# -*- coding: utf-8 -*-
"""Mock agent: streams synthetic frames to the overlay bridge so the UI can be exercised without
the game (used with troy-selftest.exe or a standalone overlay)."""
from __future__ import absolute_import

import math
import socket
import sys
import time


def _lerp(a, b, t):
    return a + (b - a) * t


def make_frame(seq, t):
    ents = []
    # three synthetic targets at different distances, one hidden (behind cover), one teammate
    fpx = 375.0 / math.tan(math.radians(27.0))
    specs = [
        {'id': 9001, 'team': False, 'vis': True, 'hp': 100, 'mhp': 100, 'd': 18.0,
         'u': 0.44 + 0.05 * math.sin(t * 0.9), 'v': 0.62},
        {'id': 9002, 'team': False, 'vis': True, 'hp': 62, 'mhp': 100, 'd': 47.0,
         'u': 0.60 + 0.04 * math.cos(t * 0.6), 'v': 0.60},
        {'id': 9003, 'team': False, 'vis': False, 'hp': 30, 'mhp': 100, 'd': 68.0,
         'u': 0.68 + 0.03 * math.sin(t * 0.5 + 1.0), 'v': 0.58},
        {'id': 9004, 'team': True, 'vis': True, 'hp': 88, 'mhp': 100, 'd': 22.0,
         'u': 0.33 + 0.03 * math.cos(t * 0.7), 'v': 0.60},
        {'id': 9005, 'team': False, 'vis': True, 'hp': 100, 'mhp': 100, 'd': 130.0,
         'u': 0.82, 'v': 0.58},
        {'id': 9006, 'team': False, 'vis': True, 'hp': 100, 'mhp': 100, 'd': 92.0,
         'u': 0.995, 'v': 0.5, 'edge': True},
    ]
    for s in specs:
        e = {'id': s['id'], 'team': s['team'], 'vis': s['vis'], 'downed': False,
             'hp': s['hp'], 'mhp': s['mhp'], 'd': s['d'], 'hdy': 5.0,
             'name': ('TEAM' if s['team'] else 'ENEMY') + '  %dm  HP %d/%d' % (int(s['d']), s['hp'], s['mhp'])}
        if s.get('edge'):
            e['edge'] = [0.985, 0.5]
        else:
            h = (18.0 * fpx / (s['d'] * 10.0)) / 750.0
            w = max(0.012, h * 0.55)
            e['bmin'] = [round(s['u'] - w * 0.5, 4), round(s['v'] - h, 4)]
            e['bmax'] = [round(s['u'] + w * 0.5, 4), round(s['v'], 4)]
        ang = t * 1.3 + s['id'] * 0.3
        e['radar'] = [round(0.55 * math.cos(ang), 4), round(0.55 * math.sin(ang), 4)]
        e['facing'] = [round(math.cos(ang + 1.5), 4), round(math.sin(ang + 1.5), 4)]
        ents.append(e)
    items = [
        {'kind': 'chest', 'label': 'CHEST  54m', 'd': 54.0, 'x': 0.37, 'y': 0.55, 'rarity': 4},
        {'kind': 'airdrop', 'label': 'AIRDROP  96m', 'd': 96.0, 'x': 0.70, 'y': 0.36, 'rarity': 5},
    ]
    hits = [{'ts': t, 'id': 9002, 'delta': -38, 'hp': 62, 'mhp': 100, 'text': 'HIT #9002  -38  HP 62/100'}]
    return {
        't': 'frame', 'seq': seq, 'ts': round(t, 3), 'gs': 1, 'hp': 100, 'mhp': 100, 'hidden': False,
        'yaw': -85.0, 'pitch': 0.8,
        'weapon': {'gt': 4, 'iid': 1423, 'name': 'VHS'},
        'aim': {'active': True, 'target': 9001, 'ticks': seq, 'dyaw': 0.03, 'dpitch': 0.01, 'lead': 0.0},
        'counts': {'enemy': 5, 'vis': 4, 'team': 1, 'xray': 0},
        'entities': ents, 'items': items, 'hits': hits,
    }


def run(port=47778, fps=60.0, duration=0.0):
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.connect(('127.0.0.1', port))
    s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    t0 = time.time()
    seq = 0
    try:
        while True:
            now = time.time()
            if duration and (now - t0) > duration:
                break
            frame = make_frame(seq, now)
            s.sendall((__import__('json').dumps(frame, separators=(',', ':')) + '\n').encode('utf-8'))
            seq += 1
            time.sleep(1.0 / fps)
    except Exception:
        pass
    finally:
        try:
            s.close()
        except Exception:
            pass
    return seq


if __name__ == '__main__':
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 47778
    dur = float(sys.argv[2]) if len(sys.argv) > 2 else 15.0
    n = run(port=port, duration=dur)
    print('mock agent sent %d frames' % n)
