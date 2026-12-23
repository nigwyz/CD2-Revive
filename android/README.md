# TROY for Android (CDRevive S18 2.0.5761) — PC-port hack

Port of the PC TROY cheat (`complex/py/esp_v24.py`) to the Android client
(`com.cubex.cdrevive`, BlueStacks). Same engine Python 2.7 + game modules as the PC build
(`g`, `cc`, `ggui`/`cocosui.ccui`, `math3d`, `game3d`, `common.EntityManager`, `ca`).
The APK is NOT modified; everything is injected through the game's own external-storage
script directory.

## How the injection works

The Android client's working directory is world-writable external storage:

```
/storage/emulated/0/Android/data/com.cubex.cdrevive/files/titan/titanDTS.cdrevive_cubex/
  Documents/cdrevive/
    boot.py                  <- pre_init hijack (read from external dir at every start)
    autorun/                 <- scripts run by boot.py; only names in boot.py's _CD_ALLOWED tuple
      05_cdrevive_options.py ... 34_cdrevive_xmas_music.py
      90_troy.py             <- OUR loader (allow-listed by a 1-line patch of boot.py)
    troy/esp_android.py      <- OUR agent (adapted esp_v24.py)
    troy-settings.json       <- live control file (hot-reloaded every 0.5 s, no hotkeys needed)
    troy.log                 <- agent log
```

1. `deploy.ps1` backs up `boot.py`, adds `'90_troy.py'` to `_CD_ALLOWED`, pushes the loader,
   the agent and the settings file via `adb push`.
2. On game start `boot.py` runs `90_troy.py` at pre_init; the loader waits for `game_ext`
   (engine ready), registers a one-shot main-thread logic tick, compiles `troy/esp_android.py`
   with `cdrevive.compile` (parser.suite -> compile, the release client has no builtin
   compile/exec of strings) and runs it in its own namespace.
3. The agent schedules `_esp_tick` with `game3d.delay_exec(16, ..., False)` (fallback
   `g.callback(0.016, ...)`), gets `cc.Director.getInstance().getVisibleSize()` each frame
   (design space 1334x750 on BlueStacks, window 800x450), and draws on the combat HUD root:
   `ui.ui_mgr.getUIInstance('uiview.combatmainview.CCombatMain').getInst()` (the same parent
   the client's mobile boxfight HUD uses).
4. Labels are `cocosui.ccui.Text.create('', 'res/font/w7.ttc', 16)`; colour via
   `setTextColor(Color4B)` (fallback `setColor(Color3B)`).

## Android adaptations vs PC esp_v24.py

| PC | Android |
|---|---|
| `import cc, ccui, ...` | `import cc, math3d, game3d` + `from cocosui import ccui` |
| Windows paths in cap\ | `CDR_DIR = cdrevive.DIR`; `troy.log`, `troy-settings.json` |
| `W=1334, H=750` constants | refreshed from `getVisibleSize()` every frame (loading screen is 1334x562) |
| layer `sc.getChildByName('GameUIPanel5')` | `ui_mgr.getUIInstance('uiview.combatmainview.CCombatMain').getInst()` |
| `ccui.Text.create(); setFontSize()` | `ccui.Text.create('', 'res/font/w7.ttc', 16)` |
| `lb.setColor(Color3B)` | `_lbl_color()` -> `setTextColor(Color4B)` |
| hotkeys via `game3d.is_key_down(vk)` | not available on Android (`AttributeError`) -> `keys_ok=False`, features driven by `troy-settings.json` hot-reload |
| triggerbot/aimbot same code | same (`aim_use_key: false` = always-on aim while `aimbot: true`) |

## Files

- `esp_android.py` — agent (from `complex/py/esp_v24.py`; diff via `fc.exe` against the PC file)
- `90_troy.py` — boot loader (allow-listed in `boot.py`)
- `troy-settings.json` — default settings pushed on first deploy
- `deploy.ps1` / `restore.ps1` — run with `powershell -ExecutionPolicy Bypass -File ...`
- `backup/boot.py.orig` — factory boot.py pulled from the device

## Control (no hotkeys on Android)

Edit `troy-settings.json` (locally or on device) — the agent reloads it when mtime changes
(`settings auto-reloaded (external edit)` in `troy.log`). Keys in the JSON are the same names
as PC `esp-settings.json` (see `_esp_defaults()` in `esp_android.py`): `show_enemy`, `show_box`,
`show_skeleton`, `xray_outline`, `radar`, `radar_x/y/size/range_m`, `aimbot`, `aim_use_key`,
`aim_fov_px`, `aim_dist`, `aim_smooth`, `triggerbot`, `trigger_visible_only`, etc.

Push settings only:

```powershell
powershell -ExecutionPolicy Bypass -File CD2-Revive\android\deploy.ps1 -SettingsOnly
```

## Test log

- `cap/android-hack/apk/base.apk` — APK pulled 2026-12-23 01:24 (124,273,582 B, SHA-256 43A33217...E1823)
- `cap/android-hack/device-snapshot/cdrevive/` — pristine device `Documents/cdrevive` snapshot
- `cap/android-hack/session1/` — first live run (during a real match): ESP/xray/radar drew,
  `errors=1` (`game3d.is_key_down` missing), `W/H` sampled as 1334x562 (loading screen) -> labels shifted
- `cap/android-hack/session2/` — after fixes: `W=1334 H=750`, `errors=0`, settings hot-reload OK;
  captured on match-end + lobby screens (no enemies -> overlay hidden outside combat)

### Anti-cheat observations (2026-12-23, Android build 48)

- `30_android_guard.py` is disabled in this build (`publish({'outcome':'disabled'})`, early `return`;
  `android_guard_status.json` = `presence_only/disabled`).
- `20_cdrevive_anticheat.py` runs: 60 s loop computing `_code_findings` (WATCH functions'
  `co_filename` + `sys.meta_path` hooks), `_file_hashes` (boot.py, autorun/*, all .py/.nxs/.pyd/.dll
  under `cdrevive/` depth 3 + `Documents/script`), `_weapon_findings`, `_script_findings`
  (`cdrevive.foreign_scripts` from boot.py + `abyss*` names). Reports go out on the authenticated
  game channel `C_GAME_UPLOAD_ANTI_CHEAT_INFO` (types 9001-9007).
- With the hack loaded the log shows: `anti-cheat native: submitted Android file inventory
  (11 files, build 48); server acceptance unverified` (9 files before deploy -> 11 now:
  `autorun/90_troy.py`, `troy/esp_android.py` + modified `boot.py`). No `anti-cheat: code findings`
  / `foreign scripts` / weapon timing lines were logged (agent is not in the WATCH list and the
  allowlist prevents `foreign_scripts`).
- `anti-cheat clock: ready (android-render-systemclock-v2)` on the second boot (unavailable on first).
- Whether the server flags the changed file hashes is not visible client-side (acceptance unverified).

## Next tests

1. Enter a match -> verify ESP box/HP/skeleton alignment after the W/H fix (screenshot).
2. `aimbot: true, aim_use_key: false` -> watch `troy.log` `aim tick:` lines + camera behaviour.
3. `triggerbot: true` -> `_esp_fire` via `me.Weapon.on_fire_btn_down/up`.
4. Detection matrix: check `cdrevive.log` for TYPE_FILES / TYPE_CODE / TYPE_SCRIPT / TYPE_WEAPON.
