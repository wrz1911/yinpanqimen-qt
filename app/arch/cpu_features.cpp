#include "cpu_features.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#if defined(QIMEN_ARCH_X86_64_V3)
#include <immintrin.h>
#elif (defined(QIMEN_ARCH_ARM_V9) || defined(QIMEN_ARCH_ARM_APPLE) || \
       defined(QIMEN_ARCH_ARM_WINDOWS)) && (defined(__clang__) || defined(__GNUC__))
#include <arm_neon.h>
#endif

namespace qimen::arch {

namespace {

void require(bool ok, const char* feature) {
    if (!ok) {
        throw std::runtime_error(std::string("CPU 基线自检失败: ") + feature);
    }
}

}  // namespace

void verify_cpu_features() {
#if defined(QIMEN_ARCH_X86_64_V3)
    // AVX2：256 位整数加法。
    const __m256i values = _mm256_setr_epi32(1, 2, 3, 4, 5, 6, 7, 8);
    const __m256i sum = _mm256_add_epi32(values, _mm256_set1_epi32(1));
    alignas(32) int result[8]{};
    _mm256_store_si256(reinterpret_cast<__m256i*>(result), sum);
    require(result[0] == 2 && result[7] == 9, "AVX2");

    // FMA：2 * 3 + 1 = 7。
    const __m256 product = _mm256_fmadd_ps(
        _mm256_set1_ps(2.0F), _mm256_set1_ps(3.0F), _mm256_set1_ps(1.0F));
    alignas(32) float fma[8]{};
    _mm256_store_ps(fma, product);
    require(fma[0] == 7.0F && fma[7] == 7.0F, "FMA");

    // BMI1。
    require(_tzcnt_u64(1ULL << 5) == 5, "BMI1/TZCNT");
    require(_blsr_u64(0b101100ULL) == 0b101000ULL, "BMI1/BLSR");
    require(_blsi_u64(0b101100ULL) == 0b100ULL, "BMI1/BLSI");
    require(_andn_u64(0xF0ULL, 0xFFULL) == 0x0FULL, "BMI1/ANDN");
    require(_bextr_u64(0xABCDULL, 4, 8) == 0xBCULL, "BMI1/BEXTR");

    // BMI2。
    require(_pdep_u64(0b11ULL, 0xF0ULL) == 0x30ULL, "BMI2/PDEP");
    require(_pext_u64(0x30ULL, 0xF0ULL) == 0x3ULL, "BMI2/PEXT");
    require(_bzhi_u64(0xFFFFFFFFULL, 8) == 0xFFULL, "BMI2/BZHI");
    unsigned long long high = 0;
    const unsigned long long low = _mulx_u64(3, 5, &high);
    require(low == 15 && high == 0, "BMI2/MULX");

    // LZCNT / POPCNT / TZCNT 的标准库入口。
    require(std::countl_zero<uint64_t>(1) == 63, "LZCNT");
    require(std::popcount<uint32_t>(0xF0F0U) == 8, "POPCNT");
    require(std::countr_zero<uint64_t>(1ULL << 7) == 7, "TZCNT");

    // MOVBE 级别的字节序能力。
    require(std::byteswap<uint32_t>(0x11223344U) == 0x44332211U, "MOVBE/BSWAP");
#elif defined(QIMEN_ARCH_ARM_APPLE) || defined(QIMEN_ARCH_ARM_V9) || \
    defined(QIMEN_ARCH_ARM_WINDOWS)
    require(std::fma(2.0, 3.0, 1.0) == 7.0, "ARM FMA");
    require(std::countl_zero<uint64_t>(1) == 63, "ARM CLZ");
    require(std::popcount<uint32_t>(0xF0F0U) == 8, "ARM CNT");
    require(std::countr_zero<uint64_t>(1ULL << 7) == 7, "ARM RBIT/CLZ");
    require(std::byteswap<uint32_t>(0x11223344U) == 0x44332211U, "ARM REV");

#if defined(__clang__) || defined(__GNUC__)
    // NEON 是 ARM64 的基线 SIMD。
    const int32x4_t neon = vaddq_s32(vdupq_n_s32(1), vdupq_n_s32(2));
    int32_t lanes[4]{};
    vst1q_s32(lanes, neon);
    require(lanes[0] == 3 && lanes[3] == 3, "ARM NEON");
#endif
#endif
}

}  // namespace qimen::arch
