# -*- coding: utf-8 -*-
"""Camera snapshot + screen projection + aim rotation helpers (ported from the v24 build).

Engine facts (verified live):
  * get_cam_angles() returns degrees; forward azimuth = 90 - ang_y, pitch = -ang_z
  * turn_around_avatar_by_y(delta) adds delta to ang_y (so +y turns the view left)
  * turn_around_avatar_by_z(delta) adds delta to ang_z (so +z looks down)
  * world_to_screen() returns frame-space coordinates; scaling by design/window_size maps them to
    the 1334x750 UI design space used by the overlay.
"""
from __future__ import absolute_import

from troy.util.log import log

W = 1334.0
H = 750.0


class CameraView(object):
    def __init__(self, game):
        self.game = game
        self.cam = None
        self.c = None
        self.pos = None
        self.fwd = None
        self.right = None
        self.yaw = 0.0
        self.pitch = 0.0
        self.sx = 1.0
        self.sy = 1.0
        self.ok = False

    def refresh(self):
        self.ok = False
        cam = self.game.camera()
        if cam is None:
            return False
        self.cam = cam
        try:
            self.c = getattr(cam, 'camera', None) or cam
        except Exception:
            self.c = cam
        try:
            cp = cam.get_camera_pos()
            self.pos = (float(cp.x), float(cp.y), float(cp.z))
        except Exception:
            self.pos = None
        try:
            fw = cam.get_forward()
            self.fwd = (float(fw.x), float(fw.y), float(fw.z))
        except Exception:
            self.fwd = None
        try:
            cr = cam.get_right()
            self.right = (float(cr.x), float(cr.y), float(cr.z))
        except Exception:
            self.right = None
        try:
            a = cam.get_cam_angles()
            self.yaw = float(a['y'])
            self.pitch = float(a['z'])
        except Exception:
            pass
        try:
            ww, wh = self.game.window_size()
            if ww > 100.0 and wh > 100.0:
                self.sx = W / ww
                self.sy = H / wh
        except Exception:
            self.sx = 1.0
            self.sy = 1.0
        self.ok = self.pos is not None and self.fwd is not None
        return self.ok

    def fov_degrees(self):
        try:
            v = self.cam.get_camera_fov()
            if v:
                return float(v)
        except Exception:
            pass
        return 54.0

    def project(self, x, y, z):
        """World -> (fx, fy) in design space (1334x750), fy measured from the top, None if behind."""
        if self.c is None:
            return None
        try:
            if self.pos is not None and self.fwd is not None:
                dz = (x - self.pos[0]) * self.fwd[0] + (y - self.pos[1]) * self.fwd[1] + (z - self.pos[2]) * self.fwd[2]
                if dz <= 25.0:
                    return None
            r = self.c.world_to_screen(self.game.vector(x, y, z))
            if not r:
                return None
            fx = float(r[0]) * self.sx
            sy = float(r[1]) * self.sy
            if fx < -9000.0 or sy < -9000.0:
                return None
            if fx < -W or fx > 2.0 * W or sy < -H or sy > 2.0 * H:
                return None
            # world_to_screen already returns UI coordinates measured from the top; snapshot_builder and
            # the overlay expect top-origin design coordinates, so do not flip Y here.
            return (fx, sy)
        except Exception:
            return None

    def turn_y(self, dyaw_deg):
        try:
            if abs(dyaw_deg) > 1e-4 and self.cam is not None:
                self.cam.turn_around_avatar_by_y(-float(dyaw_deg), True)
            return True
        except Exception:
            return False

    def turn_z(self, dpitch_deg):
        try:
            if abs(dpitch_deg) > 1e-4 and self.cam is not None:
                self.cam.turn_around_avatar_by_z(-float(dpitch_deg))
            return True
        except Exception:
            return False

    def apply_aim(self, dyaw_deg, dpitch_deg):
        """Rotates the camera toward the target; deltas in degrees."""
        ok = self.turn_y(dyaw_deg)
        zok = self.turn_z(dpitch_deg)
        if not (ok and zok):
            try:
                a = self.cam.get_cam_angles()
                self.cam.set_yaw_pitch_roll_angle(float(a['y']) - float(dyaw_deg),
                                                  float(a['z']) - float(dpitch_deg), 0.0)
                return True
            except Exception:
                return False
        return True

    def set_angles(self, y, z):
        try:
            if self.cam is not None:
                self.cam.set_yaw_pitch_roll_angle(float(y), float(z), 0.0)
                return True
        except Exception:
            pass
        return False
