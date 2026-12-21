# 第三方文件声明 / Third-Party Notices

## `version.dll`

- **来源**：《钢铁雄心4》**钢4性能插件**模组（nsYW/HOI4-Perf-Accelerator，v1.2.3 win64 发行包；其底层涉及 nsYW/engine_core）。
- **用途**：本项目仅借助其 `version.dll` DLL 代理加载特性——该文件作为系统 `version.dll` 的透明代理被游戏加载，并在启动时枚举、加载 `<游戏目录>\plugins\*.dll`，从而自动载入本项目插件 `plugins\hoi4_ime_ui.dll`。
- **修改情况**：原样分发，未做修改。
- **文件信息**：PE32+ x64 DLL，140,288 字节，SHA256 `8a450eee6cc76a43848689f18a22abfdfccc53d0bd2f5aa7cfe6e2122e1784f0`。
- **发布方式**：仓库源码不再直接跟踪该二进制；GitHub Actions 在发布时从上游 v1.2.3 发行包下载并校验 SHA256 `3dccf515f8e329caeddd4a6d03f2100d7ff366ba4effb457dae890ad8df3e6f0` 后打入发行 ZIP，同时附带上游许可证文件。
- **权利归属**：该文件的著作权及相关权利归上游作者所有，**不适用**本项目的 MIT License；发行包内的 `LICENSE-HOI4-Perf-Accelerator.txt` 与 `LICENSE-engine_core-GPL-3.0.txt` 为其许可证说明。
- **备注**：如原作者认为本仓库分发不妥，请联系删除或替换为自写的代理加载器；本项目其余文件（`src/hoi4_ime_ui.c`、`hoi4_ime_ui.dll`、文档等）均为 COOOER（海藻怡）原创。
