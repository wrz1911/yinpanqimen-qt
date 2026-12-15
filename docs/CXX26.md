# C++26 与工具链

> 版本基线见 [`ENVIRONMENT.md`](ENVIRONMENT.md)。
> 本文只记录语言/库能力、编译器矩阵和项目实际用法。

## 1. 基线

- CMake 固定 `CXX_STANDARD 26`、`CXX_STANDARD_REQUIRED ON`；
- 编译器必须支持 C++26：GCC 16+ / Clang 23+；
- 不维护 C++23/20 回退；
- 新标准特性可用即用；实验特性按能力宏启用，探测代码必须保留。

## 2. 编译器矩阵

| 能力 | GCC 16.2.1 | Clang 23.1.7 |
|---|---|---|
| `__cplusplus` | 202400L | 202400L |
| `__cpp_pack_indexing` | 1 | 1 |
| contracts | 1（`-fcontracts`） | 0 |
| reflection | 1（`-freflection`） | 0 |
| `std::stacktrace` | 可用（C++23） | 可用（C++23） |
| `std::expected` / `std::format` | 可用 | 可用 |
| `std::flat_map` / `std::generator` | 可用 | 可用 |
| `std::mdspan` / `std::submdspan` | 可用 | 可用 |
| `std::inplace_vector` | 可用（202603） | 可用（202603） |

MSVC 本机无工具链，未实测，不声称支持。

## 3. 项目实际使用

- `std::to_underlying`：枚举 → 整数；
- `std::ranges::find/contains/none_of`：替代手写迭代器算法；
- `std::countr_zero`：位扫描，x86-64-v3 用 TZCNT、ARMv9 用 CLZ；
- `std::expected` / `std::optional` / `std::string_view`：错误与只读接口；
- `std::format` / `std::print`：格式化与开发工具输出；
- `std::stacktrace`：致命错误回溯（`libstdc++exp`）；
- `std::flat_map` / `std::generator` / `std::mdspan` / `std::submdspan` /
  `std::inplace_vector`：单测实际执行；
- `QList`：Qt 6 容器命名，`QVector` 已清除；
- Qt 6.12 及更早弃用 API 编译期禁用，弃用警告视为错误；
- contracts：`QIMEN_PRE` 已用于领域层热点函数；
- reflection / pack indexing：能力探测与单测，业务逻辑不依赖。

## 4. 工具链

- CPU：x86-64-v3 / Linux/Windows ARM64 ARMv9-A / Apple Silicon 原生 ARM64；
  CMake 用 `-march` + 架构守卫，启动时执行指令自检；
- Linux Release：LTO、`_FORTIFY_SOURCE=3`、`_GLIBCXX_ASSERTIONS`、
  `-fno-plt`、`-fzero-call-used-regs=used`、`-ftrivial-auto-var-init=zero`；
- PIE、RELRO/NOW、stack protector、stack clash、CET；
- 固定 glibc 2.44 基线。

## 5. 暂不可用

以下 C++26 库特性当前 libstdc++ 未提供，项目只做能力探测，不伪造实现：

| 特性 | 当前状态 |
|---|---|
| `std::simd` | GCC 16 无；等待 GCC 17 正式发布 |
| `std::execution` | 当前 `__cpp_lib_execution` 只是旧 TS |
| `std::hive` | 无 `<hive>` |
| `std::linalg` | 无 `<linalg>` |

可用后通过 feature-test 宏启用，不在业务代码里预埋私有实现。

## 6. 验证

```bash
cmake --build build -j8
./tools/test_on_demand.sh core        # 需要时按需运行；公共 ABI 变化时跑 abi
```

- GCC 16 构建通过、core scope 通过；
- Clang 23 构建通过；
- Clang 无 contracts/reflection 只是能力宏关闭，不代表降低基线。

## 7. 文档

- 架构：[`ARCHITECTURE.md`](ARCHITECTURE.md)
- 版本：[`ENVIRONMENT.md`](ENVIRONMENT.md)
- 入口：[`../README.md`](../README.md)
