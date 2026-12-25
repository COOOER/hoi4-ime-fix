<p align="right">
<a href="README.md">简体中文</a> | <strong>English</strong> | <a href="README.ja.md">日本語</a> | <a href="README.ko.md">한국어</a>
</p>

# HOI4 IME Fix

An input method editor (IME) candidate-window fix for *Hearts of Iron IV* (HOI4).

Author: **COOOER (Haizaoyi)**

When playing the vanilla game with Chinese input, text can be typed but the candidate window never appears — you have to type blind. This plugin is loaded automatically by the `version.dll` proxy loader and sets `SDL_IME_SHOW_UI=1` inside the `hoi4.exe` process, so the SDL2 built into the game displays the system IME candidate window. It also hooks every IME coordinate passed to `ImmSetCompositionWindow` / `ImmSetCandidateWindow` (including the `CFS_FORCE_POSITION (1,1)` call made while loading) and refreshes the composition/candidate position from a 40 ms window timer on the game UI thread, so the candidate window follows the mouse cursor inside in-game text fields as well. It writes a Chinese self-check log, and supports the Plugin Status tool (`hoi4_plugin_doctor`) so the real in-process status can be verified.

## What it actually fixes

- Completely fixes the missing IME candidate window;
- The candidate window follows the mouse cursor in both the main menu and in-game text fields (no longer stuck at the top-left `0,0`);
- Works in fullscreen, borderless windowed, and windowed modes;
- Microsoft IME (Pinyin) and third-party IMEs work (both Microsoft IME and Sogou were tested to follow the mouse);
- The IME window stays visible when switching input methods;
- Writes a self-check log after startup, recording whether the plugin loaded and whether the environment variable took effect;
- Shows as `OK` when used with `hoi4_plugin_doctor.dll` (Plugin Status);
- Writes `ime_position=OK candidate=1 composition=1` to the log when the mouse-positioning hook is active.

## Notes

- IME ads and popups from other software may also be displayed (they come from the system IME, not the game).

## Known issues

- `hoi4.exe` must not use Windows fullscreen optimization; otherwise the game cannot read `version.dll` from its install directory.
- Even outside text input fields, pressing IME keys will pop up the IME window.
- Candidate positioning hooks every `ImmSetCandidateWindow` / `ImmSetCompositionWindow` call and refreshes the IME position from a 40 ms window timer on the game UI thread; a few pure TSF or self-drawn IMEs may still ignore the system candidate position.

## How it works

*Hearts of Iron IV* uses statically linked SDL2. The executable contains the `SDL_IME_SHOW_UI` hint, which is disabled by default. When disabled, SDL2 only sends composed/committed text to the game and does not show the system IME UI — hence "you can type blind but cannot see the candidate window".

The project's `hoi4_ime_ui.dll` calls the following during `DllMain` at the `DLL_PROCESS_ATTACH` stage:

```c
SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1");
```

`version.dll` automatically loads `<game directory>\plugins\*.dll` very early during game startup, before SDL reads the hint. Therefore this setting only affects the current `hoi4.exe` process; it does not modify the registry and does not affect other programs.

The plugin also caches the game window handle, wraps `ImmSetCompositionWindow` / `ImmSetCandidateWindow` regardless of the coordinates passed by the game, and attaches a 40 ms `SetTimer` timer to the game window so the IME anchor keeps following the mouse.

See [docs/TECHNICAL.md](docs/TECHNICAL.md) for details.

## Configuration

On first launch the plugin creates `plugins\hoi4_ime_ui\config.ini` (UTF-8 with BOM):

```ini
[ime]
; Candidate window follows mouse: yes = enable, no = disable (default yes)
follow_mouse=yes
```

- `yes`: enable mouse-following candidate positioning (default);
- `no`: disable mouse-following positioning while keeping the candidate window shown by `SDL_IME_SHOW_UI=1`;
- Restart the game after editing. A missing file, read failure, or missing key falls back to `yes`.

## Performance impact

- The watcher thread checks the foreground window every 150 ms (~6–7 times/s); once the game window is found, it attaches a 40 ms `WM_TIMER` on the game UI thread (~25 times/s).
- Each tick only performs lightweight system calls such as `GetCursorPos`, `GetClientRect`, `ScreenToClient`, `ImmGetContext/ImmReleaseContext` and a coordinate comparison; `ImmSetCompositionWindow` / `ImmSetCandidateWindow` are called only when the mouse moves more than 3 px.
- No rendering, GPU usage, file I/O, network access or dynamic memory allocation; `WM_TIMER` is a low-priority message, so it is only delayed when the UI thread is busy and never piles up.
- At a few to tens of microseconds per tick, ~25 ticks/s amount to less than 0.1% of one CPU core, so the impact on frame rate and game performance is negligible. If mouse-following is not needed, set `follow_mouse=no` in `plugins\hoi4_ime_ui\config.ini` and restart; the timer and coordinate hook will not be installed.

## Self-check log

The plugin creates the following directory and writes a log after loading:

```text
<game directory>\plugins\hoi4_ime_ui\hoi4_ime_ui.log
```

The log is UTF-8 with BOM and is overwritten on every startup. It records `loaded=1`, the process PID, the DLL path, the config path, `config_state=created/loaded/default`, `follow_mouse=yes/no`, `SDL_IME_SHOW_UI` before/after values, `set=OK/FAIL`, `verify=OK/FAIL`, `ime_position=OK/FAIL/DISABLED`, `candidate=1/0`, `composition=1/0`, and `status=OK/FAIL`. When `follow_mouse=no`, it writes `ime_position=DISABLED candidate=0 composition=0`.

