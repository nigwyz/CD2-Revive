# -*- coding: utf-8 -*-
"""Bone socket dumper: measures model socket offsets (head/neck/chest/...) above the feet."""
from __future__ import absolute_import

SOCKET_NAMES = ('head', 'neck', 'chest', 'pelvis', 'spine', 'hand_l', 'hand_r', 'foot_l', 'foot_r')


def dump_sockets(game, me=None):
    """Returns {'sockets': {name: {'ok': bool, 'offset_y': float}}, 'feet': [x,y,z]}."""
    out = {}
    feet = None
    target = me
    if target is None:
        try:
            for e in game.entities():
                if type(e).__name__ == 'PlayerAvatar':
                    target = e
                    break
        except Exception:
            target = None
    if target is not None:
        try:
            p = target.position
            feet = [round(float(p.x), 2), round(float(p.y), 2), round(float(p.z), 2)]
        except Exception:
            feet = None
    for name in SOCKET_NAMES:
        entry = {'ok': False, 'offset_y': 0.0}
        try:
            if target is not None:
                m = target.get_base_model().get_socket_matrix(name)
                t = m.translation
                entry['ok'] = True
                entry['offset_y'] = round(float(t.y) - (float(target.position.y) if feet else 0.0), 2)
        except Exception:
            entry = {'ok': False, 'offset_y': 0.0}
        out[name] = entry
    return {'sockets': out, 'feet': feet}
