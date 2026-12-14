# 贡献指南

## 开发

- 语言：C++26；构建：CMake ≥ 3.25 + Ninja；
- 核心：`libqimen` 不依赖 Qt/UI 类型；
- 前端：Qt 6 Widgets，不使用 HTML/QSS/QML/WebEngine；
- 领域规则放 `libqimen`，UI 只做布局、颜色、字体、动画与绘制；
- 新增运行时依赖、改变算法口径：先写清理由与影响，再改代码。

## 代码结构

- 模块职责：[`docs/CODE-MAP.md`](docs/CODE-MAP.md)
- 架构：[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
- 纯 C++ UI 约束：[`docs/PURE_CPP_UI.md`](docs/PURE_CPP_UI.md)

## 测试

```bash
cmake -S . -B build -G Ninja
cmake --build build -j8
ctest --test-dir build --output-on-failure
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

- `tests/unit`：核心单测；
- `qimen_ui_smoke_*`：六盘型离屏截图 smoke；
- 不把开发期外部数据、测试快照或第三方私有代码提交到仓库。

## 提交

- 一次提交只做一类改动；
- UI/领域层边界变化要同步文档；
- 项目 MIT；内置历法库与 Qt 的许可文件保留。

## 文档

- 当前入口：[`docs/DOCS-INDEX.md`](docs/DOCS-INDEX.md)
- 不提交开发期外部数据、截图或测试快照。
