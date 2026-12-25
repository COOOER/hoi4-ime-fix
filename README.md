<p align="right">
<strong>简体中文</strong> | <a href="README.en.md">English</a> | <a href="README.ja.md">日本語</a> | <a href="README.ko.md">한국어</a>
</p>

# 钢4输入法修复

《钢铁雄心4》（Hearts of Iron IV）输入法候选框修复项目。

作者：**COOOER（海藻怡）**

原版游戏中文输入时“能用，但不显示”，打字只能盲猜。本插件由 `version.dll` 代理加载器自动载入，在 `hoi4.exe` 进程内设置 `SDL_IME_SHOW_UI=1`，让游戏内置的 SDL2 显示系统输入法候选窗；并拦截游戏传入的输入法坐标（包括加载时写入的 `CFS_FORCE_POSITION (1,1)`），同时在游戏 UI 线程用窗口定时器持续刷新组字窗/候选窗位置，让候选框在游戏内输入框里也实时跟随鼠标附近出现；同时会写入中文自检日志，并支持「插件状态」（`hoi4_plugin_doctor`）读取真实加载状态。

## 实际效果

- 完全修复输入法不能显示的问题；
- 候选框跟随鼠标附近出现（主菜单与游戏内文本输入框均实时生效，不再固定在左上角 `0,0`）；
- 全屏、窗口无边框、窗口化均可使用；
- 微软输入法、第三方输入法可用（实测微软输入法、搜狗输入法均跟随鼠标）；
- 切换输入法窗口可看见；
- 启动后自动写自检日志，记录是否加载、环境变量是否生效、候选框定位 Hook 是否启用；

## 注意事项

- hoi4.exe>属性>兼容性>禁用全屏优化，若禁用全屏优化未开启还是读取不了version.dll，可以尝试直接点击hoi4.exe运行游戏，而不是从STEAM点击【开始游戏】然后打开启动器开始游戏或跳过启动器开始游戏。若想启用或关闭mod，可从游戏根目录dowser.exe直接启动器。

- 禁用全屏优化导致游戏不读取根目录的version.dll说法并不严谨，不被加载可能是多种原因造成的，如杀毒软件、系统安全策略等。但可以确定的是一旦游戏加载过根目录的version.dll，无论开没开“禁用全屏优化”都没影响。

- 输入法的广告、理论上其他软件的弹窗可能也会显示。

- 日志内set=OK、after=1、verify=OK、status=OK，才表明本插件效果生效，若不生效请检查日志日志文件是否都为ok，是否after=1。
- 如果没有日志，请检查dll版本是否为最新版本，最新版本不输出日志的唯一可能是本插件未被加载，可通过 plugins 文件夹内判定插件有没有被加载。 钢4性能加速插件被加载时会生成相关文件，如：hoi4_perf_accel.log、hoi4_startup_manifest.bin、hoi4_sigs_XXX.cache。plugins内都没有相关文件，那么就是version.dll未被游戏加载，请检查游戏根目录是否有version.dll。
- 不会修改游戏文件、不改多人联机协议，理论上兼容性良好，不会与mod冲突。

## 已知问题

- `hoi4.exe` 不能使用禁用全屏优化，会导致游戏无法读取游戏目录里的version.dll，并让本插件不被加载而无法使用或无效。
- 游戏内就算不是文字输入框，使用输入法按键也会弹出输入法。
- 候选框定位通过 `IMM32` IAT Hook（接管任意坐标）和游戏线程 40ms 窗口定时器刷新实现；少数纯 TSF 或自绘皮肤输入法可能不遵循系统候选框坐标。

## 原理

《钢铁雄心4》使用静态链接的 SDL2，exe 内包含 `SDL_IME_SHOW_UI` 提示项，且默认关闭。关闭时 SDL2 只把组字/上屏文字送进游戏，不显示系统输入法 UI，于是出现“能盲打但看不到候选框”。

本项目的 hoi4_ime_ui.dll 在 DllMain 的 DLL_PROCESS_ATTACH 阶段：

1. 在当前 `hoi4.exe` 进程环境中设置 `SDL_IME_SHOW_UI=1`；
2. 回读环境变量，确认设置已生效；
3. 解析主模块导入表，通过 IAT Hook 包装 `IMM32!ImmSetCandidateWindow` 与 `IMM32!ImmSetCompositionWindow`：无论游戏传入什么坐标都改写为鼠标附近锚点（候选窗 `CFS_CANDIDATEPOS` 屏幕坐标、组字窗 `CFS_POINT` 客户区坐标，稍偏右下并避让显示器工作区边缘），同时缓存当前 PID 的游戏窗口，前台窗口变化时仍可定位；是否启用由 `config.ini` 的 `follow_mouse` 控制；
4. 启动轻量监视线程，发现属于当前 `hoi4.exe` 的前台窗口后用 `SetTimer` 在该窗口上挂 40ms 定时器；定时器回调运行在游戏 UI 线程，每个周期取 `ImmGetContext`，鼠标移动超过 3 像素就调用 `ImmSetCompositionWindow` / `ImmSetCandidateWindow` 刷新输入法位置。这样能覆盖游戏只在加载时调用一次 `ImmSetCompositionWindow(CFS_FORCE_POSITION, pt=(1,1))`、之后不再通知输入法的情况；
5. 写入自检日志，并在首次启动时自动生成配置文件；
6. 导出 `Hoi4Plugin_GetStatus`，供插件状态工具读取。

