#pragma once

namespace qimen::arch {

// 启动时验证编译器目标与 CPU 指令族一致；失败直接抛异常。
// 这是基线自检，不提供旧 CPU 的运行时回退。
void verify_cpu_features();

}  // namespace qimen::arch
