# CPU 基线：x86-64-v3 / ARMv9-A。
# 这是最低硬件要求，不是“可选优化”；不提供旧架构回退。
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" QIMEN_ARCH_PROCESSOR)

if(QIMEN_ARCH_PROCESSOR MATCHES "^(x86_64|amd64)$")
    set(QIMEN_ARCH_X86_64_V3 ON)
    add_compile_definitions(QIMEN_ARCH_X86_64_V3=1)
    if(MSVC)
        add_compile_options(/arch:AVX2)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-march=x86-64-v3)
    else()
        message(FATAL_ERROR "x86-64-v3 需要 GCC/Clang 或 MSVC")
    endif()
elseif(QIMEN_ARCH_PROCESSOR MATCHES "^(aarch64|arm64)$")
    if(APPLE)
        # Apple Silicon 使用 Xcode/Apple Clang 的原生 arm64 基线；
        # 不强制 -march=armv9-a，避免破坏 Apple 工具链和部署目标。
        add_compile_definitions(QIMEN_ARCH_ARM_APPLE=1)
    elseif(MSVC)
        # MSVC ARM64 没有与 -march=armv9-a 等价的稳定开关；
        # 由 Windows ARM64 工具链目标负责，守卫只确认目标架构。
        add_compile_definitions(QIMEN_ARCH_ARM_WINDOWS=1)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_definitions(QIMEN_ARCH_ARM_V9=1)
        add_compile_options(-march=armv9-a)
    else()
        message(FATAL_ERROR "ARMv9 需要 GCC/Clang")
    endif()
else()
    message(FATAL_ERROR "只支持 x86-64-v3 或 ARMv9-A；当前架构：${CMAKE_SYSTEM_PROCESSOR}")
endif()

# 架构守卫强制包含到每个 TU，防止有人删掉 -march 后仍悄悄构建。
set(QIMEN_ARCH_GUARD "${CMAKE_CURRENT_LIST_DIR}/arch_guard.h")
if(MSVC)
    add_compile_options("/FI${QIMEN_ARCH_GUARD}")
else()
    add_compile_options(-include "${QIMEN_ARCH_GUARD}")
endif()
