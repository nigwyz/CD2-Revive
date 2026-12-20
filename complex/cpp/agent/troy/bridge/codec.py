# -*- coding: utf-8 -*-
"""JSON-lines codec for the agent <-> overlay bridge (Python 2.7 bytes/unicode safe)."""
from __future__ import absolute_import

import json


def to_text(value):
    """Converts a socket recv() chunk to text on both Python 2 (str) and Python 3 (bytes)."""
    if isinstance(value, bytes) and not isinstance(value, str):
        return value.decode('utf-8', 'replace')
    return value


def to_bytes(value):
    """Encodes text for socket send() on both Python 2 and Python 3."""
    if isinstance(value, bytes):
        return value
    return value.encode('utf-8')


def encode(obj):
    try:
        return json.dumps(obj, separators=(',', ':'), ensure_ascii=True)
    except Exception:
        return '{}'


def decode(line):
    try:
        obj = json.loads(line)
    except Exception:
        return None
    return obj if isinstance(obj, dict) else None
