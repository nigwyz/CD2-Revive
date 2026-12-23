# -*- coding: utf-8 -*-
# CDRevive S18 QA proof-of-concept v23 "Troy+" - full client-side cheat suite (in-game, streamer off).
# Injected via the localhost dev console (00_console.py) for the authorized test.
# ANDROID port: loaded in-process from Documents/cdrevive/troy/esp_android.py by autorun/90_troy.py
# (same engine Python 2.7 + game modules as the PC build; UI parent + labels via cocosui ccui).
#  - Aimbot: single lock, visible check, FOV circle, FOV, hotkey, smooth, aim distance, designated target
#             (single-target lock), aim at downed, aim at friends, triggerbot (visible check + delay + pulse)
#  - Visuals: player ESP, box, box fill, skeleton, snap line, distance, max range, visibility check with
#             visible/hidden colours, player name, platform, show teammates, advance UAV, radar
#  - Misc: save/load settings (F9/F10), hide overlay (END), menu vsync flag
#  - legacy: stream-proof external overlay feed (stream_proof default False = in-game "streamer off" mode)
import g, sys, time, math, io, traceback, os, json
import cc, math3d, game3d
from cocosui import ccui
from common.EntityManager import EntityManager
from ca import info_game_item, info_item

_prev = globals().get('ESP')
if isinstance(_prev, dict):
    _prev['stop'] = True
    try:
        _old = list(_prev.get('labels') or []) + [_prev.get('dn'), _prev.get('status')]
        for _n in _old:
            try:
                if _n is not None:
                    _p = _n.getParent()
                    if _p is not None:
                        _p.removeChild(_n, True)
            except Exception:
                pass
    except Exception:
        pass

# remove the coordinate test nodes from the earlier calibration
try:
    _ct = globals().get('_coordtest')
    if _ct:
        for _n in _ct:
            try:
                _p = _n.getParent()
                if _p is not None:
                    _p.removeChild(_n, True)
            except Exception:
                pass
        globals()['_coordtest'] = None
except Exception:
    pass

CDR_DIR = getattr(sys.modules.get('cdrevive'), 'DIR', None) or os.path.abspath('Documents/cdrevive')
LOG_PATH = os.path.join(CDR_DIR, 'troy.log')
SETTINGS_PATH = os.path.join(CDR_DIR, 'troy-settings.json')
SPOTS_PATH = os.path.join(CDR_DIR, 'troy-spots.json')
W = 1334.0
H = 750.0
try:
    _vs = cc.Director.getInstance().getVisibleSize()
    if _vs and float(_vs.width) > 100.0 and float(_vs.height) > 100.0:
        W = float(_vs.width)
        H = float(_vs.height)
except Exception:
    pass
MARK_TAG = 62001

_SKIP_KEYS = set(['stop', 'dn', 'labels', 'status', 'frames', 'errors', 'names', 'last_log', 'err_logged',
                  'hidden', 'kf', 'vis', 'colors', 'last_keys', 'aim_target', 'aim_active', 'aim_ticks',
                  'aim_last_log', 'aim_t0', 'aim_toggled', 'last_aim_t', 'ads_on', 'trig_since', 'trig_pressed',
                  'trig_down_t', 'trig_last_up', 'trig_shots', 'trig_last_log', 'trig_logged',
                  'calibrated', 'calib', 'feed_lines', 'xray_hits', 'keys_ok', '_hid_logged',
                  'menu_open', 'menu_tab', 'menu_idx', 'menu_labels', '_hp_prev', '_rc_y', '_rc_z',
                  '_spd_applied', '_jump_orig', '_fly_applied', '_spread_w', '_spread_orig', '_tp_req',
                  '_cfg_mtime', '_android_dbg', '_tp_check', '_tp_seen', '_go_poll', '_spot_seen',
                  '_np_hooked', '_np_logged', '_plate_names', '_name_probe_done',
                  '_aim_btn', '_aim_btn_t', '_aim_btn_n', '_aim_pad', '_aim_layer'])


def _esp_defaults():
    return {
        # ---------------- runtime (never saved) ----------------
        'stop': False, 'dn': None, 'labels': [], 'status': None, 'colors': {},
        'frames': 0, 'errors': 0, 'names': {}, 'last_log': 0.0, 'err_logged': {},
        'hidden': False, 'kf': {}, 'vis': {}, 'last_keys': {},
        'aim_target': None, 'aim_active': False, 'aim_ticks': 0, 'aim_last_log': 0.0,
        'aim_t0': 0.0, 'aim_toggled': False, 'last_aim_t': 0.0, 'ads_on': False,
        'menu_open': False, 'menu_tab': 0, 'menu_idx': 0, 'menu_labels': [],
        '_hp_prev': {}, '_rc_y': 0.0, '_rc_z': 0.0, '_spd_applied': 1.0, '_jump_orig': None,
        '_fly_applied': False, '_spread_w': None, '_spread_orig': None, '_tp_req': False,
        # ---------------- v24: extra features (default OFF) ----------------
        'no_recoil': False, 'no_spread': False, 'rapid_fire': False, 'no_reload': False,
        'speed_on': False, 'speed_mult': 1.25, 'big_jump': False, 'jump_mult': 1.6,
        'fly_on': False, 'teleport_key': 0, 'teleport_dist': 15.0, 'teleport_mode': 'forward',
        'show_chest': False, 'show_airdrop': False, 'show_vehicle': False, 'show_deadbox': False,
        'show_enemy_weapon': False, 'hit_log': True,
        'menu_key': 0x4A, 'menu_autosave': True,              # J = menu toggle (laptops w/o INSERT); INSERT stays as alt
        'trig_since': 0.0, 'trig_pressed': False, 'trig_down_t': 0.0, 'trig_last_up': 0.0, 'trig_shots': 0,
        'calibrated': False, 'calib': {}, 'feed_lines': 0, 'xray_hits': 0, 'keys_ok': True,
        # ---------------- visuals ----------------
        'show_enemy': True, 'show_box': True, 'box_fill': True, 'show_skeleton': True,
        'show_line': False, 'line_origin': 'bottom',         # bottom | center | top
        'show_distance': True, 'show_name': False, 'show_platform': False, 'show_hp': True,
        'show_team': True, 'show_edge': True, 'xray_outline': True, 'show_status': True,
        'visibility_check': True, 'vis_interval': 0.15, 'far_marker_h': 14.0,
        'max_enemy_dist': 300.0,
        # legacy big drops (off by default)
        'show_drop': False, 'max_drop_dist': 1500.0, 'max_drops': 12,
        'drop_min_rarity': 3, 'drop_hammer_type': 0,
        # colours (RRGGBB or AARRGGBB)
        'col_enemy_vis': '#ff5a5a', 'col_enemy_hid': '#b46bff', 'col_team': '#5ad27a',
        'col_fill': '#1aff3030',
        'col_skel_vis': '#ff5a5a', 'col_skel_hid': '#b46bff',
        'col_line_vis': '#ff5a5a', 'col_line_hid': '#b46bff',
        'col_fov': '#ffffff',
        'col_radar_bg': '#990c1018', 'col_radar_border': '#99c8d2e6', 'col_radar_local': '#ffffffff',
        'col_radar_enemy': '#ffff5a5a', 'col_radar_enemy_hid': '#ccb46bff', 'col_radar_team': '#ff5ad27a',
        # ---------------- aimbot ----------------
        'aimbot': False, 'aim_hotkey': 0x05,                  # VK_XBUTTON1 = back side mouse button
        'aim_use_key': True, 'aim_mode': 'hold',              # hold | toggle
        'aim_single_lock': True, 'aim_visible_only': False,
        'aim_fov_px': 120.0, 'show_fov_circle': True,
        'aim_smooth': 5.0,                                     # 1 = snap, higher = slower (time-based)
        'aim_dist': 250.0, 'aim_bone': 'auto',                # head | neck | chest | auto (weapon gun_type -> aim_bone_map)
        'aim_bone_map': '1:head,2:chest,3:head,4:head,5:head,6:chest,7:chest@9:none,8:none,9:head,10:head,11:head,12:head,13:head,14:chest,15:head,16:head,17:chest,18:head,19:none',
        'aim_priority': 'fov',                                 # fov | dist | hp (Designated Target)
        'aim_at_downed': False, 'aim_at_friends': False,
        'aim_max_step': 0.35, 'aim_yaw_sign': 1.0, 'aim_pitch_sign': 1.0,
        'aim_prediction': -1.0,                                # lead: 0 off, >0 fixed s, <0 auto from weapon data
        'aim_deadzone_deg': 0.10,                              # no micro-movement under this error
        'aim_snap_deg': 1.2,                                   # inside this error: instant settle (tight lock)
        'aim_fast_deg': 5.0,                                   # inside this error: recover at >=0.45/tick (beats recoil)
        'aim_head_drop': 1.2,                                  # head socket sits at the crown -> aim this many units lower
        'aim_ads': False,                                      # hold the game's AIM (ADS) while locked -> less spread
        'aim_reaction_ms': 0,                                  # delay after switching target
        'aim_hysteresis': 0.15,                                # stickiness margin when single_lock off
        'aim_rcs': 0.0,                                        # recoil control: deg/tick pull-down while firing
        'triggerbot': False, 'trigger_delay_ms': 80, 'trigger_visible_only': True,
        'trigger_key': 0, 'trigger_pad': 0.0, 'trigger_hold_ms': 45, 'trigger_gap_ms': 75,
        # ---------------- radar / UAV ----------------
        'radar': True, 'radar_size': 68.0, 'radar_x': 108.0, 'radar_y': 142.0,
        'radar_range_m': 120.0, 'radar_border': True, 'radar_draw_team': True,
        'radar_color_by_team': False, 'radar_north_lock': False, 'adv_uav': True, 'radar_height': True,
        # ---------------- misc ----------------
        'hide_overlay': False, 'menu_vsync': False,
        'panic_key': 0x23, 'save_key': 0x7A, 'load_key': 0x7B,   # END, F11, F12 (F7-F10 are in-game item slots)
        # ---------------- legacy stream-proof overlay ----------------
        'stream_proof': False,
        'feed_path': r'C:\Users\HP\Documents\Default Project\cap\overlay-feed.txt',
        'overlay_exe': r'C:\Users\HP\Documents\Default Project\cap\stream-overlay.exe',
    }


ESP = _esp_defaults()


def _esp_log(msg):
    try:
        f = io.open(LOG_PATH, 'a', encoding='utf-8')
        f.write(u'[%s] %s\n' % (time.strftime('%H:%M:%S'), msg if isinstance(msg, unicode) else unicode(msg)))
        f.close()
    except Exception:
        pass


def _esp_err(tag, exc_text):
    ESP['errors'] += 1
    key = tag + '|' + (exc_text or '')[-120:]
    n = ESP['err_logged'].get(key, 0)
    if n < 3:
        ESP['err_logged'][key] = n + 1
        _esp_log(u'ERR[%s] %s' % (tag, exc_text))


# ------------------------------------------------------------------ colours
def _hex_rgba(s, a=255):
    try:
        t = (s or '').strip().lstrip('#')
        if len(t) == 8:
            return (int(t[0:2], 16), int(t[2:4], 16), int(t[4:6], 16), int(t[6:8], 16))
        if len(t) == 6:
            return (int(t[0:2], 16), int(t[2:4], 16), int(t[4:6], 16), a)
    except Exception:
        pass
    return (255, 255, 255, a)


def _c4(s, a=255):
    r, g_, b, aa = _hex_rgba(s, a)
    return cc.Color4F(r / 255.0, g_ / 255.0, b / 255.0, aa / 255.0)


def _c3(s):
    r, g_, b, aa = _hex_rgba(s, 255)
    return cc.Color3B(r, g_, b)


def _lbl_color(lb, c3):
    """ccui.Text colour: Android binding exposes setTextColor(Color4B); fall back to setColor(Color3B)."""
    try:
        lb.setTextColor(cc.Color4B(int(c3.r), int(c3.g), int(c3.b), 255))
        return
    except Exception:
        pass
    try:
        lb.setColor(c3)
    except Exception:
        pass


def _esp_refresh_colors():
    c = ESP['colors']
    c['e_vis'] = _c4(ESP['col_enemy_vis'])
    c['e_hid'] = _c4(ESP['col_enemy_hid'])
    c['e_team'] = _c4(ESP['col_team'])
    c['fill'] = _c4(ESP['col_fill'])
    c['sk_vis'] = _c4(ESP['col_skel_vis'])
    c['sk_hid'] = _c4(ESP['col_skel_hid'])
    c['ln_vis'] = _c4(ESP['col_line_vis'])
    c['ln_hid'] = _c4(ESP['col_line_hid'])
    c['fov'] = _c4(ESP['col_fov'])
    c['rad_bg'] = _c4(ESP['col_radar_bg'])
    c['rad_bd'] = _c4(ESP['col_radar_border'])
    c['rad_loc'] = _c4(ESP['col_radar_local'])
    c['rad_en'] = _c4(ESP['col_radar_enemy'])
    c['rad_en_hid'] = _c4(ESP['col_radar_enemy_hid'])
    c['rad_tm'] = _c4(ESP['col_radar_team'])
    c['hp_bg'] = cc.Color4F(0.0, 0.0, 0.0, 0.65)
    c['hp_hi'] = cc.Color4F(0.25, 1.0, 0.35, 1.0)
    c['hp_lo'] = cc.Color4F(1.0, 0.75, 0.15, 1.0)
    c['drop'] = cc.Color4F(0.45, 1.0, 0.5, 1.0)
    c['diamond'] = cc.Color4F(0.3, 0.85, 1.0, 1.0)
    c['white'] = cc.Color4F(1.0, 1.0, 1.0, 1.0)
    c['t_vis'] = _c3(ESP['col_enemy_vis'])
    c['t_hid'] = _c3('#d0a0ff')
    c['t_team'] = _c3('#7be896')
    c['t_status'] = cc.Color3B(255, 255, 255)
    c['t_drop'] = cc.Color3B(160, 255, 185)
    c['t_diamond'] = cc.Color3B(120, 225, 255)
    rc = {2: (0.45, 1.0, 0.5), 3: (0.45, 0.68, 1.0), 4: (0.8, 0.48, 1.0), 5: (1.0, 0.7, 0.25)}
    for r_, (rr, rg, rb) in rc.items():
        c['r4_%d' % r_] = cc.Color4F(rr, rg, rb, 1.0)
        c['tr_%d' % r_] = cc.Color3B(int(rr * 255), int(rg * 255), int(rb * 255))


# ------------------------------------------------------------------ items (legacy drops)
def _esp_item_row(iid):
    return info_item.gData.get(iid) or info_game_item.gData.get(iid) or {}


def _esp_item_name(iid):
    n = ESP['names'].get(iid)
    if n is not None:
        return n
    row = _esp_item_row(iid)
    v = row.get('name') or row.get('desc') or u''
    if isinstance(v, str):
        try:
            v = v.decode('utf-8')
        except Exception:
            pass
    ESP['names'][iid] = v
    return v


def _esp_is_big_drop(iid):
    if iid == 12004:
        return True
    row = _esp_item_row(iid)
    try:
        if int(row.get('rarity') or 0) >= int(ESP['drop_min_rarity']):
            return True
    except Exception:
        pass
    try:
        ht = int(ESP.get('drop_hammer_type') or 0)
        if ht and int(row.get('type') or 0) == ht:
            return True
    except Exception:
        pass
    return False


def _esp_item_rarity(iid):
    try:
        r = int(_esp_item_row(iid).get('rarity') or 1)
    except Exception:
        r = 1
    return max(1, min(5, r))


# ------------------------------------------------------------------ state helpers
def _esp_suppressed(me=None):
    """hide while the plane showcase/loading UI is up, or when dead / in the settle screen"""
    try:
        import ui.ui_mgr as ui_mgr
        for tag in ('uiview.exterior_show.ExteriorShowUI', 'uiview.loadingview.CLoadingView'):
            inst = ui_mgr.UIInstDict.get(tag)
            if inst is not None:
                try:
                    if inst.isVisible():
                        return True
                except Exception:
                    pass
    except Exception:
        pass
    try:
        bsm = getattr(g, 'battle_state_machine', None)
        st = getattr(bsm, 'cur_state', None) if bsm is not None else None
        if st is not None and st not in (1, 2):
            return True
    except Exception:
        pass
    try:
        if me is not None and getattr(me, 'hp', None) is not None and float(me.hp) <= 0:
            return True
    except Exception:
        pass
    return False


