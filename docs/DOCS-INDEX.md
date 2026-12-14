# 文档索引

> 更新：2026-12-14
> 当前项目完全独立；不再保留外部参考文档。

## 1. 先读

1. [`../README.md`](../README.md)：项目定位、构建、运行；
2. [`CODE-MAP.md`](CODE-MAP.md)：模块职责、数据流、渲染/主题管线；
3. [`ARCHITECTURE.md`](ARCHITECTURE.md)：分层与工程结构；
4. [`STATUS.md`](STATUS.md)：当前完成度与验证；
5. [`PURE_CPP_UI.md`](PURE_CPP_UI.md)：无 HTML/QSS 的 UI 约束；
6. [`CXX26-AUDIT.md`](CXX26-AUDIT.md)：C++26 特性与编译器矩阵；
7. [`LIBQIMEN-AUDIT.md`](LIBQIMEN-AUDIT.md)：领域层与 UI 边界；

## 2. 当前文档

| 文档 | 回答 |
|---|---|
| `README.md` | 项目是什么、怎么跑 |
| `CODE-MAP.md` | 文件/模块怎么分工 |
| `ARCHITECTURE.md` | 分层与渲染/主题结构 |
| `STATUS.md` | 现在完成到哪、怎么验证 |
| `PURE_CPP_UI.md` | 为什么/怎样不用 HTML/QSS |
| `CXX26-LEARNING.md` | C++26 特性调研基线 |
| `CXX26-AUDIT.md` | 实际用了什么、编译器矩阵 |
| `LIBQIMEN-AUDIT.md` | 通用规则为何在 libqimen |

## 3. 验证入口

```bash
cmake --build build -j8
ctest --test-dir build --output-on-failure
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

## 4. 权威性

代码与构建结果 > 当前文档 > 历史归档。
冲突时以 `CODE-MAP.md`、`PURE_CPP_UI.md`、`CXX26-AUDIT.md`、`LIBQIMEN-AUDIT.md` 为准。
