# -*- coding: utf-8 -*-
"""Turns the raw aim-key state sent by the overlay into aim activation (hold / toggle modes)."""
from __future__ import absolute_import

from troy.util.log import log


class InputState(object):
    def __init__(self, settings):
        self.settings = settings
        self.toggled = False
        self.last_down = False
        self.active = False

    def update(self, raw_down, panic):
        s = self.settings
        mode = s.get_str('aim_mode', 'hold')
        if mode == 'toggle':
            if raw_down and not self.last_down:
                self.toggled = not self.toggled
                log('aim toggle: %r' % self.toggled)
            self.last_down = raw_down
            active = self.toggled
        else:
            self.last_down = raw_down
            active = raw_down
        if not s.get_bool('aimbot', False) or panic:
            active = False
        self.active = active
        return active
