# -*- coding: utf-8 -*-
"""Raw entity reader: enumerates EntityManager._entities and extracts the fields the agent needs.

No memory scanning: every value is read through the game's own Python object graph.
"""
from __future__ import absolute_import

AVATAR_TYPES = ('Avatar', 'PlayerAvatar')
ITEM_KINDS = {
    'Chest': 'chest',
    'Airdrop': 'airdrop',
    'Vehicle4W': 'vehicle',
    'DeadPlayerBoxEntity': 'deadbox',
}


def is_team(game, e):
    """Team check: camp_mgr.is_campmate -> team_mgr.is_teammate -> camp_id == cur_camp_id."""
    try:
        g = game.g
        cm = getattr(g, 'camp_mgr', None)
        if cm is not None:
            try:
                if cm.is_campmate(e):
                    return True
            except Exception:
                pass
        tm = getattr(g, 'team_mgr', None)
        if tm is not None and hasattr(tm, 'is_teammate'):
            uid = getattr(e, 'unit_id', None) or getattr(e, 'id', None)
            try:
                if tm.is_teammate(uid):
                    return True
            except Exception:
                try:
                    if tm.is_teammate(e):
                        return True
                except Exception:
                    pass
        cid = getattr(e, 'camp_id', None)
        my = getattr(g, 'cur_camp_id', None)
        if cid not in (None, 0) and my not in (None, 0):
            return int(cid) == int(my)
    except Exception:
        pass
    return False


def is_downed(e):
    try:
        if hasattr(e, 'is_dying') and e.is_dying():
            return True
    except Exception:
        pass
    return False


def _head_socket(e):
    try:
        hsm = e.get_base_model().get_socket_matrix('head')
        ht = hsm.translation
        return float(ht.x), float(ht.y), float(ht.z)
    except Exception:
        return None, None, None


def _enemy_weapon_id(e):
    try:
        ew = e.get_weapon()
        if ew is not None:
            return int(ew.get_item_id())
    except Exception:
        pass
    return 0


def read_avatars(game, me):
    """Returns a list of dicts describing every other live Avatar/PlayerAvatar."""
    out = []
    me_id = getattr(me, 'id', None) if me is not None else None
    for e in game.entities():
        try:
            t = type(e).__name__
            if t not in AVATAR_TYPES:
                continue
            if e is me or (me_id is not None and getattr(e, 'id', None) == me_id):
                continue
            ep = getattr(e, 'position', None)
            if ep is None:
                continue
            hp = getattr(e, 'hp', None)
            mhp = getattr(e, 'max_hp', None)
            try:
                if getattr(e, 'is_destroyed', False) or not e.is_alive():
                    continue
            except Exception:
                if hp is not None and hp <= 0:
                    continue
            if hp is not None and float(hp) <= 0:
                continue
            fdx = fdz = None
            try:
                fv = e.forward()
                fdx = float(fv.x)
                fdz = float(fv.z)
            except Exception:
                pass
            hx, hy, hz = _head_socket(e)
            out.append({
                'e': e,
                'id': getattr(e, 'id', 0),
                'type': t,
                'x': float(ep.x), 'y': float(ep.y), 'z': float(ep.z),
                'hp': int(hp) if hp is not None else 0,
                'mhp': int(mhp) if mhp is not None else 0,
                'team': is_team(game, e),
                'downed': is_downed(e),
                'fdx': fdx, 'fdz': fdz,
                'hx': hx, 'hy': hy, 'hz': hz,
                'wid': _enemy_weapon_id(e),
            })
        except Exception:
            continue
    return out


def read_items(game, me):
    """Returns world item entities (chest / airdrop / vehicle / dead box) with world positions."""
    out = []
    for e in game.entities():
        try:
            kind = ITEM_KINDS.get(type(e).__name__)
            if kind is None:
                continue
            ep = getattr(e, 'position', None)
            if ep is None:
                continue
            out.append({'kind': kind, 'id': getattr(e, 'id', 0),
                        'x': float(ep.x), 'y': float(ep.y), 'z': float(ep.z)})
        except Exception:
            continue
    return out
