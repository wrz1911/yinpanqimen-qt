# tyme4cpp（内置）

本目录是 [tyme4cpp](https://github.com/6tail/tyme4cpp) 的 **fork**，
由 libqimen 静态编译使用；既保留上游署名与 MIT 许可，也包含本地 C++26 演进。
**本 fork 不再跟随上游更新，后续修改随 libqimen 一起发布。**

| 项 | 值 |
|---|---|
| 版本 | v1.2.1 |
| 提交 | `a95c11d21c7f82ae1aa5aef2698bad3080757002` |
| 日期 | 2026-11-05 |
| 关系 | 2026-12-14 后停止跟随上游；fork 与 libqimen 同版发布 |
| 作者 / 版权 | Copyright (c) 6tail |
| 许可证 | MIT，全文见本目录 `LICENSE` |
| 上游 README | 本目录 `UPSTREAM-README.md` |
| 上游 CHANGELOG | 本目录 `CHANGELOG.md` |
| fork README | 本目录 `README.md` |
| fork 设计说明 | 本目录 `FORK.md` |

## 用途

libqimen 的 `src/time/tyme_bridge.cpp` 使用它计算：

- 公历 → 农历（年/月/日/闰月）
- 节气与节气时刻
- 干支年/月/日/时（四柱）
- 八字、童限、大运、流年
- 节气文本、农历文本

## 构建方式

本仓库**不**把本目录作为 CMake 子项目，而是使用本目录的源清单
`tyme/sources.cmake`：

```cmake
include(${CMAKE_CURRENT_SOURCE_DIR}/third_party/tyme4cpp/tyme/sources.cmake)
add_library(tyme STATIC ${TYME_SOURCES})
target_include_directories(tyme PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/tyme4cpp)
```

原因：上游 CMake 构建 SHARED，并会连带编译 `tests/`（依赖 Catch2）。

## 已知适配

1. 公共头不暴露 tyme；内部直接包含 tyme 头的适配点为
   `libqimen/src/time/tyme_bridge.cpp`、`libqimen/src/time/bazi_bridge.cpp` 与
   `libqimen/src/engine/shensha.cpp`。
2. tyme 当前头文件已无全局 `using namespace std` 与 `using namespace tyme::util`；
   实现文件自行包含 `<sstream>` 等所需标准库头。
3. 上游 `long` 型比较索引/时间常量在 32 位/Windows 上宽度不一致；
   本地将 `get_compare_index()` 改为 `int64_t`，相关常量改用 `LL`，
   并补充 `<cstdint>`；不改变算法。
4. 历法规则、公开类型语义与输出格式保持不变；内部可做等价缓存/实现优化。

## Fork 演进

- C++26+ 编译目标，与主项目一致；
- 移除全局 `using namespace std` / `using namespace tyme::util`；
- 标准库类型显式 `std::`，头文件改用 `#pragma once`；
- `M_PI` 宏改为 `std::numbers::pi`；
- 旧 `snprintf` 拼串改为 `std::format`；
- 共同 API 的历法/节气/童限结果与上游对拍，差异和范围见 `docs/REGRESSION-TEST-REPORT.md`。

## 版权

tyme4cpp 版权归 6tail，MIT 许可。libqimen 仅作为依赖内置，
不改变其版权与许可证；分发本仓库时请保留本目录的 `LICENSE` 与 `README.md`。

## 附加第三方来源

`tyme/core/nutation2000b.cpp` 的 IAU 2000B 章动系数与算法改编自 ERFA
`src/nut00b.c`（commit `1a8044cde5b7763295d472a6443387239127c6c8`，SOFA 派生），
按 BSD-3-Clause 分发；许可证全文见仓库根目录
`licenses/erfa-BSD-3-Clause.txt`。该部分不改变 tyme 上游的 MIT 许可。
