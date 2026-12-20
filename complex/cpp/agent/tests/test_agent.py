# -*- coding: utf-8 -*-
"""Agent test-suite (runs under Python 3 without the game client).

Usage (from the repo root):
    python agent/tests/test_agent.py
"""
from __future__ import absolute_import

import json
import math
import os
import sys
import tempfile
import time

_HERE = os.path.dirname(os.path.abspath(__file__))
_AGENT_ROOT = os.path.dirname(_HERE)
if _AGENT_ROOT not in sys.path:
    sys.path.insert(0, _AGENT_ROOT)
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)

import mock_game  # noqa: E402

mock_game.reset_env()

from troy.config.settings import Settings  # noqa: E402
from troy.config.defaults import DEFAULTS  # noqa: E402
from troy.features import bone_map, smoothing, prediction  # noqa: E402
from troy.game.kinematics import Kinematics  # noqa: E402
from troy.dumper import dump as dump_mod  # noqa: E402
from troy import runtime as runtime_mod  # noqa: E402
from troy.util import log as logmod  # noqa: E402

PASSED = []
FAILED = []


def check(name, cond, detail=''):
    if cond:
        PASSED.append(name)
    else:
        FAILED.append('%s %s' % (name, detail))
        print('FAIL: %s %s' % (name, detail))


def test_settings():
    s = Settings()
    check('settings.defaults_count', len(s.values) == 110, str(len(s.values)))
    check('settings.default_aimbot', s.get_bool('aimbot') is True)
    check('settings.default_menu_key', s.get_int('menu_key') == 74)
    changed = s.merge({'aim_mode': 'toggle', 'aim_fov_px': 33, 'unknown_key': 1, 'show_box': 1})
    check('settings.merge', 'aim_mode' in changed and s.get_str('aim_mode') == 'toggle')
    check('settings.coerce_float', isinstance(s.get('aim_fov_px'), float) and abs(s.get_float('aim_fov_px') - 33.0) < 1e-6)
    check('settings.coerce_bool', s.get_bool('show_box') is True)
    check('settings.ignore_unknown', 'unknown_key' not in s.values)


def test_pure_math():
    check('bone_map.close', bone_map.auto_bone('4:head@40:chest,8:none', 4, 30.0) == 'head')
    check('bone_map.far', bone_map.auto_bone('4:head@40:chest,8:none', 4, 50.0) == 'chest')
    check('bone_map.none', bone_map.auto_bone('4:head@40:chest,8:none', 8, 10.0) == 'none')
    check('bone_map.default', bone_map.auto_bone('1:head', 99, 10.0) == 'chest')
    check('smoothing.snap', smoothing.time_constant(1.0, 0.016) == 1.0)
    k = smoothing.time_constant(5.0, 0.016)
    check('smoothing.range', 0.0 < k < 1.0, str(k))
    check('smoothing.snap_deg', smoothing.snap_factor(0.2, 0.5, 0.5, 1.2, 5.0) == 1.0)
    check('smoothing.fast_deg', abs(smoothing.snap_factor(0.1, 3.0, 3.0, 1.2, 5.0) - 0.45) < 1e-9)
    kin = Kinematics()
    px = 0.0
    vx = 0.0
    for i in range(10):
        px, py, pz, vx, vy, vz = kin.update(1, i * 10.0, 0.0, 0.0, 1.0 + i * 0.1)
    check('kinematics.velocity', vx > 40.0, 'vx=%.2f' % vx)
    check('kinematics.position', 70.0 < px < 130.0, 'px=%.2f' % px)


def _last_frame(agent):
    lines = [l for l in agent.bridge.outbuf.split('\n') if l.strip()]
    if not lines:
        return None
    try:
        return json.loads(lines[-1])
    except Exception:
        return None


