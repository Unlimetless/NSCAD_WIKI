// NSCAD 2D CAD Kernel - exact segment intersection rounded once to double.
//
// Computes the exact proper crossing of two finite segments using exact
// binary floating-point expansion arithmetic (Big/Term) and rounds the
// result once to nearest-even IEEE-754 double (<= 0.5 ulp per coordinate).
// Used by PolygonBoolean so long edges crossing at shallow angles do not
// suffer catastrophic cancellation.
#pragma once

#include "exact_orient.hpp"
#include "nscad/geometry.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace nscad::kernel::detail::exact {

struct BigInt {
    bool neg = false;
    std::vector<std::uint32_t> limbs;

    void trim() noexcept {
        while (!limbs.empty() && limbs.back() == 0u) {
            limbs.pop_back();
        }
        if (limbs.empty()) {
            neg = false;
        }
    }
};

inline BigInt big_from_u64(std::uint64_t value) {
    BigInt out;
    if (value == 0u) {
        return out;
    }
    out.limbs.push_back(static_cast<std::uint32_t>(value));
    value >>= 32u;
    if (value != 0u) {
        out.limbs.push_back(static_cast<std::uint32_t>(value));
    }
    return out;
}

inline int cmp_abs(const BigInt& a, const BigInt& b) noexcept {
    if (a.limbs.size() != b.limbs.size()) {
        return a.limbs.size() < b.limbs.size() ? -1 : 1;
    }
    for (std::size_t i = a.limbs.size(); i-- > 0;) {
        if (a.limbs[i] != b.limbs[i]) {
            return a.limbs[i] < b.limbs[i] ? -1 : 1;
        }
    }
    return 0;
}

inline BigInt add_abs(BigInt a, const BigInt& b) {
    std::uint64_t carry = 0;
    const std::size_t n = std::max(a.limbs.size(), b.limbs.size());
    a.limbs.resize(n, 0u);
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint64_t bv = i < b.limbs.size() ? b.limbs[i] : 0u;
        carry += static_cast<std::uint64_t>(a.limbs[i]) + bv;
        a.limbs[i] = static_cast<std::uint32_t>(carry);
        carry >>= 32u;
    }
    if (carry != 0u) {
        a.limbs.push_back(static_cast<std::uint32_t>(carry));
    }
    return a;
}

inline BigInt sub_abs(BigInt a, const BigInt& b) {
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < a.limbs.size(); ++i) {
        const std::int64_t bv = i < b.limbs.size() ? static_cast<std::int64_t>(b.limbs[i]) : 0;
        std::int64_t v = static_cast<std::int64_t>(a.limbs[i]) - bv - borrow;
        if (v < 0) {
            v += static_cast<std::int64_t>(0x100000000LL);
            borrow = 1;
        } else {
            borrow = 0;
        }
        a.limbs[i] = static_cast<std::uint32_t>(v);
    }
    a.trim();
    return a;
}

inline BigInt add_signed(BigInt a, const BigInt& b) {
    if (a.neg == b.neg) {
        const bool neg = a.neg;
        BigInt sum = add_abs(std::move(a), b);
        sum.neg = neg && !sum.limbs.empty();
        return sum;
    }
    if (cmp_abs(a, b) >= 0) {
        const bool neg = a.neg;
        BigInt sum = sub_abs(std::move(a), b);
        sum.neg = neg && !sum.limbs.empty();
        return sum;
    }
    const bool neg = b.neg;
    BigInt sum = sub_abs(b, a);
    sum.neg = neg && !sum.limbs.empty();
    return sum;
}

inline BigInt shl_bits(BigInt a, int bits) {
    if (a.limbs.empty() || bits <= 0) {
        return a;
    }
    const int words = bits / 32;
    const int rem = bits % 32;
    if (words > 0) {
        a.limbs.insert(a.limbs.begin(), static_cast<std::size_t>(words), 0u);
    }
    if (rem > 0) {
        std::uint32_t carry = 0;
        for (std::uint32_t& word : a.limbs) {
            const std::uint32_t next = word >> (32 - rem);
            word = static_cast<std::uint32_t>((word << rem) | carry);
            carry = next;
        }
        if (carry != 0u) {
            a.limbs.push_back(carry);
        }
    }
    return a;
}

