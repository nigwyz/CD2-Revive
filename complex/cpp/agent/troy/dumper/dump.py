# -*- coding: utf-8 -*-
"""Dumper orchestrator: runs the requested table dump(s) and returns/writes the payloads."""
from __future__ import absolute_import

import os

from troy.dumper import camera_dumper, entity_dumper, schema_writer, socket_dumper, weapon_dumper
from troy.game import camera as camera_mod
from troy.util.log import log

KINDS = ('weapons', 'entities', 'sockets', 'camera')


def collect(game, kind='all', cam=None, me=None):
    """Runs the dumpers and returns a list of {'kind': str, 'data': dict}."""
    kinds = KINDS if kind in ('all', '', None) else (kind,)
    out = []
    if cam is None:
        cam = camera_mod.CameraView(game)
        cam.refresh()
    for k in kinds:
        try:
            if k == 'weapons':
                data = weapon_dumper.dump_weapons(game)
            elif k == 'entities':
                data = entity_dumper.dump_entities(game)
            elif k == 'sockets':
                data = socket_dumper.dump_sockets(game, me if me is not None else game.player())
            elif k == 'camera':
                data = camera_dumper.dump_camera(game, cam)
            else:
                continue
            out.append({'kind': k, 'data': data})
        except Exception as ex:
            log('dumper %s failed: %r' % (k, ex))
    return out


def dump_all(out_dir, kind='all'):
    """Runs collect() and writes <out_dir>/<kind>.json files. Returns comma-separated paths."""
    from troy.game.game import Game
    game = Game()
    cam = camera_mod.CameraView(game)
    try:
        cam.refresh()
    except Exception:
        pass
    written = []
    for item in collect(game, kind, cam=cam, me=game.player()):
        try:
            written.append(schema_writer.write_dump(out_dir, item['kind'], item['data']))
        except Exception as ex:
            log('dump write failed %s: %r' % (item['kind'], ex))
    return ','.join(written) if written else 'none'