def _esp_is_team(e):
    try:
        cm = getattr(g, 'camp_mgr', None)
        if cm is not None:
            try:
                if cm.is_campmate(e):
                    return True
            except Exception:
                pass
        tm_ = getattr(g, 'team_mgr', None)
        if tm_ is not None and hasattr(tm_, 'is_teammate'):
            uid_ = getattr(e, 'unit_id', None) or getattr(e, 'id', None)
            try:
                if tm_.is_teammate(uid_):
                    return True
            except Exception:
                try:
                    if tm_.is_teammate(e):
                        return True
                except Exception:
                    pass
        cid = getattr(e, 'camp_id', None)
        my = getattr(g, 'cur_camp_id', None)
        if cid not in (None, 0) and my not in (None, 0):
            return int(cid) == int(my)
    except Exception:
        pass
    return False


def _esp_is_downed(e):
    try:
        if hasattr(e, 'is_dying') and e.is_dying():
            return True
    except Exception:
        pass
    return False


_NAME_ATTRS = ('name', 'player_name', 'nick', 'nickname', 'user_name', 'account', 'show_name',
               'role_name', 'unit_name', 'name_str', 'player_name_str')


def _esp_entity_name(e):
    key = ('e', getattr(e, 'id', id(e)))
    if key in ESP['names']:
        return ESP['names'][key]
    nm = u''
    # teammates: helper.team_mgr.Teammate.name (from S_FIGHT_TEAM_INIT member_info.name)
    try:
        tm_ = getattr(g, 'team_mgr', None)
        if tm_ is not None:
            uid_ = getattr(e, 'unit_id', None) or getattr(e, 'id', None)
            t_ = None
            for fn in ('get_teammate_by_unit_id', 'get_teammate_or_self'):
                if hasattr(tm_, fn):
                    try:
                        t_ = getattr(tm_, fn)(uid_)
                    except Exception:
                        t_ = None
                    if t_ is not None:
                        break
            if t_ is not None:
                v = getattr(t_, 'name', None)
                if isinstance(v, str):
                    try:
                        v = v.decode('utf-8')
                    except Exception:
                        pass
                if isinstance(v, unicode) and v.strip():
                    nm = v.strip()
    except Exception:
        nm = u''
    if not nm:
        try:
            for a in _NAME_ATTRS:
                v = getattr(e, a, None)
                if isinstance(v, str):
                    try:
                        v = v.decode('utf-8')
                    except Exception:
                        pass
                if isinstance(v, unicode) and v.strip():
                    nm = v.strip()
                    break
        except Exception:
            nm = u''
    if not nm:
        try:
            pn_ = ESP.get('_plate_names') or {}
            for kk_ in (getattr(e, 'unit_id', None), getattr(e, 'id', None)):
                if kk_ is not None and str(kk_) in pn_:
                    v = pn_.get(str(kk_))
                    if isinstance(v, str):
                        try:
                            v = v.decode('utf-8')
                        except Exception:
                            pass
                    if isinstance(v, unicode) and v.strip():
                        nm = v.strip()
                        break
        except Exception:
            nm = u''
    if nm:
        if len(nm) > 16:
            nm = nm[:16] + u'~'
        ESP['names'][key] = nm
    return nm


def _esp_np_hook():
    """Android: player names come from the game's own nameplate setter
    (uiview.combat_team_name.CCombatTeamName.set_data(num, name, ...)). Wrap it once and record num -> name."""
    if ESP.get('_np_hooked'):
        return
    m = sys.modules.get('uiview.combat_team_name')
    if m is None:
        return
    cls = getattr(m, 'CCombatTeamName', None)
    if cls is None:
        return
    if getattr(cls, '_troy_np', False):
        ESP['_np_hooked'] = True
        return
    orig = getattr(cls, 'set_data', None)
    if not callable(orig):
        ESP['_np_hooked'] = True
        return

    def _troy_set_data(self, num, name, *a, **k):
        try:
            pn_ = ESP.get('_plate_names')
            if pn_ is None:
                pn_ = ESP['_plate_names'] = {}
            pn_[str(num)] = name
            for _a in ('unit_id', 'avatar_id', 'entity_id', 'uid', 'player_id', 'obj_id', 'id', 'owner_id'):
                try:
                    _v = getattr(self, _a, None)
                    if isinstance(_v, (int, long, str, unicode)):
                        pn_[str(_v)] = name
                except Exception:
                    pass
            if not ESP.get('_np_logged'):
                ESP['_np_logged'] = True
                try:
                    _esp_log(u'nameplate sample: num=%r name=%r attrs=%r' % (num, name, sorted([n for n in dir(self) if not n.startswith('_')])[:40]))
                except Exception:
                    _esp_log(u'nameplate sample: num=%r name=%r' % (num, name))
        except Exception:
            pass
        return orig(self, num, name, *a, **k)

    try:
        cls.set_data = _troy_set_data
        cls._troy_np = True
        ESP['_np_hooked'] = True
        _esp_log(u'nameplate setter hooked')
    except Exception:
        pass


def _esp_name_probe(e):
    """one-shot: dump the avatar's public attrs + short string values + g dict hits for its id."""
    if ESP.get('_name_probe_done'):
        return
    ESP['_name_probe_done'] = True
    try:
        nm_ = [n for n in dir(e) if not n.startswith('__')]
        _esp_log(u'nameprobe type=%s dir=%r' % (type(e).__name__, nm_[:140]))
    except Exception:
        pass
    try:
        for n in dir(e):
            if n.startswith('__'):
                continue
            try:
                v = getattr(e, n)
            except Exception:
                continue
            if isinstance(v, (str, unicode)) and 0 < len(v) <= 28:
                _esp_log(u'nameprobe attr %s=%r' % (n, v))
    except Exception:
        pass
    try:
        keys_ = [getattr(e, 'unit_id', None), getattr(e, 'id', None)]
        for k_, v_ in list(vars(g).items()):
            if isinstance(v_, dict):
                for kk_ in keys_:
                    if kk_ is None:
                        continue
                    try:
                        if kk_ in v_:
                            _esp_log(u'nameprobe g.%s[%r]=%s' % (k_, kk_, repr(v_.get(kk_))[:200]))
                    except Exception:
                        pass
    except Exception:
        pass


_RAY_MASK = [None]


def _esp_ray_mask():
    if _RAY_MASK[0] is not None:
        return _RAY_MASK[0]
    m = 3218864127 & 0xFFFFFFFF
    try:
        import cconst
        m = int(getattr(cconst, 'COLLISION_GROUP_ALL', 3218864127))
        for nm_ in ('COLLISION_GROUP_PLAYER', 'COLLISION_GROUP_PLAYER_PART', 'COLLISION_GROUP_SMALL_THING',
                    'COLLISION_GROUP_CAMERA', 'COLLISION_GROUP_PICKABLE', 'COLLISION_GROUP_GRENADE',
                    'COLLISION_GROUP_TRAP'):
            m = m & ~int(getattr(cconst, nm_, 0))
    except Exception:
        pass
    m = m & 0xFFFFFFFF
    _RAY_MASK[0] = m
    return m


def _esp_visibility(scn, org, vis_map, eid, ex, ey, ez, now):
    """ray_cast from the player's eye (org, world units) to the enemy chest; True = clear line of sight.
    ray_cast returns (hit, hit_point, normal, fraction_0_1, ?, rigid_body); a hit at fraction >= 0.97
    (i.e. at the target itself) or on the target's own collider counts as visible."""
    if not ESP.get('visibility_check', True):
        return True
    v = vis_map.get(eid)
    if v is not None and (now - v[1]) < float(ESP.get('vis_interval', 0.15)):
        return v[0]
    res = True
    try:
        if scn is not None and org is not None:
            col = getattr(scn, 'scene_col', None)
            if col is not None:
                m = _esp_ray_mask()
                cxp = float(org[0])
                cyp = float(org[1])
                czp = float(org[2])
                tx_ = float(ex)
                ty_ = float(ey) + 12.0
                tz_ = float(ez)
                # skip the first ~3 m so the player's own platform/ledge/structure right in front
                # of the eye does not count as cover (the game's bullets pass those)
                ddx = tx_ - cxp
                ddy = ty_ - cyp
                ddz = tz_ - czp
                ddl = math.sqrt(ddx * ddx + ddy * ddy + ddz * ddz)
                skip_ = 30.0
                if ddl > 1.0 and skip_ > ddl * 0.3:
                    skip_ = ddl * 0.3
                if ddl > 1.0:
                    sxp = cxp + ddx / ddl * skip_
                    syp = cyp + ddy / ddl * skip_
                    szp = czp + ddz / ddl * skip_
                else:
                    sxp, syp, szp = cxp, cyp, czp
                r = col.ray_cast(math3d.vector(sxp, syp, szp), math3d.vector(tx_, ty_, tz_), m, m)
                if r and r[0]:
                    frac = None
                    try:
                        frac = float(r[3])
                    except Exception:
                        frac = None
                    if frac is not None and frac >= 0.97:
                        res = True
                    else:
                        own = False
                        try:
                            obj = r[-1]
                            hid = getattr(obj, 'usr_data', None)
                            if hid is None:
                                mdl = getattr(obj, 'model', None)
                                if mdl is not None:
                                    hid = getattr(mdl, 'usr_data', None)
                            if hid is not None and str(hid) == str(eid):
                                own = True
                        except Exception:
                            own = False
                        if own:
                            res = True
                        else:
                            try:
                                hpnt = r[1]
                                hd = math.sqrt((float(hpnt.x) - cxp) ** 2 + (float(hpnt.y) - cyp) ** 2 + (float(hpnt.z) - czp) ** 2)
                                ed = math.sqrt((tx_ - cxp) ** 2 + (ty_ - cyp) ** 2 + (tz_ - czp) ** 2)
                                res = hd >= (ed - float(ESP.get('vis_margin', 10.0)))
                            except Exception:
                                res = False
                else:
                    res = True
    except Exception:
        res = True
    vis_map[eid] = (res, now)
    return res


# ------------------------------------------------------------------ keys
def _key_down(vk):
    if not ESP.get('keys_ok', True):
        return False
    f_ = getattr(game3d, 'is_key_down', None)
    if not callable(f_):
        ESP['keys_ok'] = False
        return False
    try:
        return bool(f_(int(vk)))
    except Exception:
        ESP['keys_ok'] = False
        _esp_err('keys', traceback.format_exc())
        return False


def _hotkey_down(hk):
    """True while any key in hk (int vk, or list/tuple of vks) is held"""
    if isinstance(hk, (list, tuple)):
        for k_ in hk:
            try:
                if _key_down(int(k_)):
                    return True
            except Exception:
                pass
        return False
    try:
        return _key_down(int(hk))
    except Exception:
        return False


def _esp_edge(vk):
    k = int(vk)
    d = _key_down(k)
    prev = ESP['last_keys'].get(k, False)
    ESP['last_keys'][k] = d
    return bool(d and not prev)


def _esp_apply_go(data):
    """teleport_go in troy-settings.json: any new value = one 'teleport forward now' request."""
    try:
        go = data.get('teleport_go')
        if go is not None and str(go) != str(ESP.get('_tp_seen')):
            ESP['_tp_seen'] = go
            ESP['_tp_req'] = True
            _esp_log(u'teleport request (go=%r dist=%r)' % (go, ESP.get('teleport_dist')))
    except Exception:
        pass


def _esp_spots_read():
    try:
        d = json.load(open(SPOTS_PATH))
        return d if isinstance(d, dict) else {}
    except Exception:
        return {}


def _esp_spots_write(d):
    try:
        f = open(SPOTS_PATH + '.tmp', 'w')
        json.dump(d, f, indent=1, sort_keys=True)
        f.close()
        os.rename(SPOTS_PATH + '.tmp', SPOTS_PATH)
        return True
    except Exception:
        _esp_err('spots', traceback.format_exc())
        return False


def _esp_apply_spots(data):
    """spot_save in troy-settings.json: a new non-empty name saves the player's current position as a named spot."""
    try:
        nm = data.get('spot_save')
        nm = '' if nm is None else str(nm)
        if nm == str(ESP.get('_spot_seen') or ''):
            return
        ESP['_spot_seen'] = nm
        if not nm:
            return
        me = getattr(g, 'player', None)
        if me is None:
            _esp_log(u'spot save failed (no player): %r' % (nm,))
            return
        p_ = me.position
        spots_ = _esp_spots_read()
        spots_[nm] = [round(float(p_.x), 1), round(float(p_.y), 1), round(float(p_.z), 1)]
        if _esp_spots_write(spots_):
            _esp_log(u'spot saved: %s -> (%.1f,%.1f,%.1f)' % (nm, float(p_.x), float(p_.y), float(p_.z)))
    except Exception:
        _esp_err('spot', traceback.format_exc())


def _esp_watch_settings(now):
    """Android has no PC hotkeys: reload troy-settings.json when the file changes (pushed over adb)."""
    if now - (ESP.get('_go_poll', 0.0) or 0.0) >= 0.5:
        ESP['_go_poll'] = now
        try:
            _d = json.load(open(SETTINGS_PATH))
            _esp_apply_go(_d)
            _esp_apply_spots(_d)
        except Exception:
            pass
    try:
        mt = os.path.getmtime(SETTINGS_PATH)
    except Exception:
        return
    last = ESP.get('_cfg_mtime')
    if last is None:
        ESP['_cfg_mtime'] = mt
        return
    if mt != last:
        ESP['_cfg_mtime'] = mt
        if _esp_load_settings():
            _esp_log(u'settings auto-reloaded (external edit)')


def _esp_keys(now):
    if not ESP.get('keys_ok', True):
        return
    try:
        if _esp_edge(ESP.get('panic_key', 0x23)):
            ESP['hide_overlay'] = not ESP.get('hide_overlay', False)
            ESP['_hid_logged'] = False
            if ESP['hide_overlay']:
                ESP['menu_open'] = False        # panic hides the menu too
            _esp_log(u'hotkey: hide_overlay=%r' % ESP['hide_overlay'])
        if _esp_edge(ESP.get('save_key', 0x7A)):
            _esp_save_settings()
        if _esp_edge(ESP.get('load_key', 0x7B)):
            _esp_load_settings()
        _mk1 = _esp_edge(ESP.get('menu_key', 0x4A))
        _mk2 = _esp_edge(0x2D)                          # INSERT works too, when the keyboard has it
        if _mk1 or _mk2:
            ESP['menu_open'] = not ESP.get('menu_open', False)
            _esp_log(u'menu: %r' % ESP['menu_open'])
        if ESP.get('menu_open', False):
            _esp_menu_keys()
    except Exception:
        ESP['keys_ok'] = False
        _esp_err('keys', traceback.format_exc())


# ------------------------------------------------------------------ save / load
def _esp_save_settings(path=None):
    path = path or SETTINGS_PATH
    data = {}
    for k_, v_ in ESP.items():
        if k_ in _SKIP_KEYS:
            continue
        if isinstance(v_, (bool, int, long, float, str, unicode)):
            data[k_] = v_
    try:
        f = open(path, 'w')
        json.dump(data, f, indent=1, sort_keys=True)
        f.close()
        try:
            ESP['_cfg_mtime'] = os.path.getmtime(path)
        except Exception:
            pass
        _esp_log(u'settings saved: %d keys -> %s' % (len(data), path))
        return True
    except Exception:
        _esp_err('save', traceback.format_exc())
        return False


def _esp_load_settings(path=None):
    path = path or SETTINGS_PATH
    try:
        f = open(path, 'r')
        data = json.load(f)
        f.close()
    except Exception:
        _esp_log(u'settings load failed (no/invalid file): %s' % path)
        return False
    n_ = 0
    try:
        for k_, v_ in data.items():
            if k_ in _SKIP_KEYS:
                continue
            if k_ in ESP:
                ESP[k_] = v_
                n_ += 1
        _esp_log(u'settings loaded: %d keys from %s' % (n_, path))
    except Exception:
        _esp_err('load', traceback.format_exc())
        return False
    return True


