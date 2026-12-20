# -*- coding: utf-8 -*-
"""Per-frame data preparation: world -> projected boxes / labels / radar offsets -> bridge frame.

All 2D outputs are normalized to the 1334x750 design space (0..1, origin top-left) so the C++
overlay stays independent of DPI scaling and backbuffer size.
"""
from __future__ import absolute_import

import math

from troy.game import entities as entities_mod, weapon as weapon_mod

W = 1334.0
H = 750.0


def edge_clamp(fx, fy):
    """Clamps an off-screen design-space point (top-left origin) to the screen border.

    Keeps clear of the top HUD band and the bottom-left / bottom-right UI clusters.
    """
    cx = W * 0.5
    cy = H * 0.5
    m = 42.0
    top_lim = 64.0
    bottom_lim = H - 34.0
    dx = fx - cx
    dy = fy - cy
    tx = 1.0e9
    ty = 1.0e9
    if dx < 0:
        tx = (m - cx) / dx
    elif dx > 0:
        tx = ((W - m) - cx) / dx
    if dy < 0:
        ty = (top_lim - cy) / dy
    elif dy > 0:
        ty = (bottom_lim - cy) / dy
    t = min(1.0, tx, ty)
    if t < 0.0:
        t = 0.0
    px = cx + dx * t
    py = cy + dy * t
    if px < 360.0 and py > (H - 470.0):
        px = 360.0
    if px > W - 90.0 and py > (H - 250.0):
        px = W - 90.0
    if py > H - 135.0:
        py = H - 135.0
    return px, py


def _radar_axes(cam, north_lock):
    """Returns (rgt_x, rgt_z, fwd_x, fwd_z) normalized horizontal axes for the radar plane."""
    fwd = cam.fwd or (0.0, 0.0, 1.0)
    fl = math.sqrt(fwd[0] * fwd[0] + fwd[2] * fwd[2])
    if fl < 1e-4:
        fx, fz = 0.0, 1.0
    else:
        fx, fz = fwd[0] / fl, fwd[2] / fl
    rgt = cam.right
    if rgt is not None:
        rl = math.sqrt(rgt[0] * rgt[0] + rgt[2] * rgt[2])
        if rl > 1e-4:
            return rgt[0] / rl, rgt[2] / rl, fx, fz
    return fz, -fx, fx, fz


def _to_radar_plane(dx_m, dz_m, rx, rz, fx, fz, north_lock):
    """Projects a world-space horizontal delta (meters) onto the radar disc plane (u right, v up)."""
    if north_lock:
        return dx_m, dz_m
    return dx_m * rx + dz_m * rz, dx_m * fx + dz_m * fz


def _build_label(settings, r, is_team, dist_m, game):
    show_name = settings.get_bool('show_name', True)
    show_platform = settings.get_bool('show_platform', True)
    show_weapon = settings.get_bool('show_enemy_weapon', False)
    show_dist = settings.get_bool('show_distance', True)
    show_hp = settings.get_bool('show_hp', True)
    head_tag = 'TEAM' if is_team else 'ENEMY'
    parts = []
    if show_name:
        parts.append(head_tag)
    if show_platform:
        parts.append('PC')
    if show_weapon and r.get('wid'):
        gnm = weapon_mod.gun_name(game, r['wid'])
        if gnm:
            parts.append(gnm)
    if not show_name and not show_platform:
        parts.append(head_tag)
    if show_dist:
        parts.append('%dm' % int(dist_m))
    if show_hp and r.get('mhp'):
        parts.append('HP %d/%d' % (int(r.get('hp', 0)), int(r.get('mhp', 0))))
    if r.get('downed'):
        parts.append('DOWNED')
    return '  '.join(parts)


