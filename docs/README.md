# 文档索引

> 项目文档按“当前规范 / 决策记录 / 历史归档”分层。
> 同一事实只在一处维护，其它文档只链接，不复制。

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

## 决策与历史

| 文档 | 性质 |
|---|---|
| [`decisions/ADR-UI-PURITY.md`](decisions/ADR-UI-PURITY.md) | UI 纯化决策记录；L1/L2 已完成 |
| [`archive/AUDIT-WAYLAND-VULKAN.md`](archive/AUDIT-WAYLAND-VULKAN.md) | 2026-12-14 强制基线审核快照 |
| [`archive/NATIVE-TEXT-POC.md`](archive/NATIVE-TEXT-POC.md) | 文本栈 POC 数据与结论 |

## 约定

- **支持范围/目标用户**：README 给结论，AGENTS 给硬约束；其它文档不重复。
- **版本/工具链**：只在 `ENVIRONMENT.md` 维护，README 只给链接。
- **构建验证**：只在 `AGENTS.md` / `CONTRIBUTING.md` 维护。
- **架构与模块**：只在 `ARCHITECTURE.md` 维护。
- **历史材料**：必须带“历史归档”标记，不修改原始结论，只补当前入口。
- **截图**：放在 `docs/screenshots/`；开发期临时截图放 `.tmp/`，不提交。
