# -*- coding: utf-8 -*-
"""Entity schema dumper: enumerates live entity classes and the fields/methods the agent uses."""
from __future__ import absolute_import

# fields the agent reads, with their semantic type
AVATAR_FIELDS = (
    ('id', 'int'), ('position', 'vec3'), ('hp', 'int'), ('max_hp', 'int'),
    ('camp_id', 'int'), ('unit_id', 'int'), ('is_destroyed', 'bool'),
    ('is_alive()', 'method'), ('is_dying()', 'method'), ('forward()', 'method'),
    ('get_weapon()', 'method'), ('get_base_model()', 'method'),
)
ITEM_FIELDS = (
    ('id', 'int'), ('position', 'vec3'),
)


def dump_entities(game):
    """Returns {'classes': {ClassName: {field: type}}, 'counts': {ClassName: n}}."""
    classes = {}
    counts = {}
    for e in game.entities():
        try:
            t = type(e).__name__
            counts[t] = counts.get(t, 0) + 1
            if t in classes:
                continue
            fields = {}
            if t in ('Avatar', 'PlayerAvatar'):
                for name, typ in AVATAR_FIELDS:
                    base = name[:-2] if name.endswith('()') else name
                    if hasattr(e, base):
                        fields[base] = typ
            else:
                for name, typ in ITEM_FIELDS:
                    if hasattr(e, name):
                        fields[name] = typ
                for extra in ('item_id', 'amount', 'is_destroyed'):
                    if hasattr(e, extra):
                        fields[extra] = 'bool' if extra == 'is_destroyed' else 'int'
            classes[t] = fields
        except Exception:
            continue
    return {'classes': classes, 'counts': counts}
