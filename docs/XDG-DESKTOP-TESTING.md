# XDG 真实桌面测试调研

> 状态：调研完成，测试流程改造方案待用户确认（2026-12-15）。
>
> 对应项目现象：现有 UI 测试依赖 `QT_QPA_PLATFORM=offscreen` 与应用的
> `--screenshot`（`QWidget::grab()` + 软件背景），而本机真实输出是
> 2560×1440、缩放 1.5（逻辑 1707×960）。离屏渲染是逻辑尺寸、1x、软件背景，
> 不能反映用户实际看到的字体与分数缩放、原生 Wayland/Vulkan 背景、窗口激活
> 与 XDG 桌面集成。

## 1. 结论摘要

1. DSH 以系统服务运行（`system.slice/dsh-web.service`），当前进程不继承
   桌面会话环境；只要显式设置 `XDG_RUNTIME_DIR` 与用户总线，再用
   `systemd-run --user`，就能完整继承用户会话环境（已验证）。
2. 不再用离屏截图/离屏 UI 测试作为验收；UI 测试在真实 Wayland 会话中运行，
   测试窗口会短暂出现在用户桌面上。
3. 截图：`spectacle -b -n -o`（或 `-a` 活动窗口）无需授权对话、已是 KWin
   授权调用方；XDG portal Screenshot 是标准路线，但本机 frontend 只有 v2
   （不暴露活动窗口目标），且默认首次需要“Ask Once”授权；直接调用 KWin
   `ScreenShot2` 需要受限接口 `.desktop` 声明，等于给该可执行文件截图权限。
4. 输入注入：`ydotool`（uinput，需按需启动 `ydotoold`）是 KDE Wayland 上
   可行的真实输入注入路径；`wtype` 在本机 KWin 上实测被拒绝
   （“Compositor does not support the virtual keyboard protocol”）；`xdotool`
   只适用于 X11；XDG portal RemoteDesktop（KDE 后端已实现）是标准化路线，
   但需要授权/预授权与更多实现。
5. 窗口查找与激活走 KWin Scripting D-Bus（kdotool 的做法）；KWin 没有
   “列出窗口”的普通 D-Bus 方法，`/KWin.getWindowInfo(uuid)` 需要先有 UUID。
6. 测试流程改为按需、分 scope：不再每次改动后跑全量 `ctest`；只有
   `libqimen` 公共 ABI 变化才触发回归组；UI 验收单独按需启动。

## 2. 已验证的本机事实

### 2.1 进程与用户会话

- DSH 进程：`/usr/bin/dsh web ...`，cgroup 为
  `/system.slice/dsh-web.service`；环境里没有 `XDG_RUNTIME_DIR`、
  `DBUS_SESSION_BUS_ADDRESS`、`WAYLAND_DISPLAY`、`DISPLAY`，不属于任何
  logind 会话。
- 用户会话：`loginctl` session 4，`Type=wayland`、`Active=yes`、
  `State=active`，tty7。
- 用户管理器环境（`systemctl --user show-environment`）已有：
  `WAYLAND_DISPLAY=wayland-1`、`XDG_SESSION_TYPE=wayland`、
  `XDG_CURRENT_DESKTOP=KDE`、`XDG_RUNTIME_DIR=/run/user/1000`、
  `DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/1000/bus`、
  `KDE_SESSION_VERSION=6`、`QT_WAYLAND_RECONNECT=1`。
- 已验证下面两行即可从系统服务连到用户管理器，且 `systemd-run --user`
  起来的进程完整继承 `WAYLAND_DISPLAY` 等会话变量：

  ```bash
  export XDG_RUNTIME_DIR=/run/user/1000
  export DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/1000/bus
  systemd-run --user --collect --wait --pipe /usr/bin/env
  ```

- 用户管理器环境只有一份，不是单独的测试会话；测试进程会与用户桌面共用
  键盘焦点、显示输出与 DBus。

### 2.2 显示与缩放

`kscreen-doctor -o`：输出 `DP-3`，物理 2560×1440，`Geometry: 0,0 1707x960`，
`Scale: 1.5`。真实桌面 UI 必须以这套输出为准；离屏截图不能代表真实观感。

### 2.3 本机工具与接口

