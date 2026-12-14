# libqimen

阴盘奇门遁甲的 **C++ 核心库**：历法桥、术数常量、数据模型、排盘引擎与内容数据。
**不依赖 Qt**，可被 Qt Widgets 前端、命令行工具或其他语言绑定复用。

> 应用层（`app/`）是 Qt Widgets 桌面程序；本库只负责“算”，不负责“画”。
> 当前状态见 [`../docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md)。

## 模块

```
include/qimen/
├── types.h              盘型/五行/四害/民用时间
├── utf8.h               UTF-8 码点工具
├── format.h             不依赖 locale 的格式化
├── constants/           名称表、五行/四害/八神/长生/外圈/神煞规则
├── model/               ChartRequest / ChartResult / PalaceData / ChartData
├── time/tyme_bridge.h   历法库隔离层
├── engine/              ChartEngine / ChartDataFactory / 山向 / 穿壬 / 命理 / 金口诀
├── analysis/            命理视图选择（大运/流年/流月/流日/流时）
└── content/             宫位详解、术语释义、排版
```

设计原则：

- **无 Qt**：不 include 任何 Qt 头文件；字符串统一 UTF-8 `std::string`；
- **值语义**：模型可拷贝；UI 侧用 `std::shared_ptr<const ChartData>` 共享只读盘；
- **错误可区分**：算法入口返回 `std::expected`；纯查询/构造器仍可能对非法索引抛
  `std::invalid_argument`，调用前应先校验输入。

## 构建

`libqimen` 是 CMake 静态库目标 `qimen`（产物 `libqimen.a` / `qimen.lib`）。
内置历法库编译为静态库 `tyme`，不启用其 CMake/tests：

```cmake
add_subdirectory(libqimen)
target_link_libraries(your_target PRIVATE qimen)
```

根目录构建：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DQIMEN_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

要求 **C++26（强制基线，不降级）** 与 CMake ≥ 3.25；Qt 仅应用层需要。

## 内置历法库

通用历法/节气/农历/干支/八字基础规则位于 `third_party/tyme4cpp/`。
它是上游 v1.2.1 的 **fork**，已做 C++26、目录分层、节气/农历精度修复和性能优化；
`libqimen` 只保留奇门产品规则、数据适配与错误包装。

- 为什么 fork、改了什么、性能与维护边界：
  [`third_party/tyme4cpp/README.md`](third_party/tyme4cpp/README.md)
- 共同 API 与 HKO/Zenodo/Swiss/上游对照：
  [`tyme 回归报告`](third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md)
- 上游原文：[`UPSTREAM-README.md`](third_party/tyme4cpp/UPSTREAM-README.md)
- 版本/许可/构建约束：[`BUNDLED.md`](third_party/tyme4cpp/BUNDLED.md)

公共 ABI 面、错误契约和审核范围见
[`../docs/LIBQIMEN-AUDIT.md`](../docs/LIBQIMEN-AUDIT.md)。

## 许可

libqimen 与应用层均以 **MIT** 发布，Copyright (c) 2026 地天泰。
内置历法库按其 MIT 许可证使用；完整许可见
[`third_party/tyme4cpp/LICENSE`](third_party/tyme4cpp/LICENSE)。
