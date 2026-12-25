# 技术原理

## 问题根因

《钢铁雄心4》的输入链路由静态链接进 `hoi4.exe` 的 SDL2 提供。`hoi4.exe` 内包含 `SDL_IME_SHOW_UI` 提示字符串，该 hint 在 SDL2 中默认关闭：

- 关闭时：SDL2 仍处理 `WM_IME_*` 消息并通过 `SDL_TEXTEDITING` / `SDL_TEXTINPUT` 把组字和上屏文字交给游戏，但隐藏 Windows 输入法 UI；
- 表现：游戏里可以打字，也能上屏，但看不到候选框和组字窗口，只能盲打。

## 修复方式

`src/hoi4_ime_ui.c` 是一个极简 DLL 插件，无 CRT 依赖，只导入 `KERNEL32.dll`：

1. `version.dll`（第三方代理加载器）在游戏启动早期枚举 `<游戏目录>\plugins\*.dll` 并 `LoadLibrary` 本插件；
2. 本插件在 `DllMain(DLL_PROCESS_ATTACH)` 中调用 `SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1")`；
3. 立即调用 `GetEnvironmentVariableW` 回读，确认当前进程环境块中的值为 `1`；
4. 创建 `<DLL 所在目录>\hoi4_ime_ui\` 目录，读取其中 `config.ini` 的 `[ime] follow_mouse=yes/no`（文件缺失时自动生成默认 `yes`；`no` 时跳过第 5 步的 Hook 安装）；
5. 当 `follow_mouse=yes` 时，解析主模块 PE 导入表，定位 `IMM32.dll` 的 IAT 槽，将 `ImmSetCandidateWindow` 与 `ImmSetCompositionWindow` 替换为本插件的包装函数（只改内存 IAT，不修改磁盘上的 `hoi4.exe`）；
6. 包装函数只在原始调用传入 `ptCurrentPos=(0,0)` 时接管：通过 `GetCursorPos` 取鼠标位置，鼠标在游戏客户区内时把候选框放到鼠标右下方约 `(+16,+20)` 像素处，并按显示器工作区翻转/夹紧；鼠标不在窗口内时使用窗口中心；
7. 在 `<游戏目录>\plugins\hoi4_ime_ui\hoi4_ime_ui.log` 写入自检日志（UTF-8 带 BOM，覆盖写入）；
8. 导出 `Hoi4Plugin_GetStatus`，供 `hoi4_plugin_doctor.dll`（插件状态）直接调用。

该环境变量只修改当前 `hoi4.exe` 进程的环境块，随后 SDL2 初始化时读取 hint 得到 `1`，恢复显示系统输入法 UI。IAT Hook 同样只在当前进程内存中生效，不会修改游戏文件、不写注册表、不修改系统/用户环境变量，也不影响其他 SDL2 程序。插件仍只导入 `KERNEL32.dll`，`user32.dll` 函数在首次需要定位时惰性解析。

## 配置文件

数据目录固定为 `<DLL 所在目录>\hoi4_ime_ui\`，首次启动自动创建并生成 `config.ini`（UTF-8 带 BOM）：

```ini
[ime]
; 候选框跟随鼠标：yes=启用，no=关闭（默认 yes）
follow_mouse=yes
```

- 插件使用自定义的轻量 INI 解析（不依赖 CRT）：支持 UTF-8 BOM、CRLF/LF、`;`/`#` 注释、键值两侧空白；
- 键名 `follow_mouse` 不区分大小写，值只识别 `yes` / `no`（不区分大小写）；
- 文件缺失时自动写入默认 `follow_mouse=yes`；读取失败、键缺失或值无效时回退为 `yes`；
- `follow_mouse=no` 时不安装 `IMM32` IAT Hook，但仍设置 `SDL_IME_SHOW_UI=1` 并正常写日志。

## 自检日志

日志路径固定为 `<DLL 所在目录>\hoi4_ime_ui\hoi4_ime_ui.log`，即：

