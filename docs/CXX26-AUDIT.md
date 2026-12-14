# C++26 纯净性自我审核

> 日期：2026-12-14
> 基线：[`CXX26-LEARNING.md`](CXX26-LEARNING.md)
> 结论：**C++26 只用在编译器真正支持且可回退的地方；C++20/23 特性不冒充 C++26。**

## 1. 编译器矩阵（实测）

| 能力 | GCC 16.2.1 | Clang 23.1.7 | MSVC |
|---|---|---|---|
| `__cplusplus` | 202400L | 202400L | 未实测 |
| `__cpp_pack_indexing` | 1 | 1 | 未实测 |
| `__cpp_contracts` | 1（`-fcontracts`） | 0 | 未实现 |
| reflection（`QIMEN_HAS_REFLECTION`） | 1（`-freflection`） | 0 | 未实现 |
| `std::expected` | 可用（C++23） | 可用（C++23） | 未实测 |
| `std::format` | 可用（C++20） | 可用（C++20） | 未实测 |

MSVC 本机没有可用工具链，本报告不臆测其 C++26 核心支持。

## 2. 术语纠正

以下常被误称为 C++26，实际不是：

- `std::expected`、`std::format`、`std::print`、`std::mdspan`、`std::generator`、`std::flat_map`：C++23/20；
- deducing this：C++23；
- `std::span`：C++20。

本项目真正的 C++26 使用：

- reflection（GCC 实验，`reflect.h` + 单测，诊断用途）；
- contracts（GCC 实验，`QIMEN_PRE`，仅一个引擎不变量）；
- pack indexing（GCC/Clang 编译期单测，`features.h` 能力探测）。

## 3. 审核动作

- 新增 `libqimen/include/qimen/features.h`：
  - `QIMEN_CXX_VERSION`、`QIMEN_CXX26_HAS_PACK_INDEXING`、
    `QIMEN_CXX26_HAS_CONTRACTS`、`QIMEN_CXX23_HAS_DEDUCING_THIS`；
  - 只做检测，不把实验特性当成稳定标准。
- 单测增加：
  - pack indexing 编译期断言（GCC/Clang 均通过）；
  - 打印 C++ 版本与特性宏，便于诊断。
- Clang 23 构建 `qimen_unit_tests` 通过，验证无反射/契约时的回退。
- `tools/check_pure_cpp.sh`、`tools/check_core_no_qt.sh` 继续通过。

## 4. 验证结果

- GCC 16.2.1：`ctest` 单测通过；
- Clang 23.1.7：`qimen_unit_tests` 通过；
- GCC 特性输出：`C++ version: 202400 pack_indexing: 1 contracts: 1`；
- Clang 特性输出：`C++ version: 202400 pack_indexing: 1 contracts: 0`；
- UI 截图回归（亮/暗、命理、金口诀）。

## 5. 风险与决定

| 风险 | 决定 |
|---|---|
| reflection/contracts 仅 GCC 实验，`-freflection` 为 PUBLIC | 业务逻辑不依赖；单测/诊断可回退；文档标注实验 |
| MSVC 未验证 | 不声称 MSVC 支持；发布前单独实测 |
| pack indexing 仅单测使用 | 不为了“用新特性”强行改生产代码；需要时按 `QIMEN_CXX26_HAS_PACK_INDEXING` 门控 |
| C++20/23 特性被误标 | 文档、代码注释统一按实际标准标注 |

## 6. 验收清单

- [x] C++26 特性有探测宏；
- [x] 未门控的 GCC 扩展检查；
- [x] GCC/Clang 双编译器构建；
- [x] 单测；
- [x] 纯 C++ UI/无 Qt 核心静态检查；
- [ ] MSVC 实测（无工具链，留待发布环境）。