- The log keeps only the most recent startup result;
- If the log cannot be written, the environment-variable check still works and Plugin Status reports a warning with the reason.

## Directory structure

```text
hoi4-ime-fix/
├─ README.md                      Project description (Chinese, default)
├─ README.en.md                   This file (English)
├─ README.ja.md                   Japanese description
├─ README.ko.md                   Korean description
├─ LICENSE                        MIT License (original parts of this project)
├─ THIRD_PARTY_NOTICES.md         Third-party notice for version.dll
├─ CMakeLists.txt                 Windows x64 cross-compilation configuration
├─ .editorconfig / .gitattributes Repository formatting rules
├─ .github/workflows/release.yml  Automatic build and release on v* tags
├─ docs/
│  ├─ INSTALL.md                  Release package installation guide
│  └─ TECHNICAL.md                Technical details
└─ src/
   └─ hoi4_ime_ui.c               Plugin source (minimal CRT-free DLL)
```

The repository no longer tracks binary files under `release/`; release packages are built and published to GitHub Releases by GitHub Actions when a `v*` tag is pushed.

## Installation

Download the latest `HOI4-IME-Fix-*.zip` from [GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases) and extract it into the game root directory (next to `hoi4.exe`), preserving the directory structure:

```text
<game directory>\
├─ hoi4.exe
├─ version.dll
└─ plugins\
   └─ hoi4_ime_ui.dll
```

Notes:

- `version.dll` is a transparent DLL proxy loader that enumerates and loads `<game directory>\plugins\*.dll`.
- `version.dll` comes from the "钢4性能插件" (HOI4 Performance Plugin) mod. It is borrowed and redistributed as-is solely for its DLL proxy loading feature; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- If you already have the "钢4性能插件" mod installed, keep its `version.dll` and `hoi4_perf_accel.dll`, and simply place `hoi4_ime_ui.dll` in the same `plugins` folder — the two coexist. There is no need to overwrite `version.dll`.
- The `plugins\hoi4_ime_ui` folder, including `config.ini` and `hoi4_ime_ui.log`, is created automatically at startup;
- With `hoi4_plugin_doctor.dll` installed, it reads the exported `Hoi4Plugin_GetStatus` function and shows the real status, including that IME candidate positioning follows the mouse.

See [docs/INSTALL.md](docs/INSTALL.md) for the full package guide.

## Building

The source is pure C with no CRT dependency (only imports from `KERNEL32.dll`). It can be cross-compiled with CMake and zig:

```bash
printf '#!/bin/sh\nexec zig cc "$@"\n' > zig-cc
chmod +x zig-cc
cmake -S . -B build -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER="$PWD/zig-cc" \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The output is `build/plugins/hoi4_ime_ui.dll`. You can also use the direct command:

```bash
zig cc -target x86_64-windows-gnu -shared -O2 -nostdlib \
  -fno-builtin -Wl,--entry,DllMainCRTStartup -lkernel32 \
  -o hoi4_ime_ui.dll src/hoi4_ime_ui.c
```

## Version notes

- The old release (tag `钢4输入法修复`) remains available; it only sets the environment variable, without a self-check log or status export;
- v1.1.0 adds the self-check log and `Hoi4Plugin_GetStatus` export;
- v1.1.1 renames the self-check log folder from `输入法修复 log` to `hoi4_ime_ui_log`;
- Later versions adopt repository standards, CMake builds, and automated release publishing; the source is refactored into clearer modules while keeping the Chinese log and status messages;
- v1.3.0 adds mouse-following IME candidate positioning via an `IMM32` IAT hook for `(0,0)` coordinates, adds `ime_position=OK candidate=1 composition=1` to the log, and updates the status text;
- v1.3.1 renames the data folder from `hoi4_ime_ui_log` to `hoi4_ime_ui`, auto-generates `config.ini`, and adds the `follow_mouse=yes/no` switch (default `yes`).
- v1.3.2 fixes the candidate window staying at the top-left in game: it no longer only intercepts `(0,0)` and overrides every `ImmSetCandidateWindow` / `ImmSetCompositionWindow` coordinate; a 40 ms window timer on the game UI thread keeps refreshing the composition/candidate anchor near the mouse, and a cached game window handle avoids failures when foreground changes.
- v1.3.3 fixes the candidate window's Y axis getting stuck after the panel flips above the mouse at the bottom screen edge (X kept following): the edge-avoidance reservation grows from 360x110 to 480x160, keeping the anchor far enough from the work-area bottom so Sogou's IME does not switch internally to "above anchor" mode and then ignore later Y updates; tested at the bottom edge, bottom-right corner, and back in the middle of the screen, with both X and Y following normally.

## Third-party file notice

`version.dll` in the release package is not original work of this project. It comes from the "钢4性能插件" mod for *Hearts of Iron IV* (HOI4 performance acceleration plugin / `hoi4_perf_accel`). This project only borrows and redistributes its DLL proxy loading feature as-is; that file is not covered by the MIT License. Apart from `version.dll`, all other source code, documentation, and `hoi4_ime_ui.dll` in this repository are original work of this project.

## License

The original parts of this project are open-sourced under the [MIT License](LICENSE); the third-party file `version.dll` is not covered by MIT.
