# 贡献指南

> 本项目的硬约束、支持边界与核心坑以 [`AGENTS.md`](AGENTS.md) 为准；
> 版本基线以 [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md) 为准。
> 本文只说明开发流程，不重复技术基线。

## 开发前

1. 阅读 [`AGENTS.md`](AGENTS.md) 与 [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)；
2. 运行 `./tools/check_versions.sh --strict`；落后先 `pacman -Syu`；
3. 若涉及 UI/渲染，先看 [`docs/rendering/WAYLAND-VULKAN.md`](docs/rendering/WAYLAND-VULKAN.md)。

## 修改

- `libqimen` 只放领域规则，保持零 Qt；
- `app` 只做布局、颜色、字体、动画、绘制；
- 不新增 HTML/QSS/QML/WebEngine、`QMessageBox`/`QInputDialog`；
- 不重新引入 X11/xcb、QRhiWidget、QVector、Qt 6.12 弃用 API；
- 新运行时依赖、算法口径变化、平台行为变化，先说明理由与影响。

## 构建与测试

```bash
cmake -S . -B build -G Ninja
cmake --build build -j8
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
./tools/check_versions.sh --strict
```

测试按需启动，规则与完整选项见 [`docs/TESTING.md`](TESTING.md)：

```bash
./tools/test_on_demand.sh core        # libqimen 内部算法变化：单测 + 对拍
./tools/test_on_demand.sh app         # 应用服务/持久化变化
./tools/test_on_demand.sh abi         # 仅 libqimen 公共 ABI 变化：ABI 门禁 + core + app
./tools/test_on_demand.sh desktop     # UI/视觉/交互：真实 KDE Wayland 会话，按需启动
```

- 不在每次改动后自动跑全量回归；只有公共 ABI 变化触发 `abi` 回归组；
- 不用 `QT_QPA_PLATFORM=offscreen`、应用 `--screenshot` 或离屏 smoke 作为
  UI 测试/验收；`desktop` 需要活动 KDE Plasma 6 Wayland 会话、`spectacle`、
  `ydotool`/`ydotoold`、`python-gobject` 与可写 `/dev/uinput`，缺一失败不回退；
- `desktop` 运行期间测试窗口会短暂出现在用户桌面上，生成的真实截图/日志在
  `.tmp/desktop/<时间戳>/`（不提交）。

测试范围：

- `tests/unit`：核心单测、C++26 库特性、`parse_gongli` 随机/变异性质测试与
  公共 API 并发一致性回归（`QIMEN_STRESS_THREADS`/`QIMEN_STRESS_ITERS` 可加压）；
- `tests/app`：历史/存档、会话状态与 `HistoryEntry::fromJson` 模糊性质测试；
- `tests/ui`：真实 Wayland QPA 下的 QtTest 交互回归（主题、山向角度、心盘弹窗、
  金口诀、历史保存/加载、文件对话框存档与历史导入导出、单实例激活，以及
  `help_text::parse` 性质测试）；由 `desktop` scope 按需启动，不注册进 CTest；
- `tests/python`：ABI 生成器字段解析回归（`qimen_abi_docs_selftest`）；
- `tests/oracle`：由旧 JS 独立实现冻结的规则样例对拍（时盘、刻盘、山向、穿壬、
  命理、神煞、金口诀）；
- `tests/fuzz`：Clang/libFuzzer 目标（`parse_gongli`、`HistoryEntry::fromJson`），
  需显式开启 `QIMEN_BUILD_FUZZERS` 并关闭 APP/TESTS；
- `desktop` scope：真实会话中按需运行六盘型/深色/mini→full 的 Spectacle
  活动窗口截图、`ydotool` 注入 `Ctrl+S`/`Esc` 验证，以及 Qt UI 交互测试；
- 原生 Wayland 人工验收：用户从 XDG `.desktop` 图标启动安装版应用；
  xcb 启动必须失败；原生背景颜色用真实桌面截图采样，不用 `--screenshot` 代替。

可选按需检查（不属于每次改动的默认流程）：

```bash
./tools/run_sanitizers.sh tsan          # TSan；默认 8 线程 × 200 轮
./tools/run_sanitizers.sh asan-ubsan    # ASan+UBSan；--full 可跑全部非 GUI 测试
cmake -S . -B build-fuzz -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DQIMEN_BUILD_APP=OFF -DQIMEN_BUILD_TESTS=OFF -DQIMEN_BUILD_FUZZERS=ON
python3 tools/eop_astronomy_check.py    # 需先拉取 EOP/闰秒数据
python3 tools/swiss_precision_check.py --swiss-src /tmp/swisseph-src  # 外部 Swiss 验收
```

## 提交

- 一次提交只做一类改动；
- 中文提交信息；
- UI/领域边界变化同步更新文档；
- 不提交开发期外部数据、临时截图或第三方私有代码；
- 项目 MIT，第三方许可文件保留。

## 许可

- 项目以 MIT 许可发布；提交贡献即表示同意该贡献以 MIT 许可并入本项目；
- `licenses/`、`libqimen/third_party/tyme4cpp/LICENSE` 等第三方版权与许可声明
  （tyme4cpp 的独立仓库许可见
  [`LICENSE`](https://github.com/wrz1911/tyme4cpp/blob/main/LICENSE)）
  必须保留；
- 不要提交来源不明、无许可或与现有许可不兼容的代码、数据、参考站点资源。

## 文档

- 写文档前先看 [`docs/README.md`](docs/README.md)；
- 同一事实只维护一次，其它文档链接；
- 历史材料/ADR/开发笔记不进项目仓库，统一放 data 分区。
