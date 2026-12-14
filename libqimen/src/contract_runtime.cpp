// C++26 契约运行时：GCC 在 -fcontracts 下要求用户提供该处理函数。
// Clang/MSVC 未启用契约时，本文件为空。

#if defined(QIMEN_HAS_CONTRACTS) && QIMEN_HAS_CONTRACTS

#include <contracts>

#include <cstdio>
#include <cstdlib>

void handle_contract_violation(const std::contracts::contract_violation& violation) {
    const char* comment = violation.comment();
    std::fprintf(stderr, "contract violation: %s\n", comment != nullptr ? comment : "(no comment)");
    std::abort();
}

#endif
