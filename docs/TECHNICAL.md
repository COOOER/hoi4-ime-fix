# 技术原理

## 问题根因

《钢铁雄心4》的输入链路由静态链接进 `hoi4.exe` 的 SDL2 提供。`hoi4.exe` 内包含 `SDL_IME_SHOW_UI` 提示字符串，该 hint 在 SDL2 中默认关闭：

- 关闭时：SDL2 仍处理 `WM_IME_*` 消息并通过 `SDL_TEXTEDITING` / `SDL_TEXTINPUT` 把组字和上屏文字交给游戏，但隐藏 Windows 输入法 UI；
- 表现：游戏里可以打字，也能上屏，但看不到候选框和组字窗口，只能盲打。

## 修复方式

`src/hoi4_ime_ui.c` 是一个极简 DLL 插件：

1. `version.dll`（第三方代理加载器）在游戏启动早期枚举 `<游戏目录>\plugins\*.dll` 并 `LoadLibrary` 本插件；
2. 本插件在 `DllMain(DLL_PROCESS_ATTACH)` 中调用 `SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1")`；
3. 该调用只修改当前 `hoi4.exe` 进程的环境块，随后 SDL2 初始化时读取 hint 得到 `1`，恢复显示系统输入法 UI。

不写注册表、不修改系统/用户环境变量，不影响其他 SDL2 程序，也不修改游戏文件。

## 实测结果

- 微软输入法可用；
- 第三方输入法可用（实测搜狗）；
- 全屏、无边框窗口、窗口化模式均可用；
- 切换输入法时输入法窗口可见。

## 已知限制

- `hoi4.exe` 不能启用“全屏优化”，否则游戏不会读取游戏目录中的 `version.dll`；
- 游戏内即使不在文字输入框，按输入法按键也会弹出输入法；
- 输入法广告或其他软件弹窗也可能显示在游戏上方。