# ------------------------------------------------------------------ firing (triggerbot)
def _esp_fire(me, down):
    # primary (verified in training: ammo drops, is_firing True): me.Weapon (WeaponSyncComponent)
    try:
        comp = getattr(me, 'Weapon', None) if me is not None else None
        if comp is not None:
            fo = getattr(comp, '_fire_operator', None)
            if down:
                if hasattr(comp, 'on_fire_btn_down'):
                    comp.on_fire_btn_down()
                    return True
                if fo is not None and hasattr(fo, 'on_fire_btn_down'):
                    fo.on_fire_btn_down()
                    return True
                if fo is not None and hasattr(fo, 'do_fire'):
                    fo.do_fire()
                    return True
            else:
                if hasattr(comp, 'on_fire_btn_up'):
                    comp.on_fire_btn_up()
                    return True
                if fo is not None and hasattr(fo, 'on_fire_btn_up'):
                    fo.on_fire_btn_up()
                    return True
    except Exception:
        pass
    try:
        import helper.KeyboardDef as KD
        km = getattr(g, 'keyboard_manager', None)
        if km is not None:
            km.invoke_event(int(getattr(KD, 'ACTION_FIGHT_FIRE', 20000)), bool(down))
            return True
    except Exception:
        pass
    try:
        w = None
        if me is not None:
            for fn in ('get_weapon', 'get_first_equip', 'get_cur_weapon'):
                if hasattr(me, fn):
                    try:
                        w = getattr(me, fn)()
                    except Exception:
                        w = None
                    if w is not None:
                        break
        comp = w
        if comp is not None and not hasattr(comp, 'on_fire_btn_down'):
            comp = getattr(comp, 'Weapon', None) or getattr(comp, 'weapon', None)
        if comp is not None and hasattr(comp, 'on_fire_btn_down'):
            if down:
                comp.on_fire_btn_down()
            elif hasattr(comp, 'on_fire_btn_up'):
                comp.on_fire_btn_up()
            return True
    except Exception:
        pass
    return False


def _esp_trigger_release(me):
    ESP['trig_since'] = 0.0
    if ESP.get('trig_pressed'):
        try:
            _esp_fire(me, False)
        except Exception:
            pass
        ESP['trig_pressed'] = False
        ESP['trig_last_up'] = time.time()


# ------------------------------------------------------------------ aimbot
def _esp_aim_apply(cam, dyaw_deg, dpitch_deg):
    """rotate the camera toward the target. Deltas in DEGREES.
    Engine (verified by probe): get_cam_angles() are degrees; forward azimuth = 90 - ang_y
    (so +y turns the view left, az -= delta); pitch = -ang_z (so +z looks down).
    turn_around_avatar_by_y(delta) adds delta to ang_y; turn_around_avatar_by_z(delta) adds delta to ang_z."""
    ok = False
    try:
        if abs(dyaw_deg) > 1e-4:
            cam.turn_around_avatar_by_y(-float(dyaw_deg), True)
        ok = True
    except Exception:
        ok = False
    zok = False
    try:
        if abs(dpitch_deg) > 1e-4:
            cam.turn_around_avatar_by_z(-float(dpitch_deg))
        zok = True
    except Exception:
        zok = False
    if not (ok and zok):
        try:
            a = cam.get_cam_angles()
            cam.set_yaw_pitch_roll_angle(float(a['y']) - dyaw_deg, float(a['z']) - dpitch_deg, 0.0)
            ok = True
        except Exception:
            ok = False
    return ok


def _esp_gun_type(me):
    try:
        w = me.get_weapon() if me is not None else None
        if w is not None and hasattr(w, 'get_gun_type'):
            return int(w.get_gun_type())
    except Exception:
        pass
    return -1


def _esp_auto_lead(me, dist_units):
    """lead time for the held weapon from its data: 0 for hitscan (instant_hit=1),
    distance / bullet_speed for projectiles (clamped 0..0.6 s)"""
    try:
        w = me.get_weapon() if me is not None else None
        iid = int(w.get_item_id()) if (w is not None and hasattr(w, 'get_item_id')) else 0
        ig = sys.modules.get('ca.info_gun')
        row = ig.gData.get(iid) if (ig is not None and iid) else None
        if not row:
            return 0.0
        try:
            if int(row.get('instant_hit') or 0) == 1:
                return 0.0
        except Exception:
            pass
        bs = float(row.get('bullet_speed') or 0.0)
        if bs < 50.0:
            return 0.0
        t_ = dist_units / bs
        if t_ < 0.0:
            t_ = 0.0
        if t_ > 0.6:
            t_ = 0.6
        return t_
    except Exception:
        return 0.0


def _esp_auto_bone(gt, dist):
    """aim_bone == 'auto': pick the bone from the held weapon's gun_type via aim_bone_map.
    map format: '1:head,2:chest,3:head,5:head,6:chest,...'  (none = do not aim with this weapon);
    optional distance fallback: '4:head@40:chest' = head up to 40 m, chest beyond."""
    try:
        mp = ESP.get('aim_bone_map', '') or ''
        for part in str(mp).split(','):
            part = part.strip()
            if not part or ':' not in part:
                continue
            k_, v_ = part.split(':', 1)
            if k_.strip() != str(gt):
                continue
            v_ = v_.strip()
            if '@' in v_:
                close_b, rest = v_.split('@', 1)
                thr, far_b = rest.split(':', 1)
                return close_b.strip() if dist <= float(thr) else far_b.strip()
            return v_
    except Exception:
        pass
    return 'chest'


def _esp_aimbot(me, cam, cpos, cfwd, cands, now):
    ESP['aim_active'] = False
    if not ESP.get('aimbot', False) or ESP.get('hide_overlay'):
        ESP['aim_target'] = None
        ESP['last_aim_t'] = now
        return
    if ESP.get('aim_use_key', True):
        _at_ = ESP.get('_aim_btn_t')
        _pad_ = bool(ESP.get('_aim_btn')) or (_at_ is not None and (now - float(_at_)) < 0.35)
        kd_ = _pad_ or _hotkey_down(ESP.get('aim_hotkey', 0x05))
        if ESP.get('aim_mode', 'hold') == 'toggle':
            prev_ = ESP['last_keys'].get('aimhk', False)
            if kd_ and not prev_:
                ESP['aim_toggled'] = not ESP.get('aim_toggled', False)
                _esp_log(u'aim toggle: %r' % ESP['aim_toggled'])
            ESP['last_keys']['aimhk'] = kd_
            if not ESP.get('aim_toggled', False):
                ESP['aim_target'] = None
                ESP['last_aim_t'] = now
                return
        elif not kd_:
            ESP['aim_target'] = None
            ESP['last_aim_t'] = now
            return
    cx0 = W * 0.5
    cy0 = H * 0.5
    fov = float(ESP.get('aim_fov_px', 120.0))
    amax = float(ESP.get('aim_dist', 250.0))
    vis_only = ESP.get('aim_visible_only', True)
    friends = ESP.get('aim_at_friends', False)
    down_ok = ESP.get('aim_at_downed', False)
    mode = ESP.get('aim_priority', 'fov')
    best = None
    best_score = 1e18
    cur_score = 1e18
    cur = ESP.get('aim_target')
    cur_c = None
    for c in cands:
        if c.get('team') and not friends:
            continue
        if c.get('downed') and not down_ok:
            continue
        if c.get('d', 1e9) > amax:
            continue
        if vis_only and not c.get('visible', True):
            continue
        if not c.get('proj'):
            continue
        rx_ = c['fx'] - cx0
        ry_ = c['sy'] - cy0
        rr = math.sqrt(rx_ * rx_ + ry_ * ry_)
        if rr > fov:
            continue
        if mode == 'dist':
            sc_ = c['d']
        elif mode == 'hp':
            sc_ = float(c.get('hp') or 0) + c.get('d', 0.0) * 0.01
        else:
            sc_ = rr
        if cur is not None and c.get('id') == cur:
            cur_c = c
            cur_score = sc_
        if sc_ < best_score:
            best_score = sc_
            best = c
    if best is None:
        ESP['aim_target'] = None
        ESP['last_aim_t'] = now
        return
    if cur_c is not None and cur_c is not best:
        if ESP.get('aim_single_lock', True):
            best = cur_c                     # single lock: keep the current target while valid
        else:
            hyst_ = float(ESP.get('aim_hysteresis', 0.15))
            if cur_score <= best_score * (1.0 + hyst_):
                best = cur_c                 # hysteresis: do not flip to a barely-better target
    bid = best.get('id')
    if bid != ESP.get('aim_target'):
        ESP['aim_target'] = bid
        ESP['aim_t0'] = now
    ESP['aim_active'] = True
    # reaction delay after switching to a new target
    rms = float(ESP.get('aim_reaction_ms', 0) or 0)
    if rms > 0.0 and (now - (ESP.get('aim_t0', 0.0) or 0.0)) * 1000.0 < rms:
        ESP['last_aim_t'] = now
        return
    bone = ESP.get('aim_bone', 'head')
    gt_ = -1
    if bone == 'auto':
        gt_ = _esp_gun_type(me)
        bone = _esp_auto_bone(gt_, best.get('d', 0.0))
        if bone == 'none':
            ESP['aim_target'] = None
            return
    hgt = 17.3 if bone == 'head' else (15.0 if bone == 'neck' else 12.0)
    # velocity lead (Kalman velocity, units/s): 0 = off, >0 = fixed seconds, <0 = auto from weapon data
    # (hitscan weapons -> 0 lead, projectiles -> distance / bullet_speed)
    try:
        pred_cfg = float(ESP.get('aim_prediction', 0.0) or 0.0)
    except Exception:
        pred_cfg = 0.0
    if pred_cfg < 0.0:
        pred = _esp_auto_lead(me, float(best.get('d', 0.0)) * 10.0)
    else:
        pred = pred_cfg
    if pred > 0.6:
        pred = 0.6
    if pred < 0.0:
        pred = 0.0
    vx_ = float(best.get('vx', 0.0) or 0.0)
    vy_ = float(best.get('vy', 0.0) or 0.0)
    vz_ = float(best.get('vz', 0.0) or 0.0)
    hx_ = best.get('hx')
    if bone == 'head' and hx_ is not None:
        # exact head socket position from the model (world space, follows pose/crouch);
        # the socket sits near the top of the skull (~17.7u above feet) -> aim 1.2u lower = head centre
        tx_ = float(hx_) + vx_ * pred
        ty_ = float(best.get('hy')) + float(ESP.get('aim_head_drop', 1.2) or 0.0) * -1.0 + vy_ * pred
        tz_ = float(best.get('hz')) + vz_ * pred
    else:
        tx_ = float(best['ex']) + vx_ * pred
        ty_ = float(best['ey']) + hgt + vy_ * pred
        tz_ = float(best['ez']) + vz_ * pred
    try:
        cp_ = cpos or cam.get_camera_pos()
        f_ = cfwd or cam.get_forward()
        dx_ = tx_ - float(cp_.x)
        dy_ = ty_ - float(cp_.y)
        dz_ = tz_ - float(cp_.z)
        n_ = math.sqrt(dx_ * dx_ + dy_ * dy_ + dz_ * dz_)
        if n_ < 1e-3:
            return
        dx_ /= n_
        dy_ /= n_
        dz_ /= n_
        fn_ = math.sqrt(f_.x * f_.x + f_.y * f_.y + f_.z * f_.z) or 1.0
        fxn = f_.x / fn_
        fyn = f_.y / fn_
        fzn = f_.z / fn_
        dyaw = math.atan2(dx_, dz_) - math.atan2(fxn, fzn)
        while dyaw > math.pi:
            dyaw -= 2.0 * math.pi
        while dyaw < -math.pi:
            dyaw += 2.0 * math.pi
        dpitch = math.asin(max(-1.0, min(1.0, dy_))) - math.asin(max(-1.0, min(1.0, fyn)))
        # time-based exponential smoothing (frame-rate independent)
        lastt = ESP.get('last_aim_t', 0.0) or 0.0
        dt_ = now - lastt if lastt > 0.0 else 0.016
        if dt_ < 0.004:
            dt_ = 0.004
        if dt_ > 0.060:
            dt_ = 0.060
        ESP['last_aim_t'] = now
        sm = float(ESP.get('aim_smooth', 5.0))
        base = 1.0 / max(1.0, sm)
        if base >= 1.0:
            k = 1.0
        else:
            k = 1.0 - (1.0 - base) ** (dt_ * 60.0)
        snap_deg = float(ESP.get('aim_snap_deg', 1.2) or 0.0)
        eyaw_ = abs(math.degrees(dyaw))
        epit_ = abs(math.degrees(dpitch))
        if snap_deg > 0.0 and eyaw_ <= snap_deg and epit_ <= snap_deg:
            k = 1.0                       # close enough: snap the last bit (tight, no lag under recoil)
        elif eyaw_ <= float(ESP.get('aim_fast_deg', 5.0) or 0.0) and epit_ <= float(ESP.get('aim_fast_deg', 5.0) or 0.0):
            if k < 0.45:
                k = 0.45                  # recoil kick / small error: recover quickly instead of gliding
        lim = float(ESP.get('aim_max_step', 0.35))
        sy_ = dyaw * k * float(ESP.get('aim_yaw_sign', 1.0))
        sp_ = dpitch * k * float(ESP.get('aim_pitch_sign', 1.0))
        if sy_ > lim:
            sy_ = lim
        elif sy_ < -lim:
            sy_ = -lim
        if sp_ > lim:
            sp_ = lim
        elif sp_ < -lim:
            sp_ = -lim
        dz_deg = float(ESP.get('aim_deadzone_deg', 0.10) or 0.0)
        s_yaw_deg = math.degrees(sy_)
        s_pit_deg = math.degrees(sp_)
        if abs(s_yaw_deg) > dz_deg or abs(s_pit_deg) > dz_deg:
            _esp_aim_apply(cam, s_yaw_deg, s_pit_deg)
        ESP['aim_ticks'] = ESP.get('aim_ticks', 0) + 1
        if now - (ESP.get('aim_last_log', 0.0) or 0.0) >= 1.0:
            ESP['aim_last_log'] = now
            _esp_log(u'aim tick: target=%r d=%.0f bone=%s gt=%s dyaw=%.2fdeg dpitch=%.2fdeg k=%.2f pred=%.2f ticks=%d' % (
                bid, best.get('d', 0.0), bone, gt_, math.degrees(dyaw), math.degrees(dpitch), k, pred, ESP.get('aim_ticks', 0)))
    except Exception:
        _esp_err('aim', traceback.format_exc())


def _esp_ads(me, on):
    """ADS: verified live -> me.Weapon.zoom() sets is_aimed True, unzoom() reverts."""
    try:
        wc = getattr(me, 'Weapon', None) if me is not None else None
        if wc is not None:
            if on:
                if hasattr(wc, 'zoom'):
                    wc.zoom()
                    return True
            else:
                if hasattr(wc, 'unzoom'):
                    wc.unzoom()
                    return True
    except Exception:
        pass
    try:
        import helper.KeyboardDef as KD
        km = getattr(g, 'keyboard_manager', None)
        if km is not None:
            km.invoke_event(int(getattr(KD, 'ACTION_FIGHT_AIM', 20010)), bool(on))
            return True
    except Exception:
        pass
    return False


def _esp_rcs(me, cam):
    """recoil control: while the weapon is firing pull the view down aim_rcs degrees/tick"""
    rc = float(ESP.get('aim_rcs', 0.0) or 0.0)
    if rc <= 0.0 or ESP.get('hide_overlay') or me is None:
        return
    try:
        wc = getattr(me, 'Weapon', None)
        firing = False
        if wc is not None:
            v = getattr(wc, 'is_firing', None)
            firing = bool(v() if callable(v) else v)
        if firing:
            cam.turn_around_avatar_by_z(float(rc))
    except Exception:
        pass


