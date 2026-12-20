# -*- coding: utf-8 -*-
"""Weapon table dumper: reads ca.info_gun.gData (96 guns) into a JSON-friendly dict."""
from __future__ import absolute_import

_SCALAR = (bool, int, float, str)


def _clean(v):
    if isinstance(v, bool):
        return v
    if isinstance(v, (int, float)):
        return v
    if isinstance(v, bytes):
        try:
            return v.decode('utf-8', 'replace')
        except Exception:
            return str(v)
    if isinstance(v, str):
        return v
    if isinstance(v, (list, tuple)):
        return [_clean(x) for x in v]
    if isinstance(v, dict):
        return dict((str(k), _clean(x)) for k, x in v.items())
    return str(v)


def dump_weapons(game):
    """Returns {'count': n, 'guns': [ {column: value, ...}, ... ]} sorted by item id."""
    ig = game.info_gun
    rows = []
    if ig is not None:
        try:
            data = ig.gData
            for iid in sorted(data.keys()):
                row = data[iid]
                if not isinstance(row, dict):
                    continue
                item = {'id': int(iid)}
                for k, v in row.items():
                    if isinstance(v, _SCALAR) or isinstance(v, (list, tuple, dict)):
                        item[str(k)] = _clean(v)
                rows.append(item)
        except Exception:
            rows = []
    return {'count': len(rows), 'guns': rows}