| 工具/接口 | 本机状态 | 说明 |
|---|---|---|
| KWin | 6.8.4 | `org.kde.KWin`、`org.kde.KWin.ScreenShot2` (v5)、`/Scripting` 均在 |
| xdg-desktop-portal | 1.22.1 + kde 6.8.4 | `org.freedesktop.portal.Desktop` 在总线 |
| Spectacle | 6.8.4 | CLI 与 `org.kde.Spectacle` D-Bus 均可用；已声明受限接口 |
| ydotool / ydotoold | 1.0.4 | 已安装；用户单元存在，当前未运行；`/dev/uinput` 已授权给 wrz |
| wtype | 0.4 | 已安装，但 KWin 不支持 `zwp_virtual_keyboard_v1`（见下） |
| xdotool | 已安装 | 仅 X11；原生 Wayland 窗口不可用 |
| kdotool | 未安装 | KWin scripting 做窗口控制，输入仍需 ydotool |
| grim / wlrctl | 已安装 | 依赖 wlroots 协议；KWin 不适用（未实跑） |
| libportal / libei | 0.11 / 1.6 | 已安装，可写 portal RemoteDesktop 客户端 |
| Python | python-gobject 可用 | 可用 `Gio` 调 D-Bus（含 fd 传递） |
| flatpak CLI | 已安装 | 可用于 KDE portal 预授权命令 |

### 2.4 截图路线

**A. Spectacle 后台模式（KDE 原生）**

- CLI 参数（`spectacle --help` 实测）：`-b --background`、`-n --nonotify`、
  `-o <file>`、`-f`、`-m`、`-a --activewindow`、`-d <ms>`、`-p`、`-e`、`-S`。
- D-Bus 接口 `org.kde.Spectacle`（`gdbus introspect` 实测）：
  `FullScreen`、`CurrentScreen`、`ActiveWindow`、`WindowUnderCursor`、
  `RectangularRegion` 等，均为 `NoReply`，结果通过 `ScreenshotTaken(s)` /
  `ScreenshotFailed(s)` 信号返回。
- 无需 portal 授权对话：它的 desktop 文件声明了
  `X-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2`。
- 可抓当前屏幕、全屏、活动窗口；抓任意窗口需先把目标激活，或改用
  ScreenShot2 的窗口接口。
- 这是 KDE 桌面工具，不是 XDG portal；对外依赖 KWin。

**B. XDG portal Screenshot**

- 本机 portal 属性：`org.freedesktop.portal.Screenshot.version = 2`，
  `AvailableTargets = 0`；本机接口 XML 文档包含 v3 的 `target`（活动窗口等），
  但运行中的 portal 没有暴露 v3，调用不能依赖 `target`。
- 结果经 `org.freedesktop.portal.Request.Response` 的 `uri` 返回。
- KDE 权限：默认为 “Ask Once”，首次截图需要用户在授权对话框确认，之后记住；
  可在系统设置的“应用权限”里改为总是询问/撤销。截图没有找到类似
  remote-desktop 的文档化预授权类型。
- host 应用（非 flatpak/snap）的 app_id 来自 XDG Portal Registry 或 systemd
  单元名（XDG 规范要求 `app-<desktop-id>.service`）；不在这些来源中时
  app_id 为空。Registry 接口 `org.freedesktop.host.portal.Registry` (v1) 本机
  可用。

**C. KWin ScreenShot2 直连**

- 对象 `/org/kde/KWin/ScreenShot2`，接口 `org.kde.KWin.ScreenShot2`，v5。
  方法：`CaptureWorkspace`、`CaptureActiveScreen`、`CaptureActiveWindow`、
  `CaptureArea`、`CaptureScreen`、`CaptureWindow`、`CaptureInteractive`。
  选项含 `include-cursor`、`native-resolution`（来自接口 XML 文档）。
- 调用者限制：KWin 要求 `/proc/<pid>/exe` 与某个声明了
  `X-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2` 的 desktop 文件的
  `Exec=` 首段匹配。本机只有 portal-KDE、plasmashell、spectacle 声明了该限制
  接口（`grep` `/usr/share/applications` 实测）。kwin-mcp 文档描述了同样的
  机制，未在本地实跑验证。
- 直接调用可获得窗口 UUID 级截图、区域、原生分辨率；代价是必须新增一个
  受限接口 desktop 声明，相当于给该可执行文件截图权限。

### 2.5 输入注入路线

**A. ydotool + ydotoold**

