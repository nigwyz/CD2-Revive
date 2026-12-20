# -*- coding: utf-8 -*-
"""Aimbot: target lock, bone selection, prediction, smoothing and camera rotation.

Ported from the v24 build; every delta is computed in radians, applied in degrees via the camera
helpers (turn_around_avatar_by_y/z with set_yaw_pitch_roll_angle fallback).
"""
from __future__ import absolute_import

import math

from troy.features import bone_map, prediction, smoothing, target_select
from troy.game import weapon as weapon_mod
from troy.util.log import log
from troy.util.mathutil import asin_clamped, wrap_rad


class Aimbot(object):
    def __init__(self, settings, game):
        self.settings = settings
        self.game = game
        self.state = {'target': None, 't0': 0.0}
        self.last_t = 0.0
        self.last_log = 0.0
        self.ticks = 0
        self.active = False
        self.target_id = 0
        self.dyaw_deg = 0.0
        self.dpitch_deg = 0.0
        self.lead = 0.0
        self.k = 0.0
        self.bone_used = ''
        self.gt_used = -1

    def _clear(self, now):
        self.active = False
        self.target_id = 0
        self.state['target'] = None
        self.last_t = now

    def tick(self, me, cam, cands, aim_active, now):
        s = self.settings
        if not aim_active or not s.get_bool('aimbot', False):
            self._clear(now)
            return False

        best = target_select.select_target(cands, s, self.state, now)
        if best is None:
            self._clear(now)
            return False
        bid = best.get('id')
        if bid != self.state.get('target'):
            self.state['target'] = bid
            self.state['t0'] = now
        self.target_id = bid
        self.active = True

        # reaction delay after switching to a new target
        rms = float(s.get_float('aim_reaction_ms', 0) or 0)
        if rms > 0.0 and (now - (self.state.get('t0', 0.0) or 0.0)) * 1000.0 < rms:
            self.last_t = now
            return False

        # aim bone (auto = weapon gun_type -> aim_bone_map)
        bone = s.get_str('aim_bone', 'head')
        gt = -1
        if bone == 'auto':
            gt = weapon_mod.gun_type(me)
            bone = bone_map.auto_bone(s.get_str('aim_bone_map', ''), gt, best.get('d', 0.0))
            if bone == 'none':
                self._clear(now)
                return False
        self.bone_used = bone
        self.gt_used = gt

        # prediction / lead
        pred_cfg = float(s.get_float('aim_prediction', 0.0) or 0.0)
        pred = prediction.lead_seconds(s, self.game, me, float(best.get('d', 0.0)) * 10.0, pred_cfg)
        self.lead = pred
        tx, ty, tz = prediction.target_point(best, bone, s, pred)

        cp = cam.pos
        fw = cam.fwd
        if cp is None or fw is None:
            return False
        dx = tx - cp[0]
        dy = ty - cp[1]
        dz = tz - cp[2]
        n = math.sqrt(dx * dx + dy * dy + dz * dz)
        if n < 1e-3:
            return False
        dx /= n
        dy /= n
        dz /= n
        fn = math.sqrt(fw[0] * fw[0] + fw[1] * fw[1] + fw[2] * fw[2]) or 1.0
        fxn, fyn, fzn = fw[0] / fn, fw[1] / fn, fw[2] / fn
        dyaw = wrap_rad(math.atan2(dx, dz) - math.atan2(fxn, fzn))
        dpitch = asin_clamped(dy) - asin_clamped(fyn)

        # time-based smoothing + snap / fast recovery
        lastt = self.last_t or 0.0
        dt = now - lastt if lastt > 0.0 else 0.016
        if dt < 0.004:
            dt = 0.004
        if dt > 0.060:
            dt = 0.060
        self.last_t = now
        k = smoothing.time_constant(s.get_float('aim_smooth', 5.0), dt)
        eyaw = abs(math.degrees(dyaw))
        epit = abs(math.degrees(dpitch))
        k = smoothing.snap_factor(k, eyaw, epit,
                                  float(s.get_float('aim_snap_deg', 1.2) or 0.0),
                                  float(s.get_float('aim_fast_deg', 5.0) or 0.0))
        self.k = k

        lim = float(s.get_float('aim_max_step', 0.35))
        sy = dyaw * k * float(s.get_float('aim_yaw_sign', 1.0))
        sp = dpitch * k * float(s.get_float('aim_pitch_sign', 1.0))
        if sy > lim:
            sy = lim
        elif sy < -lim:
            sy = -lim
        if sp > lim:
            sp = lim
        elif sp < -lim:
            sp = -lim

        dz_deg = float(s.get_float('aim_deadzone_deg', 0.10) or 0.0)
        yaw_deg = math.degrees(sy)
        pit_deg = math.degrees(sp)
        self.dyaw_deg = math.degrees(dyaw)
        self.dpitch_deg = math.degrees(dpitch)
        if abs(yaw_deg) > dz_deg or abs(pit_deg) > dz_deg:
            cam.apply_aim(yaw_deg, pit_deg)

        self.ticks += 1
        if now - self.last_log >= 1.0:
            self.last_log = now
            log('aim tick: target=%r d=%.0f bone=%s gt=%s dyaw=%.2fdeg dpitch=%.2fdeg k=%.2f pred=%.2f ticks=%d' % (
                bid, best.get('d', 0.0), bone, gt, math.degrees(dyaw), math.degrees(dpitch), k, pred, self.ticks))
        return True