def _esp_triggerbot(me, cands, now):
    if not ESP.get('triggerbot', False) or ESP.get('hide_overlay'):
        _esp_trigger_release(me)
        return
    tk = ESP.get('trigger_key', 0) or 0
    if tk and not _hotkey_down(tk):
        _esp_trigger_release(me)
        return
    pad = float(ESP.get('trigger_pad', 6.0))
    cx0 = W * 0.5
    cy0 = H * 0.5
    target = None
    for c in cands:
        if c.get('team'):
            continue
        if c.get('downed') and not ESP.get('aim_at_downed'):
            continue
        if c.get('d', 1e9) > float(ESP.get('aim_dist', 250.0)):
            continue
        if ESP.get('trigger_visible_only', True) and not c.get('visible', True):
            continue
        if not c.get('proj'):
            continue
        if (c['left'] - pad) <= cx0 <= (c['right'] + pad) and (c['bottom'] - pad) <= cy0 <= (c['top'] + pad):
            target = c
            break
    if target is None:
        _esp_trigger_release(me)
        return
    if not ESP.get('trig_since'):
        ESP['trig_since'] = now
    if (now - ESP['trig_since']) * 1000.0 < float(ESP.get('trigger_delay_ms', 80)):
        return
    if ESP.get('trig_pressed'):
        if now - (ESP.get('trig_down_t', 0.0) or 0.0) >= float(ESP.get('trigger_hold_ms', 45)) / 1000.0:
            _esp_fire(me, False)
            ESP['trig_pressed'] = False
            ESP['trig_last_up'] = now
    else:
        if now - (ESP.get('trig_last_up', 0.0) or 0.0) >= float(ESP.get('trigger_gap_ms', 75)) / 1000.0:
            if _esp_fire(me, True):
                ESP['trig_pressed'] = True
                ESP['trig_down_t'] = now
                ESP['trig_shots'] = ESP.get('trig_shots', 0) + 1
                if now - (ESP.get('trig_last_log', 0.0) or 0.0) >= 1.0:
                    ESP['trig_last_log'] = now
                    _esp_log(u'triggerbot: firing at %r d=%.0f shots=%d' % (target.get('id'), target.get('d', 0.0), ESP.get('trig_shots', 0)))


# ------------------------------------------------------------------ calibration (one shot, logs to esp.log)
def _esp_calibrate(me, cands, cam, cpos, cfwd, scn, now):
    if ESP.get('calibrated'):
        return
    ESP['calibrated'] = True
    out = []
    try:
        a = cam.get_cam_angles()
        out.append(u'cam angles=%r fwd=(%.3f,%.3f,%.3f) pos=(%.0f,%.0f,%.0f)' % (
            a, cfwd.x, cfwd.y, cfwd.z, cpos.x, cpos.y, cpos.z))
    except Exception:
        out.append(u'cam angles err')
    try:
        cm = getattr(g, 'camp_mgr', None)
        out.append(u'camp_mgr=%s cur_camp_id=%r' % (type(cm).__name__ if cm is not None else None, getattr(g, 'cur_camp_id', None)))
    except Exception:
        pass
    try:
        for e in EntityManager._entities.values():
            if type(e).__name__ not in ('Avatar', 'PlayerAvatar') or e is me:
                continue
            try:
                nm_attr = [n for n in _NAME_ATTRS if hasattr(e, n)]
                vals = []
                for n in nm_attr[:4]:
                    vals.append(u'%s=%r' % (n, getattr(e, n)))
                out.append(u'ent %s id=%r camp_id=%r is_campmate=%r is_dying=%r alive=%r hp=%r maxhp=%r zrot=%r name_attrs=%r vals=%r' % (
                    type(e).__name__, getattr(e, 'id', None), getattr(e, 'camp_id', None),
                    (cm.is_campmate(e) if (cm is not None and hasattr(cm, 'is_campmate')) else 'n/a'),
                    (e.is_dying() if hasattr(e, 'is_dying') else 'n/a'),
                    (e.is_alive() if hasattr(e, 'is_alive') else 'n/a'),
                    getattr(e, 'hp', None), getattr(e, 'max_hp', None),
                    (e.get_z_rotate() if hasattr(e, 'get_z_rotate') else 'n/a'),
                    nm_attr, vals))
            except Exception:
                out.append(u'ent probe err ' + unicode(traceback.format_exc()[-140:]))
            break
    except Exception:
        pass
    try:
        m = _esp_ray_mask()
        col = getattr(scn, 'scene_col', None)
        if col is not None and cands:
            c = cands[0]
            r = col.ray_cast(math3d.vector(float(cpos.x), float(cpos.y), float(cpos.z)),
                             math3d.vector(float(c['ex']), float(c['ey']) + 12.0, float(c['ez'])), m, m)
            out.append(u'raycast(e%s) -> %r' % (c.get('id'), (r[:3] if r else r)))
    except Exception:
        out.append(u'raycast err ' + unicode(traceback.format_exc()[-160:]))
    try:
        out.append(u'key_probe is_key_down(0x78)=%r' % (_key_down(0x78),))
    except Exception:
        pass
    _esp_log(u'CALIB ' + u' || '.join(out))


# ------------------------------------------------------------------ draw helpers
def _dn_solid(dn, x, y, r, col):
    try:
        dn.drawSolidCircle(cc.Vec2(x, y), r, 0.0, 14, col)
    except Exception:
        dn.drawSolidRect(cc.Vec2(x - r, y - r), cc.Vec2(x + r, y + r), col)


def _dn_ring(dn, x, y, r, col, segs=24):
    try:
        dn.drawCircle(cc.Vec2(x, y), r, 0.0, segs, col, 1.8)
        return
    except Exception:
        pass
    try:
        px0 = x + r
        py0 = y
        for i in range(1, segs + 1):
            a = 2.0 * math.pi * i / segs
            px1 = x + r * math.cos(a)
            py1 = y + r * math.sin(a)
            dn.drawLine(cc.Vec2(px0, py0), cc.Vec2(px1, py1), col)
            px0 = px1
            py0 = py1
    except Exception:
        pass


def _dn_skeleton(dn, left, right, bottom, top, col):
    w = right - left
    h = top - bottom
    if w < 8.0 or h < 22.0:
        return
    cx = (left + right) * 0.5

    def P(u, v):
        return cc.Vec2(cx + u * w, bottom + v * h)

    def L(a, b):
        dn.drawLine(P(a[0], a[1]), P(b[0], b[1]), col)

    _dn_ring(dn, cx, bottom + 0.90 * h, max(2.0, min(h * 0.075, w * 0.20)), col, 12)
    neck = (0.0, 0.84)
    pelvis = (0.0, 0.50)
    shl = (-0.20, 0.80)
    shr = (0.20, 0.80)
    ell = (-0.26, 0.63)
    elr = (0.26, 0.63)
    hal = (-0.23, 0.47)
    har = (0.23, 0.47)
    hipL = (-0.11, 0.48)
    hipR = (0.11, 0.48)
    knL = (-0.13, 0.27)
    knR = (0.13, 0.27)
    ftL = (-0.10, 0.02)
    ftR = (0.10, 0.02)
    L(neck, pelvis)
    L(shl, shr)
    L(neck, shl)
    L(neck, shr)
    L(shl, ell)
    L(ell, hal)
    L(shr, elr)
    L(elr, har)
    L(pelvis, hipL)
    L(pelvis, hipR)
    L(hipL, knL)
    L(knL, ftL)
    L(hipR, knR)
    L(knR, ftR)


def _esp_line_origin(which):
    if which == 'center':
        return (W * 0.5, H * 0.5)
    if which == 'top':
        return (W * 0.5, H)
    return (W * 0.5, 0.0)


def _dn_radar(dn, px, py, pz, cfwd, cam, pts, cols):
    try:
        R = float(ESP.get('radar_size', 68.0))
        cxr = float(ESP.get('radar_x', 108.0))
        cyr = float(ESP.get('radar_y', 142.0))
        rng = float(ESP.get('radar_range_m', 120.0)) * (1.5 if ESP.get('adv_uav', True) else 1.0)
        if rng < 10.0:
            rng = 10.0
        k = R / (rng * 10.0)
        _dn_solid(dn, cxr, cyr, R, cols['rad_bg'])
        if ESP.get('radar_border', True):
            _dn_ring(dn, cxr, cyr, R, cols['rad_bd'], 28)
            _dn_ring(dn, cxr, cyr, R * 0.5, cols['rad_bd'], 18)
        nl = ESP.get('radar_north_lock', False)
        fx_ = float(cfwd.x)
        fz_ = float(cfwd.z)
        fl = math.sqrt(fx_ * fx_ + fz_ * fz_)
        if fl < 1e-4:
            fx_ = 0.0
            fz_ = 1.0
            fl = 1.0
        fx_ /= fl
        fz_ /= fl
        rx_ = fz_
        rz_ = -fx_
        try:
            cr = cam.get_right()
            tx_ = float(cr.x)
            tz_ = float(cr.z)
            tl = math.sqrt(tx_ * tx_ + tz_ * tz_)
            if tl > 1e-4:
                rx_ = tx_ / tl
                rz_ = tz_ / tl
        except Exception:
            pass
        # view cone
        try:
            if nl:
                uf, vf = fx_, fz_
            else:
                uf, vf = 0.0, 1.0
            cl_ = R * 0.55
            for sgn in (1.0, -1.0):
                th = 0.40 * sgn
                cu = uf * math.cos(th) - vf * math.sin(th)
                cv = uf * math.sin(th) + vf * math.cos(th)
                dn.drawLine(cc.Vec2(cxr, cyr), cc.Vec2(cxr + cu * cl_, cyr + cv * cl_), cols['rad_bd'])
        except Exception:
            pass
        # dots
        for pt in pts:
            try:
                team = pt.get('team')
                if team and not ESP.get('radar_draw_team', True):
                    continue
                dx = float(pt['ex']) - px
                dz = float(pt['ez']) - pz
                if nl:
                    u = dx
                    v = dz
                else:
                    u = dx * rx_ + dz * rz_
                    v = dx * fx_ + dz * fz_
                sx_ = cxr + u * k
                sy_ = cyr + v * k
                # inside the disc? (clamp on the rim)
                du = sx_ - cxr
                dv = sy_ - cyr
                dl = math.sqrt(du * du + dv * dv)
                if dl > R * 0.97:
                    if dl < 1e-3:
                        continue
                    sx_ = cxr + du * (R * 0.97) / dl
                    sy_ = cyr + dv * (R * 0.97) / dl
                if team:
                    dcol = cols['rad_tm']
                elif ESP.get('radar_color_by_team', False):
                    dcol = cols['rad_en']
                else:
                    dcol = cols['rad_en'] if pt.get('visible', True) else cols['rad_en_hid']
                _dn_solid(dn, sx_, sy_, 3.2, dcol)
                if ESP.get('radar_height', True):
                    dyh = float(pt.get('ey', 0.0)) - py
                    if dyh > 25.0:
                        dn.drawLine(cc.Vec2(sx_ - 2.6, sy_ + 5.0), cc.Vec2(sx_, sy_ + 8.2), dcol)
                        dn.drawLine(cc.Vec2(sx_, sy_ + 8.2), cc.Vec2(sx_ + 2.6, sy_ + 5.0), dcol)
                    elif dyh < -25.0:
                        dn.drawLine(cc.Vec2(sx_ - 2.6, sy_ - 5.0), cc.Vec2(sx_, sy_ - 8.2), dcol)
                        dn.drawLine(cc.Vec2(sx_, sy_ - 8.2), cc.Vec2(sx_ + 2.6, sy_ - 5.0), dcol)
                if ESP.get('adv_uav', True):
                    ex_ = pt.get('fdx')
                    ez_ = pt.get('fdz')
                    if ex_ is None:
                        zr = pt.get('zrot')
                        if zr is not None:
                            ang = math.radians(float(zr))
                            ex_ = math.sin(ang)
                            ez_ = math.cos(ang)
                    if ex_ is not None:
                        try:
                            if nl:
                                tu, tv = ex_, ez_
                            else:
                                tu = ex_ * rx_ + ez_ * rz_
                                tv = ex_ * fx_ + ez_ * fz_
                            tl2 = math.sqrt(tu * tu + tv * tv)
                            if tl2 > 1e-4:
                                dn.drawLine(cc.Vec2(sx_, sy_), cc.Vec2(sx_ + tu / tl2 * 6.5, sy_ + tv / tl2 * 6.5), dcol)
                        except Exception:
                            pass
            except Exception:
                pass
        _dn_solid(dn, cxr, cyr, 3.6, cols['rad_loc'])
    except Exception:
        _esp_err('radar', traceback.format_exc())


def _esp_bind(layer):
    same = False
    try:
        same = layer.getChildByTag(MARK_TAG) is not None
    except Exception:
        same = False
    if same and ESP['dn'] is not None:
        return
    ESP['labels'] = []
    ESP['status'] = None
    ESP['dn'] = None
    dn = cc.DrawNode.create()
    dn.setTag(MARK_TAG)
    dn.setLocalZOrder(9998)
    layer.addChild(dn, 9998)
    ESP['dn'] = dn


def _esp_get_label(layer, i):
    labs = ESP['labels']
    while len(labs) <= i:
        lb = ccui.Text.create('', 'res/font/w7.ttc', 16)
        lb.setAnchorPoint(cc.Vec2(0.5, 0.5))
        try:
            lb.enableOutline(cc.Color4B(0, 0, 0, 255), 1)
        except Exception:
            pass
        lb.setVisible(False)
        layer.addChild(lb, 10000 + len(labs))
        labs.append(lb)
    return labs[i]


def _esp_edge_clamp(fx, fy):
    """clamp an off-screen layer-space point to the screen border, keeping clear of the top HUD"""
    cx = W * 0.5
    cy = H * 0.5
    m = 42.0
    bottom_lim = 34.0
    top_lim = H - 64.0
    dx = fx - cx
    dy = fy - cy
    tx = 1.0e9
    ty = 1.0e9
    if dx < 0:
        tx = (m - cx) / dx
    elif dx > 0:
        tx = ((W - m) - cx) / dx
    if dy < 0:
        ty = (bottom_lim - cy) / dy
    elif dy > 0:
        ty = (top_lim - cy) / dy
    t = min(1.0, tx, ty)
    if t < 0.0:
        t = 0.0
    px = cx + dx * t
    py = cy + dy * t
    if px < 360.0 and py > 470.0:
        px = 360.0
    if px > W - 90.0 and py > 250.0:
        px = W - 90.0
    if py > H - 135.0:
        py = H - 135.0
    return (px, py)


# ------------------------------------------------------------------ legacy stream-proof feed
def _esp_emit_feed(draws, counts, xray_on, ww, wh):
    """write the ESP draw list in game-window pixel coordinates for stream-overlay.exe"""
    try:
        sw = float(ww or 1536.0)
        sh = float(wh or 864.0)
    except Exception:
        sw, sh = 1536.0, 864.0
    sx = sw / W
    sy = sh / H

    def X(v):
        return int(round(v * sx))

    def Y(layer_y):
        return int(round((H - layer_y) * sy))

    lines = []
    for o in draws:
        k = o['k']
        if k == 'enemy':
            fx = o['x']
            bottom = o['bottom']
            top = o['top']
            left = o['left']
            right = o['right']
            hp = o.get('hp')
            mhp = o.get('mhp')
            if (top - bottom) < float(ESP.get('far_marker_h', 14.0)):
                lines.append('M|%d|%d|%d' % (X(fx), Y((top + bottom) / 2.0), int(round(8.0 * sy))))
                lines.append('T|%d|%d|%s|0' % (X(fx), Y(top + 10.0), o['text']))
            else:
                x1 = X(left)
                x2 = X(right)
                yt = Y(top)
                yb = Y(bottom)
                lines.append('B|%d|%d|%d|%d' % (x1, yt, max(x2, x1 + 2), max(yb, yt + 2)))
                ly = top + 12.0
                if hp is not None and mhp:
                    try:
                        frac = max(0.0, min(1.0, float(hp) / float(mhp)))
                        bar_b = top + 4.0
                        bar_t = bar_b + 4.0
                        p1 = Y(bar_t)
                        p2 = Y(bar_b)
                        lines.append('H|%d|%d|%d|%d|%d' % (x1, p1, x2, max(p2, p1 + 2), int(frac * 100.0)))
                        ly = bar_t + 11.0
                    except Exception:
                        pass
                if ly > H - 140.0:
                    ly = bottom - 12.0
                    if ly < 14.0:
                        ly = 14.0
                lines.append('T|%d|%d|%s|0' % (X(fx), Y(ly), o['text']))
        elif k == 'edge':
            exx = o['x']
            eyy = o['y']
            lines.append('D|%d|%d|0' % (X(exx), Y(eyy)))
            lines.append('X|%d|%d|%d' % (X(exx), Y(eyy), int(round(11.0 * sy))))
            tx = max(110.0, min(W - 110.0, exx))
            ty = eyy + (18.0 if eyy < H - 80.0 else -20.0)
            lines.append('T|%d|%d|%s|0' % (X(tx), Y(ty), o['text']))
        else:
            fx = o['x']
            fy = o['y']
            lines.append('D|%d|%d|%d' % (X(fx), Y(fy), 1 if k == 'diamond' else 2))
            lines.append('T|%d|%d|%s|%d' % (X(fx), Y(fy + 16.0), o['text'], 3 if k == 'diamond' else 2))
    if ESP.get('show_status', True):
        try:
            if ESP.get('show_drop'):
                st = u'ESP  E:%d  D:%d  X:%d' % (counts['enemy'], counts['drop'] + counts['diamond'], xray_on)
            else:
                st = u'ESP  E:%d  X:%d' % (counts['enemy'], xray_on)
            lines.append('S|%d|%d|%s' % (X(340.0), Y(H - 16.0), st))
        except Exception:
            pass
    try:
        data = (u'\n'.join(unicode(l) for l in lines) + u'\n').encode('ascii', 'replace')
        path = ESP.get('feed_path') or r'C:\Users\HP\Documents\Default Project\cap\overlay-feed.txt'
        f = open(path, 'wb')
        f.write(data)
        f.close()
        ESP['feed_lines'] = len(lines)
    except Exception:
        pass