- 实测无 daemon 时：连接 `/tmp/.ydotool_socket` 失败，提示先启动 `ydotoold`；
  可用 `YDOTOOL_SOCKET` 指定 socket，`ydotoold --socket-path` 可设路径。
- `/dev/uinput`：`crw-rw----+ root input`，ACL 中 `user:wrz:rw`；当前用户
  属于 `input` 组。用户级 systemd 单元 `/usr/lib/systemd/user/ydotool.service`
  存在但未运行。
- 通过 uinput 注入内核输入事件，不经过 Wayland 协议权限模型；对 KWin 有效，
  但需要显式按需启动、用完停止；权限范围较大（能注入全局键盘鼠标）。
- 建议测试运行时启动私有 `ydotoold --socket-path=<临时 socket> --socket-perm=0600`
  （或至少专用 socket），避免常驻用户服务。

**B. XDG portal RemoteDesktop**

- 本机 frontend 版本 2，`AvailableDeviceTypes = 7`（键盘+指针+触摸）；KDE
  后端实现了 `org.freedesktop.impl.portal.RemoteDesktop`。
- 方法：`CreateSession` → `SelectDevices` → `Start`（授权步骤）→
  `NotifyKeyboardKeycode` / `NotifyKeyboardKeysym` / `NotifyPointer*`；
  也可 `ConnectToEIS` 交给 libei。
- KDE 权限：“Ask Once”；官方文档支持预授权类型 `remote-desktop`
  （`flatpak permission-set kde-authorized remote-desktop <app_id> yes`，
  Plasma 6.3+）；host 应用 app_id 同样来自 Registry 或 systemd 单元名。
- 这是标准化、受权限约束的 XDG 路线；代价是首次授权、session 生命周期与
  app_id 挂接，测试工具本身也要有稳定的应用身份。

**C. 不可用**

- `wtype` 在本机真实会话实测报错：
  `Compositor does not support the virtual keyboard protocol`。KDE 有未实现的
  protocol 需求（KWin bug 497774 / 502882），不能作为测试输入工具。
- `xdotool` 只对 X11/XWayland 有效；本项目原生 Wayland 窗口不可用。
- KWin `/VirtualKeyboard` D-Bus 接口只控制屏幕键盘（visible/active/mode），
  不提供任意按键注入。
- `wlrctl`、`grim` 走 wlroots 协议，KWin 不适用。

### 2.6 窗口查找与激活

- KWin D-Bus `/Scripting`（`org.kde.kwin.Scripting`）：`loadScript(path[, name])`
  返回脚本 id、`start()`、`unloadScript(name)`；每个脚本对象在
  `/Scripting/Script<id>` 上提供 `run()` / `stop()`。
- kdotool 0.3.0 源码显示其做法：临时生成 KWin 脚本 → `loadScript` →
  `/Scripting/Script<id>.run` → 脚本用 `callDBus` 把结果发回调用方的临时
  D-Bus 名字 → `unloadScript`。窗口对象属性包括 `internalId`（UUID）、
  `caption`、`resourceClass`、`pid`、`x/y/width/height`。
- KWin `/KWin.getWindowInfo(uuid)` 返回 `a{sv}`；`/KWin` 没有窗口列表方法，
  `queryWindowInfo` 需要用户点选窗口，不适合自动化。
- KWin 是无焦点自成激活的 Wayland 合成器，测试窗口的激活需要 KWin 脚本
  （`workspace.activeWindow = ...` 一类）或用户在桌面上点击。
- 结论：用 KWin 脚本工具（可自己写最小助手，或安装 kdotool）查找/激活
  被测窗口；输入注入与截图由上面的工具负责。

## 3. 测试流程改造建议（待确认）

### 3.1 规则

- 不再把 `ctest` 全量当每次改动的默认步骤；`tools/fast_cycle.sh` 目前会
  无条件跑 `ctest`，应改为只构建或提供显式开关。
- 按改动范围按需启动：
  - `abi`：仅当 `libqimen` 公共头/类型/枚举/ABI 变化时跑 ABI 文档门禁与
    回归组；
  - `core`：`libqimen` 内部算法变化时跑相关单测/对拍；
  - `app`：应用服务、持久化、会话状态变化时跑 `qimen_app_tests`；
  - `desktop`：UI/视觉/交互变化时，在真实 Wayland 会话中按需运行；
  - 仅文档/脚本改动：不跑测试。