`version.dll` 会在游戏启动早期自动加载 `<游戏目录>\plugins\*.dll`，早于 SDL 读取 hint，因此该设置只对当前 `hoi4.exe` 进程生效，不修改注册表，也不影响其他程序。

详见 [docs/TECHNICAL.md](docs/TECHNICAL.md)。

## 配置

插件首次启动会在 `plugins\hoi4_ime_ui\` 下自动创建 `config.ini`（UTF-8 带 BOM）：

```ini
[ime]
; 候选框跟随鼠标：yes=启用，no=关闭（默认 yes）
follow_mouse=yes
```

- `yes`：启用候选框跟随鼠标（默认）；
- `no`：关闭候选框跟随鼠标，仍保留 `SDL_IME_SHOW_UI=1` 的候选框显示；
- 修改后需重启游戏生效；缺少配置文件、读取失败或没有该键时均按默认 `yes` 处理。

## 性能影响

- 监视线程每 150ms 检查一次前台窗口（约 6~7 次/秒）；找到游戏窗口后，在游戏 UI 线程挂 40ms `WM_TIMER`（约 25 次/秒）。
- 每次回调仅执行 `GetCursorPos`、`GetClientRect`、`ScreenToClient`、`ImmGetContext/ImmReleaseContext` 和坐标比较等轻量系统调用；只有鼠标移动超过 3 像素时才调用 `ImmSetCompositionWindow` / `ImmSetCandidateWindow` 刷新位置。
- 不参与渲染、不占 GPU、不读写文件、不联网、不动态分配内存；`WM_TIMER` 是低优先级消息，UI 线程忙时只会延后，不会堆积。
- 按每次回调几微秒到几十微秒估算，25 次/秒折合单核不到 0.1% 的 CPU 时间，对帧率和游戏性能的影响可忽略。如不需要鼠标跟随，可在 `plugins\hoi4_ime_ui\config.ini` 设置 `follow_mouse=no` 并重启，关闭后不会安装定时器和坐标 Hook。

## 自检日志

插件加载成功后会创建以下数据目录，写入日志并确保存在 `config.ini`：

```text
<游戏目录>\plugins\hoi4_ime_ui\
├─ config.ini
└─ hoi4_ime_ui.log
```

日志为 UTF-8（带 BOM），记录内容示例：

```text
[2026-12-21 13:23:34] 输入法修复 hoi4_ime_ui.dll 已加载
loaded=1
pid=17636
dll=C:\SteamLibrary\steamapps\common\Hearts of Iron IV\plugins\hoi4_ime_ui.dll
log=C:\SteamLibrary\steamapps\common\Hearts of Iron IV\plugins\hoi4_ime_ui\hoi4_ime_ui.log
config=C:\SteamLibrary\steamapps\common\Hearts of Iron IV\plugins\hoi4_ime_ui\config.ini
config_state=loaded
follow_mouse=yes
variable=SDL_IME_SHOW_UI
before=(未设置)
set=OK
after=1
verify=OK
ime_position=OK candidate=1 composition=1
status=OK
```

- `config_state` 为 `created`（首次自动生成）、`loaded`（读取已有配置）或 `default`（回退默认值）；
- `follow_mouse=no` 时 `ime_position=DISABLED candidate=0 composition=0`，不会安装输入法坐标 Hook；
- 每次进入游戏都会覆盖写入最新一次加载结果；
- 如果日志无法写入，日志中的环境变量检查仍然有效，插件状态会显示为“警告”并说明原因。

## 目录结构

```text
hoi4-ime-fix/
├─ README.md                      项目说明（中文，默认）
├─ README.en.md                   English 说明
├─ README.ja.md                   日本語说明
├─ README.ko.md                   한국어说明
├─ LICENSE                        MIT 许可证（本项目原创部分）
├─ THIRD_PARTY_NOTICES.md         第三方文件 version.dll 声明
├─ CMakeLists.txt                 Windows x64 交叉编译配置
├─ .editorconfig / .gitattributes 仓库格式规范
├─ .github/workflows/release.yml  v* 标签自动构建与发布
├─ docs/
│  ├─ INSTALL.md                  发行包安装说明
│  └─ TECHNICAL.md                技术原理
└─ src/
   └─ hoi4_ime_ui.c               插件源码（无 CRT 极简 DLL）
