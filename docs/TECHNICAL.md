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
6. 包装函数接管所有调用坐标（不再只判断 `(0,0)`）：通过 `GetCursorPos` 取鼠标位置，鼠标在游戏客户区内时把候选框放到鼠标右下方约 `(+16,+20)` 像素处，并按显示器工作区翻转/夹紧（边缘预留 `480×160`，详见 v1.3.3 章节）；鼠标不在窗口内时使用窗口中心。包装层同时缓存属于当前 PID 的游戏窗口句柄，即使回调时前台窗口不是游戏也能定位；
7. 启动监视线程，每 150ms 查看前台窗口；发现属于当前进程的窗口且尚未挂定时器时，用 `user32!SetTimer` 在该窗口上挂 40ms 定时器（ID `0x494D45`）。`WM_TIMER` 由游戏 UI 线程派发，回调中调用 `ImmGetContext(hwnd)`、`ImmSetCompositionWindow(CFS_POINT)`、`ImmSetCandidateWindow(CFS_CANDIDATEPOS)`，鼠标移动超过 3 像素才更新；之所以必须运行在游戏 UI 线程，是因为从其他线程/进程调用 `ImmGetContext(hwnd)` 会返回 `NULL`；
8. 在 `<游戏目录>\plugins\hoi4_ime_ui\hoi4_ime_ui.log` 写入自检日志（UTF-8 带 BOM，覆盖写入）；
9. 导出 `Hoi4Plugin_GetStatus`，供 `hoi4_plugin_doctor.dll`（插件状态）直接调用。

该环境变量只修改当前 `hoi4.exe` 进程的环境块，随后 SDL2 初始化时读取 hint 得到 `1`，恢复显示系统输入法 UI。IAT Hook 同样只在当前进程内存中生效，不会修改游戏文件、不写注册表、不修改系统/用户环境变量，也不影响其他 SDL2 程序。插件仍只导入 `KERNEL32.dll`，`user32.dll` 函数在首次需要定位时惰性解析。

## v1.3.3 候选框贴近屏幕底边后 Y 轴粘滞修复（游戏 1.20.2.1/develop）

### 现象与复现

- 用户反馈：候选框显示时把鼠标移到屏幕底部边缘，候选框会自动翻到鼠标上方；之后鼠标再移到其他位置，候选框 Y 轴停在翻转后的位置不再变化，X 轴仍跟随鼠标。
- 主菜单“多人游戏”玩家名输入框复现（1920×1080，搜狗拼音）：先输入 `nihao` 保持组合状态，把鼠标移到 `(900,1068)`，候选框翻到鼠标上方约 `(916,886)`（候选框尺寸约 440×72）；随后移动到 `(600,800)`，候选框 X 移到约 `620`，Y 仍停在 `886` 不变；再横向移动 X 继续跟随，确认 Y 粘滞。

### 根因

- v1.3.2 的避让逻辑按 `360×110` 预留候选区域：`cursor.y=1068` 时先算 `screen.y=1068-110=958`，再夹到工作区 `bottom-8=1032` 以内。
- 搜狗候选面板实际约 `440×72`，且自身还会预留底部边距；锚点 `y=958` 离工作区底边只剩约 74px，搜狗判定放不下后**内部**翻转到锚点上方（候选窗顶≈`958-72=886`），并缓存“上方模式”。此后它不再响应 `ImmSetCandidateWindow` 的新 Y 坐标（X 仍跟随），所以 DLL 即使已把新锚点算成 `(620,820)` 也无法把候选窗 Y 拉回来。
- 之前把鼠标放在 `y=1020` 时锚点为 `910`，搜狗仍在下方模式，所以能正常跟随；只有贴近底边触发搜狗内部翻转后才会粘滞。

### 修复实现

- 将候选框边缘避让预留空间从 `360×110` 扩大到 `480×160`（`CANDIDATE_SAFE_WIDTH` / `CANDIDATE_SAFE_HEIGHT`）。
- 鼠标在屏幕底部 `(900,1068)` 时锚点变为 `(916,908)`，候选框顶约 `924`、底约 `996`，完全落在工作区内且仍在鼠标上方，搜狗保持在下方模式，后续 Y 坐标更新继续生效。
- 同时修复右侧边缘预留宽度偏小（360 < 实际候选框约 440）的问题：右下角 `(1890,1065)` 锚点 `x=1410`，候选框完整落在屏内。

### 实测结果

- 鼠标 `(900,1068)`：候选框约 `(920,933)`（鼠标上方、贴近底部）；
- 鼠标移到 `(600,800)`：候选框约 `(620,827)`（X/Y 同时跟随，不再粘滞）；
- 鼠标移到 `(900,500)`：候选框约 `(920,536)`；
- 鼠标到右下角 `(1890,1065)`：候选框仍在屏内约 `(1416,933)`，再回 `(1300,600)` 时 X/Y 正常跟随；
- 主菜单多人面板玩家名输入框实测通过，日志保持 `ime_position=OK candidate=1 composition=1`、`status=OK`。

## v1.3.2 候选框跟随鼠标修复（游戏 1.20.2.1/develop）

### 现象与根因

