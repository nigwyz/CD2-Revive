# -*- coding: utf-8 -*-
"""Weapon helpers: held gun type / item id / display name and auto-lead time from ca.info_gun."""
from __future__ import absolute_import


def info_row(game, iid):
    try:
        ig = game.info_gun
        if ig is not None and iid:
            return ig.gData.get(iid)
    except Exception:
        pass
    return None


def gun_type(me):
    try:
        w = me.get_weapon() if me is not None else None
        if w is not None and hasattr(w, 'get_gun_type'):
            return int(w.get_gun_type())
    except Exception:
        pass
    return -1


def _clean_name(v):
    if isinstance(v, bytes) and not isinstance(v, str):
        try:
            v = v.decode('utf-8', 'replace')
        except Exception:
            v = ''
    return v or ''


def gun_name(game, iid):
    row = info_row(game, iid)
    if not row:
        return ''
    nm = ''
    try:
        nm = _clean_name(row.get('gun_name') or '')
        if not nm:
            v2 = _clean_name(row.get('name') or '')
            if v2 and '?' not in v2 and '\ufffd' not in v2:
                nm = v2
    except Exception:
        nm = ''
    if nm:
        nm = nm.replace('_', ' ').upper()
    else:
        nm = 'GUN'
    if len(nm) > 14:
        nm = nm[:14] + '~'
    return str(nm)


def held_weapon(game, me):
    """Returns {'gt': gun_type, 'iid': item_id, 'name': display name, 'capacity': int}."""
    info = {'gt': -1, 'iid': 0, 'name': '', 'capacity': 0}
    try:
        w = me.get_weapon() if me is not None else None
        if w is None:
            return info
        try:
            info['iid'] = int(w.get_item_id())
        except Exception:
            info['iid'] = 0
        try:
            info['gt'] = int(w.get_gun_type())
        except Exception:
            info['gt'] = -1
        try:
            info['capacity'] = int(w.get_capacity())
        except Exception:
            info['capacity'] = 0
        if info['iid']:
            info['name'] = gun_name(game, info['iid'])
    except Exception:
        pass
    return info


def auto_lead(game, me, dist_units):
    """Lead time from weapon data: 0 for hitscan (instant_hit=1), distance / bullet_speed otherwise."""
    try:
        w = me.get_weapon() if me is not None else None
        iid = int(w.get_item_id()) if (w is not None and hasattr(w, 'get_item_id')) else 0
        row = info_row(game, iid)
        if not row:
            return 0.0
        try:
            if int(row.get('instant_hit') or 0) == 1:
                return 0.0
        except Exception:
            pass
        bs = float(row.get('bullet_speed') or 0.0)
        if bs < 50.0:
            return 0.0
        t = dist_units / bs
        if t < 0.0:
            t = 0.0
        if t > 0.6:
            t = 0.6
        return t
    except Exception:
        return 0.0