def _esp_start_overlay():
    """spawn the external stream-proof overlay window (single instance via named mutex inside the exe)"""
    try:
        exe = ESP.get('overlay_exe')
        if not exe or not os.path.isfile(exe):
            _esp_log('overlay exe missing: %r' % (exe,))
            return
        os.spawnv(os.P_NOWAIT, exe, [exe])
        _esp_log('overlay exe spawned')
    except Exception:
        _esp_log('overlay spawn failed: ' + traceback.format_exc())


# ------------------------------------------------------------------ v24: in-game menu
_MENU = [
    ('AIMBOT', 'Aimbot', 'aimbot', 'bool'),
    ('AIMBOT', 'Mode', 'aim_mode', 'enum', ['hold', 'toggle']),
    ('AIMBOT', 'Bone', 'aim_bone', 'enum', ['auto', 'head', 'neck', 'chest']),
    ('AIMBOT', 'FOV px', 'aim_fov_px', 'float', 20.0, 400.0, 5.0),
    ('AIMBOT', 'FOV circle', 'show_fov_circle', 'bool'),
    ('AIMBOT', 'Smooth', 'aim_smooth', 'float', 1.0, 20.0, 0.5),
    ('AIMBOT', 'Snap deg', 'aim_snap_deg', 'float', 0.0, 6.0, 0.1),
    ('AIMBOT', 'Fast deg', 'aim_fast_deg', 'float', 0.0, 15.0, 0.5),
    ('AIMBOT', 'Deadzone deg', 'aim_deadzone_deg', 'float', 0.0, 2.0, 0.02),
    ('AIMBOT', 'Reaction ms', 'aim_reaction_ms', 'float', 0.0, 500.0, 10.0),
    ('AIMBOT', 'Aim distance m', 'aim_dist', 'float', 10.0, 500.0, 10.0),
    ('AIMBOT', 'Visible only', 'aim_visible_only', 'bool'),
    ('AIMBOT', 'Aim at downed', 'aim_at_downed', 'bool'),
    ('AIMBOT', 'Aim at friends', 'aim_at_friends', 'bool'),
    ('AIMBOT', 'Single lock', 'aim_single_lock', 'bool'),
    ('AIMBOT', 'Prediction s', 'aim_prediction', 'float', -1.0, 0.5, 0.01),
    ('AIMBOT', 'RCS deg/tick', 'aim_rcs', 'float', 0.0, 2.0, 0.05),
    ('AIMBOT', 'ADS zoom', 'aim_ads', 'bool'),
    ('AIMBOT', 'No recoil', 'no_recoil', 'bool'),
    ('AIMBOT', 'No spread', 'no_spread', 'bool'),
    ('AIMBOT', 'Rapid fire', 'rapid_fire', 'bool'),
    ('AIMBOT', 'No reload', 'no_reload', 'bool'),
    ('VISUALS', 'Show enemies', 'show_enemy', 'bool'),
    ('VISUALS', 'Box', 'show_box', 'bool'),
    ('VISUALS', 'Box fill', 'box_fill', 'bool'),
    ('VISUALS', 'Skeleton', 'show_skeleton', 'bool'),
    ('VISUALS', 'Snap line', 'show_line', 'bool'),
    ('VISUALS', 'Distance', 'show_distance', 'bool'),
    ('VISUALS', 'HP bar', 'show_hp', 'bool'),
    ('VISUALS', 'Name', 'show_name', 'bool'),
    ('VISUALS', 'Platform', 'show_platform', 'bool'),
    ('VISUALS', 'Enemy weapon', 'show_enemy_weapon', 'bool'),
    ('VISUALS', 'Show teammates', 'show_team', 'bool'),
    ('VISUALS', 'Edge markers', 'show_edge', 'bool'),
    ('VISUALS', 'X-ray outline', 'xray_outline', 'bool'),
    ('VISUALS', 'Visibility check', 'visibility_check', 'bool'),
    ('VISUALS', 'Far marker h', 'far_marker_h', 'float', 0.0, 40.0, 2.0),
    ('VISUALS', 'Max dist m', 'max_enemy_dist', 'float', 50.0, 1000.0, 25.0),
    ('VISUALS', 'Chests', 'show_chest', 'bool'),
    ('VISUALS', 'Airdrops', 'show_airdrop', 'bool'),
    ('VISUALS', 'Vehicles', 'show_vehicle', 'bool'),
    ('VISUALS', 'Dead boxes', 'show_deadbox', 'bool'),
    ('VISUALS', 'Hit log', 'hit_log', 'bool'),
    ('RADAR', 'Radar', 'radar', 'bool'),
    ('RADAR', 'Size', 'radar_size', 'float', 30.0, 140.0, 4.0),
    ('RADAR', 'X', 'radar_x', 'float', 30.0, 1300.0, 8.0),
    ('RADAR', 'Y', 'radar_y', 'float', 30.0, 720.0, 8.0),
    ('RADAR', 'Range m', 'radar_range_m', 'float', 20.0, 400.0, 10.0),
    ('RADAR', 'Border', 'radar_border', 'bool'),
    ('RADAR', 'Draw team', 'radar_draw_team', 'bool'),
    ('RADAR', 'Color by team', 'radar_color_by_team', 'bool'),
    ('RADAR', 'North lock', 'radar_north_lock', 'bool'),
    ('RADAR', 'Adv UAV', 'adv_uav', 'bool'),
    ('RADAR', 'Height ticks', 'radar_height', 'bool'),
    ('MISC', 'Triggerbot (auto fire)', 'triggerbot', 'bool'),
    ('MISC', '  delay ms', 'trigger_delay_ms', 'float', 0.0, 400.0, 10.0),
    ('MISC', '  visible only', 'trigger_visible_only', 'bool'),
    ('MISC', '  hold ms', 'trigger_hold_ms', 'float', 10.0, 150.0, 5.0),
    ('MISC', '  gap ms', 'trigger_gap_ms', 'float', 20.0, 300.0, 5.0),
    ('MISC', 'Speed hack', 'speed_on', 'bool'),
    ('MISC', '  speed x', 'speed_mult', 'float', 1.0, 2.5, 0.05),
    ('MISC', 'Big jump', 'big_jump', 'bool'),
    ('MISC', '  jump x', 'jump_mult', 'float', 1.0, 3.0, 0.1),
    ('MISC', 'Fly (free fly)', 'fly_on', 'bool'),
    ('MISC', 'Teleport dist m', 'teleport_dist', 'float', 3.0, 60.0, 3.0),
    ('MISC', 'Teleport forward now', '_act_tp', 'action'),
    ('MISC', 'Hide overlay (END)', 'hide_overlay', 'bool'),
    ('MISC', 'Autosave on change', 'menu_autosave', 'bool'),
    ('MISC', 'Save settings (F11)', '_act_save', 'action'),
    ('MISC', 'Load settings (F12)', '_act_load', 'action'),
    ('MISC', 'Reset to defaults', '_act_defaults', 'action'),
]


def _esp_menu_tabs():
    tabs = []
    for it in _MENU:
        if it[0] not in tabs:
            tabs.append(it[0])
    return tabs


def _esp_menu_rows(tab):
    return [it for it in _MENU if it[0] == tab]


def _esp_menu_change(it, step):
    typ = it[3]
    key = it[2]
    if typ == 'action':
        if key == '_act_save':
            _esp_save_settings()
        elif key == '_act_load':
            _esp_load_settings()
        elif key == '_act_tp':
            ESP['_tp_req'] = True
        elif key == '_act_defaults':
            d = _esp_defaults()
            for k_, v_ in d.items():
                if k_ in _SKIP_KEYS:
                    continue
                ESP[k_] = v_
            _esp_log(u'menu: reset to defaults')
        return
    if typ == 'bool':
        ESP[key] = not bool(ESP.get(key, False))
    elif typ == 'enum':
        vals = it[4]
        v = ESP.get(key)
        i_ = vals.index(v) if v in vals else 0
        ESP[key] = vals[(i_ + (1 if step >= 0 else -1)) % len(vals)]
    elif typ == 'float':
        lo, hi, st = float(it[4]), float(it[5]), float(it[6])
        try:
            v = float(ESP.get(key, lo))
        except Exception:
            v = lo
        nv = v + st * (1 if step >= 0 else -1)
        if nv > hi + 1e-6:
            nv = hi
        if nv < lo - 1e-6:
            nv = lo
        ESP[key] = round(nv, 4)
    if ESP.get('menu_autosave', True):
        _esp_save_settings()


def _esp_menu_keys():
    tabs = _esp_menu_tabs()
    ti = int(ESP.get('menu_tab', 0)) % len(tabs)
    _e_e = _esp_edge(0x45)                           # E : next tab
    _e_q = _esp_edge(0x51)                           # Q : previous tab
    for _di in range(4):                             # 1..4 : jump straight to tab (TAB is the game's backpack key)
        if _esp_edge(0x31 + _di):
            if _di < len(tabs):
                ESP['menu_tab'] = _di
                ESP['menu_idx'] = 0
            return
    if _e_e:
        ESP['menu_tab'] = (ti + 1) % len(tabs)
        ESP['menu_idx'] = 0
        return
    if _e_q:
        ESP['menu_tab'] = (ti - 1) % len(tabs)
        ESP['menu_idx'] = 0
        return
    rows = _esp_menu_rows(tabs[ti])
    idx = int(ESP.get('menu_idx', 0))
    if _esp_edge(0x28):                              # DOWN
        idx = min(len(rows) - 1, idx + 1)
    if _esp_edge(0x26):                              # UP
        idx = max(0, idx - 1)
    if 0 <= idx < len(rows):
        it = rows[idx]
        if _esp_edge(0x27):                          # RIGHT
            _esp_menu_change(it, 1)
        if _esp_edge(0x25):                          # LEFT
            _esp_menu_change(it, -1)
        if _esp_edge(0x20):                          # SPACE (ENTER opens the game chat - avoided)
            typ = it[3]; key = it[2]
            if typ == 'action':
                _esp_menu_change(it, 1)
            elif typ == 'bool':
                _esp_menu_change(it, 1)
            elif typ == 'enum':
                _esp_menu_change(it, 1)
            elif typ == 'float':
                _esp_menu_change(it, 1)
        if _esp_edge(0x08):                          # BACKSPACE : reset this row
            try:
                d = _esp_defaults()
                if it[2] in d:
                    ESP[it[2]] = d[it[2]]
                    if ESP.get('menu_autosave', True):
                        _esp_save_settings()
            except Exception:
                pass
    ESP['menu_idx'] = idx


def _esp_mlabel(layer, i, text, x, y, r_, g_, b_, size=16, center=False):
    labs = ESP['menu_labels']
    while len(labs) <= i:
        lb = ccui.Text.create('', 'res/font/w7.ttc', 16)
        lb.setAnchorPoint(cc.Vec2(0.5 if center else 0.0, 0.5))
        lb.setVisible(False)
        layer.addChild(lb, 11000 + len(labs))
        labs.append(lb)
    lb = labs[i]
    try:
        lb.setString(text)
        lb.setPosition(cc.Vec2(x, y))
        _lbl_color(lb, cc.Color3B(int(r_ * 255), int(g_ * 255), int(b_ * 255)))
        lb.setVisible(True)
    except Exception:
        pass
    return i + 1


def _esp_menu(layer, dn, cols):
    tabs = _esp_menu_tabs()
    ti = int(ESP.get('menu_tab', 0)) % len(tabs)
    tab = tabs[ti]
    rows = _esp_menu_rows(tab)
    nidx = int(ESP.get('menu_idx', 0))
    if nidx < 0:
        nidx = 0
    if nidx >= len(rows):
        nidx = len(rows) - 1
    ESP['menu_idx'] = nidx
    left = 347.0; right = 987.0; top = 654.0; bottom = 62.0
    dn.drawSolidRect(cc.Vec2(left, bottom), cc.Vec2(right, top), cc.Color4F(0.03, 0.045, 0.07, 0.94))
    dn.drawRect(cc.Vec2(left, bottom), cc.Vec2(right, top), cc.Color4F(0.96, 0.70, 0.24, 0.9))
    dn.drawSolidRect(cc.Vec2(left, top - 32.0), cc.Vec2(right, top), cc.Color4F(0.96, 0.70, 0.24, 1.0))
    k = 0
    _mk_ = int(ESP.get('menu_key', 0x4A) or 0)
    _mkname = {0x4A: u'J', 0x2D: u'INS', 0x75: u'F6', 0x2E: u'DEL'}.get(_mk_, u'KEY')
    k = _esp_mlabel(layer, k, u'CDREVIVE S18  //  TROY+ v24   [%s] close   [Q/E/1-4] tabs' % _mkname, left + 12.0, top - 16.0, 0.05, 0.07, 0.10, 17, False)
    tx = left + 16.0
    for j, tb in enumerate(tabs):
        s_ = (u'[ %s ]' % tb) if j == ti else (u' %s ' % tb)
        c_ = (0.96, 0.70, 0.24) if j == ti else (0.55, 0.60, 0.68)
        k = _esp_mlabel(layer, k, s_, tx, top - 50.0, c_[0], c_[1], c_[2], 16, False)
        tx += 15.0 * len(tb) + 46.0
    vis_rows = 17
    start = 0
    if nidx >= vis_rows:
        start = nidx - vis_rows + 1
    ry = top - 82.0
    for i in range(start, min(len(rows), start + vis_rows)):
        it = rows[i]
        key = it[2]; typ = it[3]
        sel = (i == nidx)
        if sel:
            dn.drawSolidRect(cc.Vec2(left + 8.0, ry - 11.5), cc.Vec2(right - 8.0, ry + 11.5), cc.Color4F(0.96, 0.70, 0.24, 0.22))
        try:
            v = ESP.get(key)
        except Exception:
            v = None
        if typ == 'bool':
            val = u'ON' if v else u'off'
        elif typ == 'enum':
            val = unicode(v)
        elif typ == 'float':
            try:
                val = u'%g' % float(v)
            except Exception:
                val = unicode(v)
        elif typ == 'action':
            val = u'RUN'
        else:
            val = unicode(v)
        k = _esp_mlabel(layer, k, it[1], left + 20.0, ry, 1.0 if sel else 0.86, 1.0 if sel else 0.88, 1.0 if sel else 0.95, 16, False)
        vc_ = (0.96, 0.70, 0.24) if (typ != 'bool' or v) else (0.62, 0.66, 0.72)
        k = _esp_mlabel(layer, k, val, right - 70.0, ry, vc_[0], vc_[1], vc_[2], 16, True)
        ry -= 26.0
    k = _esp_mlabel(layer, k, u'UP/DOWN move   LEFT/RIGHT change   SPACE toggle/run   BKSP reset   F11 save   F12 load   END panic', left + 12.0, bottom + 14.0, 0.55, 0.60, 0.68, 13, False)
    labs = ESP['menu_labels']
    for j in range(k, len(labs)):
        try:
            if labs[j].isVisible():
                labs[j].setVisible(False)
        except Exception:
            pass


