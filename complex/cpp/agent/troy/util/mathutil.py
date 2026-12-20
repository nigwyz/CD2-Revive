# -*- coding: utf-8 -*-
"""Small math helpers shared by feature modules."""
from __future__ import absolute_import

import math


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def length2(x, y):
    return math.sqrt(x * x + y * y)


def length3(x, y, z):
    return math.sqrt(x * x + y * y + z * z)


def wrap_rad(a):
    while a > math.pi:
        a -= 2.0 * math.pi
    while a < -math.pi:
        a += 2.0 * math.pi
    return a


def asin_clamped(v):
    return math.asin(clamp(v, -1.0, 1.0))
