# Installation

1. Download the latest release ZIP from [GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases/latest).
2. Copy `version.dll` beside `hoi4.exe`.
3. Copy `plugins/hoi4_ime_ui.dll` into the game's `plugins` directory.

The installed layout should be:

```text
<game directory>/
├─ hoi4.exe
├─ version.dll
└─ plugins/
   └─ hoi4_ime_ui.dll
```

If a compatible `version.dll` loader is already installed, keep it and copy only `hoi4_ime_ui.dll` into its `plugins` directory.

The release workflow fetches `version.dll` from [HOI4-Perf-Accelerator v1.2.3](https://github.com/nsYW/HOI4-Perf-Accelerator/releases/download/v1.2.3/HOI4-Perf-Accelerator-win64.zip). See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) for its source and license information.
