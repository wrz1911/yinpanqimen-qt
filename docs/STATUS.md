# 项目状态

> 更新：2026-12-14

## 已完成

- **libqimen**：纯 C++、零 Qt；六盘型、八字/大运/神煞、心盘、金口诀、内容数据；
- **验证**：自带单测 + 六盘型 UI smoke；
- **Qt 前端**：六盘型、时间选择、九宫盘、命理表、金口诀、详情/术语/帮助；
- **纯 C++ UI**：无 HTML/QSS/QML/WebEngine；`NativeTextView`/`NativeStyle`/自绘面板；
- **C++26 审核**：GCC/Clang 双编译器；特性按支持门控；
- **libqimen 解耦审核**：命理选择/流月起点/流日流时等规则已回领域层；
- **工程整理**：app 按 assets/dialogs/panels/render/services/theme 归类；
  README/文档改为独立项目叙述。

## 验证

```bash
cmake --build build -j8
ctest --test-dir build --output-on-failure       # 单测 + UI smoke
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

- GCC 16.2.1、Clang 23.1.7 构建通过；
- 亮/暗/命理/金口诀截图正常。

## 已知例外/待办

- Qt 输入控件保留输入法/无障碍行为，只自绘外观；系统 `QFileDialog` 为平台例外；
- `NativeTextView` 只读，不含文本选择/复制；
- 主题切换、链接点击建议做真实鼠标 GUI 回归；
- Windows/macOS 发布前需单独验证；MSVC 未实测。

## 文档入口

- 代码地图：[`CODE-MAP.md`](CODE-MAP.md)
- 架构：[`ARCHITECTURE.md`](ARCHITECTURE.md)
- 纯 C++ UI：[`PURE_CPP_UI.md`](PURE_CPP_UI.md)
- C++26：[`CXX26-AUDIT.md`](CXX26-AUDIT.md)
- 解耦审核：[`LIBQIMEN-AUDIT.md`](LIBQIMEN-AUDIT.md)
