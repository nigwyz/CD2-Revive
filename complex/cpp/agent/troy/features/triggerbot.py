# -*- coding: utf-8 -*-
"""Triggerbot: fires real weapon rounds when the crosshair is on a (visible) enemy box.

Pulses: hold trigger_hold_ms, release, wait trigger_gap_ms, repeat. Visible-only mode skips
targets the visibility ray marks as hidden behind cover.
"""
from __future__ import absolute_import

from troy.game.camera import W, H
from troy.util.log import log


def _fire_component(me):
    try:
        comp = getattr(me, 'Weapon', None) if me is not None else None
        if comp is not None:
            return comp, getattr(comp, '_fire_operator', None)
    except Exception:
        pass
    return None, None


def fire(me, down, game=None):
    """Sends the fire button down/up through the weapon component (verified: ammo drops, is_firing True)."""
    comp, fo = _fire_component(me)
    try:
        if comp is not None:
            if down:
                if hasattr(comp, 'on_fire_btn_down'):
                    comp.on_fire_btn_down()
                    return True
                if fo is not None and hasattr(fo, 'on_fire_btn_down'):
                    fo.on_fire_btn_down()
                    return True
                if fo is not None and hasattr(fo, 'do_fire'):
                    fo.do_fire()
                    return True
            else:
                if hasattr(comp, 'on_fire_btn_up'):
                    comp.on_fire_btn_up()
                    return True
                if fo is not None and hasattr(fo, 'on_fire_btn_up'):
                    fo.on_fire_btn_up()
                    return True
    except Exception:
        pass
    # fallbacks: keyboard manager event, then the weapon object returned by get_weapon()
    try:
        if game is not None and game.g is not None:
            km = getattr(game.g, 'keyboard_manager', None)
            if km is not None:
                import helper.KeyboardDef as KD
                km.invoke_event(int(getattr(KD, 'ACTION_FIGHT_FIRE', 20000)), bool(down))
                return True
    except Exception:
        pass
    try:
        w = None
        if me is not None:
            for fn in ('get_weapon', 'get_first_equip', 'get_cur_weapon'):
                if hasattr(me, fn):
                    try:
                        w = getattr(me, fn)()
                    except Exception:
                        w = None
                    if w is not None:
                        break
        wc = w
        if wc is not None and not hasattr(wc, 'on_fire_btn_down'):
            wc = getattr(wc, 'Weapon', None) or getattr(wc, 'weapon', None)
        if wc is not None and hasattr(wc, 'on_fire_btn_down'):
            if down:
                wc.on_fire_btn_down()
            elif hasattr(wc, 'on_fire_btn_up'):
                wc.on_fire_btn_up()
            return True
    except Exception:
        pass
    return False


class Triggerbot(object):
    def __init__(self, settings, game):
        self.settings = settings
        self.game = game
        self.since = 0.0
        self.pressed = False
        self.down_t = 0.0
        self.last_up = 0.0
        self.shots = 0
        self.last_log = 0.0

    def release(self, me, now):
        self.since = 0.0
        if self.pressed:
            try:
                fire(me, False, self.game)
            except Exception:
                pass
            self.pressed = False
            self.last_up = now

    def tick(self, me, cands, now, panic):
        s = self.settings
        if not s.get_bool('triggerbot', False) or panic:
            self.release(me, now)
            return
        pad = float(s.get_float('trigger_pad', 0.0))
        cx0 = W * 0.5
        cy0 = H * 0.5
        target = None
        amax = float(s.get_float('aim_dist', 250.0))
        vis_only = s.get_bool('trigger_visible_only', True)
        down_ok = s.get_bool('aim_at_downed', False)
        for c in cands:
            if c.get('team'):
                continue
            if c.get('downed') and not down_ok:
                continue
            if c.get('d', 1e9) > amax:
                continue
            if vis_only and not c.get('visible', True):
                continue
            if not c.get('proj'):
                continue
            # top-down design coords: top (head) < bottom (feet)
            if (c['left'] - pad) <= cx0 <= (c['right'] + pad) and (c['top'] - pad) <= cy0 <= (c['bottom'] + pad):
                target = c
                break
        if target is None:
            self.release(me, now)
            return
        if not self.since:
            self.since = now
        if (now - self.since) * 1000.0 < float(s.get_float('trigger_delay_ms', 80)):
            return
        if self.pressed:
            if now - (self.down_t or 0.0) >= float(s.get_float('trigger_hold_ms', 45)) / 1000.0:
                fire(me, False, self.game)
                self.pressed = False
                self.last_up = now
        else:
            if now - (self.last_up or 0.0) >= float(s.get_float('trigger_gap_ms', 75)) / 1000.0:
                if fire(me, True, self.game):
                    self.pressed = True
                    self.down_t = now
                    self.shots += 1
                    if now - (self.last_log or 0.0) >= 1.0:
                        self.last_log = now
                        log('triggerbot: firing at %r d=%.0f shots=%d' % (
                            target.get('id'), target.get('d', 0.0), self.shots))
