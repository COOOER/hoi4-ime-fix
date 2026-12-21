# Technical Overview

## How it works

*Hearts of Iron IV* uses SDL2 for text input. SDL2's `SDL_IME_SHOW_UI` hint is disabled by default, leaving the IME candidate and composition windows hidden. The game's `version.dll` proxy loader loads plugins from `<game directory>\plugins\`. At process attach, `hoi4_ime_ui.dll` sets the hint to `1` in the `hoi4.exe` process environment. SDL2 reads it during initialization.

This changes only the current process environment. It does not alter persistent user or system variables, registry settings, game files, or other processes.

## Self-check and status

At startup, the plugin writes `plugins/hoi4_ime_ui_log/hoi4_ime_ui.log`, replacing the previous log. It records the process ID, DLL path, the hint before and after setting it, and whether setting, verification, and log writing succeeded.

The exported `Hoi4Plugin_GetStatus(char *buf, int cap)` function lets `hoi4_plugin_doctor.dll` read the live plugin status. It returns `0` for success, `1` for a warning, or `2` if initialization or the call parameters are invalid. A log write failure does not undo the environment setting, but is reported as a warning.

## Notes

- Disable Windows fullscreen optimizations for `hoi4.exe`; otherwise the game may not load the game-directory `version.dll`.
- IME shortcuts may open the IME outside text fields, and IME or other application pop-ups may appear over the game.
- Microsoft IME and third-party IMEs have been tested in fullscreen, borderless, and windowed modes.
