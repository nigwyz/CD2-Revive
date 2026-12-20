# -*- coding: utf-8 -*-
"""v24 extra client-side features: recoil control, no-spread, rapid fire, no reload, speed,
big jump, free fly, teleport. All default OFF (toggled from the overlay MISC/AIMBOT tabs)."""
from __future__ import absolute_import

import math

from troy.util.log import log


class Extras(object):
    def __init__(self, settings, game):
        self.settings = settings
        self.game = game
        self.rc_y = 0.0
        self.rc_z = 0.0
        self.spread_w = None
        self.spread_orig = None
        self.spd_applied = 1.0
        self.jump_orig = None
        self.fly_applied = False
        self.teleport_log = 0.0

    # ---- recoil control: while firing pull the view down aim_rcs deg/tick --------------------
    def rcs(self, me, cam, panic):
        rc = float(self.settings.get_float('aim_rcs', 0.0) or 0.0)
        if rc <= 0.0 or panic or me is None:
            return
        try:
            wc = getattr(me, 'Weapon', None)
            firing = False
            if wc is not None:
                v = getattr(wc, 'is_firing', None)
                firing = bool(v() if callable(v) else v)
            if firing and cam.cam is not None:
                cam.cam.turn_around_avatar_by_z(float(rc))
        except Exception:
            pass

    # ---- camera No Recoil: restore the pre-fire angles while the trigger is held -------------
    def norecoil(self, me, cam, panic):
        if not self.settings.get_bool('no_recoil', False) or panic:
            return
        try:
            wc = getattr(me, 'Weapon', None)
            fv = getattr(wc, 'is_firing', None) if wc is not None else None
            firing = bool(fv() if callable(fv) else fv)
            if cam.cam is None:
                return
            a = cam.cam.get_cam_angles()
            y = float(a['y'])
            z = float(a['z'])
            if not firing:
                self.rc_y, self.rc_z = y, z
                return
            dy = y - self.rc_y
            dz = z - self.rc_z
            if abs(dy) < 6.0 and abs(dz) < 6.0:
                cam.cam.set_yaw_pitch_roll_angle(self.rc_y, self.rc_z, 0.0)
                self.rc_y = self.rc_y + dy * 0.03
                self.rc_z = self.rc_z + dz * 0.03
            else:
                self.rc_y, self.rc_z = y, z
        except Exception:
            pass

    # ---- No Spread: zero get_scattering_angle on the held weapon -----------------------------
    def nospread(self, me, panic):
        on = self.settings.get_bool('no_spread', False) and not panic
        try:
            w = me.get_weapon() if me is not None else None
        except Exception:
            w = None
        prev = self.spread_w
        if prev is not None and (prev is not w or not on):
            try:
                if self.spread_orig is not None:
                    prev.get_scattering_angle = self.spread_orig
            except Exception:
                pass
            self.spread_w = None
            self.spread_orig = None
        if on and w is not None and self.spread_w is not w:
            try:
                orig = getattr(w, 'get_scattering_angle', None)
                if orig is not None:
                    self.spread_orig = orig
                    w.get_scattering_angle = lambda: 0.0
                    self.spread_w = w
            except Exception:
                pass

    # ---- Rapid fire --------------------------------------------------------------------------
    def rapid(self, me, panic):
        if not self.settings.get_bool('rapid_fire', False) or panic:
            return
        try:
            wc = getattr(me, 'Weapon', None)
            fo = getattr(wc, '_fire_operator', None) if wc is not None else None
            if fo is not None and hasattr(fo, 'next_fire_valid_time'):
                try:
                    fo.next_fire_valid_time = 0.0
                except Exception:
                    pass
        except Exception:
            pass

    # ---- No reload: keep the magazine topped up client-side ----------------------------------
    def noreload(self, me, panic):
        if not self.settings.get_bool('no_reload', False) or panic:
            return
        try:
            w = me.get_weapon()
            cap = None
            try:
                cap = int(w.get_capacity())
            except Exception:
                cap = None
            if cap is None or cap <= 0:
                cap = 30
            for nm in ('_bullet_num', 'bullet_num'):
                if hasattr(w, nm):
                    try:
                        if int(getattr(w, nm) or 0) < cap:
                            setattr(w, nm, cap)
                    except Exception:
                        pass
        except Exception:
            pass

    # ---- Speed -------------------------------------------------------------------------------
    def speed(self, me):
        try:
            f = float(self.settings.get_float('speed_mult', 1.0) or 1.0) if self.settings.get_bool('speed_on', False) else 1.0
            if f < 1.0:
                f = 1.0
            if f > 3.0:
                f = 3.0
            if abs(self.spd_applied - f) > 1e-3:
                ok = False
                if hasattr(me, 'set_speed_factor'):
                    try:
                        me.set_speed_factor(f)
                        ok = True
                    except Exception:
                        ok = False
                if not ok:
                    try:
                        me._move_speed_factor = f
                        ok = True
                    except Exception:
                        pass
                self.spd_applied = f if ok else 1.0
                log('speed factor -> %g (ok=%r)' % (f, ok))
        except Exception:
            pass

    # ---- Big jump ----------------------------------------------------------------------------
    def jump(self, me):
        try:
            on = self.settings.get_bool('big_jump', False)
            m = float(self.settings.get_float('jump_mult', 1.6) or 1.6)
            if not hasattr(me, 'jump_speed'):
                return
            if self.jump_orig is None:
                self.jump_orig = float(me.jump_speed or 95.0)
            tgt = float(self.jump_orig) * (m if on else 1.0)
            if abs(float(me.jump_speed or 0.0) - tgt) > 0.01:
                me.jump_speed = tgt
        except Exception:
            pass

    # ---- Free fly ----------------------------------------------------------------------------
    def fly(self, me):
        try:
            on = self.settings.get_bool('fly_on', False)
            if on != bool(self.fly_applied):
                ok = False
                if hasattr(me, 'set_free_fly'):
                    try:
                        me.set_free_fly(on)
                        ok = True
                    except Exception:
                        ok = False
                self.fly_applied = on if ok else False
                log('fly -> %r (ok=%r)' % (on, ok))
        except Exception:
            pass

    # ---- Teleport forward (requested from the overlay MISC tab) ------------------------------
    def teleport(self, me, cam, req):
        if req is None or me is None:
            return
        try:
            fw = cam.fwd or (0.0, 0.0, 1.0)
            fl = math.sqrt(fw[0] * fw[0] + fw[2] * fw[2]) or 1.0
            p = me.position
            dist = float(req) * 10.0
            tx = float(p.x) + fw[0] / fl * dist
            tz = float(p.z) + fw[2] / fl * dist
            ty = float(p.y)
            ec = getattr(me, 'EntityCtrl', None)
            fn = None
            if ec is not None:
                fn = (getattr(ec, '_set_character_pos', None) or getattr(ec, 'fix_pos', None) or
                      getattr(ec, 'set_real_pos', None))
            ok = False
            vec = self.game.vector(tx, ty, tz)
            if fn is not None and vec is not None:
                try:
                    fn(vec)
                    ok = True
                except Exception:
                    ok = False
            if not ok and vec is not None:
                try:
                    me.position = vec
                    ok = True
                except Exception:
                    pass
            log('teleport -> (%.0f,%.0f,%.0f) ok=%r' % (tx, ty, tz, ok))
        except Exception as ex:
            log('teleport err %r' % (ex,))

    def tick(self, me, cam, now, panic, teleport_req=None):
        self.norecoil(me, cam, panic)
        self.nospread(me, panic)
        self.rapid(me, panic)
        self.noreload(me, panic)
        self.speed(me)
        self.jump(me)
        self.fly(me)
        self.rcs(me, cam, panic)
        if teleport_req is not None:
            self.teleport(me, cam, teleport_req)
