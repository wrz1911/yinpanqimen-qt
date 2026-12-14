// 阴盘奇门遁甲 · libqimen
// C++26 契约（实验特性）的可选包装。
//
// GCC 16+：-std=c++26 -fcontracts 时使用 pre(...) 契约；
// Clang 23 / MSVC 14.50：尚无该支持，宏展开为空，不影响编译。
#pragma once

#if defined(QIMEN_HAS_CONTRACTS) && QIMEN_HAS_CONTRACTS
#define QIMEN_PRE(condition) pre(condition)
#else
#define QIMEN_PRE(condition)
#endif
