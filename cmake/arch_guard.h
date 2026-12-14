#pragma once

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
#else
#  error "未定义 QIMEN_ARCH_X86_64_V3 或 QIMEN_ARCH_ARM_V9"
#endif