# ------------------------------------------------------------------ v24: extra features (all default OFF)
def _esp_gun_name(iid):
    k_ = ('gun', iid)
    if k_ in ESP['names']:
        return ESP['names'][k_]
    nm = u''
    try:
        ig = sys.modules.get('ca.info_gun')
        if ig is not None:
            row = ig.gData.get(iid) or {}
            # gun_name is clean ASCII ('pistol', 'chainsaw', 'scar'...); localized 'name' is often mojibake
            v = row.get('gun_name') or u''
            if isinstance(v, str):
                try:
                    v = v.decode('utf-8')
                except Exception:
                    v = v.decode('latin-1', 'replace')
            if isinstance(v, basestring) and v:
                nm = v if isinstance(v, unicode) else v.decode('utf-8', 'replace')
            if not nm:
                v2 = row.get('name') or u''
                if isinstance(v2, str):
                    try:
                        v2 = v2.encode('latin-1').decode('utf-8')
                    except Exception:
                        v2 = v2.decode('latin-1', 'replace')
                if isinstance(v2, basestring) and u'?' not in v2 and u'\ufffd' not in v2:
                    nm = v2 if isinstance(v2, unicode) else v2.decode('utf-8', 'replace')
    except Exception:
        nm = u''
    if nm:
        nm = nm.replace(u'_', u' ').upper()
    if len(nm) > 14:
        nm = nm[:14] + u'~'
    ESP['names'][k_] = nm
    return nm


def _esp_feat_norecoil(me, cam):
    if not ESP.get('no_recoil', False) or ESP.get('hide_overlay'):
        return
    try:
        wc = getattr(me, 'Weapon', None)
        fv = getattr(wc, 'is_firing', None) if wc is not None else None
        firing = bool(fv() if callable(fv) else fv)
        a = cam.get_cam_angles()
        y_ = float(a['y']); z_ = float(a['z'])
        if not firing:
            ESP['_rc_y'] = y_; ESP['_rc_z'] = z_
            return
        dy_ = y_ - float(ESP.get('_rc_y', y_))
        dz_ = z_ - float(ESP.get('_rc_z', z_))
        if abs(dy_) < 6.0 and abs(dz_) < 6.0:
            cam.set_yaw_pitch_roll_angle(float(ESP.get('_rc_y', y_)), float(ESP.get('_rc_z', z_)), 0.0)
            ESP['_rc_y'] = float(ESP.get('_rc_y', y_)) + dy_ * 0.03
            ESP['_rc_z'] = float(ESP.get('_rc_z', z_)) + dz_ * 0.03
        else:
            ESP['_rc_y'] = y_; ESP['_rc_z'] = z_
    except Exception:
        pass


def _esp_feat_nospread(me):
    on = bool(ESP.get('no_spread', False)) and not ESP.get('hide_overlay')
    try:
        w = me.get_weapon() if me is not None else None
    except Exception:
        w = None
    prev = ESP.get('_spread_w')
    if prev is not None and (prev is not w or not on):
        try:
            if ESP.get('_spread_orig') is not None:
                prev.get_scattering_angle = ESP['_spread_orig']
        except Exception:
            pass
        ESP['_spread_w'] = None
        ESP['_spread_orig'] = None
    if on and w is not None and ESP.get('_spread_w') is not w:
        try:
            orig = getattr(w, 'get_scattering_angle', None)
            if orig is not None:
                ESP['_spread_orig'] = orig
                w.get_scattering_angle = lambda: 0.0
                ESP['_spread_w'] = w
        except Exception:
            pass


def _esp_feat_rapid(me):
    if not ESP.get('rapid_fire', False) or ESP.get('hide_overlay'):
        return
    try:
        wc = getattr(me, 'Weapon', None)
        fo = getattr(wc, '_fire_operator', None) if wc is not None else None
        if fo is not None and hasattr(fo, 'next_fire_valid_time'):
            try:
                fo.next_fire_valid_time = 0.0
            except Exception:
                pass
    except Exception:
        pass


def _esp_feat_noreload(me):
    if not ESP.get('no_reload', False) or ESP.get('hide_overlay'):
        return
    try:
        w = me.get_weapon()
        cap_ = None
        try:
            cap_ = int(w.get_capacity())
        except Exception:
            cap_ = None
        if cap_ is None or cap_ <= 0:
            cap_ = 30
        for nm_ in ('_bullet_num', 'bullet_num'):
            if hasattr(w, nm_):
                try:
                    if int(getattr(w, nm_) or 0) < cap_:
                        setattr(w, nm_, cap_)
                except Exception:
                    pass
    except Exception:
        pass


def _esp_feat_speed(me):
    try:
        f = float(ESP.get('speed_mult', 1.0) or 1.0) if ESP.get('speed_on', False) else 1.0
        if f < 1.0:
            f = 1.0
        if f > 3.0:
            f = 3.0
        if abs(float(ESP.get('_spd_applied', 1.0)) - f) > 1e-3:
            ok_ = False
            if hasattr(me, 'set_speed_factor'):
                try:
                    me.set_speed_factor(f); ok_ = True
                except Exception:
                    ok_ = False
            if not ok_:
                try:
                    me._move_speed_factor = f; ok_ = True
                except Exception:
                    pass
            ESP['_spd_applied'] = f if ok_ else 1.0
            _esp_log(u'speed factor -> %g (ok=%r)' % (f, ok_))
    except Exception:
        pass


def _esp_feat_jump(me):
    try:
        on = bool(ESP.get('big_jump', False))
        m = float(ESP.get('jump_mult', 1.6) or 1.6)
        if not hasattr(me, 'jump_speed'):
            return
        if ESP.get('_jump_orig') is None:
            ESP['_jump_orig'] = float(me.jump_speed or 95.0)
        tgt = float(ESP['_jump_orig']) * (m if on else 1.0)
        if abs(float(me.jump_speed or 0.0) - tgt) > 0.01:
            me.jump_speed = tgt
    except Exception:
        pass


def _esp_feat_fly(me):
    try:
        on = bool(ESP.get('fly_on', False))
        if on != bool(ESP.get('_fly_applied', False)):
            ok_ = False
            if hasattr(me, 'set_free_fly'):
                try:
                    me.set_free_fly(on); ok_ = True
                except Exception:
                    ok_ = False
            ESP['_fly_applied'] = on if ok_ else False
            _esp_log(u'fly -> %r (ok=%r)' % (on, ok_))
    except Exception:
        pass


def _esp_next_enemy(me):
    """nearest valid living opponent (same filters as the ESP) -> (id, x, y, z, d_units) or None"""
    best_ = None
    best_d_ = 1e18
    try:
        p0_ = me.position
        maxd_ = float(ESP.get('max_enemy_dist', 300.0)) * 10.0
        for e_ in list(EntityManager._entities.values()):
            try:
                if e_ is me or type(e_).__name__ not in ('Avatar', 'PlayerAvatar'):
                    continue
                if getattr(e_, 'id', None) == getattr(me, 'id', None):
                    continue
                if getattr(e_, 'is_destroyed', False):
                    continue
                try:
                    if not e_.is_alive():
                        continue
                except Exception:
                    pass
                if _esp_is_team(e_) or _esp_is_downed(e_):
                    continue
                hp_ = getattr(e_, 'hp', None)
                if hp_ is not None and float(hp_) <= 0.0:
                    continue
                ep_ = getattr(e_, 'position', None)
                if ep_ is None:
                    continue
                dx_ = float(ep_.x) - float(p0_.x)
                dy_ = float(ep_.y) - float(p0_.y)
                dz_ = float(ep_.z) - float(p0_.z)
                d_ = math.sqrt(dx_ * dx_ + dy_ * dy_ + dz_ * dz_)
                if d_ > maxd_ or d_ < 30.0:
                    continue
                if d_ < best_d_:
                    best_d_ = d_
                    best_ = (getattr(e_, 'id', None), float(ep_.x), float(ep_.y), float(ep_.z), d_)
            except Exception:
                continue
    except Exception:
        _esp_err('tgt', traceback.format_exc())
    return best_


def _esp_next_vehicle(me):
    """nearest vehicle entity (entity.vehicle_entity.Vehicle / entity.vehicle2w_entity.Vehicle2W) -> tuple or None"""
    best_ = None
    best_d_ = 1e18
    try:
        p0_ = me.position
        for e_ in list(EntityManager._entities.values()):
            try:
                tn_ = type(e_).__name__
                if 'vehicle' not in tn_.lower():
                    continue
                if getattr(e_, 'is_destroyed', False):
                    continue
                ep_ = getattr(e_, 'position', None)
                if ep_ is None:
                    continue
                dx_ = float(ep_.x) - float(p0_.x)
                dy_ = float(ep_.y) - float(p0_.y)
                dz_ = float(ep_.z) - float(p0_.z)
                d_ = math.sqrt(dx_ * dx_ + dy_ * dy_ + dz_ * dz_)
                if d_ < 30.0:
                    continue
                if d_ < best_d_:
                    best_d_ = d_
                    best_ = (getattr(e_, 'id', None), float(ep_.x), float(ep_.y), float(ep_.z), d_)
            except Exception:
                continue
    except Exception:
        _esp_err('veh', traceback.format_exc())
    return best_


def _esp_feat_teleport(me, cam):
    try:
        tk_ = int(ESP.get('teleport_key', 0) or 0)
        req_ = bool(ESP.pop('_tp_req', False))
        if not req_ and (not tk_ or not _esp_edge(tk_)):
            return
        mode_ = str(ESP.get('teleport_mode', 'forward') or 'forward').lower()
        tgt_ = None
        spot_ = None
        key_ = ''
        if mode_ in ('enemy', 'opponent', 'nearest'):
            tgt_ = _esp_next_enemy(me)
        elif mode_ in ('vehicle', 'car', 'ride', 'nearest_vehicle'):
            tgt_ = _esp_next_vehicle(me)
        elif mode_ in ('spot', 'point', 'waypoint'):
            sp_ = _esp_spots_read()
            key_ = str(ESP.get('teleport_spot', '') or '')
            if key_ in sp_:
                spot_ = sp_[key_]
            elif sp_:
                key_ = sorted(sp_)[0]
                spot_ = sp_[key_]
        is_veh_ = mode_ in ('vehicle', 'car', 'ride', 'nearest_vehicle')
        if tgt_ is not None:
            eid_, ex_, ey_, ez_, ed_ = tgt_
            p0_ = me.position
            dx_ = float(p0_.x) - ex_
            dz_ = float(p0_.z) - ez_
            dl_ = math.sqrt(dx_ * dx_ + dz_ * dz_) or 1.0
            off_ = 20.0 if is_veh_ else 15.0      # land 2 m / 1.5 m short
            tx_ = ex_ + dx_ / dl_ * off_
            tz_ = ez_ + dz_ / dl_ * off_
            ty_ = ey_
            _esp_log(u'teleport target: %s id=%s d=%.1fm at (%.0f,%.0f,%.0f)' % (
                ('vehicle' if is_veh_ else 'enemy'), eid_, ed_ / 10.0, ex_, ey_, ez_))
        elif spot_ is not None:
            tx_, ty_, tz_ = float(spot_[0]), float(spot_[1]), float(spot_[2])
            _esp_log(u'teleport target: spot %r at (%.0f,%.0f,%.0f)' % (key_, tx_, ty_, tz_))
        else:
            if mode_ in ('enemy', 'opponent', 'nearest'):
                _esp_log(u'teleport: no opponent found -> forward %.0fm' % (float(ESP.get('teleport_dist', 15.0) or 15.0),))
            elif is_veh_:
                _esp_log(u'teleport: no vehicle found -> forward %.0fm' % (float(ESP.get('teleport_dist', 15.0) or 15.0),))
            elif mode_ in ('spot', 'point', 'waypoint'):
                _esp_log(u'teleport: no spot %r found -> forward %.0fm' % (key_, float(ESP.get('teleport_dist', 15.0) or 15.0)))
            f_ = cam.get_forward()
            fl = math.sqrt(f_.x * f_.x + f_.z * f_.z) or 1.0
            p_ = me.position
            dist_ = float(ESP.get('teleport_dist', 15.0) or 15.0) * 10.0
            tx_ = float(p_.x) + float(f_.x) / fl * dist_
            tz_ = float(p_.z) + float(f_.z) / fl * dist_
            ty_ = float(p_.y)
        p_ = me.position
        ec = getattr(me, 'EntityCtrl', None)
        fn = None
        if ec is not None:
            fn = (getattr(ec, 'set_character_pos', None) or getattr(ec, '_set_character_pos', None)
                  or getattr(ec, 'fix_pos', None) or getattr(ec, 'set_real_pos', None))
        ok_ = False
        if fn is not None:
            try:
                fn(math3d.vector(tx_, ty_, tz_)); ok_ = True
            except Exception:
                ok_ = False
        if not ok_:
            try:
                me.position = math3d.vector(tx_, ty_, tz_); ok_ = True
            except Exception:
                pass
        ESP['_tp_check'] = (tx_, ty_, tz_, time.time())
        _esp_log(u'teleport -> (%.0f,%.0f,%.0f) from (%.0f,%.0f,%.0f) ok=%r ctrl=%r fn=%r' % (
            tx_, ty_, tz_, float(p_.x), float(p_.y), float(p_.z), ok_, ec is not None,
            getattr(fn, '__name__', None)))
    except Exception:
        _esp_err('tp', traceback.format_exc())


def _esp_tp_verify(me, now):
    tc_ = ESP.get('_tp_check')
    if tc_ is None:
        return
    try:
        p2_ = me.position
        dd_ = math.sqrt((float(p2_.x) - tc_[0]) ** 2 + (float(p2_.y) - tc_[1]) ** 2 + (float(p2_.z) - tc_[2]) ** 2)
        if now - tc_[3] > 0.25 or dd_ < 60.0:
            ESP['_tp_check'] = None
            _esp_log(u'teleport verify: pos=(%.0f,%.0f,%.0f) target=(%.0f,%.0f,%.0f) delta=%.0f units' % (
                float(p2_.x), float(p2_.y), float(p2_.z), tc_[0], tc_[1], tc_[2], dd_))
    except Exception:
        ESP['_tp_check'] = None


def _esp_passives(me, cam):
    _esp_feat_norecoil(me, cam)
    _esp_feat_nospread(me)
    _esp_feat_rapid(me)
    _esp_feat_noreload(me)
    _esp_feat_speed(me)
    _esp_feat_jump(me)
    _esp_feat_fly(me)
    _esp_feat_teleport(me, cam)


# ------------------------------------------------------------------ main frame
def _esp_android_parent():
    """combat HUD root node (same parent the client's mobile boxfight HUD uses). None outside a match."""
    try:
        from ui import ui_mgr
        inst = ui_mgr.getUIInstance('uiview.combatmainview.CCombatMain')
        if inst is None:
            return None
        return inst.getInst() if hasattr(inst, 'getInst') else inst
    except Exception:
        return None


def _esp_aim_pad(layer):
    """screen-centre touch gate (BlueStacks keymap Tap on MouseMButton @ 50%/50%): a raw
    EventListenerTouchOneByOne on a top-most scene node. While the centre zone is touched,
    ESP['_aim_btn'] is True -> the aimbot gate (hold) when aim_use_key is True."""
    try:
        node_ = ESP.get('_aim_pad')
        if node_ is not None:
            try:
                if node_.getParent() is not None:
                    return
            except Exception:
                pass
        sc_ = cc.Director.getInstance().getRunningScene()
        if sc_ is None:
            return
        cx_ = W * 0.5
        cy_ = H * 0.5
        node_ = cc.Node.create()
        node_.setName('troy_aim_pad')
        node_.setPosition(cc.Vec2(cx_, cy_))
        node_.setContentSize(cc.Size(140.0, 100.0))
        node_.setLocalZOrder(60000)
        sc_.addChild(node_, 60000)

        def _hit(touch):
            try:
                loc = touch.getLocation()
                lx = float(loc.x)
                ly = float(loc.y)
            except Exception:
                return True
            return abs(lx - cx_) <= 70.0 and abs(ly - cy_) <= 50.0

        def _began(touch, event):
            try:
                ok_ = _hit(touch)
                if ok_:
                    ESP['_aim_btn'] = True
                    ESP['_aim_btn_t'] = time.time()
                n_ = int(ESP.get('_aim_btn_n') or 0)
                if n_ < 10:
                    ESP['_aim_btn_n'] = n_ + 1
                if ok_ or n_ < 10:
                    try:
                        loc = touch.getLocation()
                        _esp_log(u'aim pad touch loc=(%.0f,%.0f) hit=%r' % (float(loc.x), float(loc.y), ok_))
                    except Exception:
                        _esp_log(u'aim pad touch hit=%r' % (ok_,))
                return ok_
            except Exception:
                _esp_err('aimpadcb', traceback.format_exc())
                return False

        def _moved(touch, event):
            try:
                if _hit(touch):
                    ESP['_aim_btn'] = True
                    ESP['_aim_btn_t'] = time.time()
            except Exception:
                pass

        def _ended(touch, event):
            try:
                ESP['_aim_btn'] = False
                _esp_log(u'aim pad released')
            except Exception:
                pass

        lsn_ = cc.EventListenerTouchOneByOne.create()
        try:
            lsn_.setSwallowTouches(True)
        except Exception:
            pass
        lsn_.setOnTouchBeganCallback(_began)
        lsn_.setOnTouchMovedCallback(_moved)
        lsn_.setOnTouchEndedCallback(_ended)
        lsn_.setOnTouchCancelledCallback(_ended)
        ed_ = cc.Director.getInstance().getEventDispatcher()
        ed_.addEventListenerWithSceneGraphPriority(lsn_, node_)
        ESP['_aim_pad'] = node_
        ESP['_aim_lsn'] = lsn_
        _esp_log(u'aim pad listener installed at (%.0f,%.0f)' % (cx_, cy_))
    except Exception:
        _esp_err('aimpad', traceback.format_exc())


