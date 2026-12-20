# -*- coding: utf-8 -*-
"""Camera dumper: captures the camera convention (position, forward, angles, fov) for calibration."""
from __future__ import absolute_import

from troy.game.camera import W, H


def _vec3(v):
    try:
        return [round(float(v.x), 3), round(float(v.y), 3), round(float(v.z), 3)]
    except Exception:
        return None


def dump_camera(game, cam):
    """Returns a dict describing the current camera state and the design/window size mapping."""
    out = {'design': [W, H], 'ok': False}
    if cam is None or getattr(cam, 'cam', None) is None:
        return out
    raw = cam.cam
    out['ok'] = True
    out['pos'] = list(cam.pos) if cam.pos is not None else None
    out['fwd'] = list(cam.fwd) if cam.fwd is not None else None
    out['right'] = list(cam.right) if cam.right is not None else None
    out['yaw_deg'] = round(cam.yaw, 3)
    out['pitch_deg'] = round(cam.pitch, 3)
    out['fov'] = round(cam.fov_degrees(), 2)
    try:
        out['scale'] = [round(cam.sx, 5), round(cam.sy, 5)]
        ww, wh = game.window_size()
        out['window'] = [ww, wh]
    except Exception:
        pass
    try:
        out['angles'] = {'y': float(raw.get_cam_angles()['y']), 'z': float(raw.get_cam_angles()['z'])}
    except Exception:
        pass
    return out