- 用户实测：主菜单“多人游戏”玩家名输入框的候选条在屏幕底部居中，但进入游戏后文本框（陆军总览筛选框等）候选框仍在屏幕左上角。
- 静态分析 `hoi4.exe`（ImageBase `0x140000000`）：
  - `IMM32.dll` 导入的函数经 `0x228c388~0x228c3be` 的跳转 thunk 调用；IAT 槽：`ImmSetCompositionWindow` = `0x2790140`、`ImmSetCandidateWindow` = `0x2790148`、`ImmGetContext` = `0x2790158`、`ImmReleaseContext` = `0x2790160`；
  - `ImmSetCandidateWindow` 仅在 RVA `0x218b905` 被调用（SDL 文本区域路径，`dwStyle=0x80` 即 `CFS_EXCLUDE`）；
  - `ImmSetCompositionWindow` 在 RVA `0x218b8b6`（SDL 更新文本输入区域路径，`CFS_RECT`）与 RVA `0x2242afe`（返回地址 RVA `0x2242b03`，游戏自身路径）被调用。
- 实机诊断日志抓到游戏加载期间 `0x2242afe` 只调用一次 `ImmSetCompositionWindow`：`style=0x20`（`CFS_FORCE_POSITION`）、`pt=(1,1)`。旧版只在 `pt==(0,0)` 时接管，因此没有命中；这个 `(1,1)` 被写入该线程的 IME 上下文后，游戏内后续文本输入不再调用 `ImmSetCompositionWindow`，搜狗拼音候选窗就一直停在左上角。
- 主菜单玩家名输入框没有经历这次 `(1,1)` 调用，搜狗 TSF 按自身默认行为显示在底部居中，所以表现为“主菜单正常、游戏内左上角”。
- 实机也确认：在游戏内输入框打字时搜狗 TSF 不会再触发 `ImmSetCandidateWindow` / `ImmSetCompositionWindow` 的导出函数调用，因此只在加载时改一次坐标仍不能做到“跟随鼠标”，需要周期性刷新。

### 修复实现

- IAT Hook 条件改为任意坐标都接管：`hook_set_candidate` / `hook_set_composition` 不再要求 `ptCurrentPos==(0,0)`，`override_candidate_form` / `override_composition_form` 去掉 `(0,0)` 判断。
- `resolve_game_window()`：当 `GetForegroundWindow()` 的 PID 等于当前 `hoi4.exe` 时缓存窗口句柄到 `g_game_window`；之后即便前台切到其他程序，仍用缓存句柄计算客户区/屏幕锚点。
- `follow_watch_thread()`（`CreateThread`，`KERNEL32.dll`）：启动后延迟 300ms 再加载 `imm32!ImmGetContext` / `ImmReleaseContext`，之后每 150ms 检查前台窗口；首次发现属于当前进程的窗口时调用 `SetTimer(hwnd, 0x494D45, 40, follow_timer_proc)`。
- `follow_timer_proc()` 在游戏 UI 线程执行：`ImmGetContext(hwnd)` 返回非空时计算鼠标锚点，若与上次位置相差超过 3 像素则调用 `ImmSetCompositionWindow(CFS_POINT, 客户区坐标)` 与 `ImmSetCandidateWindow(CFS_CANDIDATEPOS, 屏幕坐标)`；结束时 `ImmReleaseContext`。候选窗仍避让显示器工作区并放在鼠标右下方约 `(+16,+20)`。
- 仍只静态导入 `KERNEL32.dll`；`user32.dll` 的 `SetTimer` 与 `imm32.dll` 的 `GetContext/ReleaseContext` 通过 `GetProcAddress` 惰性解析，无 CRT 依赖。

### 实测结果

- 诊断构建在新游戏（德国 1936 剧本）加载后日志记录：`CALL composition rva=0x2242b03 style=0x20 pt=1,1 -> override pt=1420,936`，说明 `(1,1)` 调用已被正确重写；
- 在游戏内文本输入框输入 `nihao` 时，搜狗候选条出现在鼠标右下方约 `(1430, 965)`（鼠标约 `(1420, 936)`）；
- 不结束组合直接移动鼠标到 `(700, 420)` 再输入字母，候选条立即移动到约 `(716, 460)`，确认跟随鼠标实时生效；
- 主菜单“多人游戏”玩家名输入框同样跟随鼠标，不再固定底部居中。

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
- 自检日志可正常写入，插件状态显示为“正常”；
- v1.3.2：主菜单与游戏内文本输入框候选框均实时跟随鼠标移动（1936 德国新游戏实测）。
- v1.3.3：屏幕底部边缘翻转、右下角及返回屏幕中部时均正常跟随 X/Y 轴，修复底边翻转后 Y 轴粘滞（主菜单多人面板玩家名输入框实测）。

## 已知限制

- `hoi4.exe` 不能启用“全屏优化”，否则游戏不会读取游戏目录中的 `version.dll`；
- 游戏内即使不在文字输入框，按输入法按键也会弹出输入法；
- 输入法广告或其他软件弹窗也可能显示在游戏上方；
- 自检日志每次启动覆盖写入，只保留最近一次启动结果；
- 候选框定位会接管所有 `ImmSetCandidateWindow` / `ImmSetCompositionWindow` 调用坐标，并用 40ms 窗口定时器持续刷新，因此候选框始终在鼠标附近，而不是贴在游戏原生输入框旁；少数纯 TSF 或自绘皮肤输入法可能不遵循系统候选框坐标。

## 构建与发布

- `CMakeLists.txt` 负责 Windows x64 交叉编译，生成到 `build/plugins/hoi4_ime_ui.dll`，供 MSVC 或其他编译器使用的分支已关闭 CRT 并启用 `/utf-8` 以正确编译中文文案；
- 推送 `v*` 标签时，`.github/workflows/release.yml` 使用 Zig 交叉编译插件，下载并校验上游 `version.dll`，附上许可证与 `docs/INSTALL.md` 后打包为 `HOI4-IME-Fix-<标签>.zip` 发布到 GitHub Releases；
- 仓库不再跟踪发布二进制文件，旧版发行仍保留在 Releases 与历史标签中。
