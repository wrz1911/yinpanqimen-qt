#pragma once

#include <stdint.h>

// 本项目不支持 32 位/ILP32 目标；编译器不得静默生成 32 位代码。
#if !defined(UINTPTR_MAX) || UINTPTR_MAX != UINT64_MAX
#  error "本项目只支持 64 位指针目标"
#endif

// 架构基线守卫；由 CMake 强制 -include 到每个编译单元。
#if defined(QIMEN_ARCH_X86_64_V3)
#  if !defined(__x86_64__) && !defined(_M_X64)
#    error "QIMEN_ARCH_X86_64_V3 需要 x86-64"
#  endif
#  if defined(_MSC_VER)
#    if !defined(__AVX2__)
#      error "x86-64-v3 基线需要 /arch:AVX2"
#    endif
#  else
#    if !defined(__AVX2__) || !defined(__BMI__) || !defined(__BMI2__) || \
        !defined(__FMA__) || !defined(__LZCNT__) || !defined(__POPCNT__)
#      error "x86-64-v3 基线需要 AVX2/BMI1/BMI2/FMA/LZCNT/POPCNT"
#    endif
#  endif
#elif defined(QIMEN_ARCH_ARM_V9)
#  if !defined(__aarch64__)
#    error "QIMEN_ARCH_ARM_V9 需要 AArch64"
#  endif
#  if !defined(__ARM_ARCH) || __ARM_ARCH < 9
#    error "ARM 基线需要 ARMv9-A（-march=armv9-a）"
#  endif
#elif defined(QIMEN_ARCH_ARM_APPLE)
#  if !defined(__aarch64__) || !defined(__APPLE__)
#    error "QIMEN_ARCH_ARM_APPLE 需要 Apple Silicon arm64"
#  endif
#elif defined(QIMEN_ARCH_ARM_WINDOWS)
#  if !defined(_M_ARM64) && !defined(__aarch64__)
#    error "QIMEN_ARCH_ARM_WINDOWS 需要 Windows arm64"
#  endif
#else
#  error "未定义受支持的 CPU 架构宏"
#endif
