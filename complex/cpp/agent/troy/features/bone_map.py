# -*- coding: utf-8 -*-
"""Weapon-aware aim bone selection for aim_bone == 'auto'.

Map format: '1:head,2:chest,4:head@40:chest,...'
  * key   = weapon gun_type (me.get_weapon().get_gun_type())
  * value = bone name, 'none' (never aim), or 'close_bone@distance_m:far_bone'
"""
from __future__ import absolute_import


def auto_bone(mapping, gt, dist):
    try:
        for part in str(mapping or '').split(','):
            part = part.strip()
            if not part or ':' not in part:
                continue
            k, v = part.split(':', 1)
            if k.strip() != str(gt):
                continue
            v = v.strip()
            if '@' in v:
                close_b, rest = v.split('@', 1)
                thr, far_b = rest.split(':', 1)
                return close_b.strip() if dist <= float(thr) else far_b.strip()
            return v
    except Exception:
        pass
    return 'chest'
