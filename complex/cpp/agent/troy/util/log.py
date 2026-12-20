# -*- coding: utf-8 -*-
"""Tiny append-only logger (Python 2.7 + 3 compatible). Writes to %TEMP%\\troy-plus\\agent.log."""
from __future__ import absolute_import

import os
import time

_PATH = [None]


def set_path(path):
    _PATH[0] = path


def get_path():
    return _PATH[0]


def log(msg):
    path = _PATH[0]
    if not path:
        return
    try:
        line = '[%s] %s\n' % (time.strftime('%H:%M:%S'), msg)
        folder = os.path.dirname(path)
        if folder and not os.path.isdir(folder):
            os.makedirs(folder)
        f = open(path, 'a')
        try:
            f.write(line)
        finally:
            f.close()
    except Exception:
        pass
