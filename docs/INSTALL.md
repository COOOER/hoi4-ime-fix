# 安装说明

## 发行包内容

从 GitHub Releases 下载最新 `HOI4-IME-Fix-*.zip` 并解压到游戏根目录（与 `hoi4.exe` 同级）：

```text
<游戏目录>\
├─ hoi4.exe
├─ version.dll
├─ LICENSE
├─ THIRD_PARTY_NOTICES.md
├─ README.md
└─ plugins\
   └─ hoi4_ime_ui.dll
```

- `version.dll` 是透明 DLL 代理加载器，会枚举并加载 `<游戏目录>\plugins\*.dll`。
- `hoi4_ime_ui.dll` 是本项目插件，启动后会在 `plugins\hoi4_ime_ui_log\hoi4_ime_ui.log` 写入中文自检日志，并启用“候选框跟随鼠标”功能（候选框默认出现在鼠标右下方附近，避让屏幕边缘）。
- `plugins\hoi4_ime_ui_log` 由插件自动创建，无需手动建立。
- 如果已经安装「钢4性能插件」，保留其 `version.dll` 与 `hoi4_perf_accel.dll`，只把 `hoi4_ime_ui.dll` 放进同一个 `plugins` 目录即可共存。
- 如使用 `hoi4_plugin_doctor.dll`（插件状态），会读取导出接口并显示“输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程，候选框跟随鼠标已启用”。

## 第三方文件

`version.dll` 来自「钢4性能插件」模组，不适用本项目 MIT License，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。发行包同时附带对应上游许可证文件。
