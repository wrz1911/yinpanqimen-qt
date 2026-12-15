// 阴盘奇门遁甲 · 无头引擎调试入口
//
// 无头模式与 Qt/GUI/离屏渲染无关：它只调用 libqimen 公共引擎接口并输出
// 原始请求/结果。qimen_headless 不链接 Qt；qimen_app --headless 在创建任何
// Qt 对象之前分流到同一实现。
// Agent 自维护：文档、功能特性、schema、测试与注释由 Agent 自主决定，
// 用户不参与；详见 docs/HEADLESS-RAW.md。
#pragma once

#include <iosfwd>

namespace qimen::headless {

/// 命令行是否显式请求了 `--headless`。
bool is_invocation(int argc, char** argv);

/// 执行无头模式；out/err 供测试或调用方重定向。
int run(int argc, char** argv, std::ostream& out, std::ostream& err);

/// 使用 stdout/stderr 执行无头模式。
int run(int argc, char** argv);

}  // namespace qimen::headless
