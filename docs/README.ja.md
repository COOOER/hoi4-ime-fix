# HOI4 IME 候補ウィンドウ修正

<p align="right">
<a href="../README.md">English</a> | <a href="README.zh.md">简体中文</a> | <strong>日本語</strong> | <a href="README.ko.md">한국어</a>
</p>

`hoi4.exe` のプロセス内で `SDL_IME_SHOW_UI=1` を設定し、『Hearts of Iron IV』の SDL2 で IME 候補ウィンドウを有効にします。

起動時に `plugins/hoi4_ime_ui_log/hoi4_ime_ui.log` を書き込み（毎回上書き）、状態を `hoi4_plugin_doctor.dll` にエクスポートします。

## インストール

[GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases/latest) から最新の ZIP をダウンロードし、`hoi4.exe` のあるゲームフォルダに展開します：

```text
<ゲームフォルダ>/
├─ hoi4.exe
├─ version.dll
└─ plugins/
   └─ hoi4_ime_ui.dll
```

互換性のある `version.dll` がすでにある場合はそのまま残し、`plugins/hoi4_ime_ui.dll` のみコピーしてください。プラグインが読み込まれない場合は、`hoi4.exe` の Windows フルスクリーン最適化を無効にしてください。

## ビルド

CMake 3.20 以降と Windows x64 用 C コンパイラ（MSVC、MinGW-w64、または Clang）が必要です。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --config Release --prefix install
```

インストールされた DLL は `install/plugins/hoi4_ime_ui.dll` にあります。Zig でクロスコンパイルする場合は `-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=zig -DCMAKE_C_COMPILER_ARG1=cc -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu` を指定してください。

## ライセンス

[MIT License](../LICENSE)
