# -*- coding: utf-8 -*-
"""Time-based exponential aim smoothing + snap / fast-recovery helpers (ported from v24)."""
from __future__ import absolute_import


def time_constant(smooth, dt):
    """k = 1 - (1 - 1/smooth)^(dt*60): frame-rate independent; smooth<=1 snaps."""
    sm = float(smooth)
    base = 1.0 / max(1.0, sm)
    if base >= 1.0:
        return 1.0
    if dt < 0.004:
        dt = 0.004
    if dt > 0.060:
        dt = 0.060
    return 1.0 - (1.0 - base) ** (dt * 60.0)


def snap_factor(k, eyaw_deg, epit_deg, snap_deg, fast_deg):
    """snap_deg: instant settle inside this error; fast_deg: recover at >= 0.45/tick (beats recoil)."""
    if snap_deg > 0.0 and eyaw_deg <= snap_deg and epit_deg <= snap_deg:
        return 1.0
    if eyaw_deg <= fast_deg and epit_deg <= fast_deg and k < 0.45:
        return 0.45
    return k
