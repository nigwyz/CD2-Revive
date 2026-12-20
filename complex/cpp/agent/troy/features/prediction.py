# -*- coding: utf-8 -*-
"""Aim prediction: lead time from weapon data and the resulting target point."""
from __future__ import absolute_import

from troy.game import weapon as weapon_mod

_BONE_HEIGHT = {'head': 17.3, 'neck': 15.0, 'chest': 12.0}


def lead_seconds(settings, game, me, dist_units, pred_cfg):
    """pred_cfg: 0 = off, >0 fixed seconds, <0 auto from weapon data (hitscan -> 0)."""
    if pred_cfg < 0.0:
        pred = weapon_mod.auto_lead(game, me, dist_units)
    else:
        pred = pred_cfg
    if pred > 0.6:
        pred = 0.6
    if pred < 0.0:
        pred = 0.0
    return pred


def target_point(cand, bone, settings, pred):
    """World-space aim point (with velocity lead). Head uses the real model socket minus aim_head_drop."""
    vx = float(cand.get('vx', 0.0) or 0.0)
    vy = float(cand.get('vy', 0.0) or 0.0)
    vz = float(cand.get('vz', 0.0) or 0.0)
    if bone == 'head' and cand.get('hx') is not None:
        drop = float(settings.get_float('aim_head_drop', 1.2) or 0.0)
        return (cand['hx'] + vx * pred, cand['hy'] - drop + vy * pred, cand['hz'] + vz * pred)
    hgt = _BONE_HEIGHT.get(bone, _BONE_HEIGHT['chest'])
    return (cand['ex'] + vx * pred, cand['ey'] + hgt + vy * pred, cand['ez'] + vz * pred)
