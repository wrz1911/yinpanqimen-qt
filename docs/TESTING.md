# 测试

> 当前测试规范。历史审计/验证文档（如 `FUNCTIONAL-AUDIT.md`、`APP-AUDIT.md`、
> `LIBQIMEN-AUDIT.md`、`FINAL-AUDIT.md`、`ABI-AUDIT.md`）中的 `ctest`、UI smoke
> 记录是当时的快照，不代表现在的测试入口。

## 1. 规则

- **测试按需启动**：不在每次改动后自动跑全量回归；由改动范围决定跑哪个 scope。
- **只有 `libqimen` 公共头/ABI 变化才触发回归组**（`abi` scope）。内部算法、
  应用服务、UI 各自按 scope 按需运行。
- **UI 必须在真实 Wayland 会话里验证**：不再使用 `QT_QPA_PLATFORM=offscreen`、
  应用 `--screenshot`（`QWidget::grab()` + 软件背景）或离屏 smoke 作为测试/验收。
  真实桌面是本机 2560×1440、缩放 1.5 的 KWin 会话；离屏无法反映真实缩放、字体、
  原生 Wayland/Vulkan 背景与窗口激活。
- 会话不可用、工具缺失或权限不足时**直接失败**，不回退离屏、不裸跑；不添加 CI。
- 历史审计文档中的测试清单和“ctest 全量通过”是历史快照，不再作为当前入口。
- 150% 缩放的实测数据与风险见 [`HIDPI-SCALING.md`](HIDPI-SCALING.md)：
  本机真实桌面截图是物理像素（内容 2160×1340），KWin 窗口几何是逻辑像素且可能
  带小数；不要用离屏 1x 图当缩放基线，也不要在测试中断言 1440×920。

## 2. scopes

统一入口：

```bash
./tools/test_on_demand.sh abi
./tools/test_on_demand.sh core
./tools/test_on_demand.sh app
./tools/test_on_demand.sh headless
./tools/test_on_demand.sh desktop [--only screens|input|qt|layout]
```

| scope | 何时触发 | 内容 |
|---|---|---|
| `abi` | `libqimen` 公共头、类型、枚举、公共 ABI 变化 | ABI 门禁（`qimen_abi_docs`、`qimen_abi_docs_selftest`）+ `core` + `app` + `headless` 回归 |
| `core` | `libqimen` 内部算法/历法实现变化 | `qimen_unit_tests`、`qimen_rule_oracle_tests` |
| `app` | 应用服务、持久化、会话状态变化 | `qimen_app_tests` |
| `headless` | 无头引擎调试入口、原始数据 schema 或 `libqimen` 公共结果变化 | `qimen_headless_cli`、`qimen_app_headless_cli`（不需要显示会话） |
| `desktop` | UI、视觉、交互变化 | 真实 KDE Wayland 会话：Qt UI 交互测试 + 实机截图 + 真实键盘注入 + 紧凑窗口布局检查 |

- scope 之外不跑测试（例如纯文档、脚本、注释改动）；用户明确要求时可以单独运行。
- `headless` 不创建 Qt/QApplication，不走桌面/离屏路径；独立二进制
  `qimen_headless` 不链接 Qt。其边界见 [`HEADLESS-RAW.md`](HEADLESS-RAW.md)。
  `headless` 是 Agent 自维护接口，用户默认不参与；不要要求用户运行或验收它。
- 只要 `libqimen` 的行为或 API 变化，Agent 除对应的 `core`/`abi` 外还要运行
  `headless` 并同步其字段、schema 与测试；公共头/字段变化时 `abi` 已包含
  `headless`，内部行为变化则自行补跑 `headless`，确保 Agent 调试通道与引擎
  保持一致。
- 非 desktop scope 走 CTest 标签（`ctest -L <label>`），由
  `tools/test_on_demand.sh` 包装；不要直接假设需要全量 `ctest`。
- 构建目录默认 `build/`，可用 `QIMEN_TEST_BUILD_DIR` 覆盖。
- `tools/fast_cycle.sh` 只构建，不再顺带跑 `ctest`。

## 3. desktop scope

### 3.1 前置条件

- 当前有活动的 KDE Plasma 6 Wayland 会话（KWin、`WAYLAND_DISPLAY`、用户总线）；
- `spectacle`、`ydotool`、`ydotoold`、`python3` + `python-gobject`；
- `/dev/uinput` 对当前用户可写（`input` 组/ACL；`getfacl /dev/uinput` 可查）；
- 已构建 `qimen_app` 与 `qimen_ui_interaction_tests`。

DSH 以系统服务运行时不在桌面会话里：`test_on_demand.sh desktop` 会显式设置
`XDG_RUNTIME_DIR=/run/user/<uid>` 与用户总线，通过
`systemd-run --user --collect --wait --pipe` 进入用户会话，继承
`WAYLAND_DISPLAY`、`XDG_SESSION_TYPE=wayland`、`XDG_CURRENT_DESKTOP=KDE` 等。

运行期间**测试窗口会短暂出现在用户桌面上并抢占键盘焦点**；仅在按需确认后运行。
不触发 XDG portal 授权对话，不读取用户正在运行的应用实例/配置。

### 3.2 实际链路

