# complex / py - TROY+ Python edition (v24)

Single-file in-game cheat for CDRevive S18: `esp_v24.py` (~104 KB, Python 2.7).

Everything in the stable edition plus:

## v24 additions
- **In-game menu** (keyboard driven, drawn in-game): `J` open/close, `Q`/`E` or `1`-`4` tabs
  (AIMBOT / VISUALS / RADAR / MISC), `UP/DOWN` row, `LEFT/RIGHT` or `SPACE` change, `BACKSPACE` reset,
  `F11` save, `F12` load, `END` panic. Every change applies live and autosaves.
- **Extra client-side features** (menu toggles, default off): no recoil, no spread, rapid fire,
  no reload, speed multiplier, big jump, free fly, teleport forward.
- **World-item ESP**: chests, airdrops, vehicles, dead boxes.
- **Enemy held weapon** in the label (gun name from the weapon table).
- **Hit feed**: `HIT e<id> -N hp=…` lines for every HP drop.

## Install
```powershell
.\tools\inject.ps1 -File .\esp_v24.py
```
`settings.example.json` holds the full settings table (autoloaded on inject as `esp-settings.json`).
