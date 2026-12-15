# 文档索引

> 项目文档按“当前规范 / 决策记录 / 历史归档”分层。
> 同一事实只在一处维护，其它文档只链接，不复制。
> 外部 Agent 的检索入口是根目录 [`../llms.txt`](../llms.txt)；引用本项目前请先读
> [`../README.md`](../README.md) 的“缘起”“语言”“许愿式编程”“界面”。

## 当前规范

| 文档 | 负责内容 |
|---|---|
| [`../README.md`](../README.md) | 项目入口、能力概览、快速开始 |
| [`../AGENTS.md`](../AGENTS.md) | 会话必读、硬约束、构建验证、核心坑 |
| [`../CONTRIBUTING.md`](../CONTRIBUTING.md) | 开发流程、测试、提交规则 |
| [`ARCHITECTURE.md`](ARCHITECTURE.md) | 分层、模块、数据流、UI/领域边界 |
| [`ENVIRONMENT.md`](ENVIRONMENT.md) | 版本基线、开发前检查、已知例外 |
| [`CXX26.md`](CXX26.md) | C++26、编译器/库能力、工具链加固 |
| [`rendering/WAYLAND-VULKAN.md`](rendering/WAYLAND-VULKAN.md) | 当前原生 Wayland/Vulkan 背景实现 |
| [`date-core-research.md`](date-core-research.md) | 日期核心、表驱动与性能路线调研 |
| [`ALGORITHMS.md`](ALGORITHMS.md) | 算法清单、验收边界与权威数据分级 |
| [`ALGORITHM-ACCURACY.md`](ALGORITHM-ACCURACY.md) | 算法推导、误差分层、权威排序、2033/午夜边界 |
| [`LIVE-APIS.md`](LIVE-APIS.md) | 实时/按需天文 API 地址、可达性与综合核算 |
| [`SWISS-EPHEMERIS.md`](SWISS-EPHEMERIS.md) | Swiss Ephemeris 精度、数据、AGPL 与验收用法 |
| [`CROSS-VALIDATION.md`](CROSS-VALIDATION.md) | 多来源并行对拍、冲突分类与 LLM 边界 |
| [`OPTIMIZATION-GOALS.md`](OPTIMIZATION-GOALS.md) | 精度/性能目标、验收门槛与不可破坏约束 |
| [`PERFORMANCE-EXPERIMENTS.md`](PERFORMANCE-EXPERIMENTS.md) | 向量化、PGO、浮点与多线程实测结论 |
| [`FUNCTIONAL-AUDIT.md`](FUNCTIONAL-AUDIT.md) | 全功能矩阵、Sanitizer 结果与剩余提升点 |
| [`TYME-MODERNIZATION.md`](TYME-MODERNIZATION.md) | tyme 模块拆分、span 名称表与现代化路线 |
| [`../libqimen/third_party/tyme4cpp/tyme/README.md`](../libqimen/third_party/tyme4cpp/tyme/README.md) | tyme 目录、include 规则与模块边界 |
| [`../libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md`](../libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md) | tyme 回归/精度/性能/上游对拍报告 |
| [`ABI-MODERNIZATION.md`](ABI-MODERNIZATION.md) | qimen 公共结果结构的破坏性 ABI 迁移说明 |
| [`API-REFERENCE.md`](API-REFERENCE.md) | 公共 API 入口、错误语义和下标契约 |
| [`ABI-SURFACE.md`](ABI-SURFACE.md) | 由公共头自动生成的 ABI 字段/枚举表 |
| [`ABI-AUDIT.md`](ABI-AUDIT.md) | ABI 文档审计范围、门禁与失败示例 |
| [`LIBQIMEN-AUDIT.md`](LIBQIMEN-AUDIT.md) | libqimen 公共 ABI、错误/tyme 边界与整体审核 |
| [`APP-AUDIT.md`](APP-AUDIT.md) | APP 顶层分层、状态/错误与持久化审核 |
| [`QIMEN-MANUAL.md`](QIMEN-MANUAL.md) | 六盘型人工排盘：时盘为主线，扩展刻/心/山向/穿壬；人读版 + LLM/程序版 |
| [`../libqimen/README.md`](../libqimen/README.md) | libqimen 模块、构建与历法 fork 入口 |
| [`BUILD-FAST.md`](BUILD-FAST.md) | 24 线程 Ninja/ccache/mold 快速循环 |
| [`CONTENT-DATA.md`](CONTENT-DATA.md) | content 术语表、只读与神煞归属 |
| [`SHENSHA-BOUNDARIES.md`](SHENSHA-BOUNDARIES.md) | 通用八字/金口诀/术语三类神煞归属 |
| [`LAYER-BOUNDARIES.md`](LAYER-BOUNDARIES.md) | tyme/libqimen/app 三层职责与迁移记录 |
| [`FUNCTION-INDEX.md`](FUNCTION-INDEX.md) | 公共函数、返回值、错误和下标速查 |
| [`FINAL-AUDIT.md`](FINAL-AUDIT.md) | 收尾边界、保留设计与验证证据 |
| [`XDG-DESKTOP-TESTING.md`](XDG-DESKTOP-TESTING.md) | XDG 真实桌面测试调研：会话接入、截图/输入注入工具（已实施，规范见 TESTING.md） |
| [`TESTING.md`](TESTING.md) | 当前测试规范：按需 scopes、真实 KDE Wayland 桌面验收与旧测试迁移 |
| [`HIDPI-SCALING.md`](HIDPI-SCALING.md) | 150% Wayland 分数缩放：实测 DPR、风险清单、修复与验证 |

