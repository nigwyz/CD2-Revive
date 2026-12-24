# -*- coding: utf-8 -*-
"""Fake CDRevive game modules so the agent can be exercised under plain Python 3 (no client.exe).

Mirrors the object graph the agent reads in-game:
  g.player / g.world.active_camera / EntityManager._entities / ca.info_gun.gData / game3d / math3d
"""
from __future__ import absolute_import

import math
import sys
import types
import json

W = 1334.0
H = 750.0


class Vec3(object):
    def __init__(self, x=0.0, y=0.0, z=0.0):
        self.x = float(x)
        self.y = float(y)
        self.z = float(z)

    def __repr__(self):
        return 'Vec3(%.2f, %.2f, %.2f)' % (self.x, self.y, self.z)


class SocketMatrix(object):
    def __init__(self, pos):
        self.translation = pos


class BaseModel(object):
    def __init__(self, owner):
        self.owner = owner

    def get_socket_matrix(self, name):
        p = self.owner.position
        off = {'head': 17.7, 'neck': 15.0, 'chest': 12.0}.get(name, 0.0)
        if name == 'head':
            return SocketMatrix(Vec3(p.x, p.y + off, p.z))
        raise KeyError(name)


class FakeGun(object):
    def __init__(self, gt=4, iid=1423, capacity=30):
        self.gt = gt
        self.iid = iid
        self.capacity = capacity

    def get_gun_type(self):
        return self.gt

    def get_item_id(self):
        return self.iid

    def get_capacity(self):
        return self.capacity

    def get_scattering_angle(self):
        return 3.0


class FireOperator(object):
    def __init__(self, owner):
        self.owner = owner
        self.next_fire_valid_time = 1.0


class WeaponComponent(object):
    def __init__(self, owner):
        self.owner = owner
        self.is_firing = False
        self.down_calls = 0
        self.up_calls = 0
        self._fire_operator = FireOperator(owner)

    def on_fire_btn_down(self):
        self.is_firing = True
        self.down_calls += 1

    def on_fire_btn_up(self):
        self.is_firing = False
        self.up_calls += 1

    def zoom(self):
        self.zoomed = True

    def unzoom(self):
        self.zoomed = False


class FakeAvatar(object):
    def __init__(self, eid, x, z, hp=100, camp_id=2, name='Avatar', y=0.0):
        self.id = eid
        self.position = Vec3(x, y, z)
        self.hp = hp
        self.max_hp = 100
        self.camp_id = camp_id
        self._name = name
        self._weapon = FakeGun()
        self._model = BaseModel(self)
        self._dying = False
        self._alive = True
        if self._is_player():
            self.Weapon = WeaponComponent(self)
            self.jump_speed = 95.0

    def _is_player(self):
        return self._name == 'PlayerAvatar'

    def __class_getitem__(cls, item):
        return cls

    def is_alive(self):
        return self._alive

    def is_dying(self):
        return self._dying

    def forward(self):
        return Vec3(0.0, 0.0, 1.0)

    def get_weapon(self):
        return self._weapon

    def get_base_model(self):
        return self._model


class PlayerAvatar(FakeAvatar):
    def __init__(self, eid, x, z, hp=100, camp_id=1):
        FakeAvatar.__init__(self, eid, x, z, hp, camp_id, name='PlayerAvatar')

    def set_speed_factor(self, f):
        self.speed_factor = f


class Avatar(FakeAvatar):
    """Enemy/teammate avatar: class name must be exactly 'Avatar' (the agent classifies by type name)."""
    pass


class Chest(FakeAvatar):
    def __init__(self, eid, x, z):
        FakeAvatar.__init__(self, eid, x, z, hp=0, camp_id=0, name='Chest')

    def is_alive(self):
        return True


class FakeCameraInner(object):
    def __init__(self, cam):
        self.cam = cam

    def world_to_screen(self, v):
        return self.cam.world_to_screen(v)


