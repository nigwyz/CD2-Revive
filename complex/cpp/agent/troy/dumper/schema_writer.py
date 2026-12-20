# -*- coding: utf-8 -*-
"""Writes dump payloads to JSON files (used by tools/dump_tables.py and runtime dump requests)."""
from __future__ import absolute_import

import json
import os


def write_dump(out_dir, kind, data):
    if not os.path.isdir(out_dir):
        try:
            os.makedirs(out_dir)
        except Exception:
            pass
    path = os.path.join(out_dir, '%s.json' % kind)
    f = open(path, 'w')
    try:
        f.write(json.dumps({'kind': kind, 'data': data}, indent=1, sort_keys=True))
    finally:
        f.close()
    return path
