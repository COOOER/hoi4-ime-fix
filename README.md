# HOI4 IME Fix

<p align="right">
<strong>English</strong> | <a href="docs/README.zh.md">简体中文</a> | <a href="docs/README.ja.md">日本語</a> | <a href="docs/README.ko.md">한국어</a>
</p>

Enables SDL2’s IME candidate window in *Hearts of Iron IV* by setting `SDL_IME_SHOW_UI=1` in the `hoi4.exe` process. It also writes a startup self-check log and exports the plugin status for `hoi4_plugin_doctor`.

## Installation

Download the latest ZIP from [GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases/latest) and extract it to the game directory (the folder containing `hoi4.exe`):

```text
<game directory>/
├─ hoi4.exe
├─ version.dll
└─ plugins/
   └─ hoi4_ime_ui.dll
```

If a compatible `version.dll` is already present, keep it and copy only `plugins/hoi4_ime_ui.dll`. If the plugin does not load, disable Windows fullscreen optimizations for `hoi4.exe`.

The plugin writes `plugins/hoi4_ime_ui_log/hoi4_ime_ui.log`, replacing it on each startup. Install `hoi4_plugin_doctor.dll` to read the plugin's exported status directly.

## Build

Requires CMake 3.20 or later and a Windows x64 C compiler (MSVC, MinGW-w64, or Clang).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --config Release --prefix install
```

The installed DLL is at `install/plugins/hoi4_ime_ui.dll`. For cross-compiling with Zig, configure with `-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=zig -DCMAKE_C_COMPILER_ARG1=cc -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu`.

## License

[MIT License](LICENSE)
