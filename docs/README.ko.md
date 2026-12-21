# HOI4 IME 후보 창 수정

<p align="right">
<a href="../README.md">English</a> | <a href="README.zh.md">简体中文</a> | <a href="README.ja.md">日本語</a> | <strong>한국어</strong>
</p>

`hoi4.exe` 프로세스에서 `SDL_IME_SHOW_UI=1`을 설정해 *Hearts of Iron IV*의 SDL2 입력기 후보 창을 표시합니다.

시작할 때 `plugins/hoi4_ime_ui_log/hoi4_ime_ui.log`를 기록하고(매번 덮어씀), `hoi4_plugin_doctor.dll`에서 읽을 수 있도록 상태를 내보냅니다.

## 설치

[GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases/latest)에서 최신 ZIP을 다운로드해 `hoi4.exe`가 있는 게임 폴더에 압축을 풉니다:

```text
<게임 폴더>/
├─ hoi4.exe
├─ version.dll
└─ plugins/
   └─ hoi4_ime_ui.dll
```

호환되는 `version.dll`이 이미 있으면 그대로 두고 `plugins/hoi4_ime_ui.dll`만 복사하세요. 플러그인이 로드되지 않으면 `hoi4.exe`의 Windows 전체 화면 최적화를 끄세요.

## 빌드

CMake 3.20 이상과 Windows x64 C 컴파일러(MSVC, MinGW-w64 또는 Clang)가 필요합니다.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --config Release --prefix install
```

설치된 DLL은 `install/plugins/hoi4_ime_ui.dll`에 있습니다. Zig로 크로스 컴파일하려면 `-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=zig -DCMAKE_C_COMPILER_ARG1=cc -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu`를 지정하세요.

## 라이선스

[MIT License](../LICENSE)