```

仓库不再直接跟踪 `release/` 里的二进制文件，发行包由 GitHub Actions 在推送 `v*` 标签时构建并发布到 Releases。

## 安装

从 [GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases) 下载最新 `HOI4-IME-Fix-*.zip`，解压到游戏根目录（与 `hoi4.exe` 同级）：

```text
<游戏目录>\
├─ hoi4.exe
├─ version.dll
└─ plugins\
   └─ hoi4_ime_ui.dll
```

说明：

- `version.dll` 是透明 DLL 代理加载器，会枚举并加载 `<游戏目录>\plugins\*.dll`。
- `version.dll` 来源于「钢4性能插件」模组，仅借用并原样分发其 DLL 代理加载特性，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
- 如果已经安装了「钢4性能插件」，保留其 `version.dll` 与 `hoi4_perf_accel.dll`，把 `hoi4_ime_ui.dll` 放进同一个 `plugins` 目录即可共存，无需重复覆盖 `version.dll`。
- `plugins\hoi4_ime_ui` 目录及其中 `config.ini`、`hoi4_ime_ui.log` 由插件在启动时自动创建，无需手动建立。
- 如使用 `hoi4_plugin_doctor.dll`（插件状态），它会通过导出接口读取真实状态：启用时显示“输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程，候选框跟随鼠标已启用”；`follow_mouse=no` 时显示“候选框跟随鼠标已关闭”。

更完整的发行包说明见 [docs/INSTALL.md](docs/INSTALL.md)。

## 编译

源码为纯 C，无 CRT 依赖（只导入 `KERNEL32.dll`）。可用 CMake 配合 zig 交叉编译：

```bash
printf '#!/bin/sh\nexec zig cc "$@"\n' > zig-cc
chmod +x zig-cc
cmake -S . -B build -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER="$PWD/zig-cc" \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

输出位置：`build/plugins/hoi4_ime_ui.dll`。也可以直接使用原有命令：

```bash
zig cc -target x86_64-windows-gnu -shared -O2 -nostdlib \
  -fno-builtin -Wl,--entry,DllMainCRTStartup -lkernel32 \
  -o hoi4_ime_ui.dll src/hoi4_ime_ui.c
```

## 版本说明

- 旧版发行（标签 `钢4输入法修复`）继续保留，仅设置环境变量，不写自检日志，也不导出状态接口；
- v1.1.0 新增自检日志与 `Hoi4Plugin_GetStatus` 导出接口；
- v1.1.1 将自检日志目录由 `输入法修复 log` 改为 `hoi4_ime_ui_log`；
- 后续版本吸收仓库规范化配置、CMake 构建与自动发布工作流，源码重构为更清晰的模块化写法，同时保留中文日志和中文状态文案；
- v1.3.0 新增输入法候选框鼠标定位：通过 `IMM32` IAT Hook 接管 `(0,0)` 坐标，日志新增 `ime_position=OK candidate=1 composition=1`，状态文案新增“候选框跟随鼠标已启用”；
- v1.3.1 将数据目录由 `hoi4_ime_ui_log` 改为 `hoi4_ime_ui`，自动生成 `config.ini`，支持用 `follow_mouse=yes/no` 开关候选框跟随鼠标（默认 `yes`）。
- v1.3.2 修复候选框在游戏内仍停在左上角：不再只拦截 `(0,0)`，改为接管所有 `ImmSetCandidateWindow` / `ImmSetCompositionWindow` 坐标；新增游戏 UI 线程 40ms 窗口定时器持续把组字窗/候选窗更新到鼠标附近，并用缓存窗口句柄避免前台切换时定位失败。
- v1.3.3 修复候选框在屏幕底部边缘翻到鼠标上方后 Y 轴卡住不跟随、X 轴仍跟随的问题：边缘避让预留空间由 360×110 增大到 480×160，让锚点与工作区底边保留足够距离，避免搜狗输入法内部切换为“锚点上方”模式后忽略后续 Y 坐标更新；实测鼠标在屏幕底部、右下角以及回到屏幕中部时 X/Y 轴均正常跟随。

## 第三方文件声明

发行包内的 version.dll 并非本项目原创，来源于《钢铁雄心4》「钢4性能插件」模组（HOI4 性能加速插件 / hoi4_perf_accel），本项目仅借鉴并原样分发其 DLL 代理加载特性；该文件不适用 MIT License。除 version.dll 外，本仓库其余源码、文档与 hoi4_ime_ui.dll 均为本项目原创。

## 许可证

本项目原创部分以 [MIT License](LICENSE) 开源；第三方文件 version.dll 不在 MIT 许可范围内。