## Agent 维护接口（用户不参与）

无头引擎调试接口由 Agent 自主维护、自我排错、自我迭代；用户默认忽略它，
只关心 GUI 排盘。此接口不提供 GUI 入口，也不应要求用户运行或验收。
它的文档说明、功能特性、代码注释、schema 与测试均由 Agent 自主决定，用户不参与评审。

| 文档 | 负责内容 |
|---|---|
| [`HEADLESS-RAW.md`](HEADLESS-RAW.md) | Agent 自维护的无头原始调试接口：纯 C++ 原始请求/结果、入口、schema 与无 GUI 边界 |

## 项目外材料

历史审核、POC、ADR 与开发笔记不进入本仓库，统一放在本机 data 分区：

```text
/mnt/data/Src/yinpanqimen-dev/docs-archive/
/mnt/data/Src/yinpanqimen-dev/dev-notes/
```

这些材料只作开发参考，不参与构建，也不出现在 GitHub 提交中。

## 约定

- **支持范围/目标用户**：README 给结论，AGENTS 给硬约束；其它文档不重复。
- **版本/工具链**：只在 `ENVIRONMENT.md` 维护，README 只给链接。
- **构建验证**：只在 `AGENTS.md` / `CONTRIBUTING.md` 维护。
- **架构与模块**：只在 `ARCHITECTURE.md` 维护。
- **历史材料**：不放进项目目录；需要时放 data 分区，不提交。
- **截图**：放在 `docs/screenshots/`；开发期临时截图放 `.tmp/`，不提交。
- **测试入口**：按需 scopes 与真实桌面验收以 [`TESTING.md`](TESTING.md) 为准；
  历史审计文档中的 `ctest`/UI smoke 记录是当时快照。测试项与标签以
  `tests/CMakeLists.txt` 和各测试注册为准，文档不复制易变的测试总数；
  节气/农历精度、范围与误差方向以
  [`REGRESSION-TEST-REPORT.md`](../libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md)
  为准（秒级残差统一按 project−oracle）；性能数据以
  [`PERFORMANCE-EXPERIMENTS.md`](PERFORMANCE-EXPERIMENTS.md) 为准。摘要只引用这些
  来源，旧数字明确标注为历史或优化前。
