<p align="right">
<a href="README.md">简体中文</a> | <strong>English</strong> | <a href="README.ja.md">日本語</a> | <a href="README.ko.md">한국어</a>
</p>

# HOI4 IME Fix

An input method editor (IME) candidate-window fix for *Hearts of Iron IV* (HOI4).

Author: **海藻怡 (Haizaoyi)**

When playing the vanilla game with Chinese input, text can be typed but the candidate window never appears — you have to type blind. This plugin is loaded automatically by the `version.dll` proxy loader and sets `SDL_IME_SHOW_UI=1` inside the `hoi4.exe` process, so the SDL2 built into the game displays the system IME candidate window. It also writes a self-check log and supports the Plugin Status tool (`hoi4_plugin_doctor`) so the real in-process status can be verified.

## What it actually fixes

- Completely fixes the missing IME candidate window;
- Works in fullscreen, borderless windowed, and windowed modes;
- Microsoft IME (Pinyin) works;
- Third-party IMEs work (tested with Sogou only);
- The IME window stays visible when switching input methods;
- Writes a self-check log after startup, recording whether the plugin loaded and whether the environment variable took effect;
- Shows as `OK` when used with `hoi4_plugin_doctor.dll` (Plugin Status).

## Notes

- IME ads and popups from other software may also be displayed (they come from the system IME, not the game).

## Known issues

- `hoi4.exe` must not use Windows fullscreen optimization; otherwise the game cannot read `version.dll` from its install directory.
- Even outside text input fields, pressing IME keys will pop up the IME window.

## How it works

*Hearts of Iron IV* uses statically linked SDL2. The executable contains the `SDL_IME_SHOW_UI` hint, which is disabled by default. When disabled, SDL2 only sends composed/committed text to the game and does not show the system IME UI — hence "you can type blind but cannot see the candidate window".

The project's `hoi4_ime_ui.dll` calls the following during `DllMain` at the `DLL_PROCESS_ATTACH` stage:

```c
SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1");
```

`version.dll` automatically loads `<game directory>\plugins\*.dll` very early during game startup, before SDL reads the hint. Therefore this setting only affects the current `hoi4.exe` process; it does not modify the registry and does not affect other programs.

See [docs/TECHNICAL.md](docs/TECHNICAL.md) for details.

## Self-check log

The plugin creates the following directory and writes a log after loading:

```text
<game directory>\plugins\hoi4_ime_ui_log\hoi4_ime_ui.log
```

The log is UTF-8 with BOM and is overwritten on every startup. It records `loaded=1`, the process PID, the DLL path, `SDL_IME_SHOW_UI` before/after values, `set=OK/FAIL`, `verify=OK/FAIL`, and `status=OK/FAIL`.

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
├─ docs/
│  └─ TECHNICAL.md                Technical details
├─ src/
│  └─ hoi4_ime_ui.c               Plugin source (minimal CRT-free DLL)
└─ release/
   ├─ version.dll                 Third-party DLL proxy loader (from the HOI4 Performance Plugin mod)
   ├─ README.txt                  Release package instructions
   └─ plugins/
      └─ hoi4_ime_ui.dll          Compiled plugin
```

## Installation

Copy the contents of `release/` into the game root directory (the same folder as `hoi4.exe`), preserving the directory structure:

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
- The `plugins\hoi4_ime_ui_log` folder is created automatically at startup;
- With `hoi4_plugin_doctor.dll` installed, it reads the exported `Hoi4Plugin_GetStatus` function and shows `输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程`.

## Building

The source is pure C with no CRT dependency (only imports from `KERNEL32.dll`). It can be cross-compiled with zig:

```bash
zig cc -target x86_64-windows-gnu -shared -O2 -nostdlib \
  -fno-builtin -Wl,--entry,DllMainCRTStartup -lkernel32 \
  -o hoi4_ime_ui.dll src/hoi4_ime_ui.c
```

## Version notes

- The old release (tag `钢4输入法修复`) remains available; it only sets the environment variable, without a self-check log or status export;
- v1.1.0 adds the self-check log and `Hoi4Plugin_GetStatus` export;
- v1.1.1 renames the self-check log folder from `输入法修复 log` to `hoi4_ime_ui_log`.

## Third-party file notice

`release/version.dll` is not original work of this project. It comes from the "钢4性能插件" mod for *Hearts of Iron IV* (HOI4 performance acceleration plugin / `hoi4_perf_accel`). This project only borrows and redistributes its DLL proxy loading feature as-is; that file is not covered by the MIT License. Apart from `version.dll`, all other source code, documentation, and `hoi4_ime_ui.dll` in this repository are original work of this project.

## License

The original parts of this project are open-sourced under the [MIT License](LICENSE); the third-party file `version.dll` is not covered by MIT.
