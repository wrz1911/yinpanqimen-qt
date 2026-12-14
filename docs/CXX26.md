# C++26 与编译器

> 更新：2026-12-14
> 原 CXX26-LEARNING/AUDIT 合并为此文。

## 1. 结论

- 项目以 C++26 为基线，但只在编译器真正支持且可回退处使用新特性；
- `std::expected`、`std::format`、`std::mdspan`、deducing this 等不是 C++26；
- 当前真正的 C++26 使用：GCC 实验性 reflection/contracts，以及 pack indexing 的单测探测；
- 业务逻辑不依赖 reflection/contracts。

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

- `libqimen/include/qimen/features.h`：`QIMEN_CXX_VERSION`、pack indexing、
  contracts、deducing this 能力探测；
- 单测：pack indexing 编译期断言；
- `libqimen/src/contract.h`：`QIMEN_PRE` 仅在 GCC contracts 可用时生效；
- `libqimen/include/qimen/reflect.h`：reflection 仅用于诊断/单测；
- 其余 `std::expected/std::format` 按实际标准使用，不冒充 C++26。

## 4. 决定与风险

| 项 | 决定 |
|---|---|
| reflection/contracts | 仅 GCC 实验；宏门控；业务逻辑不依赖 |
| pack indexing | 仅单测探测；需要时按宏门控 |
| MSVC | 未验证；发布前实测 |
| C++20/23 特性 | 文档与注释按实际标准标注 |

## 5. 验证

```bash
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

- GCC 16：构建通过、ctest 通过；
- Clang 23：`qimen_unit_tests` 构建通过；
- clang 无 contracts/reflection 时自动回退。

## 6. 文档

- 架构与工程约束：[`ARCHITECTURE.md`](ARCHITECTURE.md)
- 入口：[`../README.md`](../README.md)