inline void shr1_inplace(BigInt& a) noexcept {
    std::uint32_t carry = 0;
    for (std::size_t i = a.limbs.size(); i-- > 0;) {
        const std::uint32_t next = a.limbs[i] & 1u;
        a.limbs[i] = (a.limbs[i] >> 1u) | (carry << 31u);
        carry = next;
    }
    a.trim();
}

inline int top_bit(const BigInt& a) noexcept {
    if (a.limbs.empty()) {
        return -1;
    }
    const std::size_t last = a.limbs.size() - 1;
    const std::uint32_t w = a.limbs[last];
    int b = 31;
    while (b > 0 && ((w >> b) & 1u) == 0u) {
        --b;
    }
    return static_cast<int>(last) * 32 + b;
}

struct ExactTerm {
    BigInt mag;
    int pow2 = 0;
};

inline ExactTerm term_from_double(double x) {
    ExactTerm t;
    if (std::fpclassify(x) == FP_ZERO) {
        return t;
    }
    int be = 0;
    const double frac = std::frexp(x, &be);
    const auto bits = static_cast<std::int64_t>(std::ldexp(frac, 53));
    const std::uint64_t abs_bits =
        bits < 0 ? static_cast<std::uint64_t>(-bits) : static_cast<std::uint64_t>(bits);
    t.mag = big_from_u64(abs_bits);
    t.mag.neg = bits < 0;
    t.pow2 = be - 53;
    return t;
}

inline ExactTerm mul_term(const ExactTerm& a, const ExactTerm& b) {
    ExactTerm r;
    r.pow2 = a.pow2 + b.pow2;
    if (a.mag.limbs.empty() || b.mag.limbs.empty()) {
        return r;
    }
    r.mag.neg = a.mag.neg != b.mag.neg;
    std::vector<std::uint64_t> acc(a.mag.limbs.size() + b.mag.limbs.size(), 0u);
    for (std::size_t i = 0; i < a.mag.limbs.size(); ++i) {
        std::uint64_t carry = 0;
        for (std::size_t j = 0; j < b.mag.limbs.size(); ++j) {
            const std::uint64_t v = acc[i + j] + carry +
                                    static_cast<std::uint64_t>(a.mag.limbs[i]) * b.mag.limbs[j];
            acc[i + j] = v & 0xffffffffu;
            carry = v >> 32u;
        }
        acc[i + b.mag.limbs.size()] += carry;
    }
    std::uint64_t spill = 0;
    for (std::uint64_t& word : acc) {
        spill += word;
        word = spill & 0xffffffffu;
        spill >>= 32u;
    }
    for (const std::uint64_t word : acc) {
        r.mag.limbs.push_back(static_cast<std::uint32_t>(word));
    }
    while (spill != 0u) {
        r.mag.limbs.push_back(static_cast<std::uint32_t>(spill));
        spill >>= 32u;
    }
    r.mag.trim();
    return r;
}

inline ExactTerm add_term(ExactTerm a, ExactTerm b) {
    if (a.mag.limbs.empty()) {
        return b;
    }
    if (b.mag.limbs.empty()) {
        return a;
    }
    if (a.pow2 < b.pow2) {
        std::swap(a, b);
    }
    a.mag = shl_bits(std::move(a.mag), a.pow2 - b.pow2);
    a.pow2 = b.pow2;
    a.mag = add_signed(std::move(a.mag), b.mag);
    return a;
}

inline ExactTerm sub_term(ExactTerm a, ExactTerm b) {
    if (!b.mag.limbs.empty()) {
        b.mag.neg = !b.mag.neg;
    }
    return add_term(std::move(a), std::move(b));
}

