# C++26 与编译器

> 更新：2026-12-14
> 原 CXX26-LEARNING/AUDIT 合并为此文。

## 1. 强制基线

**本项目把 C++26 作为强制最低标准，不维护 C++23/20 回退分支。**

- CMake 固定 `CXX_STANDARD 26`、`CXX_STANDARD_REQUIRED ON`；
- 编译器必须支持 C++26（GCC 16+ / Clang 23+）；不支持 C++26 的工具链不在支持范围；
- C++26 及更新特性可用即用，优先使用新标准写法；
- 实验特性（reflection/contracts/pack indexing）按能力宏启用，但代码、构建选项与
  能力探测必须保留，不得为兼容旧编译器删除；
- `std::expected`、`std::format`、`std::mdspan`、deducing this 等不是 C++26，
  文档与注释按实际标准标注，不冒充 C++26。

## 2. 编译器矩阵

| 能力 | GCC 16.2.1 | Clang 23.1.7 | MSVC |
|---|---|---|---|
| `__cplusplus` | 202400L | 202400L | 未实测 |
| `__cpp_pack_indexing` | 1 | 1 | 未实测 |
| contracts | 1（`-fcontracts`） | 0 | 未实现 |
| reflection | 1（`-freflection`） | 0 | 未实现 |
| `std::expected` | 可用（C++23） | 可用（C++23） | 未实测 |
| `std::format` | 可用（C++20） | 可用（C++20） | 未实测 |

MSVC 本机无工具链，未做实测，不声称支持。

## 3. 项目实际使用

- `std::to_underlying`：枚举到整数显式转换，替代 `static_cast<int>(enum)`；
- `std::ranges::find`/`std::ranges::contains`/`std::ranges::none_of`：
  替代手写迭代器算法；
- `std::countr_zero`：位扫描热点，x86-64-v3 走 TZCNT、ARMv9 走 CLZ；
- CPU 基线：x86-64-v3；Linux/Windows ARM64 为 ARMv9-A；Apple Silicon
  使用 Xcode/Apple Clang 原生 ARM64；CMake 用 `-march` 与架构守卫强制，
  不提供旧指令集回退；
- 启动自检实际执行 AVX2/FMA/BMI1/BMI2/LZCNT/POPCNT 或 ARM NEON/FMA/CLZ/CNT
  代表指令，失败直接抛异常；
- 工具链：Release 开启 LTO；Linux 启用 `_FORTIFY_SOURCE=3`、
  `_GLIBCXX_ASSERTIONS`、`-fno-plt`、`-fzero-call-used-regs=used`、
  `-ftrivial-auto-var-init=zero` 与 PIE/RELRO/NOW；
- `std::expected`/`std::format`/`std::optional`/`std::string_view`：按实际标准使用；
- `std::stacktrace`：致命错误输出调用栈；
- `std::flat_map`/`std::generator`/`std::inplace_vector`/`std::mdspan`/
  `std::submdspan`/`std::print`：单测实际执行；
- Qt 6 容器统一 `QList`，Qt 6.12 弃用 API 在编译期禁用，弃用警告视为错误；
- `libqimen/include/qimen/features.h`：`QIMEN_CXX_VERSION`、pack indexing、
  contracts、deducing this 能力探测；
- 单测：pack indexing 编译期断言；
- `libqimen/src/contract.h`：`QIMEN_PRE` 仅在 GCC contracts 可用时生效；
- `libqimen/include/qimen/reflect.h`：reflection 仅用于诊断/单测；
- 其余 `std::expected/std::format` 按实际标准使用，不冒充 C++26。

## 4. 决定与风险

| 项 | 决定 |
|---|---|
| C++26 基线 | **强制**；不降级；新特性可用即用 |
| reflection/contracts | GCC 实验；宏门控；代码与探测保留，业务逻辑不依赖 |
| pack indexing | 单测探测；需要时按宏门控 |
| MSVC | 未验证；发布前实测 |
| C++20/23 特性 | 只按实际标准标注；不因其缺失而降低 C++26 基线 |
| 旧 Qt API | 编译期禁用 6.12 及更早弃用声明；`QList` 取代 `QVector` |

## 5. 验证

```bash
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

- GCC 16：构建通过、ctest 通过；
- Clang 23：`qimen_unit_tests` 构建通过；
- clang 无 contracts/reflection 时只是能力宏关闭，不代表支持旧标准或降低基线；
- 任何“回退”都只允许出现在能力探测层，不允许出现在 CMake 标准版本或业务代码。

## 6. 文档

- 架构与工程约束：[`ARCHITECTURE.md`](ARCHITECTURE.md)
- 入口：[`../README.md`](../README.md)