1. **隔离**：测试进程使用临时 `HOME`、`XDG_CONFIG_HOME`、`XDG_DATA_HOME`、
   `XDG_CACHE_HOME` 和临时 `XDG_RUNTIME_DIR`；临时 runtime 内放一个指向真实
   Wayland socket 的符号链接（保持真实输出），DBus 仍连接真实会话总线。
   因此不会碰到用户已运行的 qimen_app 配置、历史或
   `$XDG_RUNTIME_DIR/yinpanqimen/instance.varlink` 单实例 socket。
2. **窗口查找/激活**：`tools/kwin_window.py` 通过 KWin `/Scripting` 临时加载脚本，
   用 `workspace.windowList()` 按 PID 查找窗口、`workspace.activeWindow = ...`
   激活，结果经 `callDBus` 回传。
3. **截图**：`spectacle -b -n -a -e -S -o <file>` 用 KDE 已授权的后台模式抓活动
   窗口（真实合成器输出、真实缩放）。抓的是应用内容，不含窗口装饰/阴影。
4. **真实输入注入**：按需启动私有 `ydotoold --socket-path=<临时 socket>`
   （`YDOTOOL_SOCKET`，权限 0600），用 `ydotool key` 注入 Linux input 事件码：
   - `Ctrl+S` 必须打开保存对话框（KWin 窗口列表出现标题含“保存到历史”的窗口）；
   - 抓取该对话框后注入 `Esc`，窗口必须从 KWin 列表消失。
   用完立即停止 `ydotoold`；不启用常驻用户服务。
5. **qt-ui-interaction**：在真实 Wayland QPA（`QT_QPA_PLATFORM=wayland`）下运行
   `qimen_ui_interaction_tests`（同样的隔离环境）。测试进程禁用 Qt 原生文件对话框
   （`AA_DontUseNativeDialogs`），使文件对话框测试可以接管 `QFileDialog` 控件；
   生产应用不受影响。
6. **紧凑布局**：KWin 脚本把窗口内容压到 1200×700（时盘与命理页，后者覆盖
   顶栏时间选择器/性别框碰撞）、1256×672（1920×1080@150% 的最低逻辑工作区
   减去预留）与 1256×672 Mini，验证顶栏、信息条、对话框/主窗口的尺寸适配
   不会溢出、裁切或重叠。与真实 1080p 显示器的区别见
   [`HIDPI-SCALING.md`](HIDPI-SCALING.md)。
7. 自动生成的截图/日志写入：

   ```text
   .tmp/desktop/<YYYYMMDD-HHMMSS>/
     pan-1-shi.png ... pan-6-mingli.png
     dark-pan-1.png
     mini.png
     mini-full.png
     layout-1200x700-shi.png
     layout-1200x700-mingli.png
     layout-1256x672-mingli.png
     layout-1256x672-mini-shi.png
     input-save-dialog.png
     qt-ui-interaction.log
     pan-*.log / layout-*.log / ydotoold.log / input.log
   ```

   `.tmp/` 不提交；需要留档的截图由维护者挑选。

### 3.3 选项与范围

- `--only screens`：只跑真实截图（六盘型、深色、Mini、mini→full）；
- `--only input`：只跑 ydotoold 真实注入验证；
- `--only qt`：只跑真实 Wayland 下的 Qt UI 交互测试（19 项，含几何适配、
  帮助对话框缩小、最小窗口碰撞、信息条四柱居中、心盘交互与文案测试）；
- `--only layout`：只跑 1200×700 / 1256×672 的紧凑布局截图检查（含 Mini）；
- 默认四部分全跑，互不阻断汇总失败；任何一项失败退出码非 0。
- 目前只做键盘注入（`Ctrl+S`/`Esc`）；尚未加入鼠标绝对坐标注入和 XDG portal
  RemoteDesktop 注入。KWin 6 的 Wayland 会话不支持 `wtype`（无
  `zwp_virtual_keyboard_v1`），`xdotool` 只适用于 X11。

## 4. 旧测试的迁移

- 删除 CTest 中的 6 个 `qimen_ui_smoke_*` 与 `qimen_ui_smoke_mini_full`
  （原 `QT_QPA_PLATFORM=offscreen` + `--screenshot`）；真实截图由 desktop scope 的
  Spectacle 链路替代。
- `qimen_ui_interaction_tests` 不再注册进 CTest，也不再带 offscreen 环境；
  由 `test_on_demand.sh desktop` 在真实会话里运行。
- CTest 只保留非 GUI 测试，标签包括 `abi`、`core`、`app`、`headless`。
- 应用 `--screenshot` / `--theme-dump` 只保留为开发期离屏预览便利参数，
  明确不是测试/验收手段，任何测试不得依赖它们。

## 5. 相关文件

- [`tools/test_on_demand.sh`](../tools/test_on_demand.sh)：scope 入口与会话引导；
- [`tools/desktop_test.py`](../tools/desktop_test.py)：真实桌面验收编排；
- [`tools/kwin_window.py`](../tools/kwin_window.py)：KWin 窗口查找/激活；
- [`app/screen_fit.h`](../app/screen_fit.h)：顶层窗口/对话框的逻辑屏幕适配；
- [`docs/XDG-DESKTOP-TESTING.md`](XDG-DESKTOP-TESTING.md)：调研记录、工具对比与来源。