def prepare_entities(ctx, me, now):
    """Reads + filters avatars, updates Kalman, visibility and projectes boxes/labels/radar.

    Returns (cands, frame_entities, counts).
    """
    settings = ctx['settings']
    game = ctx['game']
    cam = ctx['cam']
    kin = ctx['kin']
    vis = ctx['vis']
    cands = []
    frame_ents = []
    counts = {'enemy': 0, 'vis': 0, 'team': 0, 'xray': 0}
    p = getattr(me, 'position', None) if me is not None else None
    if p is None:
        return cands, frame_ents, counts
    px, py, pz = float(p.x), float(p.y), float(p.z)

    max_d = float(settings.get_float('max_enemy_dist', 300.0))
    show_team = settings.get_bool('show_team', True)
    show_edge = settings.get_bool('show_edge', True)
    north_lock = settings.get_bool('radar_north_lock', False)
    adv_uav = settings.get_bool('adv_uav', True)
    rng_m = max(10.0, float(settings.get_float('radar_range_m', 120.0)) * (1.5 if adv_uav else 1.0))
    rx, rz, fx, fz = _radar_axes(cam, north_lock)
    scene = game.scene()
    org = (px, py + 16.0, pz)

    raw = entities_mod.read_avatars(game, me)
    seen = set()
    for r in raw:
        eid = r['id']
        seen.add(eid)
        ex, ey, ez, vx, vy, vz = kin.update(eid, r['x'], r['y'], r['z'], now)
        d_units = math.sqrt((ex - px) ** 2 + (ey - py) ** 2 + (ez - pz) ** 2)
        d = d_units / 10.0
        if d < 0.8 or d > max_d:
            continue
        is_team = r['team']
        visible = vis.is_visible(scene, org, eid, ex, ey, ez, now, settings)

        counts['enemy'] += 1
        if is_team:
            counts['team'] += 1
        if visible:
            counts['vis'] += 1

        fe = {
            'id': eid,
            'team': bool(is_team),
            'vis': bool(visible),
            'downed': bool(r['downed']),
            'hp': int(r['hp']),
            'mhp': int(r['mhp']),
            'd': round(d, 1),
            'hdy': round(ey - py, 1),
            'name': '' if (is_team and not show_team) else _build_label(settings, r, is_team, d, game),
        }

        # ---- radar plane offset + facing tick ----
        ru, rv = _to_radar_plane((ex - px) / 10.0, (ez - pz) / 10.0, rx, rz, fx, fz, north_lock)
        fe['radar'] = [round(ru / rng_m, 4), round(rv / rng_m, 4)]
        if r['fdx'] is not None and r['fdz'] is not None:
            fu, fv = _to_radar_plane(r['fdx'], r['fdz'], rx, rz, fx, fz, north_lock)
            tl = math.sqrt(fu * fu + fv * fv)
            if tl > 1e-4:
                fe['facing'] = [round(fu / tl, 4), round(fv / tl, 4)]

        # ---- projection + box ----
        proj = cam.project(ex, ey, ez)
        box_design = None
        if proj is not None:
            fxp, fyp = proj
            dcam = d_units
            fov = cam.fov_degrees()
            try:
                fpx = (H * 0.5) / math.tan(math.radians(fov) * 0.5)
                h = 18.0 * fpx / max(dcam, 40.0)
            except Exception:
                h = 60.0
            h = max(16.0, min(h, 520.0))
            bottom = fyp
            top = bottom - h
            wbox = max(10.0, min(h * 0.55, 320.0))
            left = fxp - wbox / 2.0
            right = fxp + wbox / 2.0
            if right < 0.0 or left > W or top < 0.0 or bottom > H:
                if show_edge:
                    exx, eyy = edge_clamp(fxp, (top + bottom) * 0.5)
                    fe['edge'] = [round(exx / W, 4), round(eyy / H, 4)]
            else:
                box_design = (left, right, top, bottom, fxp, fyp)
                fe['bmin'] = [round(max(0.0, left) / W, 4), round(max(0.0, top) / H, 4)]
                fe['bmax'] = [round(min(W, right) / W, 4), round(min(H, bottom) / H, 4)]
        elif show_edge and cam.pos is not None and cam.fwd is not None:
            # behind camera / near clip: point the border marker toward the target direction
            ddx = ex - cam.pos[0]
            ddz = ez - cam.pos[2]
            # horizontal camera axes: forward (fx, fz), right (fz, -fx)
            lx = ddx * fz + ddz * (-fx)
            lz = ddx * fx + ddz * fz
            denom = abs(lx) + abs(lz)
            if denom > 1e-3:
                sx = W * 0.5 + lx / denom * W * 0.6
                sy = H * 0.5 - lz / denom * H * 0.6
                exx, eyy = edge_clamp(sx, sy)
                fe['edge'] = [round(exx / W, 4), round(eyy / H, 4)]

        frame_ents.append(fe)

        if box_design is not None:
            left, right, top, bottom, fxp, fyp = box_design
            cands.append({
                'id': eid, 'ex': ex, 'ey': ey, 'ez': ez, 'd': d,
                'hp': r['hp'], 'mhp': r['mhp'],
                'team': is_team, 'downed': r['downed'], 'visible': visible,
                'fx': fxp, 'fy': fyp, 'bottom': bottom, 'top': top, 'left': left, 'right': right,
                'proj': True,
                'vx': vx, 'vy': vy, 'vz': vz,
                'hx': r['hx'], 'hy': r['hy'], 'hz': r['hz'],
            })

    kin.prune(seen, now)
    return cands, frame_ents, counts


