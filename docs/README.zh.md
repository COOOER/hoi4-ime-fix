# 钢4输入法修复

<p align="right">
<strong>简体中文</strong> | <a href="../README.md">English</a> | <a href="README.ja.md">日本語</a> | <a href="README.ko.md">한국어</a>
</p>

为《钢铁雄心4》启用 SDL2 输入法候选窗。本插件在 `hoi4.exe` 进程中设置 `SDL_IME_SHOW_UI=1`。

插件启动后会写入 `plugins/hoi4_ime_ui_log/hoi4_ime_ui.log`（每次启动覆盖），并导出状态供 `hoi4_plugin_doctor.dll` 读取。

## 安装

从 [GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases/latest) 下载最新 ZIP，解压到游戏目录（与 `hoi4.exe` 同级）：

```text
<游戏目录>/
├─ hoi4.exe
├─ version.dll
└─ plugins/
   └─ hoi4_ime_ui.dll
```

如果游戏目录已有兼容的 `version.dll`，保留它，只需复制 `plugins/hoi4_ime_ui.dll`。若插件未加载，请关闭 `hoi4.exe` 的 Windows 全屏优化。

## 构建

需要 CMake 3.20 或更高版本，以及 Windows x64 C 编译器（MSVC、MinGW-w64 或 Clang）。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --config Release --prefix install
```

安装后的 DLL 位于 `install/plugins/hoi4_ime_ui.dll`。使用 Zig 交叉编译时，配置参数为 `-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=zig -DCMAKE_C_COMPILER_ARG1=cc -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu`。

## 许可证

[MIT License](../LICENSE)
