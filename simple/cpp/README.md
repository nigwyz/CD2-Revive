# simple / cpp - stable C++ edition

The same C++ overlay engine as [`../../complex/cpp`](../../complex/cpp), built with
`TROY_SIMPLE_EDITION=ON`: ESP, radar, FOV circle, aim status and status bar stay; the interactive
in-game menu is compiled out (no `J` menu, no menu navigation).

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The resulting `build/bin` contains the same binaries (`troy-loader.exe`, `troy_overlay.dll`,
`troy_tests.exe`, `troy-selftest.exe`). Configuration still comes from `settings.json`
(see [`../../complex/cpp/settings.example.json`](../../complex/cpp/settings.example.json)).
