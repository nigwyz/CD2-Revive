# -*- coding: utf-8 -*-
"""Standalone table dumper entry (run inside the game via: python -c "import tools.dump_tables ...").

Usage:
    loader --dump all                # asks the running agent to dump + save via bridge
    loader --dump weapons            # single table

Or from a Python console inside the game:
    import sys; sys.path.insert(0, r'...\\agent')
    from tools import dump_tables; dump_tables.main(r'...\\dumps', 'all')
"""
from __future__ import absolute_import

import os
import sys

_THIS = os.path.dirname(os.path.abspath(__file__))
_AGENT_ROOT = os.path.dirname(_THIS)
if _AGENT_ROOT not in sys.path:
    sys.path.insert(0, _AGENT_ROOT)


def main(out_dir=None, kind='all'):
    from troy.dumper import dump as dump_mod
    if not out_dir:
        tmp = os.environ.get('TEMP') or '.'
        out_dir = os.path.join(tmp, 'troy-plus', 'dumps')
    written = dump_mod.dump_all(out_dir, kind)
    print('TROY_DUMP', written)
    return written


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else None, sys.argv[2] if len(sys.argv) > 2 else 'all')
