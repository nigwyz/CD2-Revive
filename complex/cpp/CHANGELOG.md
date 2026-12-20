# Changelog

## 1.0.0

- C++ overlay (`troy_overlay.dll`): D3D9 EndScene hook (DXVK compatible), ImGui renderer,
  keyboard-driven 4-tab menu (J), ESP, radar, FOV circle, aim status, status bar.
- `troy-loader.exe`: enables the dev console, launches `client.exe`, uploads the Python agent
  module-by-module over the dev console, injects the overlay DLL, supports `--attach` / `--dump`.
- Python 2.7 agent (`agent/`): entity/camera/weapon readers, Kalman velocity, visibility ray,
  aimbot (auto-bone map, prediction/lead, smoothing, snap/fast recovery), triggerbot,
  v24 extras (no recoil, no spread, rapid fire, no reload, speed, big jump, fly, teleport),
  snapshot bridge on `127.0.0.1:47778`, dumper package (weapons/entities/sockets/camera).
- Dumper subsystem in C++ (`src/dumper/`) + Python (`agent/troy/dumper/`), dump orchestration,
  runtime schema registry, JSON table output.
- Tests: `troy_tests` (C++ unit tests), `agent/tests/test_agent.py` (mock game, 41 checks),
  `troy-selftest.exe` (full overlay run against a real D3D9 window + synthetic agent).
