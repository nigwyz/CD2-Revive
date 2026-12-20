# -*- coding: utf-8 -*-
"""Agent runtime: the 60 Hz in-game tick.

Flow of one tick:
  1. poll bridge socket, drain overlay commands (settings / input / actions)
  2. refresh camera, read entities, update Kalman + visibility + projection (snapshot_builder)
  3. run extras -> aimbot -> triggerbot on the prepared candidates
  4. build the normalized frame and send it to the overlay
"""
from __future__ import absolute_import

import os
import time

from troy.bridge.client import BridgeClient
from troy.bridge.commands import CommandState
from troy.config.settings import Settings
from troy.features import snapshot_builder
from troy.features.aimbot import Aimbot
from troy.features.extras import Extras
from troy.features.triggerbot import Triggerbot
from troy.game import camera as camera_mod, weapon as weapon_mod
from troy.game.game import Game
from troy.game.input_state import InputState
from troy.game.kinematics import Kinematics
from troy.game.visibility import Visibility
from troy.util import log as logmod

log = logmod.log

_agent = None


class Agent(object):
    def __init__(self):
        self.settings = Settings()
        self.game = Game()
        self.cam = camera_mod.CameraView(self.game)
        self.kin = Kinematics()
        self.vis = Visibility(self.game)
        self.bridge = BridgeClient('127.0.0.1', 47778)
        self.cmds = CommandState(self.settings)
        self.input = InputState(self.settings)
        self.aim = Aimbot(self.settings, self.game)
        self.trig = Triggerbot(self.settings, self.game)
        self.extras = Extras(self.settings, self.game)
        self.seq = 0
        self.hits = []
        self.hp_prev = {}
        self.weapon = {'gt': -1, 'iid': 0, 'name': ''}
        self.counts = {'enemy': 0, 'vis': 0, 'team': 0, 'xray': 0}
        self.errors = 0
        self.last_tick = 0.0
        self.hidden = True

    # ------------------------------------------------------------------ helpers
    def ctx(self):
        return {
            'settings': self.settings,
            'game': self.game,
            'cam': self.cam,
            'kin': self.kin,
            'vis': self.vis,
            'weapon': self.weapon,
            'aim': self.aim,
        }

    def _suppressed(self, me):
        try:
            import ui.ui_mgr as ui_mgr
            for tag in ('uiview.exterior_show.ExteriorShowUI', 'uiview.loadingview.CLoadingView'):
                inst = ui_mgr.UIInstDict.get(tag)
                if inst is not None:
                    try:
                        if inst.isVisible():
                            return True
                    except Exception:
                        pass
        except Exception:
            pass
        try:
            bsm = getattr(self.game.g, 'battle_state_machine', None)
            st = getattr(bsm, 'cur_state', None) if bsm is not None else None
            if st is not None and st not in (1, 2):
                return True
        except Exception:
            pass
        try:
            if me is not None and getattr(me, 'hp', None) is not None and float(me.hp) <= 0:
                return True
        except Exception:
            pass
        return False

    def _update_hits(self, ents, now):
        for e in ents:
            eid = e.get('id')
            hp = e.get('hp')
            if eid is None or hp is None:
                continue
            prev = self.hp_prev.get(eid)
            if prev is not None and float(hp) < float(prev) - 0.5 and self.settings.get_bool('hit_log', True):
                delta = int(float(prev) - float(hp))
                mhp = int(e.get('mhp', 0))
                txt = 'HIT #%s  -%d  HP %d/%d' % (eid, delta, int(hp), mhp)
                self.hits.append({'ts': round(now, 3), 'id': int(eid), 'delta': -delta,
                                  'hp': int(hp), 'mhp': mhp, 'text': txt})
                log('HIT e%s -%d hp=%d/%d' % (eid, delta, int(hp), mhp))
            self.hp_prev[eid] = hp
        self.hits = [h for h in self.hits if (now - h.get('ts', 0.0)) <= 5.0]
        for eid in list(self.hp_prev.keys()):
            if eid not in set([e.get('id') for e in ents]):
                del self.hp_prev[eid]

    def _do_dump(self, kind):
        try:
            from troy.dumper import dump as dump_mod
            items = dump_mod.collect(self.game, kind, cam=self.cam, me=self.game.player())
            for one in items:
                self.bridge.send({'t': dump_mod_msg(), 'kind': one['kind'], 'data': one['data']})
            log('dump sent: %s' % ','.join([i['kind'] for i in items]))
        except Exception as ex:
            log('dump err %r' % (ex,))

    # ------------------------------------------------------------------ tick
    def tick(self):
        now = time.time()
        self.bridge.poll()
        self.cmds.drain_inbox(self.bridge.inbox)
        panic = self.cmds.panic

        if self.cmds.dump_req:
            kind = self.cmds.dump_req
            self.cmds.dump_req = None
            self._do_dump(kind)
        tp_req = self.cmds.teleport_req
        self.cmds.teleport_req = None

        me = self.game.player()
        hidden = me is None or panic or self._suppressed(me)
        cam_ok = self.cam.refresh()
        if not cam_ok:
            hidden = True
        self.weapon = weapon_mod.held_weapon(self.game, me)
        aim_active = self.input.update(self.cmds.aim_down, panic)

        cands = []
        ents = []
        items = []
        if not hidden:
            try:
                cands, ents, self.counts = snapshot_builder.prepare_entities(self.ctx(), me, now)
                items = snapshot_builder.prepare_items(self.ctx(), me)
                self._update_hits(ents, now)
            except Exception as ex:
                self.errors += 1
                log('read err %r' % (ex,))
            try:
                self.extras.tick(me, self.cam, now, False, tp_req)
            except Exception as ex:
                self.errors += 1
                log('extras err %r' % (ex,))
            try:
                self.aim.tick(me, self.cam, cands, aim_active, now)
            except Exception as ex:
                self.errors += 1
                log('aim err %r' % (ex,))
            try:
                self.trig.tick(me, cands, now, False)
            except Exception as ex:
                self.errors += 1
                log('trigger err %r' % (ex,))
        else:
            self.aim._clear(now)
            try:
                self.trig.tick(me, [], now, True)
            except Exception:
                pass
        self.hidden = hidden

        self.seq += 1
        frame = snapshot_builder.build_frame(self.ctx(), self.seq, now, me, hidden, aim_active,
                                             ents, items, list(self.hits), dict(self.counts))
        self.bridge.send(frame)
        self.cmds.end_tick()
        self.last_tick = now


def dump_mod_msg():
    return 'dump'


def _tick():
    global _agent
    if _agent is None:
        return
    try:
        _agent.tick()
    except Exception as ex:
        _agent.errors += 1
        log('tick err %r' % (ex,))
    try:
        import game3d
        game3d.delay_exec(16, _tick, (), False)
    except Exception:
        pass


def start():
    """Called once from the dev console (after the loader uploaded all modules)."""
    global _agent
    try:
        tmp = os.environ.get('TEMP') or os.environ.get('TMP') or '.'
        logmod.set_path(os.path.join(tmp, 'troy-plus', 'agent.log'))
        log('=== TROY+ agent starting ===')
        _agent = Agent()
        import game3d
        game3d.delay_exec(16, _tick, (), False)
        log('scheduler armed (60 Hz)')
        return 'ok'
    except Exception as ex:
        log('start failed %r' % (ex,))
        return 'fail %r' % (ex,)


def get_agent():
    return _agent
