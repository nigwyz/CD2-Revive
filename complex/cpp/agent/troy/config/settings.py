# -*- coding: utf-8 -*-
"""Typed accessor around the DEFAULTS table (110 keys, identical to the C++ overlay settings)."""
from __future__ import absolute_import

import copy

from troy.config import merge
from troy.config.defaults import DEFAULTS


class Settings(object):
    def __init__(self, values=None):
        self.values = copy.deepcopy(DEFAULTS)
        if values:
            merge.apply_into(self, values)

    def get(self, key, default=None):
        return self.values.get(key, default)

    def get_bool(self, key, default=False):
        v = self.values.get(key, default)
        return bool(v)

    def get_int(self, key, default=0):
        try:
            return int(self.values.get(key, default))
        except Exception:
            return default

    def get_float(self, key, default=0.0):
        try:
            return float(self.values.get(key, default))
        except Exception:
            return default

    def get_str(self, key, default=''):
        v = self.values.get(key, default)
        if v is None:
            return ''
        if isinstance(v, bytes) and not isinstance(v, str):
            return v.decode('utf-8', 'replace')
        return str(v)

    def set(self, key, value):
        self.values[key] = value

    def merge(self, incoming):
        return merge.apply_into(self, incoming)
