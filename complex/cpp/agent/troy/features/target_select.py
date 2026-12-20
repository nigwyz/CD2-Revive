# -*- coding: utf-8 -*-
"""Target selection for the aimbot: filters, priority scoring, single-lock / hysteresis."""
from __future__ import absolute_import

import math

from troy.game.camera import W, H


def candidate_score(cand, settings):
    """Lower is better. mode: fov (pixel distance to crosshair) | dist | hp."""
    mode = settings.get_str('aim_priority', 'fov')
    if mode == 'dist':
        return cand.get('d', 1e9)
    if mode == 'hp':
        return float(cand.get('hp') or 0) + cand.get('d', 0.0) * 0.01
    rx = cand['fx'] - W * 0.5
    ry = cand['fy'] - H * 0.5
    return math.sqrt(rx * rx + ry * ry)


def select_target(cands, settings, state, now):
    """Returns the best candidate dict or None. state = {'target': id, 't0': ts}."""
    fov = float(settings.get_float('aim_fov_px', 120.0))
    amax = float(settings.get_float('aim_dist', 250.0))
    vis_only = settings.get_bool('aim_visible_only', False)
    friends = settings.get_bool('aim_at_friends', False)
    down_ok = settings.get_bool('aim_at_downed', False)

    best = None
    best_score = 1e18
    cur = state.get('target')
    cur_c = None
    cur_score = 1e18

    for c in cands:
        if c.get('team') and not friends:
            continue
        if c.get('downed') and not down_ok:
            continue
        if c.get('d', 1e9) > amax:
            continue
        if vis_only and not c.get('visible', True):
            continue
        if not c.get('proj'):
            continue
        rx = c['fx'] - W * 0.5
        ry = c['fy'] - H * 0.5
        rr = math.sqrt(rx * rx + ry * ry)
        if rr > fov:
            continue
        score = candidate_score(c, settings)
        if cur is not None and c.get('id') == cur:
            cur_c = c
            cur_score = score
        if score < best_score:
            best_score = score
            best = c

    if best is None:
        return None
    if cur_c is not None and cur_c is not best:
        if settings.get_bool('aim_single_lock', True):
            best = cur_c
        else:
            hyst = float(settings.get_float('aim_hysteresis', 0.15))
            if cur_score <= best_score * (1.0 + hyst):
                best = cur_c
    return best