// Computes num / den rounded once to nearest-even IEEE-754 double.
// Precondition: !den.mag.limbs.empty(). An empty denominator is misuse:
// debug builds assert, then every build returns quiet_NaN (not 4.0).
// An empty numerator with a non-empty denominator returns +0.
inline double div_term_to_double(const ExactTerm& num, const ExactTerm& den) {
    assert(!den.mag.limbs.empty());
    if (den.mag.limbs.empty()) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (num.mag.limbs.empty()) {
        return 0.0;
    }
    const bool neg = num.mag.neg != den.mag.neg;
    const int tn = top_bit(num.mag);
    const int td = top_bit(den.mag);
    const int s = 54 - (tn - td);
    BigInt rem = num.mag;
    rem.neg = false;
    BigInt d = den.mag;
    d.neg = false;
    if (s > 0) {
        rem = shl_bits(std::move(rem), s);
    } else if (s < 0) {
        d = shl_bits(std::move(d), -s);
    }
    BigInt d_shift = shl_bits(d, 54);
    std::uint64_t q = 0;
    for (int k = 54; k >= 0; --k) {
        if (cmp_abs(rem, d_shift) >= 0) {
            rem = sub_abs(std::move(rem), d_shift);
            q |= (std::uint64_t{1} << static_cast<unsigned>(k));
        }
        shr1_inplace(d_shift);
    }
    const bool has_rem = !rem.limbs.empty();
    int exp = (num.pow2 - den.pow2) - s;
    std::uint64_t mant = 0;
    bool round_bit = false;
    bool sticky = false;
    if (q >= (std::uint64_t{1} << 54u)) {
        mant = q >> 2u;
        round_bit = ((q >> 1u) & 1u) != 0u;
        sticky = ((q & 1u) != 0u) || has_rem;
        exp += 2;
    } else {
        mant = q >> 1u;
        round_bit = (q & 1u) != 0u;
        sticky = has_rem;
        exp += 1;
    }
    if (round_bit && (sticky || (mant & 1u) != 0u)) {
        ++mant;
        if (mant == (std::uint64_t{1} << 53u)) {
            mant >>= 1u;
            ++exp;
        }
    }
    const double val = std::ldexp(static_cast<double>(mant), exp);
    return neg ? -val : val;
}

// Exact proper crossing of open segments (a1, a2) and (b1, b2), rounded once
// to double per coordinate. Returns false if segments do not properly cross.
[[nodiscard]] inline bool exact_proper_crossing(const Point2D& a1, const Point2D& a2,
                                                const Point2D& b1, const Point2D& b2,
                                                Point2D& hit) {
    if (std::max(a1.x, a2.x) < std::min(b1.x, b2.x) ||
        std::max(b1.x, b2.x) < std::min(a1.x, a2.x) ||
        std::max(a1.y, a2.y) < std::min(b1.y, b2.y) ||
        std::max(b1.y, b2.y) < std::min(a1.y, a2.y)) {
        return false;
    }
    const int o1 = orient_sign(a1, a2, b1);
    const int o2 = orient_sign(a1, a2, b2);
    if (o1 * o2 >= 0) {
        return false;
    }
    const int o3 = orient_sign(b1, b2, a1);
    const int o4 = orient_sign(b1, b2, a2);
    if (o3 * o4 >= 0) {
        return false;
    }
    const ExactTerm a1x = term_from_double(a1.x);
    const ExactTerm a1y = term_from_double(a1.y);
    const ExactTerm dax = sub_term(term_from_double(a2.x), a1x);
    const ExactTerm day = sub_term(term_from_double(a2.y), a1y);
    const ExactTerm dbx = sub_term(term_from_double(b2.x), term_from_double(b1.x));
    const ExactTerm dby = sub_term(term_from_double(b2.y), term_from_double(b1.y));
    const ExactTerm den = sub_term(mul_term(dax, dby), mul_term(day, dbx));
    if (den.mag.limbs.empty()) {
        return false;
    }
    const ExactTerm dpx = sub_term(term_from_double(b1.x), a1x);
    const ExactTerm dpy = sub_term(term_from_double(b1.y), a1y);
    const ExactTerm num_a = sub_term(mul_term(dpx, dby), mul_term(dpy, dbx));
    const ExactTerm hx_num = add_term(mul_term(a1x, den), mul_term(dax, num_a));
    const ExactTerm hy_num = add_term(mul_term(a1y, den), mul_term(day, num_a));
    hit.x = div_term_to_double(hx_num, den);
    hit.y = div_term_to_double(hy_num, den);
    if (same_value(a1.x, a2.x)) hit.x = a1.x;
    if (same_value(a1.y, a2.y)) hit.y = a1.y;
    if (same_value(b1.x, b2.x)) hit.x = b1.x;
    if (same_value(b1.y, b2.y)) hit.y = b1.y;
    return std::isfinite(hit.x) && std::isfinite(hit.y);
}

} // namespace nscad::kernel::detail::exact
