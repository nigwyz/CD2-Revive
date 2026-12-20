# -*- coding: utf-8 -*-
"""Line-of-sight check via the game's physics ray_cast (ported from the v24 build).

Ray from the player's eye to the enemy chest; the first ~3 m are skipped so the player's own
platform / ledge / structure right in front of the eye does not count as cover.
"""
from __future__ import absolute_import

import math


class Visibility(object):
    def __init__(self, game):
        self.game = game
        self.cache = {}     # eid -> (visible, ts)
        self._mask = None

    def ray_mask(self):
        if self._mask is not None:
            return self._mask
        m = 3218864127 & 0xFFFFFFFF
        try:
            cc = self.game.cconst
            if cc is not None:
                m = int(getattr(cc, 'COLLISION_GROUP_ALL', 3218864127))
                for nm in ('COLLISION_GROUP_PLAYER', 'COLLISION_GROUP_PLAYER_PART', 'COLLISION_GROUP_SMALL_THING',
                           'COLLISION_GROUP_CAMERA', 'COLLISION_GROUP_PICKABLE', 'COLLISION_GROUP_GRENADE',
                           'COLLISION_GROUP_TRAP'):
                    m = m & ~int(getattr(cc, nm, 0))
        except Exception:
            pass
        m = m & 0xFFFFFFFF
        self._mask = m
        return m

    def is_visible(self, scene, org, eid, ex, ey, ez, now, settings):
        if not settings.get_bool('visibility_check', True):
            return True
        cached = self.cache.get(eid)
        if cached is not None and (now - cached[1]) < settings.get_float('vis_interval', 0.15):
            return cached[0]
        res = True
        try:
            if scene is not None and org is not None:
                col = getattr(scene, 'scene_col', None)
                if col is not None:
                    mask = self.ray_mask()
                    cxp, cyp, czp = float(org[0]), float(org[1]), float(org[2])
                    tx, ty, tz = float(ex), float(ey) + 12.0, float(ez)
                    ddx, ddy, ddz = tx - cxp, ty - cyp, tz - czp
                    ddl = math.sqrt(ddx * ddx + ddy * ddy + ddz * ddz)
                    skip = 30.0
                    if ddl > 1.0 and skip > ddl * 0.3:
                        skip = ddl * 0.3
                    if ddl > 1.0:
                        sx = cxp + ddx / ddl * skip
                        sy = cyp + ddy / ddl * skip
                        sz = czp + ddz / ddl * skip
                    else:
                        sx, sy, sz = cxp, cyp, czp
                    r = col.ray_cast(self.game.vector(sx, sy, sz), self.game.vector(tx, ty, tz), mask, mask)
                    if r and r[0]:
                        frac = None
                        try:
                            frac = float(r[3])
                        except Exception:
                            frac = None
                        if frac is not None and frac >= 0.97:
                            res = True
                        else:
                            own = False
                            try:
                                obj = r[-1]
                                hid = getattr(obj, 'usr_data', None)
                                if hid is None:
                                    mdl = getattr(obj, 'model', None)
                                    if mdl is not None:
                                        hid = getattr(mdl, 'usr_data', None)
                                if hid is not None and str(hid) == str(eid):
                                    own = True
                            except Exception:
                                own = False
                            if own:
                                res = True
                            else:
                                try:
                                    hpnt = r[1]
                                    hd = math.sqrt((float(hpnt.x) - cxp) ** 2 + (float(hpnt.y) - cyp) ** 2 +
                                                   (float(hpnt.z) - czp) ** 2)
                                    ed = math.sqrt((tx - cxp) ** 2 + (ty - cyp) ** 2 + (tz - czp) ** 2)
                                    res = hd >= (ed - settings.get_float('vis_margin', 10.0))
                                except Exception:
                                    res = False
                    else:
                        res = True
        except Exception:
            res = True
        self.cache[eid] = (res, now)
        return res

    def prune(self, now, keep_seconds=5.0):
        for eid in list(self.cache.keys()):
            if (now - self.cache[eid][1]) > keep_seconds:
                del self.cache[eid]
