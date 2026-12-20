# -*- coding: utf-8 -*-
"""Constant-velocity Kalman filter per entity (world space, one 1-D filter per axis).

The server does not send velocity, so the filter estimates position + velocity from position
samples. Used for aim prediction/lead and nothing else.
"""
from __future__ import absolute_import

_Q = 2500.0   # process noise
_R = 4.0      # measurement noise


class Kinematics(object):
    def __init__(self):
        self.state = {}

    def reset(self):
        self.state = {}

    def update(self, eid, x, y, z, now):
        """Returns filtered (px, py, pz, vx, vy, vz) in world units and units/s."""
        st = self.state.get(eid)
        if st is None:
            st = {'t': now, 'p': [[x, 0.0, 30.0, 0.0, 30.0],
                                  [y, 0.0, 30.0, 0.0, 30.0],
                                  [z, 0.0, 30.0, 0.0, 30.0]]}
            self.state[eid] = st
        else:
            dt = now - st['t']
            if dt < 0.001:
                dt = 0.001
            if dt > 0.25:
                dt = 0.25
            st['t'] = now
            meas = (x, y, z)
            for i in range(3):
                s = st['p'][i]
                px, vx, p00, p01, p11 = s[0], s[1], s[2], s[3], s[4]
                px = px + vx * dt
                p00 = p00 + dt * (2.0 * p01 + dt * p11) + _Q * dt * dt * dt / 3.0
                p01 = p01 + dt * p11 + _Q * dt * dt * 0.5
                p11 = p11 + _Q * dt
                err = meas[i] - px
                S = p00 + _R
                k0 = p00 / S
                k1 = p01 / S
                px = px + k0 * err
                vx = vx + k1 * err
                p00n = p00 - k0 * p00
                p01n = p01 - k0 * p01
                p11n = p11 - k1 * p01
                s[0], s[1], s[2], s[3], s[4] = px, vx, p00n, p01n, p11n
                if abs(meas[i] - px) > 120.0:
                    s[0] = meas[i]
                    s[1] = 0.0
                    s[2] = 30.0
                    s[3] = 0.0
                    s[4] = 30.0
        s = st['p']
        return s[0][0], s[1][0], s[2][0], s[0][1], s[1][1], s[2][1]

    def prune(self, seen, now):
        for eid in list(self.state.keys()):
            if eid not in seen and (now - self.state[eid]['t']) > 2.0:
                del self.state[eid]
