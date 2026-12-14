# C++26 学习与项目审核报告

> 日期：2026-12-14
> 范围：C++26 标准状态、GCC/Clang/MSVC 支持、本项目实际使用情况、纯 C++ UI 项目可落地建议
> 审核结果与验收：[`CXX26-AUDIT.md`](CXX26-AUDIT.md)
> 结论先行：**很多常被称作“C++26”的特性其实是 C++20/23；本项目真正用到的 C++26 只有 GCC 实验性的 reflection/contracts。**

---

## 1. 标准与编译器现状

### 1.1 C++26 标准时间线

- 2026-06 Croydon 会议完成 C++26 技术内容（含 contract assertions）；
- DIS 投票期 2026-10-22 结束；
- 截至 2026-12-14 处于 IS 发布/收尾阶段；cppreference 仍把 C++26 页面标为“下一代标准”；
- 编译器厂商仍在追赶，**没有一家编译器声称完整实现 C++26**。

来源：

- [WG21 P4388R0 "Ship C++26"](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4388r0)
- [cppreference C++26（镜像）](https://cppreference.tw/cpp/26)
- [WG21 2026-07 mailing（Croydon 完成 C++26）](https://wg21.org/mailing/?group=direction&group=ewg&group=lewg&group=sg22&mailing=2026-07)

### 1.2 三家编译器

| 编译器 | 版本（本机/官方） | C++26 状态 | 关键限制 |
|---|---|---|---|
| GCC | 16.2.1 | 实验性支持，`-std=c++26` | Reflection 需 `-freflection`；Contracts 需 `-fcontracts`；官方明确“不保证向后兼容” |
| Clang | 23.1.7（任务书写 23.1.5） | `-std=c++2c`，Partial | 无 Contracts；无 Reflection；Expansion statements 仅部分；`#embed` 要 Clang 24 |
| MSVC | VS 2022 17.x / VS 2026 14.52 | 部分，`/std:c++latest` | 官方 conformance 页尚无完整 C++26 核心表；Contracts/Reflection 未实现，社区请求仍在评估 |

来源：

- [GCC C++ Standards Support](https://gcc.gnu.org/projects/cxx-status.html)
- [Clang C++ Status](https://clang.llvm.org/cxx_status.html)
- [MSVC C/C++ Conformance](https://learn.microsoft.com/en-us/cpp/overview/visual-cpp-language-conformance)
- [MSVC 社区：C++26 contracts 请求（2026-12）](https://developercommunity.visualstudio.com/t/C-language-support:-Add-C26-contract/11189032)

> 注：cppreference.com 直连返回 403，本报告使用 `cppreference.tw` 镜像；MSVC 未列出的特性一律标“未确认”，不臆测。

---

## 2. C++26 语言特性总表

状态说明：`GCC16` 表示 GCC 16 可用；`-freflection`/`-fcontracts` 为额外实验开关；`No` 表示官方表明确未实现；`未确认` 表示官方 C++26 表未列出，需实测。

| 特性 | 论文 | GCC | Clang | MSVC | 对本项目价值 |
|---|---|---|---|---|---|
| Contracts（`pre`/`post`/`contract_assert`） | P2900R14 | 16（`-fcontracts`） | No | No/未确认 | 高：引擎不变量 |
| Reflection（`std::meta`、`^^`） | P2996R13 | 16（`-freflection`），17 更完整 | No | No | 中：诊断/枚举名，不能做业务逻辑 |
| Reflection 扩展（P3394/P3293/P3096 等） | 多个 | 16/17 | No | No | 低 |
| Expansion statements | P1306R5 | 16 | 23（部分） | 未确认 | 中：表驱动代码 |
| Pack indexing `pack...[N]` | P2662R3 | 15 | 19 | 未确认 | 中：模板/常量表 |
| `#embed` | P1967R14 | 15 | 24 | 未确认 | 低：资源嵌入 |
| Erroneous behavior for uninitialized reads | P2795R5 | 16 | No | 未确认 | 低 |
| `constexpr` structured bindings | P2686R5 | 16（部分） | No | 未确认 | 低 |
| `constexpr` exceptions | P3068R6 | 16 | No | 未确认 | 低 |
| `constexpr` placement new | P2747R2 | 15 | 20 | 未确认 | 低 |
| Structured bindings can introduce a pack | P1061R10 | 16 | 21 | 未确认 | 低 |
| `= delete("reason")` | P2573R2 | 15 | 19 | 未确认 | 低 |
| Trivial unions | P3074R7 | 17 | No | 未确认 | 低 |
| Partial program correctness | P1494R5 | 16 | No | 未确认 | 低 |
| `@ $ \`` 进入基本字符集 | P2558R2 | 15 | Yes | 未确认 | 无 |
| Unevaluated strings | P2361R6 | 14 | 18 | 未确认 | 无 |
| Attributes 可忽略性（DR） | P2552R3 | 15 | Yes | 未确认 | 无 |
| Static storage for braced initializers（DR） | P2752R3 | 14 | No | 未确认 | 无 |
| Pack indexing for template names | P3670R4 | **C++29**（GCC 17） | No | — | 无（非 C++26） |

**重要澄清：以下常被误认为 C++26，实际是 C++20/23：**

| 特性 | 实际标准 | GCC | Clang | MSVC |
|---|---|---|---|---|
| `std::expected` | C++23 | 13 | 16 | 19.33 |
| `std::format` | C++20 | 13 | 14 | 19.29 |
| `std::print` | C++23 | 14 | 18 | 19.37 |
| `std::mdspan` | C++23 | 14 | 18 | 19.39 |
| `std::generator` | C++23 | 14 | 17 | 19.30 |
| `std::flat_map` | C++23 | 15 | 20 | 19.44 |
| `std::span` | C++20 | 10 | 7 | 19.26 |
| `std::ranges` | C++20 | 10 | 15 | 19.29 |
| deducing this（explicit object parameter） | **C++23** | 14 | 18 | 19.32 |

> 结论：项目若要“C++26 纯净性审核”，不能把 `std::expected`/`std::format`/`std::mdspan`/`std::generator`/`std::flat_map`/deducing this 当成 C++26 特性；它们是 C++23 或 C++20。

---

## 3. C++26 库特性与厂商实现

C++26 新增头文件/库较多，但截至 2026-12，**跨厂商稳定实现很少**：

| 库特性 | 论文 | 状态（2026-12） | 说明 |
|---|---|---|---|
| `std::execution`（sender/receiver） | P2300R10 | 三大标准库均无稳定实现 | WG21 P4133 显示 libstdc++/libc++/MSVC STL 均为 none；只有参考实现 |
| `std::simd` | P1922 | GCC 16 开发中补丁，未作为稳定库特性 | 可关注，不用于生产 |
| `std::hive` | P0447 | 未确认 | — |
| `std::inplace_vector` | P0843 | MSVC 14.52 有部分推进 | 跨厂商未统一 |
| `std::text_encoding` | P1885 | 未确认 | — |
| `std::hazard_pointer` | P2530 | 未确认 | — |
| `std::linalg` | P1673 | 未确认 | 线性代数 |
| `std::rcu` | P2545 | 未确认 | — |
| `std::debugging` | P2546 | 未确认 | — |
| `std::submdspan` | P2630 | 未确认 | mdspan 子视图 |
| member `visit` | P2637R3 | GCC 16 部分 | — |
| `std::copyable_function` | P2548 | GCC 16 | — |
| `<contracts>` / `<meta>` 头 | P2900/P2996 | 仅 GCC 16 实验 | 其他厂商无 |

来源：

- [cppreference C++26 编译器支持（镜像）](https://cppreference.tw/cpp/compiler_support/26)
- [WG21 P4133R0 厂商可用性对比](https://open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4133r0.pdf)
- [WG21 P2300R10](https://wg21.link/P2300R10)
- [WG21 P2900R14](https://wg21.link/P2900R14)
- [WG21 P2996R13](https://wg21.link/P2996R13)
- [WG21 P2662R3](https://wg21.link/P2662R3)

---

## 4. 项目编译配置

| 项 | 值 | 位置 |
|---|---|---|
| C++ 标准 | 26，必需，扩展关闭 | `CMakeLists.txt:8–10` |
| MSVC | `/std:c++latest` | `CMakeLists.txt:14–16` |
| libqimen | `cxx_std_26` | `libqimen/CMakeLists.txt:41` |
| tyme4cpp | C++17（第三方隔离） | `libqimen/CMakeLists.txt:48–55` |
| Reflection 检测 | 仅 GNU，`-std=c++26 -freflection` | `libqimen/CMakeLists.txt:58–85` |
| Contracts 检测 | 仅 GNU，`-std=c++26 -fcontracts` | `libqimen/CMakeLists.txt:86–90` |
| 契约运行时 | `handle_contract_violation` | `libqimen/src/contract_runtime.cpp` |
| 警告 | `QIMEN_WARNINGS_AS_ERRORS` 可选 | 顶层 CMake |
| 本机 GCC | 16.2.1 | `c++ --version` |
| 本机 Clang | 23.1.7 | `clang++ --version` |

实测编译标志（GCC Debug）：

```
-std=c++26 -freflection -fcontracts
-DQIMEN_HAS_REFLECTION=1 -DQIMEN_HAS_CONTRACTS=1
```

Clang 构建（`build-clang`）只有 `-std=c++26`，没有 `-freflection/-fcontracts`、没有 `QIMEN_HAS_*` 定义。

---

## 5. 仓库当前 C++26/23 使用盘点

| 特性 | 引用数 | 文件/位置 | 性质 |
|---|---|---|---|
| `std::expected` | 30 | 14 个文件：`chart_engine.h`、`chuanren.h`、`bazi.h`、`mingli.h`、`jinkou.h`、`tyme_bridge.h`、`bazi_bridge.h` 及对应 `.cpp` | C++23，已全面使用 |
| `std::format` | 7 | `chart_data_factory.cpp:31,407`、`tyme_bridge.cpp:19,24,120,158`、`util/format.cpp:12` | C++20，已使用 |
| `std::meta` / `qimen::reflect` | 反射 API 4 处 + 调用 10 处 | `libqimen/include/qimen/reflect.h`、`tests/unit/main.cpp:58–61` | C++26 实验，GCC `-freflection`；Clang/MSVC 回退空 |
| Contracts `pre(...)` | 1 处实际使用 | `libqimen/src/engine/chart_engine.cpp:21`（`fly_step` 的 `QIMEN_PRE`） | C++26 实验，GCC `-fcontracts` |
| `constexpr` | 107 处 | 全仓库 | 多数 C++11/14/17，不能算 C++26 |
| `std::print` | 0 | — | 未使用（C++23） |
| `std::mdspan` | 0 | — | 未使用（C++23） |
| `std::generator` | 0 | — | 未使用（C++23） |
| `std::flat_map` | 0 | — | 未使用（C++23） |
| `std::simd` | 0 | — | 未使用（C++26，未成熟） |
| `std::execution` | 0 | — | 未使用（C++26，未成熟） |
| deducing this | 0 | — | 未使用（C++23） |
| pack indexing | 0 | — | 未使用（C++26；GCC15/Clang19） |
| `#embed` | 0 | — | 未使用（C++26；GCC15/Clang24） |
| `std::span` | 0 | — | 未使用（C++20） |
| `std::ranges` | 0 | — | 未使用（C++20） |

结论：

- 项目真正落地的“C++26 特性”只有 **GCC 实验 reflection/contracts**，且都在可选开关内；
- 其余常用新特性是 C++20/23；
- Clang 构建没有 reflection/contracts，回退路径已存在；
- `-freflection` 是 `PUBLIC` 传播，app 编译链也会带该 flag（依赖 GCC 16 实验支持）；`-fcontracts` 是 `PRIVATE`；
- `reflect.h` 明确写“只用于诊断/日志，不依赖业务逻辑”，当前仅单元测试使用，风险可控。

---

## 6. 推荐可落地特性（10–15 个）

按“跨编译器可用性 / 对本项目价值”排序，不按标准版本炒作。

| # | 特性 | 标准 | 建议用途 | GCC/Clang/MSVC 风险 |
|---|---|---|---|---|
| 1 | `std::expected` | C++23 | 统一错误返回，替代 `bool + string` | 低：三端可用；项目已用 30 处，继续保持 |
| 2 | `std::format` | C++20 | 日志、日期、错误信息，替代字符串拼接 | 低：三端可用；项目已用 7 处 |
| 3 | `std::span` | C++20 | 引擎/解析 API 的只读视图，替代 `(ptr, len)` | 低：三端可用 |
| 4 | `std::ranges` | C++20 | 数据过滤/转换，减少手写循环 | 低：三端可用 |
| 5 | `std::print` | C++23 | 诊断/CLI 输出 | 中：GCC14/Clang18/MSVC19.37；注意 libstdc++ 版本 |
| 6 | `std::mdspan` | C++23 | 九宫/网格/图像缓冲区视图 | 中：三端可用但版本要求高 |
| 7 | deducing this（explicit object parameter） | C++23 | 简化 CRTP/访问器 | 低：GCC14/Clang18/MSVC19.32 |
| 8 | `std::generator` | C++23 | 懒加载遍历（历史、表格行） | 中：编译器/库版本 |
| 9 | `std::flat_map` | C++23 | 小规模查找表（内容数据） | 中：GCC15/Clang20/MSVC19.44 |
| 10 | Pack indexing `pack...[N]` | C++26 | 编译期表/常量查询 | 中：GCC15/Clang19；MSVC 未确认 |
| 11 | Contracts `pre/post` | C++26 | 引擎不变量、调试构建 | **高：仅 GCC16 `-fcontracts`；Clang/MSVC 无；必须宏回退** |
| 12 | Reflection `std::meta` | C++26 | 枚举名/类型名诊断 | **高：仅 GCC16/17 `-freflection`；不能进业务逻辑** |
| 13 | Expansion statements | C++26 | 生成静态表/枚举遍历 | 高：GCC16；Clang23 部分；MSVC 无 |
| 14 | `#embed` | C++26 | 内嵌小资源/字体/表 | 中：GCC15/Clang24；MSVC 未确认 |
| 15 | `std::simd` / `std::execution` | C++26 | 盘面批量计算/并行 | **不建议现在用**：厂商未稳定、跨平台不可控 |

### Top 5（当前最值得）

1. `std::expected`（C++23，已用，继续统一）；
2. `std::format`（C++20，已用，扩展到日志/错误）；
3. `std::span`（C++20，API 边界，零成本）；
4. pack indexing（C++26，GCC15/Clang19，用于模板表）；
5. Contracts（C++26，GCC16，严格宏回退，用于引擎不变量）。

Reflection 排在第六：保留在 `qimen::reflect` 诊断层，不进入算法/UI 业务逻辑。

---

## 7. “C++26 纯净性”审核清单

后续目标建议按以下门槛验收：

### 7.1 语言/标准

- [ ] 全仓 `-std=c++26`，`CXX_EXTENSIONS OFF`；MSVC 使用 `/std:c++latest`；
- [ ] 不使用 `-std=gnu++26`；
- [ ] 所有 C++26-only 代码都有 CMake 探测/宏守卫（参考现有 `QIMEN_HAS_REFLECTION`/`QIMEN_HAS_CONTRACTS`）；
- [ ] Clang 构建（无 reflection/contracts）必须通过；
- [ ] 未来 MSVC 构建必须通过（Tier 2）；
- [ ] 每个 C++26 特性有 `__cpp_*` 特性宏检查或编译探测，不按编译器版本硬编码。

### 7.2 特性使用

- [ ] 明确“C++26 / C++23 / C++20”标签，禁止把 C++23 特性宣传成 C++26；
- [ ] Contracts 仅用于 debug/不变量；release 回退为空；
- [ ] Reflection 仅用于诊断/日志，不得用于序列化/业务分支；
- [ ] 不为用而用：新特性必须有收益（性能/可读性/安全）；
- [ ] 关键新特性（execution/simd）在厂商稳定前不进入主路径。

### 7.3 工程/质量

- [ ] `ctest` 单测通过；
- [ ] GCC + Clang 双编译（必要时 warnings-as-errors）；
- [ ] `QIMEN_HAS_REFLECTION`/`QIMEN_HAS_CONTRACTS` 的 fallback 测试；
- [ ] 契约运行时 `handle_contract_violation` 行为验证；
- [ ] 无新增未使用特性、无未守卫的 `-freflection` 依赖；
- [ ] 与“纯 C++ UI”检查合并：`rg "setHtml|setStyleSheet|QTextBrowser|QTextDocument|QTextEdit|QWebEngine" app/` 归零（P1/P2 完成后）。

### 7.4 建议的 CI 命令

```bash
# GCC 16
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure

# Clang 23（无 reflection/contracts）
cmake -S . -B build-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Debug
cmake --build build-clang -j
ctest --test-dir build-clang --output-on-failure

# C++ 特性宏抽查
grep -R "__cpp_impl_reflection\|__cpp_contracts\|__cpp_pack_indexing" libqimen app
```

---

## 8. 关键风险

1. **标准未正式发布**：C++26 在 2026-12 仍处 IS 收尾；GCC 明确“不保证实验特性向后兼容”；
2. **Reflection/Contracts 只有 GCC**：Clang/MSVC 无，跨平台项目不能把二者放进业务逻辑；
3. **库特性滞后**：`std::execution`/`std::simd` 等没有稳定跨厂商实现；
4. **`-freflection` PUBLIC 传播**：app 也被迫使用 GCC 实验 flag，未来 GCC 改动可能破坏构建；
5. **MSVC 信息不完整**：官方 conformance 页尚无完整 C++26 核心表，必须实测；
6. **“C++26”营销化**：大量 C++20/23 特性容易被误标，审核时要按论文/标准版本核对。

---

## 9. 参考链接

- [GCC C++ Standards Support](https://gcc.gnu.org/projects/cxx-status.html)
- [Clang C++ Status](https://clang.llvm.org/cxx_status.html)
- [MSVC C/C++ Conformance](https://learn.microsoft.com/en-us/cpp/overview/visual-cpp-language-conformance)
- [cppreference C++26（镜像）](https://cppreference.tw/cpp/26)
- [cppreference C++26 编译器支持（镜像）](https://cppreference.tw/cpp/compiler_support/26)
- [WG21 P4388R0 Ship C++26](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4388r0)
- [WG21 P4133R0 厂商可用性对比](https://open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4133r0.pdf)
- [WG21 P2900R14 Contracts](https://wg21.link/P2900R14)
- [WG21 P2996R13 Reflection](https://wg21.link/P2996R13)
- [WG21 P2662R3 Pack indexing](https://wg21.link/P2662R3)
- [WG21 P2300R10 std::execution](https://wg21.link/P2300R10)
- [WG21 P1967R14 #embed](https://wg21.link/P1967R14)

---

## 10. 对本项目的直接判断

1. **项目不是“C++26 纯度”不足，而是“C++26 可用性”不足**：真正 C++26 的 reflection/contracts 只有 GCC 16 实验支持，项目已经做了正确的条件隔离；
2. **不要为了“C++26”把 C++23 的 `std::expected`/`std::format` 改写成 C++26 新库**：它们已经是当前最稳的跨平台选择；
3. **下一批值得投入的是 C++20/23 的 `std::span`、`std::ranges`、`std::mdspan`、deducing this**，而不是 `std::execution`/`std::simd`；
4. **Reflection/Contracts 保持诊断/不变量定位**，并在 Clang/MSVC 做空回退；审核时把“GCC-only”视为已知限制，而不是缺陷；
5. **建议在 AGENTS/技术栈中明确标注**：C++26 特性分“已用（C++23 兼容层）”和“实验（GCC-only）”两栏，避免后续误用。
