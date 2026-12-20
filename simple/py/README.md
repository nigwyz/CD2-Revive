# simple / py - stable Python edition (v23)

Single-file in-game cheat for CDRevive S18: `esp_stable.py` (~80 KB, Python 2.7).

## Features
- ESP: box + corner accents, box fill, skeleton, distance/name/platform/HP label, HP bar,
  team colours, edge markers, far markers, visibility colours (red = visible, violet = behind cover),
  x-ray outline, optional world drops.
- Aimbot: single lock, visible-only option, FOV circle, hold/toggle on the back side mouse button,
  smoothing with snap + fast recovery, deadzone, reaction delay, prediction (auto lead from weapon data),
  weapon-aware bone selection (`aim_bone=auto` + `aim_bone_map`).
- Triggerbot: pulse firing through the game's own fire path, visible-only, configurable delay/hold/gap.
- Radar: circular UAV with view cone, facing ticks, height chevrons, north lock.
- JSON settings: autoload from `esp-settings.json`, F11 save / F12 load, END panic hide.

## Install
1. Enable the dev console once: `"dev_console": true` in `Documents\cdrevive\config.json`.
2. Start the game, then send the file to the console:

```powershell
.\tools\inject.ps1 -File .\esp_stable.py
```

3. In game: hold the back side mouse button to aim, `END` hides the overlay, `F11`/`F12` save/load.

`settings.example.json` holds the full 110-key settings table with the recommended values.
