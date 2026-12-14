#pragma once

// C++26 特性探测。只做能力检测，不把 GCC 实验特性当成可移植标准。
// 注意：C++20/23 的 std::expected/std::format/mdspan 不在此处冒充 C++26。

#define QIMEN_CXX_VERSION __cplusplus

#if defined(__cpp_pack_indexing)
#define QIMEN_CXX26_HAS_PACK_INDEXING 1
#else
#define QIMEN_CXX26_HAS_PACK_INDEXING 0
#endif

#if defined(__cpp_contracts)
#define QIMEN_CXX26_HAS_CONTRACTS 1
#else
#define QIMEN_CXX26_HAS_CONTRACTS 0
#endif

#if defined(__cpp_explicit_this_parameter)
#define QIMEN_CXX23_HAS_DEDUCING_THIS 1
#else
#define QIMEN_CXX23_HAS_DEDUCING_THIS 0
#endif
