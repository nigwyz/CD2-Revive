# -*- coding: utf-8 -*-
"""TROY+ in-game agent.

Runs inside the CDRevive client (embedded Python 2.7) and is uploaded by troy-loader over the
dev console. It reads the game object graph (entities, camera, weapon tables), runs the aimbot /
triggerbot / extras, and streams normalized frame snapshots to the C++ overlay over localhost TCP.
"""

__version__ = '1.0.0'