class FakeCamera(object):
    """Pinhole camera at pos looking along +z (fwd=(0,0,1), right=(1,0,0), up=(0,1,0))."""

    def __init__(self, fov=54.0):
        self.pos = Vec3(0.0, 16.0, 0.0)
        self.yaw = 0.0      # engine ang_y: forward azimuth = 90 - ang_y; 0 -> azimuth 90 -> +z
        self.pitch = 0.0
        self.fov = fov
        self.camera = FakeCameraInner(self)

    def _basis(self):
        az = math.radians(90.0 - self.yaw)
        el = math.radians(-self.pitch)
        fx = math.cos(el) * math.cos(az)
        fy = math.sin(el)
        fz = math.cos(el) * math.sin(az)
        return (fx, fy, fz)

    def get_camera_pos(self):
        return self.pos

    def get_forward(self):
        f = self._basis()
        return Vec3(*f)

    def get_right(self):
        az = math.radians(90.0 - self.yaw)
        return Vec3(math.cos(az + math.pi / 2.0), 0.0, math.sin(az + math.pi / 2.0))

    def get_cam_angles(self):
        return {'y': self.yaw, 'z': self.pitch}

    def get_camera_fov(self):
        return self.fov

    def turn_around_avatar_by_y(self, d, flag=True):
        self.yaw += float(d)

    def turn_around_avatar_by_z(self, d):
        self.pitch += float(d)

    def set_yaw_pitch_roll_angle(self, y, z, r):
        self.yaw = float(y)
        self.pitch = float(z)

    def world_to_screen(self, v):
        fx, fy, fz = self._basis()
        # right = normalize(cross(up, fwd)) for y-up
        rx = fz
        rz = -fx
        rl = math.sqrt(rx * rx + rz * rz) or 1.0
        rx /= rl
        rz /= rl
        # up = cross(fwd, right)
        ux = fy * rz - fz * 0.0
        uy = fz * rx - fx * rz
        uz = fx * 0.0 - fy * rx
        dx = v.x - self.pos.x
        dy = v.y - self.pos.y
        dz = v.z - self.pos.z
        depth = dx * fx + dy * fy + dz * fz
        if depth <= 1.0:
            return None
        xr = dx * rx + dy * 0.0 + dz * rz
        yr = dx * ux + dy * uy + dz * uz
        f = (H * 0.5) / math.tan(math.radians(self.fov) * 0.5)
        sx = W * 0.5 + (xr / depth) * f
        # the real engine's world_to_screen returns UI coordinates measured from the TOP (y grows downward)
        sy = H * 0.5 - (yr / depth) * f
        return (sx, sy, depth)


class FakeScene(object):
    def __init__(self):
        self.scene_col = None   # no physics -> visibility defaults to True


class FakeWorld(object):
    def __init__(self):
        self.active_camera = FakeCamera()


class FakeG(object):
    def __init__(self):
        self.player = PlayerAvatar(1, 0.0, 0.0)
        self.world = FakeWorld()
        self.cur_game_state = 1
        self.current_scene = FakeScene()
        self.camp_mgr = None
        self.team_mgr = None
        self.cur_camp_id = 1
        self.battle_state_machine = types.SimpleNamespace(cur_state=1)


def make_env():
    """Builds the fake modules and returns (g, entities dict, info_gun module)."""
    g = FakeG()
    me = g.player
    ents = {
        me.id: me,
        9001: Avatar(9001, 0.0, 600.0, hp=80),          # enemy dead ahead, 60 m
        9002: Avatar(9002, 260.0, 900.0, hp=100),       # enemy off to the right, ~94 m
        9003: Avatar(9003, -180.0, 700.0, hp=100, camp_id=1),  # teammate
        9500: Chest(9500, 120.0, 400.0),
    }
    em = types.ModuleType('common.EntityManager')
    em.EntityManager = types.SimpleNamespace(_entities=ents)
    common = types.ModuleType('common')
    common.EntityManager = em

    info_gun = types.ModuleType('ca.info_gun')
    info_gun.gData = {
        1423: {'id': 1423, 'gun_name': 'vhs', 'name': 'VHS', 'gun_type': 4, 'instant_hit': 1,
               'bullet_speed': 0, 'capacity': 30, 'max_damage': 20},
        1421: {'id': 1421, 'gun_name': 'awp', 'name': 'AWP', 'gun_type': 4, 'instant_hit': 0,
               'bullet_speed': 2000, 'capacity': 5, 'max_damage': 90},
        1211: {'id': 1211, 'gun_name': 'shotgun', 'name': 'Shotgun', 'gun_type': 2, 'instant_hit': 1,
               'bullet_speed': 0, 'capacity': 8, 'max_damage': 10},
    }
    ca = types.ModuleType('ca')
    ca.info_gun = info_gun

    math3d = types.ModuleType('math3d')
    math3d.vector = lambda x, y, z: Vec3(x, y, z)

    game3d = types.ModuleType('game3d')
    game3d.get_window_size = lambda: (W, H, 32, 1, 0)
    game3d._scheduled = []
    game3d.delay_exec = lambda ms, fn, args=(), repeat=False: game3d._scheduled.append(fn)
    game3d.is_key_down = lambda vk: False

    cconst = types.ModuleType('cconst')
    cc = types.ModuleType('cc')

    sys.modules['g'] = g
    sys.modules['game3d'] = game3d
    sys.modules['math3d'] = math3d
    sys.modules['cconst'] = cconst
    sys.modules['cc'] = cc
    sys.modules['common'] = common
    sys.modules['common.EntityManager'] = em
    sys.modules['ca'] = ca
    sys.modules['ca.info_gun'] = info_gun
    return g, ents, info_gun


def reset_env():
    g, ents, info_gun = make_env()
    g.player.position = Vec3(0.0, 0.0, 0.0)
    g.world.active_camera = FakeCamera()
    return g