def test_agent_loop():
    g = mock_game.reset_env()
    logmod.set_path(os.path.join(tempfile.gettempdir(), 'troy-plus-test.log'))
    agent = runtime_mod.Agent()
    s = agent.settings
    s.merge({
        'aimbot': True, 'triggerbot': True, 'aim_mode': 'hold', 'aim_bone': 'head',
        'aim_fov_px': 200.0, 'aim_smooth': 1.0, 'aim_snap_deg': 1.2, 'aim_fast_deg': 5.0,
        'aim_deadzone_deg': 0.02, 'aim_visibility_off': False, 'aim_prediction': -1.0,
        'aim_at_friends': False, 'aim_at_downed': True, 'max_enemy_dist': 300.0,
        'visibility_check': False, 'show_team': True, 'show_chest': True,
        'trigger_visible_only': True, 'trigger_delay_ms': 0.0, 'trigger_hold_ms': 20.0,
        'trigger_gap_ms': 20.0, 'radar_north_lock': False, 'adv_uav': True,
        'aim_dist': 250.0,
    })
    # aim down (hold) and run a few ticks
    agent.cmds.aim_down = True
    weapon_comp = g.player.Weapon
    for _ in range(4):
        agent.tick()
        time.sleep(0.012)
        agent.cmds.aim_down = True

    frame = _last_frame(agent)
    check('frame.emitted', frame is not None and frame.get('t') == 'frame')
    if frame:
        ids = [e['id'] for e in frame.get('entities', [])]
        check('frame.entities', 9001 in ids and 9002 in ids and 9003 in ids, str(ids))
        e1 = [e for e in frame['entities'] if e['id'] == 9001][0]
        check('frame.enemy_box', 'bmin' in e1 and 'bmax' in e1, str(e1))
        check('frame.enemy_label', 'ENEMY' in e1['name'] and '60m' in e1['name'], e1['name'])
        check('frame.radar', 'radar' in e1)
        check('frame.chest_item', any(i['kind'] == 'chest' for i in frame.get('items', [])))
        check('frame.counts', frame['counts']['enemy'] >= 3 and frame['counts']['team'] >= 1, str(frame['counts']))
        check('frame.aim_active', frame['aim']['active'] is True and frame['aim']['target'] == 9001, str(frame['aim']))

    # aimbot should have turned the camera toward enemy 9001 (dead ahead -> error near zero)
    cam = g.world.active_camera
    check('aimbot.locked', agent.aim.active and agent.aim.target_id == 9001, 'target=%r' % agent.aim.target_id)
    check('aimbot.camera_moved', abs(cam.yaw) < 8.0, 'yaw=%.3f' % cam.yaw)
    check('aimbot.ticks', agent.aim.ticks >= 1, str(agent.aim.ticks))

    # triggerbot: crosshair is on 9001 (box centered at screen centre) -> must fire
    check('trigger.fired', weapon_comp.down_calls > 0, 'down=%d' % weapon_comp.down_calls)

    # release aim key -> no aim target, triggerbot stops
    agent.cmds.aim_down = False
    for _ in range(3):
        agent.tick()
        agent.cmds.aim_down = False
        time.sleep(0.012)
    check('aimbot.released', agent.aim.active is False)

    # panic -> hidden frame, trigger released
    agent.cmds.panic = True
    agent.tick()
    agent.cmds.panic = False
    frame = _last_frame(agent)
    check('frame.hidden_on_panic', frame is not None and frame.get('hidden') is True)
    check('trigger.released', weapon_comp.is_firing is False)

    # hit log: drop enemy hp and tick
    g2, ents, _ = mock_game.make_env()
    hut = [e for e in ents.values() if e.id == 9001]
    agent2 = runtime_mod.Agent()
    agent2.settings.merge({'aimbot': False, 'triggerbot': False, 'visibility_check': False})
    agent2.tick()
    ents[9001].hp = 35
    agent2.tick()
    frame = _last_frame(agent2)
    check('hit_feed', frame is not None and any(h['id'] == 9001 and h['delta'] == -45 for h in frame.get('hits', [])),
          str(frame.get('hits') if frame else None))
    return True


def test_dumper():
    g = mock_game.reset_env()
    items = dump_mod.collect(None, 'all') if False else None
    from troy.game.game import Game
    game = Game()
    collected = dump_mod.collect(game, 'all')
    kinds = dict((c['kind'], c['data']) for c in collected)
    check('dumper.kinds', set(kinds.keys()) == {'weapons', 'entities', 'sockets', 'camera'}, str(list(kinds.keys())))
    check('dumper.weapons', kinds['weapons']['count'] == 3 and kinds['weapons']['guns'][0]['gun_name'] in ('vhs', 'awp', 'shotgun'))
    check('dumper.entities', 'PlayerAvatar' in kinds['entities']['classes'] or 'Avatar' in kinds['entities']['classes'])
    check('dumper.sockets', kinds['sockets']['sockets']['head']['ok'] is True and
          abs(kinds['sockets']['sockets']['head']['offset_y'] - 17.7) < 0.1)
    check('dumper.camera', kinds['camera']['ok'] is True and kinds['camera']['design'] == [1334.0, 750.0])
    tmp = os.path.join(tempfile.gettempdir(), 'troy-plus-dump-test')
    written = dump_mod.dump_all(tmp, 'weapons')
    check('dumper.written', 'weapons.json' in written and os.path.isfile(os.path.join(tmp, 'weapons.json')), written)


def test_bridge_client():
    import socket
    import threading
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(('127.0.0.1', 0))
    port = srv.getsockname()[1]
    srv.listen(1)
    received = []

    def server():
        try:
            conn, _ = srv.accept()
            conn.sendall(b'{"t":"settings","values":{"aim_bone":"neck"}}\n{"t":"input","aim_down":true,"panic":false}\n')
            time.sleep(0.25)
            try:
                data = conn.recv(65536)
                if data:
                    received.append(data)
            except Exception:
                pass
            conn.close()
        except Exception:
            pass
        srv.close()

    th = threading.Thread(target=server)
    th.daemon = True
    th.start()
    from troy.bridge.client import BridgeClient
    c = BridgeClient('127.0.0.1', port)
    deadline = time.time() + 2.0
    while time.time() < deadline and len(c.inbox) < 2:
        c.poll()
        time.sleep(0.01)
    check('bridge.receive', len(c.inbox) >= 2 and any(m.get('t') == 'input' for m in c.inbox), str(c.inbox))
    c.send({'t': 'frame', 'seq': 1})
    time.sleep(0.05)
    c.poll()
    th.join(timeout=1.0)
    check('bridge.send', bool(received) and b'"seq":1' in received[0], repr(received)[:80])


def main():
    test_settings()
    test_pure_math()
    test_agent_loop()
    test_dumper()
    test_bridge_client()
    print('---')
    print('passed: %d  failed: %d' % (len(PASSED), len(FAILED)))
    if FAILED:
        for f in FAILED:
            print('  FAILED:', f)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
