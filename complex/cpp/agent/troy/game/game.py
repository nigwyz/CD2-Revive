# -*- coding: utf-8 -*-
"""Access layer for the host game's Python modules (g, game3d, math3d, EntityManager, ca.info_gun)."""
from __future__ import absolute_import

import sys


def _module(name):
    m = sys.modules.get(name)
    if m is not None:
        return m
    try:
        __import__(name)
        return sys.modules.get(name)
    except Exception:
        return None


class Game(object):
    """All game imports are resolved lazily so the agent can run against a mock game in tests."""

    def __init__(self):
        self.g = _module('g')
        self.game3d = _module('game3d')
        self.math3d = _module('math3d')
        self.em = _module('common.EntityManager')
        self.cc = _module('cc')
        self.cconst = _module('cconst')
        self.info_gun = _module('ca.info_gun')

    def player(self):
        try:
            return getattr(self.g, 'player', None)
        except Exception:
            return None

    def world(self):
        try:
            return getattr(self.g, 'world', None)
        except Exception:
            return None

    def state(self):
        try:
            return int(getattr(self.g, 'cur_game_state', 0) or 0)
        except Exception:
            return 0

    def camera(self):
        w = self.world()
        try:
            return getattr(w, 'active_camera', None) if w is not None else None
        except Exception:
            return None

    def scene(self):
        try:
            return getattr(self.g, 'current_scene', None)
        except Exception:
            return None

    def entities(self):
        try:
            if self.em is not None and hasattr(self.em, 'EntityManager'):
                return list(self.em.EntityManager._entities.values())
        except Exception:
            pass
        return []

    def vector(self, x, y, z):
        try:
            return self.math3d.vector(x, y, z)
        except Exception:
            return None

    def window_size(self):
        try:
            ws = self.game3d.get_window_size()
            return float(ws[0]), float(ws[1])
        except Exception:
            return 1334.0, 750.0
