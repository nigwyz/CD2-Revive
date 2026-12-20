# -*- coding: utf-8 -*-
"""Applies incoming settings dictionaries from the overlay onto the agent's Settings store."""
from __future__ import absolute_import

from troy.config.defaults import DEFAULTS


def coerce(key, value):
    """Coerces a JSON value to the declared type of the default entry."""
    default = DEFAULTS.get(key)
    if isinstance(default, bool):
        if isinstance(value, bool):
            return value
        if isinstance(value, (int, float)):
            return value != 0
        if isinstance(value, str):
            return value.lower() in ('1', 'true', 'on', 'yes')
        return bool(value)
    if isinstance(default, int) and not isinstance(default, bool):
        try:
            return int(value)
        except Exception:
            return default
    if isinstance(default, float):
        try:
            return float(value)
        except Exception:
            return default
    if isinstance(default, str):
        if isinstance(value, bytes) and not isinstance(value, str):
            return value.decode('utf-8', 'replace')
        return str(value)
    return value


def apply_into(settings, incoming):
    """Applies a {key: value} dict; unknown keys are ignored. Returns the list of changed keys."""
    changed = []
    if not isinstance(incoming, dict):
        return changed
    for k, v in incoming.items():
        if k not in DEFAULTS:
            continue
        cv = coerce(k, v)
        if settings.values.get(k) != cv:
            settings.values[k] = cv
            changed.append(k)
    return changed