def _esp_frame():
    global W, H
    try:
        _vsz = cc.Director.getInstance().getVisibleSize()
        _vw, _vh = float(_vsz.width), float(_vsz.height)
        if _vw > 100.0 and _vh > 100.0 and (_vw != W or _vh != H):
            W = _vw
            H = _vh
    except Exception:
        pass
    _esp_refresh_colors()
    cols = ESP['colors']
    frame_t = time.time()
    _esp_keys(frame_t)
    _esp_watch_settings(frame_t)
    _esp_np_hook()
    sc = cc.Director.getInstance().getRunningScene()
    if sc is None:
        return
    layer = _esp_android_parent()
    if layer is None:
        ESP['dn'] = None
        ESP['labels'] = []
        ESP['status'] = None
        ESP['menu_labels'] = []
        return
    _esp_bind(layer)
    _esp_aim_pad(layer)
    dn = ESP['dn']
    dn.clear()

    me = getattr(g, 'player', None)
    w = getattr(g, 'world', None)

    def hide_all():
        for lb in ESP['labels']:
            try:
                if lb.isVisible():
                    lb.setVisible(False)
            except Exception:
                pass
        st_ = ESP['status']
        if st_ is not None:
            try:
                st_.setVisible(False)
            except Exception:
                pass
        for lb in ESP.get('menu_labels', []):
            try:
                if lb.isVisible():
                    lb.setVisible(False)
            except Exception:
                pass

    if ESP.get('hide_overlay'):
        if not ESP.get('_hid_logged'):
            ESP['_hid_logged'] = True
            _esp_log(u'overlay hidden (hide_overlay / panic)')
        hide_all()
        return

    if me is None or w is None or _esp_suppressed(me):
        if not ESP['hidden']:
            ESP['hidden'] = True
            _esp_log(u'overlay hidden (showcase/loading/dead/settle/no player)')
        hide_all()
        return
    if ESP['hidden']:
        ESP['hidden'] = False
        _esp_log(u'overlay visible')
    cam = getattr(w, 'active_camera', None)
    if cam is None:
        return
    c = getattr(cam, 'camera', None) or cam
    try:
        p = me.position
        px, py, pz = float(p.x), float(p.y), float(p.z)
    except Exception:
        px, py, pz = 0.0, 0.0, 0.0
    me_id = getattr(me, 'id', None)

    try:
        _ws = game3d.get_window_size()
        _ww = float(_ws[0])
        _wh = float(_ws[1])
        if _ww < 100.0 or _wh < 100.0:
            _ww, _wh = W, H
    except Exception:
        _ww, _wh = 1536.0, 864.0
    _sx = W / _ww
    _sy = H / _wh
    if not ESP.get('_android_dbg'):
        ESP['_android_dbg'] = True
        try:
            _vsz = cc.Director.getInstance().getVisibleSize()
            _esp_log(u'android frame0: W=%.0f H=%.0f window=%r visible=%.1fx%.1f layer=%s' % (
                W, H, tuple(_ws[:2]) if _ws else None, float(_vsz.width), float(_vsz.height), type(layer).__name__))
        except Exception:
            pass

    cpos = None
    cfwd = None
    try:
        cpos = cam.get_camera_pos()
        cfwd = cam.get_forward()
    except Exception:
        cpos = None
        cfwd = None

    def proj(x, y, z):
        """world -> (screen_x, screen_y_from_top) in the 1334x750 UI design space; None when behind/near camera"""
        if cpos is not None and cfwd is not None:
            try:
                dz = (x - cpos.x) * cfwd.x + (y - cpos.y) * cfwd.y + (z - cpos.z) * cfwd.z
                if dz <= 25.0:
                    return None
            except Exception:
                pass
        try:
            r = c.world_to_screen(math3d.vector(x, y, z))
        except Exception:
            return None
        if not r:
            return None
        sx = float(r[0]) * _sx
        sy = float(r[1]) * _sy
        if sx < -9000.0 or sy < -9000.0:
            return None
        if sx < -W or sx > 2.0 * W or sy < -H or sy > 2.0 * H:
            return None
        return (sx, sy)

    def add_xray(e):
        if not ESP['xray_outline']:
            return False
        try:
            if getattr(e, 'show_xray', False):
                return True
            e.show_xray_outline(True)
            ESP['xray_hits'] += 1
            return True
        except Exception:
            return False

    scn = getattr(g, 'current_scene', None)
    enemy_draws = []
    drop_draws = []
    enemy_dbg = []
    cands = []
    radar_pts = []
    seen_kf = set()
    counts = {'enemy': 0, 'team': 0, 'vis': 0, 'drop': 0, 'diamond': 0, 'edge': 0}
    xray_on = 0
    ents = list(EntityManager._entities.values())
    pos_buckets = {}
    for _e in ents:
        try:
            if type(_e).__name__ == 'Avatar':
                _p = getattr(_e, 'position', None)
                if _p is not None:
                    _k = (int(round(float(_p.x) / 15.0)), int(round(float(_p.y) / 15.0)), int(round(float(_p.z) / 15.0)))
                    pos_buckets[_k] = pos_buckets.get(_k, 0) + 1
        except Exception:
            pass
    for e in ents:
        try:
            t = type(e).__name__
            if t in ('Avatar', 'PlayerAvatar'):
                if e is me or getattr(e, 'id', None) == me_id:
                    continue
                if not ESP['show_enemy']:
                    try:
                        if getattr(e, 'show_xray', False):
                            e.show_xray_outline(False)
                    except Exception:
                        pass
                    continue
                hp = getattr(e, 'hp', None)
                mhp = getattr(e, 'max_hp', None)
                try:
                    if hp is not None:
                        hp_prev_ = ESP['_hp_prev'].get(e.id)
                        if hp_prev_ is not None and float(hp) < float(hp_prev_) - 0.5 and ESP.get('hit_log', True):
                            _esp_log(u'HIT e%s  -%d  hp=%d/%d' % (e.id, int(float(hp_prev_) - float(hp)), int(hp), int(mhp or 0)))
                        ESP['_hp_prev'][e.id] = float(hp)
                except Exception:
                    pass
                try:
                    if getattr(e, 'is_destroyed', False) or not e.is_alive():
                        continue
                except Exception:
                    if hp is not None and hp <= 0:
                        continue
                ep = getattr(e, 'position', None)
                if ep is None:
                    continue
                rx, ry, rz = float(ep.x), float(ep.y), float(ep.z)
                d = math.sqrt((rx - px) ** 2 + (ry - py) ** 2 + (rz - pz) ** 2) / 10.0
                if d < 0.8:
                    continue
                _k = (int(round(rx / 15.0)), int(round(ry / 15.0)), int(round(rz / 15.0)))
                if pos_buckets.get(_k, 0) >= 3:
                    continue
                if d > float(ESP['max_enemy_dist']):
                    continue
                # ---- Kalman filter: constant-velocity model, world space, one 1D filter per axis ----
                seen_kf.add(e.id)
                st = ESP['kf'].get(e.id)
                if st is None:
                    st = {'t': frame_t, 'p': [[rx, 0.0, 30.0, 0.0, 30.0],
                                              [ry, 0.0, 30.0, 0.0, 30.0],
                                              [rz, 0.0, 30.0, 0.0, 30.0]]}
                    ESP['kf'][e.id] = st
                else:
                    dt = frame_t - st['t']
                    if dt < 0.001:
                        dt = 0.001
                    if dt > 0.25:
                        dt = 0.25
                    st['t'] = frame_t
                    Q = 2500.0
                    R = 4.0
                    meas = (rx, ry, rz)
                    for _i in range(3):
                        s_ = st['p'][_i]
                        px_, vx_, p00, p01, p11 = s_[0], s_[1], s_[2], s_[3], s_[4]
                        px_ = px_ + vx_ * dt
                        p00 = p00 + dt * (2.0 * p01 + dt * p11) + Q * dt * dt * dt / 3.0
                        p01 = p01 + dt * p11 + Q * dt * dt * 0.5
                        p11 = p11 + Q * dt
                        _y = meas[_i] - px_
                        S_ = p00 + R
                        k0 = p00 / S_
                        k1 = p01 / S_
                        px_ = px_ + k0 * _y
                        vx_ = vx_ + k1 * _y
                        p00n = p00 - k0 * p00
                        p01n = p01 - k0 * p01
                        p11n = p11 - k1 * p01
                        s_[0] = px_
                        s_[1] = vx_
                        s_[2] = p00n
                        s_[3] = p01n
                        s_[4] = p11n
                        if abs(meas[_i] - px_) > 120.0:
                            s_[0] = meas[_i]
                            s_[1] = 0.0
                            s_[2] = 30.0
                            s_[3] = 0.0
                            s_[4] = 30.0
                ex = st['p'][0][0]
                ey = st['p'][1][0]
                ez = st['p'][2][0]
                d = math.sqrt((ex - px) ** 2 + (ey - py) ** 2 + (ez - pz) ** 2) / 10.0
                is_team = _esp_is_team(e)
                downed = _esp_is_downed(e)
                if is_team and not ESP.get('show_team', True):
                    if ESP.get('stream_proof'):
                        try:
                            if getattr(e, 'show_xray', False):
                                e.show_xray_outline(False)
                        except Exception:
                            pass
                    continue
                if ESP.get('stream_proof'):
                    try:
                        if getattr(e, 'show_xray', False):
                            e.show_xray_outline(False)
                    except Exception:
                        pass
                elif add_xray(e):
                    xray_on += 1
                visible = _esp_visibility(scn, (px, py + 16.0, pz), ESP['vis'], e.id, ex, ey, ez, frame_t)
                counts['enemy'] += 1
                if is_team:
                    counts['team'] += 1
                if visible:
                    counts['vis'] += 1
                # radar point (all valid enemies, on screen or not)
                fdx = None
                fdz = None
                try:
                    fv = e.forward()
                    fdx = float(fv.x)
                    fdz = float(fv.z)
                except Exception:
                    fdx = None
                    fdz = None
                radar_pts.append({'ex': ex, 'ey': ey, 'ez': ez, 'team': is_team, 'visible': visible,
                                  'fdx': fdx, 'fdz': fdz})
                # label text
                nm = _esp_entity_name(e)
                if not nm and not ESP.get('_name_probe_done'):
                    _esp_name_probe(e)
                head_tag = u'TEAM' if is_team else u'ENEMY'
                parts = []
                if ESP.get('show_name', True):
                    parts.append(nm if nm else head_tag)
                if ESP.get('show_platform', True):
                    parts.append(u'PC')
                if ESP.get('show_enemy_weapon', False):
                    try:
                        ew_ = e.get_weapon()
                        eid_ = int(ew_.get_item_id()) if ew_ is not None else 0
                        if eid_:
                            gnm_ = _esp_gun_name(eid_)
                            if gnm_:
                                parts.append(gnm_)
                    except Exception:
                        pass
                if not ESP.get('show_name', True) and not ESP.get('show_platform', True):
                    parts.append(head_tag)
                if ESP.get('show_distance', True):
                    parts.append(u'%dm' % int(d))
                if ESP.get('show_hp', True) and hp is not None and mhp is not None:
                    parts.append(u'HP %d/%d' % (int(hp), int(mhp)))
                if downed:
                    parts.append(u'DOWNED')
                txt = u'  '.join(parts)
                a = proj(ex, ey, ez)
                if a is None:
                    continue
                fx, sy = a
                bottom = H - sy
                try:
                    dcam_u = math.sqrt((ex - cpos.x) ** 2 + (ey - cpos.y) ** 2 + (ez - cpos.z) ** 2)
                except Exception:
                    dcam_u = d * 10.0
                fov = 54.0
                try:
                    fov = float(cam.get_camera_fov() or 54.0)
                    fpx = (H * 0.5) / math.tan(math.radians(fov) * 0.5)
                    h = 18.0 * fpx / max(dcam_u, 40.0)
                except Exception:
                    h = 60.0
                h = max(16.0, min(h, 520.0))
                top = bottom + h
                wbox = max(10.0, min(h * 0.55, 320.0))
                enemy_dbg.append((e.id, round(d, 1), round(dcam_u / 10.0, 1), round(fx), round(sy), round(h), round(wbox), round(fov)))
                left = fx - wbox / 2.0
                right = fx + wbox / 2.0
                if right < 0.0 or left > W or top < 0.0 or bottom > H:
                    if ESP['show_edge']:
                        exx, eyy = _esp_edge_clamp(fx, (top + bottom) / 2.0)
                        enemy_draws.append({'k': 'edge', 'x': exx, 'y': eyy, 'text': txt, 'd': d,
                                            'team': is_team, 'downed': downed, 'visible': visible})
                        counts['edge'] += 1
                    continue
                enemy_draws.append({'k': 'enemy', 'x': fx, 'bottom': bottom, 'top': top,
                                    'left': left, 'right': right, 'text': txt, 'd': d,
                                    'hp': hp, 'mhp': mhp, 'team': is_team, 'downed': downed,
                                    'visible': visible, 'sy': sy, 'ex': ex, 'ey': ey, 'ez': ez,
                                    'id': e.id})
                hx_ = None
                hy_ = None
                hz_ = None
                try:
                    hsm_ = e.get_base_model().get_socket_matrix('head')
                    ht_ = hsm_.translation
                    hx_ = float(ht_.x)
                    hy_ = float(ht_.y)
                    hz_ = float(ht_.z)
                except Exception:
                    hx_ = None
                cands.append({'id': e.id, 'ex': ex, 'ey': ey, 'ez': ez, 'd': d, 'hp': hp, 'mhp': mhp,
                              'team': is_team, 'downed': downed, 'visible': visible,
                              'fx': fx, 'sy': sy, 'bottom': bottom, 'top': top, 'left': left,
                              'right': right, 'proj': True,
                              'vx': st['p'][0][1], 'vy': st['p'][1][1], 'vz': st['p'][2][1],
                              'hx': hx_, 'hy': hy_, 'hz': hz_})
            elif t == 'SceneItemEntity':
                if not ESP['show_drop']:
                    continue
                ep = getattr(e, 'position', None)
                if ep is None:
                    continue
                ex, ey, ez = float(ep.x), float(ep.y), float(ep.z)
                d = math.sqrt((ex - px) ** 2 + (ey - py) ** 2 + (ez - pz) ** 2) / 10.0
                if d > ESP['max_drop_dist']:
                    continue
                iid = int(getattr(e, 'item_id', 0) or 0)
                if not _esp_is_big_drop(iid):
                    continue
                a = proj(ex, ey + 25.0, ez)
                if a is None:
                    continue
                fx, sy = a
                fy = H - sy
                if fx < -40.0 or fx > W + 40.0 or fy < -40.0 or fy > H + 40.0:
                    continue
                nm = _esp_item_name(iid) or (u'item%d' % iid)
                amt = int(getattr(e, 'amount', 1) or 1)
                is_dia = (iid == 12004)
                if amt > 1:
                    txt = u'%s x%d  %dm' % (nm, amt, int(d))
                else:
                    txt = u'%s  %dm' % (nm, int(d))
                drop_draws.append({'k': 'diamond' if is_dia else 'drop', 'x': fx, 'y': fy, 'text': txt, 'd': d,
                                   'r': _esp_item_rarity(iid)})
            elif t in ('Chest', 'Airdrop', 'Vehicle4W', 'DeadPlayerBoxEntity'):
                flag_ = {'Chest': 'show_chest', 'Airdrop': 'show_airdrop', 'Vehicle4W': 'show_vehicle',
                         'DeadPlayerBoxEntity': 'show_deadbox'}[t]
                if not ESP.get(flag_, False):
                    continue
                ep = getattr(e, 'position', None)
                if ep is None:
                    continue
                ex, ey, ez = float(ep.x), float(ep.y), float(ep.z)
                d = math.sqrt((ex - px) ** 2 + (ey - py) ** 2 + (ez - pz) ** 2) / 10.0
                if d > float(ESP.get('max_drop_dist', 1500.0)):
                    continue
                a = proj(ex, ey + 20.0, ez)
                if a is None:
                    continue
                fx, sy = a
                fy = H - sy
                if fx < -40.0 or fx > W + 40.0 or fy < -40.0 or fy > H + 40.0:
                    continue
                tag_ = {'Chest': u'CHEST', 'Airdrop': u'AIRDROP', 'Vehicle4W': u'VEHICLE', 'DeadPlayerBoxEntity': u'DEADBOX'}[t]
                drop_draws.append({'k': 'drop', 'x': fx, 'y': fy, 'text': u'%s  %dm' % (tag_, int(d)), 'd': d,
                                   'r': 5 if t == 'Airdrop' else 4})
        except Exception:
            _esp_err('item', traceback.format_exc())

    # prune Kalman states of entities that disappeared (kept 2 s for re-appearance)
    try:
        for _kid in list(ESP['kf'].keys()):
            if _kid not in seen_kf and (frame_t - ESP['kf'][_kid].get('t', 0.0)) > 2.0:
                del ESP['kf'][_kid]
        for _hk in list(ESP['_hp_prev'].keys()):
            if _hk not in seen_kf:
                del ESP['_hp_prev'][_hk]
    except Exception:
        pass

    drop_draws.sort(key=lambda o: o['d'])
    drop_draws = drop_draws[:ESP['max_drops']]
    for o in drop_draws:
        counts[o['k']] += 1
    draws = enemy_draws + drop_draws
    draws.sort(key=lambda o: -o['d'])

    # one-shot calibration log (first frame with an enemy / candidate)
    if not ESP.get('calibrated'):
        try:
            _esp_calibrate(me, cands, cam, cpos, cfwd, scn, frame_t)
        except Exception:
            pass

    # aimbot + triggerbot (work in both modes, independent of drawing)
    try:
        _esp_aimbot(me, cam, cpos, cfwd, cands, frame_t)
    except Exception:
        _esp_err('aim', traceback.format_exc())
    try:
        if ESP.get('aim_ads', False):
            want_ = bool(ESP.get('aim_active')) and bool(ESP.get('aimbot')) and not ESP.get('hide_overlay')
            if want_ and not ESP.get('ads_on'):
                if _esp_ads(me, True):
                    ESP['ads_on'] = True
            elif not want_ and ESP.get('ads_on'):
                _esp_ads(me, False)
                ESP['ads_on'] = False
    except Exception:
        pass
    try:
        _esp_rcs(me, cam)
    except Exception:
        _esp_err('rcs', traceback.format_exc())
    try:
        _esp_passives(me, cam)
    except Exception:
        _esp_err('feat', traceback.format_exc())
    _esp_tp_verify(me, frame_t)
    try:
        _esp_triggerbot(me, cands, frame_t)
    except Exception:
        _esp_err('trig', traceback.format_exc())

    if ESP.get('stream_proof'):
        try:
            _esp_emit_feed(draws, counts, xray_on, _ww, _wh)
        except Exception:
            _esp_err('feed', traceback.format_exc())
        dn.clear()
        for _lb in ESP['labels']:
            try:
                if _lb.isVisible():
                    _lb.setVisible(False)
            except Exception:
                pass
        if ESP['status'] is not None:
            try:
                ESP['status'].setVisible(False)
            except Exception:
                pass
        ESP['frames'] += 1
        now = time.time()
        if now - ESP['last_log'] >= 1.0:
            ESP['last_log'] = now
            _esp_log(u'feed frame=%d entities=%d drawn=%r xray=%d errors=%d feed_lines=%d' % (
                ESP['frames'], len(ents), counts, xray_on, ESP['errors'], ESP.get('feed_lines', 0)))
        return counts

    placed = []

    def _txt_w(t_):
        w_ = 0.0
        for ch in t_:
            w_ += 15.0 if ord(ch) > 127 else 8.5
        return w_ + 12.0

    def _padd(x, y, t_):
        hw = _txt_w(t_) / 2.0
        placed.append((x - hw, y - 10.0, x + hw, y + 10.0))

    def _pfree(x, y, t_):
        hw = _txt_w(t_) / 2.0
        r = (x - hw, y - 10.0, x + hw, y + 10.0)
        for q in placed:
            if not (r[2] < q[0] or r[0] > q[2] or r[3] < q[1] or r[1] > q[3]):
                return False
        return True

    # aimbot FOV circle
    if ESP.get('aimbot', False) and ESP.get('show_fov_circle', True):
        try:
            _dn_ring(dn, W * 0.5, H * 0.5, float(ESP.get('aim_fov_px', 120.0)), cols['fov'], 32)
        except Exception:
            pass

    nlab = 0
    for o in draws:
        kind = o['k']
        try:
            if kind == 'enemy':
                fx = o['x']
                bottom = o['bottom']
                top = o['top']
                left = o['left']
                right = o['right']
                team = o.get('team', False)
                vis = o.get('visible', True)
                if team:
                    col = cols['e_team']
                    tcol = cols['t_team']
                    skcol = cols['e_team']
                    lcol = cols['e_team']
                else:
                    col = cols['e_vis'] if vis else cols['e_hid']
                    tcol = cols['t_vis'] if vis else cols['t_hid']
                    skcol = cols['sk_vis'] if vis else cols['sk_hid']
                    lcol = cols['ln_vis'] if vis else cols['ln_hid']
                if ESP.get('show_line', False):
                    ox, oy = _esp_line_origin(ESP.get('line_origin', 'bottom'))
                    dn.drawLine(cc.Vec2(ox, oy), cc.Vec2(fx, bottom), lcol)
                far_marker = (top - bottom) < float(ESP.get('far_marker_h', 14.0))
                if far_marker:
                    cy = (top + bottom) / 2.0
                    try:
                        dn.drawSolidCircle(cc.Vec2(fx, cy), 5.0, 0.0, 10, col)
                    except Exception:
                        dn.drawSolidRect(cc.Vec2(fx - 4.0, cy - 4.0), cc.Vec2(fx + 4.0, cy + 4.0), col)
                    dn.drawLine(cc.Vec2(fx - 8.0, cy), cc.Vec2(fx + 8.0, cy), col)
                    dn.drawLine(cc.Vec2(fx, cy - 8.0), cc.Vec2(fx, cy + 8.0), col)
                    ly = top + 10.0
                else:
                    if ESP.get('show_box', True):
                        if ESP.get('box_fill', True):
                            dn.drawSolidRect(cc.Vec2(left, bottom), cc.Vec2(right, top), cols['fill'])
                        dn.drawRect(cc.Vec2(left, bottom), cc.Vec2(right, top), col)
                        clen = min(16.0, (right - left) * 0.35, (top - bottom) * 0.22)
                        dn.drawLine(cc.Vec2(left, bottom), cc.Vec2(left + clen, bottom), col)
                        dn.drawLine(cc.Vec2(left, bottom), cc.Vec2(left, bottom + clen), col)
                        dn.drawLine(cc.Vec2(right, bottom), cc.Vec2(right - clen, bottom), col)
                        dn.drawLine(cc.Vec2(right, bottom), cc.Vec2(right, bottom + clen), col)
                        dn.drawLine(cc.Vec2(left, top), cc.Vec2(left + clen, top), col)
                        dn.drawLine(cc.Vec2(left, top), cc.Vec2(left, top - clen), col)
                        dn.drawLine(cc.Vec2(right, top), cc.Vec2(right - clen, top), col)
                        dn.drawLine(cc.Vec2(right, top), cc.Vec2(right, top - clen), col)
                    if ESP.get('show_skeleton', True):
                        _dn_skeleton(dn, left, right, bottom, top, skcol)
                    ly = top + 12.0
                    hp = o.get('hp')
                    mhp = o.get('mhp')
                    if ESP.get('show_hp', True) and hp is not None and mhp:
                        try:
                            frac = max(0.0, min(1.0, float(hp) / float(mhp)))
                            bar_b = top + 4.0
                            bar_t = bar_b + 4.0
                            dn.drawSolidRect(cc.Vec2(left, bar_b), cc.Vec2(right, bar_t), cols['hp_bg'])
                            if frac > 0.0:
                                dn.drawSolidRect(cc.Vec2(left, bar_b), cc.Vec2(left + (right - left) * frac, bar_t),
                                                 cols['hp_hi'] if frac > 0.5 else cols['hp_lo'])
                            ly = bar_t + 11.0
                        except Exception:
                            pass
                if ly > H - 140.0:
                    ly = bottom - 12.0
                    if ly < 14.0:
                        ly = 14.0
                for _try in range(4):
                    if _pfree(fx, ly, o['text']):
                        break
                    ly += 22.0
                    if ly > H - 140.0:
                        ly = max(14.0, bottom - 34.0)
                        break
                lb = _esp_get_label(layer, nlab)
                nlab += 1
                _lbl_color(lb, tcol)
                lb.setString(o['text'])
                lb.setPosition(cc.Vec2(fx, ly))
                lb.setVisible(True)
                _padd(fx, ly, o['text'])
            elif kind == 'edge':
                exx = o['x']
                eyy = o['y']
                team = o.get('team', False)
                vis = o.get('visible', True)
                if team:
                    col = cols['e_team']
                    tcol = cols['t_team']
                else:
                    col = cols['e_vis'] if vis else cols['e_hid']
                    tcol = cols['t_vis'] if vis else cols['t_hid']
                try:
                    dn.drawSolidCircle(cc.Vec2(exx, eyy), 8.0, 0.0, 12, col)
                except Exception:
                    dn.drawSolidRect(cc.Vec2(exx - 6.0, eyy - 6.0), cc.Vec2(exx + 6.0, eyy + 6.0), col)
                dn.drawLine(cc.Vec2(exx - 11.0, eyy), cc.Vec2(exx + 11.0, eyy), col)
                dn.drawLine(cc.Vec2(exx, eyy - 11.0), cc.Vec2(exx, eyy + 11.0), col)
                lb = _esp_get_label(layer, nlab)
                nlab += 1
                _lbl_color(lb, tcol)
                lb.setString(o['text'])
                tx = max(110.0, min(W - 110.0, exx))
                ty = eyy + (18.0 if eyy < H - 80.0 else -20.0)
                step = 20.0 if ty < H - 100.0 else -20.0
                for _try in range(4):
                    if 14.0 <= ty <= H - 14.0 and _pfree(tx, ty, o['text']):
                        break
                    ty += step
                    if ty > H - 14.0 or ty < 14.0:
                        ty = max(14.0, min(H - 14.0, ty - step))
                        break
                lb.setPosition(cc.Vec2(tx, ty))
                lb.setVisible(True)
                _padd(tx, ty, o['text'])
            else:
                fx = o['x']
                fy = o['y']
                rr = o.get('r', 2)
                col = cols['diamond'] if kind == 'diamond' else cols.get('r4_%d' % rr, cols['drop'])
                tcol = cols['t_diamond'] if kind == 'diamond' else cols.get('tr_%d' % rr, cols['t_drop'])
                try:
                    dn.drawSolidCircle(cc.Vec2(fx, fy), 5.0, 0.0, 10, col)
                except Exception:
                    dn.drawSolidRect(cc.Vec2(fx - 4.0, fy - 4.0), cc.Vec2(fx + 4.0, fy + 4.0), col)
                dn.drawLine(cc.Vec2(fx - 7.0, fy), cc.Vec2(fx + 7.0, fy), col)
                dn.drawLine(cc.Vec2(fx, fy - 7.0), cc.Vec2(fx, fy + 7.0), col)
                ly = fy + 16.0
                if ly < 14.0:
                    ly = 14.0
                if ly > H - 10.0:
                    ly = H - 10.0
                if not _pfree(fx, ly, o['text']):
                    continue
                _padd(fx, ly, o['text'])
                lb = _esp_get_label(layer, nlab)
                nlab += 1
                _lbl_color(lb, tcol)
                lb.setString(o['text'])
                lb.setPosition(cc.Vec2(fx, ly))
                lb.setVisible(True)
        except Exception:
            _esp_err('draw', traceback.format_exc())
    for j in range(nlab, len(ESP['labels'])):
        try:
            lb = ESP['labels'][j]
            if lb.isVisible():
                lb.setVisible(False)
        except Exception:
            pass

    # radar (drawn on top of the boxes)
    if ESP.get('radar', True):
        try:
            _dn_radar(dn, px, py, pz, cfwd, cam, radar_pts, cols)
        except Exception:
            _esp_err('radar', traceback.format_exc())

    # status line
    st = ESP['status']
    if st is None:
        st = ccui.Text.create('', 'res/font/w7.ttc', 16)
        st.setAnchorPoint(cc.Vec2(0.0, 0.5))
        layer.addChild(st, 10001)
        ESP['status'] = st
    if ESP.get('show_status', True):
        try:
            _lbl_color(st, cols['t_status'])
            st.setString(u'ESP  E:%d  V:%d  T:%d  X:%d  AIM:%s%s' % (
                counts['enemy'] - counts['team'], counts['vis'], counts['team'], xray_on,
                (u'ON' if ESP.get('aimbot') else u'off'), (u'  TRIG' if ESP.get('triggerbot') else u'')))
            st.setPosition(cc.Vec2(340.0, H - 16.0))
            st.setVisible(True)
        except Exception:
            _esp_err('status', traceback.format_exc())
    else:
        try:
            st.setVisible(False)
        except Exception:
            pass
    # in-game menu (v24) - drawn on top of everything
    if ESP.get('menu_open', False):
        try:
            _esp_menu(layer, dn, cols)
        except Exception:
            _esp_err('menu', traceback.format_exc())
    else:
        for _lb in ESP.get('menu_labels', []):
            try:
                if _lb.isVisible():
                    _lb.setVisible(False)
            except Exception:
                pass
    ESP['frames'] += 1
    now = time.time()
    if now - ESP['last_log'] >= 1.0:
        ESP['last_log'] = now
        _esp_log(u'frame=%d entities=%d drawn=%r xray=%d errors=%d aim=%s%s dbg=%r' % (
            ESP['frames'], len(ents), counts, xray_on, ESP['errors'],
            (u'ON' if ESP.get('aimbot') else u'off'), (u' TRIG' if ESP.get('triggerbot') else u''),
            enemy_dbg[:6]))
    return counts


def _esp_schedule():
    try:
        game3d.delay_exec(16, _esp_tick, (), False)
    except Exception:
        try:
            g.callback(0.016, _esp_tick)
        except Exception:
            _esp_err('schedule', traceback.format_exc())


def _esp_tick():
    if ESP['stop']:
        return
    try:
        _esp_frame()
    except Exception:
        _esp_err('tick', traceback.format_exc())
    if not ESP['stop']:
        _esp_schedule()


_esp_log(u'=== ESP v24 "Troy+" Android port injected ===')
try:
    if os.path.isfile(SETTINGS_PATH):
        _esp_load_settings()          # restore saved settings across re-injects
except Exception:
    pass
try:
    ESP['_cfg_mtime'] = os.path.getmtime(SETTINGS_PATH) if os.path.isfile(SETTINGS_PATH) else None
except Exception:
    pass
try:
    _d0 = json.load(open(SETTINGS_PATH))
    ESP['_tp_seen'] = _d0.get('teleport_go')      # arm the trigger without firing it at boot
    ESP['_spot_seen'] = str(_d0.get('spot_save') or '')
except Exception:
    pass
_esp_schedule()
print 'TROY Android scheduled'
