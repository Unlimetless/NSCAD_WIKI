#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Payne-Hanek pi/2 reduction for finite |x| > 2^20.
// Integer arithmetic only. No libm fmod, sin, or cos.
#ifndef NSCAD_SRC_MATH_TRIG_PAYNE_HANEK_HPP
#define NSCAD_SRC_MATH_TRIG_PAYNE_HANEK_HPP

#include <bit>
#include <cstdint>

namespace nscad::kernel::math::detail {

// Top 1280 fraction bits of 2/pi, most significant limb first.
// Limb 0 bit 63 has weight 2^-1. Value is round((2/pi) * 2^1280).
inline constexpr std::uint64_t kTwoOverPi[20] = {
    UINT64_C(0xa2f9836e4e441529), UINT64_C(0xfc2757d1f534ddc0),
    UINT64_C(0xdb6295993c439041), UINT64_C(0xfe5163abdebbc561),
    UINT64_C(0xb7246e3a424dd2e0), UINT64_C(0x06492eea09d1921c),
    UINT64_C(0xfe1deb1cb129a73e), UINT64_C(0xe88235f52ebb4484),
    UINT64_C(0xe99c7026b45f7e41), UINT64_C(0x3991d639835339f4),
    UINT64_C(0x9c845f8bbdf9283b), UINT64_C(0x1ff897ffde05980f),
    UINT64_C(0xef2f118b5a0a6d1f), UINT64_C(0x6d367ecf27cb09b7),
    UINT64_C(0x4f463f669e5fea2d), UINT64_C(0x7527bac7ebe5f17b),
    UINT64_C(0x3d0739f78a5292ea), UINT64_C(0x6bfb5fb11f8d5d08),
    UINT64_C(0x56033046fc7b6bab), UINT64_C(0xf0cfbc209af4361d),
};

// Little-endian limbs of round(pi * 2^256). Limb 4 is the integer 3.
inline constexpr std::uint64_t kPi256[5] = {
    UINT64_C(0x082efa98ec4e6c89), UINT64_C(0xa4093822299f31d0),
    UINT64_C(0x13198a2e03707344), UINT64_C(0x243f6a8885a308d3),
    UINT64_C(0x0000000000000003),
};

inline void mul_wide(std::uint64_t a, std::uint64_t b,
                     std::uint64_t& hi, std::uint64_t& lo) noexcept {
    const std::uint64_t a0 = a & UINT64_C(0xffffffff);
    const std::uint64_t a1 = a >> 32;
    const std::uint64_t b0 = b & UINT64_C(0xffffffff);
    const std::uint64_t b1 = b >> 32;
    const std::uint64_t p0 = a0 * b0;
    const std::uint64_t p1 = a0 * b1;
    const std::uint64_t p2 = a1 * b0;
    const std::uint64_t p3 = a1 * b1;
    const std::uint64_t mid = (p0 >> 32) + (p1 & UINT64_C(0xffffffff)) + (p2 & UINT64_C(0xffffffff));
    lo = (p0 & UINT64_C(0xffffffff)) | (mid << 32);
    hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
}

inline void add_at(std::uint64_t* p, int place, std::uint64_t lo, std::uint64_t hi) noexcept {
    const std::uint64_t s0 = p[place] + lo;
    const std::uint64_t c0 = (s0 < p[place]) ? UINT64_C(1) : UINT64_C(0);
    p[place] = s0;
    const std::uint64_t s1 = p[place + 1] + hi;
    const std::uint64_t c1 = (s1 < p[place + 1]) ? UINT64_C(1) : UINT64_C(0);
    const std::uint64_t s2 = s1 + c0;
    const std::uint64_t c2 = (s2 < s1) ? UINT64_C(1) : UINT64_C(0);
    p[place + 1] = s2;
    std::uint64_t carry = c1 + c2;
    for (int i = place + 2; carry != UINT64_C(0); ++i) {
        const std::uint64_t s = p[i] + carry;
        carry = (s < p[i]) ? UINT64_C(1) : UINT64_C(0);
        p[i] = s;
    }
}

inline std::uint64_t load_bits(const std::uint64_t* p, int nlimbs, int start, int count) noexcept {
    if (start < 0 || count <= 0 || count > 63) {
        return 0;
    }
    const int limb = start >> 6;
    if (limb >= nlimbs) {
        return 0;
    }
    const int off = start & 63;
    std::uint64_t w = p[limb] >> off;
    if (off != 0 && limb + 1 < nlimbs) {
        w |= p[limb + 1] << (64 - off);
    }
    if (count == 63) {
        return w & ((UINT64_C(1) << 63) - UINT64_C(1));
    }
    return w & ((UINT64_C(1) << count) - UINT64_C(1));
}

inline double pack_normal(std::uint64_t mant53, int exp_unb, bool neg) noexcept {
    if (mant53 == 0 || exp_unb > 1023 || exp_unb < -1022) {
        return 0.0;
    }
    const std::uint64_t frac = mant53 & ((UINT64_C(1) << 52) - UINT64_C(1));
    std::uint64_t bits = (static_cast<std::uint64_t>(exp_unb + 1023) << 52) | frac;
    if (neg) {
        bits |= UINT64_C(0x8000000000000000);
    }
    return std::bit_cast<double>(bits);
}

// Split value = integer / 2^scale into a high double and a same-sign tail.
inline void split_scaled(const std::uint64_t* limbs, int nlimbs, int scale,
                         bool neg, double& r_hi, double& r_lo) noexcept {
    int top = nlimbs - 1;
    while (top > 0 && limbs[top] == 0) {
        --top;
    }
    if (limbs[top] == 0) {
        r_hi = 0.0;
        r_lo = 0.0;
        return;
    }
    const int msb = top * 64 + (63 - std::countl_zero(limbs[top]));
    std::uint64_t hi_mant = 0;
    if (msb >= 52) {
        hi_mant = load_bits(limbs, nlimbs, msb - 52, 53);
    } else {
        hi_mant = load_bits(limbs, nlimbs, 0, msb + 1) << (52 - msb);
    }
    r_hi = pack_normal(hi_mant, msb - scale, neg);
    r_lo = 0.0;
    if (msb >= 105) {
        const std::uint64_t lo_mant = load_bits(limbs, nlimbs, msb - 105, 53);
        const int lo_msb_bit = msb - 105 + 52;
        r_lo = pack_normal(lo_mant, lo_msb_bit - scale, neg);
    }
}

// ax > 0, finite, and ax > 2^20 (normal, implicit bit set).
// Returns the quadrant in {0,1,2,3}. Writes a two-term remainder.
inline int reduce_pio2_large(double ax, double& r_hi, double& r_lo) noexcept {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(ax);
    const int exp = static_cast<int>((bits >> 52) & UINT64_C(0x7ff)) - 1023;
    const std::uint64_t mant =
        (bits & UINT64_C(0x000fffffffffffff)) | UINT64_C(0x0010000000000000);

    std::uint64_t prod[22] = {};
    for (int i = 0; i < 20; ++i) {
        std::uint64_t hi = 0;
        std::uint64_t lo = 0;
        mul_wide(mant, kTwoOverPi[i], hi, lo);
        add_at(prod, 19 - i, lo, hi);
    }

    // shift = 1280 - 160 - (exp - 52) = 1172 - exp.
    // Window bit 0 is the round bit of (ax * 2/pi * 2^160).
    const int start = (1172 - exp) - 1;
    const int limb = start >> 6;
    const int off = start & 63;
    std::uint64_t w0 = prod[limb] >> static_cast<unsigned>(off);
    std::uint64_t w1 = 0;
    std::uint64_t w2 = 0;
    std::uint64_t w3 = 0;
    if (off != 0) {
        w0 |= prod[limb + 1] << (64 - off);
        w1 = prod[limb + 1] >> static_cast<unsigned>(off);
        w1 |= prod[limb + 2] << (64 - off);
        w2 = prod[limb + 2] >> static_cast<unsigned>(off);
        w2 |= prod[limb + 3] << (64 - off);
        w3 = prod[limb + 3] >> static_cast<unsigned>(off);
    } else {
        w1 = prod[limb + 1];
        w2 = prod[limb + 2];
        w3 = prod[limb + 3];
    }
    const std::uint64_t round_bit = w0 & UINT64_C(1);
    std::uint64_t s0 = (w0 >> 1) | (w1 << 63);
    std::uint64_t s1 = (w1 >> 1) | (w2 << 63);
    std::uint64_t s2 = (w2 >> 1) | (w3 << 63);
    std::uint64_t s3 = w3 >> 1;
    if (round_bit != 0) {
        const std::uint64_t z0 = s0 + UINT64_C(1);
        const std::uint64_t c0 = (z0 == 0) ? UINT64_C(1) : UINT64_C(0);
        s0 = z0;
        const std::uint64_t z1 = s1 + c0;
        const std::uint64_t c1 = (c0 != 0 && z1 == 0) ? UINT64_C(1) : UINT64_C(0);
        s1 = z1;
        const std::uint64_t z2 = s2 + c1;
        const std::uint64_t c2 = (c1 != 0 && z2 == 0) ? UINT64_C(1) : UINT64_C(0);
        s2 = z2;
        s3 += c2;
    }

    // Bit 159 of the 160-bit fraction is the 0.5 place. It is s2 bit 31.
    const bool ge_half = (s2 & UINT64_C(0x80000000)) != 0;
    const std::uint64_t int_lo = (s2 >> 32) | (s3 << 32);
    unsigned q = static_cast<unsigned>(int_lo & UINT64_C(3));
    if (ge_half) {
        q = (q + 1u) & 3u;
    }

    std::uint64_t m0 = s0;
    std::uint64_t m1 = s1;
    std::uint64_t m2 = s2 & UINT64_C(0xffffffff);
    bool neg_r = false;
    if (ge_half) {
        m0 = ~s0;
        m1 = ~s1;
        m2 = (~s2) & UINT64_C(0xffffffff);
        const std::uint64_t z0 = m0 + UINT64_C(1);
        const std::uint64_t c0 = (z0 == 0) ? UINT64_C(1) : UINT64_C(0);
        m0 = z0;
        const std::uint64_t z1 = m1 + c0;
        const std::uint64_t c1 = (c0 != 0 && z1 == 0) ? UINT64_C(1) : UINT64_C(0);
        m1 = z1;
        m2 = (m2 + c1) & UINT64_C(0xffffffff);
        neg_r = true;
    }

    std::uint64_t acc[9] = {};
    const std::uint64_t mag[3] = {m0, m1, m2};
    for (int i = 0; i < 3; ++i) {
        if (mag[i] == 0) {
            continue;
        }
        for (int j = 0; j < 5; ++j) {
            std::uint64_t hi = 0;
            std::uint64_t lo = 0;
            mul_wide(mag[i], kPi256[j], hi, lo);
            add_at(acc, i + j, lo, hi);
        }
    }
    // r = mag * pi / 2^(160+1) = mag * kPi256 / 2^(256+160+1).
    split_scaled(acc, 9, 417, neg_r, r_hi, r_lo);
    return static_cast<int>(q);
}

} // namespace nscad::kernel::math::detail

#endif