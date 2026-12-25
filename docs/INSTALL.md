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
- `hoi4_ime_ui.dll` 是本项目插件，启动后会创建 `plugins\hoi4_ime_ui\`，写入中文自检日志 `hoi4_ime_ui.log`，并自动生成 `config.ini`（`follow_mouse=yes` 默认启用“候选框跟随鼠标”，改为 `no` 可关闭；修改后重启游戏生效）。
- `plugins\hoi4_ime_ui` 目录及其中配置、日志文件由插件自动创建，无需手动建立。
- 如果已经安装「钢4性能插件」，保留其 `version.dll` 与 `hoi4_perf_accel.dll`，只把 `hoi4_ime_ui.dll` 放进同一个 `plugins` 目录即可共存。
- 如使用 `hoi4_plugin_doctor.dll`（插件状态），会读取导出接口：启用时显示“输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程，候选框跟随鼠标已启用”；`follow_mouse=no` 时显示“候选框跟随鼠标已关闭”。

## 配置

编辑 `plugins\hoi4_ime_ui\config.ini`：

```ini
[ime]
; 候选框跟随鼠标：yes=启用，no=关闭（默认 yes）
follow_mouse=yes
```

修改后重启游戏生效。

## 第三方文件

`version.dll` 来自「钢4性能插件」模组，不适用本项目 MIT License，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。发行包同时附带对应上游许可证文件。
