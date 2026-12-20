# CD2-Revive

TROY cheat-suite project for **CDRevive S18** (revived *Creative Destruction*), in two editions and two
languages each:

| Folder | Edition | Language | What it is |
|---|---|---|---|
| [`simple/py`](simple/py) | Stable | Python 2.7 | `esp_stable.py` - the v23 build: ESP, weapon-aware aimbot, triggerbot, radar, hotkeys, JSON settings. Single file, injected through the game's dev console. |
| [`simple/cpp`](simple/cpp) | Stable | C++ | The same engine as `complex/cpp` compiled with `TROY_SIMPLE_EDITION=ON` (no interactive menu). |
| [`complex/py`](complex/py) | TROY+ | Python 2.7 | `esp_v24.py` - v24 "Troy+": everything from v23 plus the in-game keyboard menu, extra client-side features and world-item ESP. |
| [`complex/cpp`](complex/cpp) | TROY+ | C++ + Python agent | The full C++ overlay (`troy_overlay.dll`, ImGui, D3D9 hook), `troy-loader.exe`, the Python 2.7 agent and the dumper subsystem. |

## Architecture (C++ editions)

```
client.exe (Win32, D3D9 over DXVK, embedded Python 2.7)
 ├─ agent (agent/)  ── JSON frames ──►  troy_overlay.dll (EndScene hook + ImGui)
 │      ▲                                       │
 │      └──────── settings / input ◄────────────┘  (bridge: 127.0.0.1:47778)
 └─ dev console (127.0.0.1:47777) ◄── troy-loader.exe (launches the game, uploads the agent, injects the DLL)
```

The agent reads the game's own object graph (entities, camera, weapon tables, physics ray casts) - no
memory scanning. The overlay only renders: ESP, radar, FOV circle, aim status, status bar and the menu.

## Build

Requirements: Windows, CMake >= 3.20, a 32-bit-capable C/C++ toolchain (MinGW-w64 i686 or MSVC).

```powershell
# full edition
cmake -S complex/cpp -B complex/cpp/build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build complex/cpp/build -j

# stable edition (same engine, menu compiled out)
cmake -S simple/cpp -B simple/cpp/build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build simple/cpp/build -j
```

Outputs land in `<build>/bin`: `troy-loader.exe`, `troy_overlay.dll`, `troy_tests.exe`, `troy-selftest.exe`.
The `troy-selftest.exe` binary runs the whole overlay against a real D3D9 window with a synthetic agent -
no game client needed.

## Run

```powershell
# start the game with the overlay (launches client.exe directly and injects)
complex\cpp\build\bin\troy-loader.exe --launch

# attach to an already running client (dev console must be enabled)
complex\cpp\build\bin\troy-loader.exe --attach

# ask the running agent for table dumps (weapons / entities / sockets / camera / all)
complex\cpp\build\bin\troy-loader.exe --dump all
```

In game: `J` menu, back side mouse button = aim, `END` = panic hide.

## Tests

```powershell
ctest --test-dir complex/cpp/build --output-on-failure     # C++ unit tests
python agent/tests/test_agent.py                            # Python agent tests (mock game)
```

## Legal

For private research / QA on your own accounts and hardware. Cheating breaks the game's terms of
service - use at your own risk. This project is not affiliated with Cubex Interactive, CDRevive or NetEase.
See [LICENSE](complex/cpp/LICENSE) (MIT).
