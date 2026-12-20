# -*- coding: utf-8 -*-
"""Dispatches command messages received from the overlay (settings / input / actions)."""
from __future__ import absolute_import

from troy.config import merge as settings_merge
from troy.util.log import log


class CommandState(object):
    def __init__(self, settings):
        self.settings = settings
        self.aim_down = False
        self.aim_down_prev = False
        self.panic = False
        self.teleport_req = None   # distance in meters when requested
        self.dump_req = None       # dump kind ("weapons", "entities", ..., "all")
        self.settings_rev = 0

    def handle(self, msg):
        t = msg.get('t')
        if t == 'settings':
            changed = settings_merge.apply_into(self.settings, msg.get('values') or {})
            if changed:
                self.settings_rev += 1
                log('settings updated (%d): %s' % (len(changed), ','.join(changed[:12])))
        elif t == 'input':
            self.aim_down = bool(msg.get('aim_down', False))
            self.panic = bool(msg.get('panic', False))
        elif t == 'action':
            name = msg.get('name')
            if name == 'teleport':
                try:
                    self.teleport_req = float(msg.get('dist', self.settings.get_float('teleport_dist', 15.0)))
                except Exception:
                    self.teleport_req = self.settings.get_float('teleport_dist', 15.0)
            elif name == 'dump':
                self.dump_req = str(msg.get('kind', 'all'))
        return t

    def drain_inbox(self, inbox):
        for msg in inbox:
            try:
                self.handle(msg)
            except Exception as ex:
                log('command error %r' % (ex,))
        del inbox[:]

    def end_tick(self):
        self.aim_down_prev = self.aim_down