```text
<游戏目录>\plugins\hoi4_ime_ui\hoi4_ime_ui.log
```

日志字段：

| 字段 | 含义 |
| --- | --- |
| `loaded=1` | 插件 `DllMain` 已执行 |
| `pid=` | 当前进程 PID（用于确认写入的是本次游戏进程） |
| `dll=` | 插件 DLL 完整路径 |
| `log=` | 自检日志完整路径 |
| `config=` | 配置文件完整路径 |
| `config_state=` | `created`（自动生成）、`loaded`（读取已有文件）或 `default`（回退默认值） |
| `follow_mouse=` | 生效的候选框跟随鼠标开关：`yes` / `no` |
| `variable=` | 环境变量名 `SDL_IME_SHOW_UI` |
| `before=` | 设置前环境变量值 |
| `set=OK/FAIL error=` | 设置环境变量是否成功 |
| `after=` | 设置后回读到的值 |
| `verify=OK/FAIL` | 回读值是否为 `1` |
| `ime_position=OK/FAIL/DISABLED` | `IMM32` 的候选框/组字窗 IAT Hook 状态；`DISABLED` 表示配置关闭；`FAIL` 时会附 `error=` |
| `candidate=1/0` | `ImmSetCandidateWindow` 是否成功挂钩 |
| `composition=1/0` | `ImmSetCompositionWindow` 是否成功挂钩 |
| `status=OK/FAIL` | 综合结果 |

如果日志文件写入失败（例如目录不可写），日志字段中 `set` 与 `verify` 仍会反映环境变量状态，导出接口会返回“警告”并附带失败阶段和错误码。

## 状态导出接口

```c
int __cdecl Hoi4Plugin_GetStatus(char *buf, int cap);
```

返回值：

- `0`：正常（已加载、环境变量写入成功、回读为 `1`、日志写入成功；启用时定位 Hook 均安装成功，或配置已关闭定位）；
- `1`：警告（已加载但设置失败、回读不一致、日志写入失败，或启用时定位 Hook 未能全部安装）；
- `2`：失败（未初始化或参数无效）。

`buf` 输出 UTF-8 状态说明。启用时包含“输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程，候选框跟随鼠标已启用”；配置关闭时包含“候选框跟随鼠标已关闭（config.ini follow_mouse=no）”。`hoi4_plugin_doctor.dll` 会优先调用该导出接口，因此插件状态中显示的是本插件进程内真实状态，而不是仅凭 DLL 文件是否存在来猜测。

## 实测结果

- 微软输入法可用；
- 第三方输入法可用（实测搜狗）；
- 全屏、无边框窗口、窗口化模式均可用；
- 切换输入法时输入法窗口可见；
- 自检日志可正常写入，插件状态显示为“正常”。

## 已知限制

- `hoi4.exe` 不能启用“全屏优化”，否则游戏不会读取游戏目录中的 `version.dll`；
- 游戏内即使不在文字输入框，按输入法按键也会弹出输入法；
- 输入法广告或其他软件弹窗也可能显示在游戏上方；
- 自检日志每次启动覆盖写入，只保留最近一次启动结果；
- 候选框定位只在原始调用坐标为 `(0,0)` 时接管，不覆盖游戏/其他组件已经提供的有效坐标；少数纯 TSF 或自绘皮肤输入法可能不遵循 `ImmSetCandidateWindow` 的坐标。

## 构建与发布

- `CMakeLists.txt` 负责 Windows x64 交叉编译，生成到 `build/plugins/hoi4_ime_ui.dll`，供 MSVC 或其他编译器使用的分支已关闭 CRT 并启用 `/utf-8` 以正确编译中文文案；
- 推送 `v*` 标签时，`.github/workflows/release.yml` 使用 Zig 交叉编译插件，下载并校验上游 `version.dll`，附上许可证与 `docs/INSTALL.md` 后打包为 `HOI4-IME-Fix-<标签>.zip` 发布到 GitHub Releases；
- 仓库不再跟踪发布二进制文件，旧版发行仍保留在 Releases 与历史标签中。