- UI 验收不再使用 `QT_QPA_PLATFORM=offscreen`、`--screenshot`、`QWidget::grab()`；
  改为用户桌面上的真实窗口 + 合成器输出截图。

### 3.2 现有测试的对应改造

- 删除或停用 6 个 `qimen_ui_smoke_*` 与 `qimen_ui_smoke_mini_full` CTest
  （`tests/CMakeLists.txt` 中显式 `QT_QPA_PLATFORM=offscreen` + `--screenshot`）。
- `qimen_ui_interaction_tests` 去掉离屏环境，按需在真实 Wayland 会话中运行；
  内部 QTest 事件注入只能验证应用行为，不能替代系统级真实输入注入，
  需要另加一条外部注入链路（或用户确认这部分需求）。
- 新增按需桌面脚本（示例，待确认）：
  1. 检测并连接用户会话（`XDG_RUNTIME_DIR`、用户总线、wayland、KDE）；
  2. 用 `systemd-run --user` 在真实会话中启动被测应用/测试；
  3. KWin 脚本查找并激活目标窗口；
  4. Spectacle 后台或 XDG portal 截图；
  5. 需要时启动私有 `ydotoold`，用 ydotool 注入真实输入后停止；
  6. 清理临时脚本、实例、进程、socket，输出截图/日志到 `.tmp/`。
- 测试实例要与用户正在运行的应用隔离：当前单实例 socket 位于
  `$XDG_RUNTIME_DIR/yinpanqimen/instance.varlink`，且配置/历史在用户文档目录。
  可考虑临时 `HOME`/配置目录 + 应用测试开关（如跳过单实例）或临时
  `XDG_RUNTIME_DIR` 配合绝对路径 `WAYLAND_DISPLAY`（后者需实测 libwayland
  是否接受绝对路径）。这一项是实现前必须确认的边界。

### 3.3 需要用户决定

1. 截图路线选哪条：Spectacle 后台模式（无授权弹窗、KDE 专用）／XDG portal
   Screenshot（标准、首次 Ask Once、本机 v2 无活动窗口目标）／受限接口的
   KWin ScreenShot2 助手（最精确但要新增权限声明）？
2. 输入注入选哪条：ydotool（真实、无弹窗、绕过 compositor 权限模型）／
   XDG portal RemoteDesktop（标准、需授权/预授权、实现更重）／不做系统级
   输入注入、仅保留应用内 QTest 交互？
3. 测试启动形式：CTest 标签 + 按 scope 的显式命令，还是新增一个
   `tools/test_on_demand.sh <scope>` 统一入口？
4. 现有离屏 UI smoke 是删除并由真实桌面截图脚本替代，还是保留为不默认运行
   的开发工具？

## 4. 关键来源

- KWin ScreenShot2 接口 XML（含受限接口说明、`include-cursor` /
  `native-resolution` 选项）：
  <https://lxr.kde.org/source/plasma/kwin/src/effects/screenshot/org.kde.KWin.ScreenShot2.xml?v=stable-kf5-qt5>
- ScreenShot2 调用者限制（kwin-mcp 文档，说明 `/proc/<pid>/exe` 与 desktop
  `Exec=` 匹配机制）：<https://pypi.org/project/kwin-mcp/>
- xdg-desktop-portal Screenshot 文档（options / v3 target）：
  <https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Screenshot.html>
- KDE portal 权限配置说明（Ask Once、应用权限页）：
  <https://planet.kde.org/david-redondo-2025-09-04-configuring-portal-permissions-in-plasma/>
- KDE XDG portal 预授权（Plasma 6.3+，`kde-authorized`、`remote-desktop`）：
  <https://develop.kde.org/docs/administration/portal-permissions/>
- Host App Registry（app_id 注册）：
  <https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.host.portal.Registry.html>
- wtype 在 KWin 不可用（KDE bug）：
  <https://bugs.kde.org/show_bug.cgi?id=497774>、
  <https://bugs.kde.org/show_bug.cgi?id=502882>
- kdotool（KWin scripting 窗口控制，源码与 README）：
  <https://github.com/jinliu/kdotool>、
  <https://docs.rs/kdotool/0.3.0/src/kdotool/lib.rs.html>
- ydotool：<https://github.com/ReimuNotMoe/ydotool>
- 外部输入注入/portal 客户端先例（libei、RemoteDesktop）：
  <https://github.com/cushycush/wdotool>