def prepare_items(ctx, me):
    settings = ctx['settings']
    cam = ctx['cam']
    game = ctx['game']
    out = []
    if me is None:
        return out
    p = getattr(me, 'position', None)
    if p is None:
        return out
    flags = {
        'chest': settings.get_bool('show_chest', False),
        'airdrop': settings.get_bool('show_airdrop', False),
        'vehicle': settings.get_bool('show_vehicle', False),
        'deadbox': settings.get_bool('show_deadbox', False),
    }
    maxd = float(settings.get_float('max_drop_dist', 1500.0))
    tags = {'chest': 'CHEST', 'airdrop': 'AIRDROP', 'vehicle': 'VEHICLE', 'deadbox': 'DEADBOX'}
    for it in entities_mod.read_items(game, me):
        if not flags.get(it['kind'], False):
            continue
        ex, ey, ez = it['x'], it['y'], it['z']
        d = math.sqrt((ex - float(p.x)) ** 2 + (ey - float(p.y)) ** 2 + (ez - float(p.z)) ** 2) / 10.0
        if d > maxd:
            continue
        pr = cam.project(ex, ey + 20.0, ez)
        if pr is None:
            continue
        fxp, fyp = pr
        if fxp < -40.0 or fxp > W + 40.0 or fyp < -40.0 or fyp > H + 40.0:
            continue
        out.append({
            'kind': it['kind'],
            'label': '%s  %dm' % (tags[it['kind']], int(d)),
            'd': round(d, 1),
            'x': round(fxp / W, 4),
            'y': round(fyp / H, 4),
            'rarity': 5 if it['kind'] == 'airdrop' else 4,
        })
    return out


def build_frame(ctx, seq, now, me, hidden, aim_active, entities, items, hits, counts):
    game = ctx['game']
    cam = ctx['cam']
    aim = ctx['aim']
    weapon = ctx['weapon'] or {'gt': -1, 'iid': 0, 'name': ''}
    hp = 0
    mhp = 0
    try:
        if me is not None:
            hp = int(getattr(me, 'hp', 0) or 0)
            mhp = int(getattr(me, 'max_hp', 0) or 0)
    except Exception:
        pass
    return {
        't': 'frame',
        'seq': int(seq),
        'ts': round(now, 3),
        'gs': game.state(),
        'hp': hp,
        'mhp': mhp,
        'hidden': bool(hidden),
        'yaw': round(cam.yaw, 2),
        'pitch': round(cam.pitch, 2),
        'weapon': {'gt': int(weapon.get('gt', -1)), 'iid': int(weapon.get('iid', 0)),
                   'name': str(weapon.get('name', ''))},
        'aim': {
            'active': bool(aim_active),
            'target': int(aim.target_id) if aim_active else 0,
            'ticks': int(aim.ticks),
            'dyaw': round(aim.dyaw_deg, 3),
            'dpitch': round(aim.dpitch_deg, 3),
            'lead': round(aim.lead, 3),
        },
        'counts': counts,
        'entities': entities,
        'items': items,
        'hits': hits,
    }
