// NSCAD 2D CAD Kernel - exact in-circle sign for double coordinates.
//
// incircle_sign(a, b, c, d) is the exact sign of the in-circle determinant
// of d against triangle (a, b, c). When orient_sign(a, b, c) > 0 the
// return is +1 if d is inside the circumcircle, 0 if d is cocircular, and
// -1 if d is outside. The predicate reuses two_sum / two_prod / grow from
// exact_orient.hpp; it does not copy orient2d.
//
// The determinant is degree 4. The orient_sign floor 2^-400 is not enough:
// (2^-400)^4 = 2^-1600 underflows IEEE-754 binary64. The fast path
// (filter + Shewchuk raw-coordinate expansion, proven length <= 384) runs
// only when every coordinate is zero or at least 2^-240 after an optional
// common power-of-two scale. Mixed scales that still have a tiny nonzero
// coordinate take a cold stack-integer dyadic fallback: no heap, no
// underflow to zero, and no assert abort. Every finite coordinate in
// [-MAX_COORDINATE, MAX_COORDINATE], including subnormals, is exact.
#pragma once

#include "exact_orient.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace nscad::kernel::detail::exact {

inline constexpr int kIncircleTinyExp = -240;
inline constexpr std::size_t kExpCap = 384;
inline constexpr int kStackLimbs = 256;

[[nodiscard]] inline bool expansion_nonzero(double v) noexcept {
    return std::fpclassify(v) != FP_ZERO;
}

[[nodiscard]] inline std::size_t fast_expansion_sum_zeroelim(const double* e, std::size_t elen,
                                                             const double* f, std::size_t flen,
                                                             double* h) noexcept {
    if (elen == 0) {
        for (std::size_t i = 0; i < flen; ++i) {
            h[i] = f[i];
        }
        return flen;
    }
    if (flen == 0) {
        for (std::size_t i = 0; i < elen; ++i) {
            h[i] = e[i];
        }
        return elen;
    }
    double enow = e[0];
    double fnow = f[0];
    std::size_t eindex = 0;
    std::size_t findex = 0;
    double q = 0.0;
    if ((fnow > enow) == (fnow > -enow)) {
        q = enow;
        ++eindex;
        if (eindex < elen) {
            enow = e[eindex];
        }
    } else {
        q = fnow;
        ++findex;
        if (findex < flen) {
            fnow = f[findex];
        }
    }
    std::size_t hindex = 0;
    if (eindex < elen && findex < flen) {
        double qnew = 0.0;
        double hh = 0.0;
        if ((fnow > enow) == (fnow > -enow)) {
            two_sum(enow, q, qnew, hh);
            ++eindex;
            if (eindex < elen) {
                enow = e[eindex];
            }
        } else {
            two_sum(fnow, q, qnew, hh);
            ++findex;
            if (findex < flen) {
                fnow = f[findex];
            }
        }
        q = qnew;
        if (expansion_nonzero(hh)) {
            h[hindex++] = hh;
        }
        while (eindex < elen && findex < flen) {
            if ((fnow > enow) == (fnow > -enow)) {
                two_sum(q, enow, qnew, hh);
                ++eindex;
                if (eindex < elen) {
                    enow = e[eindex];
                }
            } else {
                two_sum(q, fnow, qnew, hh);
                ++findex;
                if (findex < flen) {
                    fnow = f[findex];
                }
            }
            q = qnew;
            if (expansion_nonzero(hh)) {
                h[hindex++] = hh;
            }
        }
    }
    while (eindex < elen) {
        double qnew = 0.0;
        double hh = 0.0;
        two_sum(q, enow, qnew, hh);
        ++eindex;
        if (eindex < elen) {
            enow = e[eindex];
        }
        q = qnew;
        if (expansion_nonzero(hh)) {
            h[hindex++] = hh;
        }
    }
    while (findex < flen) {
        double qnew = 0.0;
        double hh = 0.0;
        two_sum(q, fnow, qnew, hh);
        ++findex;
        if (findex < flen) {
            fnow = f[findex];
        }
        q = qnew;
        if (expansion_nonzero(hh)) {
            h[hindex++] = hh;
        }
    }
    if (expansion_nonzero(q) || hindex == 0) {
        h[hindex++] = q;
    }
    assert(hindex <= kExpCap);
    return hindex;
}

[[nodiscard]] inline std::size_t scale_expansion_zeroelim(const double* e, std::size_t elen, double b,
                                                          double* h) noexcept {
    if (elen == 0 || !expansion_nonzero(b)) {
        h[0] = 0.0;
        return 1;
    }
    double q = 0.0;
    double hh = 0.0;
    two_prod(e[0], b, q, hh);
    std::size_t hindex = 0;
    if (expansion_nonzero(hh)) {
        h[hindex++] = hh;
    }
    for (std::size_t i = 1; i < elen; ++i) {
        double product1 = 0.0;
        double product0 = 0.0;
        two_prod(e[i], b, product1, product0);
        double sum = 0.0;
        two_sum(q, product0, sum, hh);
        if (expansion_nonzero(hh)) {
            h[hindex++] = hh;
        }
        two_sum(product1, sum, q, hh);
        if (expansion_nonzero(hh)) {
            h[hindex++] = hh;
        }
    }
    if (expansion_nonzero(q) || hindex == 0) {
        h[hindex++] = q;
    }
    assert(hindex <= kExpCap);
    return hindex;
}

inline void negate_expansion(double* e, std::size_t n) noexcept {
    for (std::size_t i = 0; i < n; ++i) {
        e[i] = -e[i];
    }
}

[[nodiscard]] inline std::size_t copy_expansion(const double* e, std::size_t n, double* h) noexcept {
    if (n == 0) {
        h[0] = 0.0;
        return 1;
    }
    for (std::size_t i = 0; i < n; ++i) {
        h[i] = e[i];
    }
    return n;
}

// ab = ax*by - bx*ay, length <= 4.
[[nodiscard]] inline std::size_t two_product_orient(double ax, double ay, double bx, double by,
                                                    double* h) noexcept {
    double p[2];
    double q[2];
    two_prod(ax, by, p[1], p[0]);
    two_prod(bx, ay, q[1], q[0]);
    q[0] = -q[0];
    q[1] = -q[1];
    const std::size_t np = expansion_nonzero(p[0]) ? 2u : (expansion_nonzero(p[1]) ? 1u : 0u);
    const std::size_t nq = expansion_nonzero(q[0]) ? 2u : (expansion_nonzero(q[1]) ? 1u : 0u);
    const double* ps = expansion_nonzero(p[0]) ? p : &p[1];
    const double* qs = expansion_nonzero(q[0]) ? q : &q[1];
    return fast_expansion_sum_zeroelim(ps, np, qs, nq, h);
}

// orient(a,b,c) as ab + bc + ca, length <= 12.
[[nodiscard]] inline std::size_t orient_expansion(const Point2D& a, const Point2D& b, const Point2D& c,
                                                  double* h, double* t0, double* t1,
                                                  double* t2) noexcept {
    const std::size_t n0 = two_product_orient(a.x, a.y, b.x, b.y, t0);
    const std::size_t n1 = two_product_orient(b.x, b.y, c.x, c.y, t1);
    const std::size_t n2 = two_product_orient(c.x, c.y, a.x, a.y, t2);
    const std::size_t n01 = fast_expansion_sum_zeroelim(t0, n0, t1, n1, h);
    const std::size_t n = fast_expansion_sum_zeroelim(h, n01, t2, n2, t0);
    return copy_expansion(t0, n, h);
}

[[nodiscard]] inline std::size_t lift_expansion(const Point2D& p, double* h) noexcept {
    double x2[2];
    double y2[2];
    two_prod(p.x, p.x, x2[1], x2[0]);
    two_prod(p.y, p.y, y2[1], y2[0]);
    const std::size_t nx = expansion_nonzero(x2[0]) ? 2u : (expansion_nonzero(x2[1]) ? 1u : 0u);
    const std::size_t ny = expansion_nonzero(y2[0]) ? 2u : (expansion_nonzero(y2[1]) ? 1u : 0u);
    const double* xs = expansion_nonzero(x2[0]) ? x2 : &x2[1];
    const double* ys = expansion_nonzero(y2[0]) ? y2 : &y2[1];
    return fast_expansion_sum_zeroelim(xs, nx, ys, ny, h);
}

[[nodiscard]] inline std::size_t multiply_expansions(const double* e, std::size_t elen, const double* f,
                                                     std::size_t flen, double* h, double* scaled,
                                                     double* acc) noexcept {
    if (elen == 0 || flen == 0) {
        h[0] = 0.0;
        return 1;
    }
    std::size_t n_acc = 0;
    for (std::size_t i = 0; i < flen; ++i) {
        const std::size_t ns = scale_expansion_zeroelim(e, elen, f[i], scaled);
        if (n_acc == 0) {
            n_acc = copy_expansion(scaled, ns, acc);
        } else {
            n_acc = fast_expansion_sum_zeroelim(acc, n_acc, scaled, ns, h);
            n_acc = copy_expansion(h, n_acc, acc);
        }
    }
    return copy_expansion(acc, n_acc, h);
}

[[nodiscard]] inline bool coord_fast_ok(double v, double tiny) noexcept {
    const double a = std::abs(v);
    return std::isfinite(v) && a <= policy::MAX_COORDINATE &&
           (std::fpclassify(v) == FP_ZERO || a >= tiny);
}

[[nodiscard]] inline bool incircle_range_ok(const Point2D& p) noexcept {
    const double tiny = std::ldexp(1.0, kIncircleTinyExp);
    return coord_fast_ok(p.x, tiny) && coord_fast_ok(p.y, tiny);
}

[[nodiscard]] inline double max_abs_coord(const Point2D& p) noexcept {
    return std::fmax(std::abs(p.x), std::abs(p.y));
}

[[nodiscard]] inline int common_scale_exp(double m) noexcept {
    if (std::fpclassify(m) == FP_ZERO || m >= 1.0) {
        return 0;
    }
    int exp = 0;
    (void)std::frexp(m, &exp);
    return 1 - exp;
}

[[nodiscard]] inline Point2D scaled_point(const Point2D& p, int k) noexcept {
    if (k == 0) {
        return p;
    }
    return {std::ldexp(p.x, k), std::ldexp(p.y, k)};
}

[[nodiscard]] inline int expansion_sign(const double* e, std::size_t n) noexcept {
    for (std::size_t i = n; i-- > 0;) {
        if (expansion_nonzero(e[i])) {
            return e[i] > 0.0 ? 1 : -1;
        }
    }
    return 0;
}

// Shewchuk raw-coordinate expansion:
//   det = alift*orient(b,c,d) - blift*orient(a,c,d) + clift*orient(a,b,d)
//         - dlift*orient(a,b,c)
// Proven component bounds: orient <= 12, lift <= 4, lift*orient <= 96,
// four-term sum <= 384. The translated 3x3 form is not used.
// The 4x4 sign matches the translated in-circle sign: +1 = inside when
// (a,b,c) is CCW.
[[nodiscard]] inline int incircle_sign_exact(const Point2D& a, const Point2D& b, const Point2D& c,
                                             const Point2D& d) noexcept {
    double t0[kExpCap];
    double t1[kExpCap];
    double t2[kExpCap];
    double scaled[kExpCap];
    double acc[kExpCap];
    double alift[kExpCap];
    double blift[kExpCap];
    double clift[kExpCap];
    double dlift[kExpCap];
    double bcd[kExpCap];
    double acd[kExpCap];
    double abd[kExpCap];
    double abc[kExpCap];
    double term[kExpCap];
    double sum[kExpCap];

    const std::size_t n_alift = lift_expansion(a, alift);
    const std::size_t n_blift = lift_expansion(b, blift);
    const std::size_t n_clift = lift_expansion(c, clift);
    const std::size_t n_dlift = lift_expansion(d, dlift);
    const std::size_t n_bcd = orient_expansion(b, c, d, bcd, t0, t1, t2);
    const std::size_t n_acd = orient_expansion(a, c, d, acd, t0, t1, t2);
    const std::size_t n_abd = orient_expansion(a, b, d, abd, t0, t1, t2);
    const std::size_t n_abc = orient_expansion(a, b, c, abc, t0, t1, t2);

    std::size_t n_term = multiply_expansions(alift, n_alift, bcd, n_bcd, term, scaled, acc);
    std::size_t n_sum = copy_expansion(term, n_term, sum);

    n_term = multiply_expansions(blift, n_blift, acd, n_acd, term, scaled, acc);
    negate_expansion(term, n_term);
    n_sum = fast_expansion_sum_zeroelim(sum, n_sum, term, n_term, t0);
    n_sum = copy_expansion(t0, n_sum, sum);

    n_term = multiply_expansions(clift, n_clift, abd, n_abd, term, scaled, acc);
    n_sum = fast_expansion_sum_zeroelim(sum, n_sum, term, n_term, t0);
    n_sum = copy_expansion(t0, n_sum, sum);

    n_term = multiply_expansions(dlift, n_dlift, abc, n_abc, term, scaled, acc);
    negate_expansion(term, n_term);
    n_sum = fast_expansion_sum_zeroelim(sum, n_sum, term, n_term, t0);
    return expansion_sign(t0, n_sum);
}

// ---- cold stack-integer dyadic fallback (no heap) ----

struct StackInt {
    std::uint32_t w[kStackLimbs]{};
    int n = 0;
    bool neg = false;

    void trim() noexcept {
        while (n > 0 && w[n - 1] == 0u) {
            --n;
        }
        if (n == 0) {
            neg = false;
        }
    }
};

struct Dyadic {
    StackInt mag;
    int pow2 = 0;
};

inline void stack_from_u64(StackInt& out, std::uint64_t value) noexcept {
    out.n = 0;
    out.neg = false;
    out.w[0] = 0;
    if (value == 0u) {
        return;
    }
    out.w[0] = static_cast<std::uint32_t>(value);
    value >>= 32u;
    out.n = 1;
    if (value != 0u) {
        out.w[1] = static_cast<std::uint32_t>(value);
        out.n = 2;
    }
}

[[nodiscard]] inline int stack_cmp_abs(const StackInt& a, const StackInt& b) noexcept {
    if (a.n != b.n) {
        return a.n < b.n ? -1 : 1;
    }
    for (int i = a.n; i-- > 0;) {
        if (a.w[i] != b.w[i]) {
            return a.w[i] < b.w[i] ? -1 : 1;
        }
    }
    return 0;
}

inline void stack_add_abs(StackInt& a, const StackInt& b) noexcept {
    const int n = a.n > b.n ? a.n : b.n;
    std::uint64_t carry = 0;
    for (int i = 0; i < n; ++i) {
        const std::uint64_t av = i < a.n ? a.w[i] : 0u;
        const std::uint64_t bv = i < b.n ? b.w[i] : 0u;
        const std::uint64_t sum = av + bv + carry;
        a.w[i] = static_cast<std::uint32_t>(sum);
        carry = sum >> 32u;
    }
    a.n = n;
    if (carry != 0u) {
        assert(a.n < kStackLimbs);
        a.w[a.n++] = static_cast<std::uint32_t>(carry);
    }
}

inline void stack_sub_abs(StackInt& a, const StackInt& b) noexcept {
    std::int64_t borrow = 0;
    for (int i = 0; i < a.n; ++i) {
        const std::int64_t bv = i < b.n ? static_cast<std::int64_t>(b.w[i]) : 0;
        std::int64_t diff = static_cast<std::int64_t>(a.w[i]) - bv - borrow;
        if (diff < 0) {
            diff += 0x100000000LL;
            borrow = 1;
        } else {
            borrow = 0;
        }
        a.w[i] = static_cast<std::uint32_t>(diff);
    }
    a.trim();
}

inline void stack_shl_bits(StackInt& a, int bits) noexcept {
    if (a.n == 0 || bits <= 0) {
        return;
    }
    const int limb_shift = bits / 32;
    const int bit_shift = bits % 32;
    assert(a.n + limb_shift + 1 <= kStackLimbs);
    if (bit_shift != 0) {
        std::uint32_t carry = 0;
        for (int i = 0; i < a.n; ++i) {
            const std::uint32_t next = a.w[i] >> (32 - bit_shift);
            a.w[i] = (a.w[i] << bit_shift) | carry;
            carry = next;
        }
        if (carry != 0u) {
            a.w[a.n++] = carry;
        }
    }
    if (limb_shift != 0) {
        for (int i = a.n; i-- > 0;) {
            a.w[i + limb_shift] = a.w[i];
        }
        for (int i = 0; i < limb_shift; ++i) {
            a.w[i] = 0;
        }
        a.n += limb_shift;
    }
}

inline void stack_mul(StackInt& out, const StackInt& a, const StackInt& b) noexcept {
    out.n = 0;
    out.neg = false;
    if (a.n == 0 || b.n == 0) {
        return;
    }
    assert(a.n + b.n <= kStackLimbs);
    for (int i = 0; i < a.n + b.n; ++i) {
        out.w[i] = 0;
    }
    for (int i = 0; i < a.n; ++i) {
        std::uint64_t carry = 0;
        for (int j = 0; j < b.n; ++j) {
            const std::uint64_t cur =
                static_cast<std::uint64_t>(out.w[i + j]) +
                static_cast<std::uint64_t>(a.w[i]) * static_cast<std::uint64_t>(b.w[j]) + carry;
            out.w[i + j] = static_cast<std::uint32_t>(cur);
            carry = cur >> 32u;
        }
        out.w[i + b.n] = static_cast<std::uint32_t>(carry);
    }
    out.n = a.n + b.n;
    out.neg = a.neg != b.neg;
    out.trim();
}

[[nodiscard]] inline Dyadic dyadic_from_double(double x) noexcept {
    Dyadic d;
    if (std::fpclassify(x) == FP_ZERO) {
        return d;
    }
    int exp = 0;
    const double frac = std::frexp(x, &exp);
    const auto bits = static_cast<std::int64_t>(std::ldexp(frac, 53));
    const std::uint64_t mag =
        bits < 0 ? static_cast<std::uint64_t>(-bits) : static_cast<std::uint64_t>(bits);
    stack_from_u64(d.mag, mag);
    d.mag.neg = bits < 0;
    d.pow2 = exp - 53;
    return d;
}

inline void dyadic_align(Dyadic& a, Dyadic& b) noexcept {
    if (a.mag.n == 0) {
        a.pow2 = b.pow2;
        return;
    }
    if (b.mag.n == 0) {
        b.pow2 = a.pow2;
        return;
    }
    if (a.pow2 < b.pow2) {
        stack_shl_bits(b.mag, b.pow2 - a.pow2);
        b.pow2 = a.pow2;
    } else if (b.pow2 < a.pow2) {
        stack_shl_bits(a.mag, a.pow2 - b.pow2);
        a.pow2 = b.pow2;
    }
}

[[nodiscard]] inline Dyadic dyadic_add(Dyadic a, Dyadic b) noexcept {
    if (a.mag.n == 0) {
        return b;
    }
    if (b.mag.n == 0) {
        return a;
    }
    dyadic_align(a, b);
    Dyadic r;
    r.pow2 = a.pow2;
    if (a.mag.neg == b.mag.neg) {
        r.mag = a.mag;
        stack_add_abs(r.mag, b.mag);
        r.mag.neg = a.mag.neg;
    } else {
        const int cmp = stack_cmp_abs(a.mag, b.mag);
        if (cmp == 0) {
            return {};
        }
        if (cmp > 0) {
            r.mag = a.mag;
            stack_sub_abs(r.mag, b.mag);
            r.mag.neg = a.mag.neg;
        } else {
            r.mag = b.mag;
            stack_sub_abs(r.mag, a.mag);
            r.mag.neg = b.mag.neg;
        }
    }
    r.mag.trim();
    return r;
}

[[nodiscard]] inline Dyadic dyadic_neg(Dyadic a) noexcept {
    if (a.mag.n != 0) {
        a.mag.neg = !a.mag.neg;
    }
    return a;
}

[[nodiscard]] inline Dyadic dyadic_sub(Dyadic a, const Dyadic& b) noexcept {
    return dyadic_add(a, dyadic_neg(b));
}

[[nodiscard]] inline Dyadic dyadic_mul(const Dyadic& a, const Dyadic& b) noexcept {
    Dyadic r;
    if (a.mag.n == 0 || b.mag.n == 0) {
        return r;
    }
    stack_mul(r.mag, a.mag, b.mag);
    r.pow2 = a.pow2 + b.pow2;
    return r;
}

[[nodiscard]] inline int dyadic_sign(const Dyadic& a) noexcept {
    if (a.mag.n == 0) {
        return 0;
    }
    return a.mag.neg ? -1 : 1;
}

[[nodiscard]] inline Dyadic dyadic_orient(const Point2D& a, const Point2D& b, const Point2D& c) noexcept {
    const Dyadic abx = dyadic_sub(dyadic_from_double(b.x), dyadic_from_double(a.x));
    const Dyadic aby = dyadic_sub(dyadic_from_double(b.y), dyadic_from_double(a.y));
    const Dyadic acx = dyadic_sub(dyadic_from_double(c.x), dyadic_from_double(a.x));
    const Dyadic acy = dyadic_sub(dyadic_from_double(c.y), dyadic_from_double(a.y));
    return dyadic_sub(dyadic_mul(abx, acy), dyadic_mul(aby, acx));
}

[[nodiscard]] inline Dyadic dyadic_lift(const Point2D& p) noexcept {
    const Dyadic x = dyadic_from_double(p.x);
    const Dyadic y = dyadic_from_double(p.y);
    return dyadic_add(dyadic_mul(x, x), dyadic_mul(y, y));
}

[[nodiscard]] inline int orient_sign_cold(const Point2D& a, const Point2D& b, const Point2D& c) noexcept {
    return dyadic_sign(dyadic_orient(a, b, c));
}

[[nodiscard]] inline int incircle_sign_cold(const Point2D& a, const Point2D& b, const Point2D& c,
                                            const Point2D& d) noexcept {
    const Dyadic alift = dyadic_lift(a);
    const Dyadic blift = dyadic_lift(b);
    const Dyadic clift = dyadic_lift(c);
    const Dyadic dlift = dyadic_lift(d);
    Dyadic det = dyadic_mul(alift, dyadic_orient(b, c, d));
    det = dyadic_sub(det, dyadic_mul(blift, dyadic_orient(a, c, d)));
    det = dyadic_add(det, dyadic_mul(clift, dyadic_orient(a, b, d)));
    det = dyadic_sub(det, dyadic_mul(dlift, dyadic_orient(a, b, c)));
    return dyadic_sign(det);
}

[[nodiscard]] inline bool four_incircle_fast(const Point2D& a, const Point2D& b, const Point2D& c,
                                             const Point2D& d) noexcept {
    return incircle_range_ok(a) && incircle_range_ok(b) && incircle_range_ok(c) && incircle_range_ok(d);
}

[[nodiscard]] inline bool three_orient_fast(const Point2D& a, const Point2D& b,
                                            const Point2D& c) noexcept {
    return exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c);
}

// Precondition: finite coordinates with |x|,|y| <= MAX_COORDINATE.
// Debug builds assert that. Tiny or mixed-scale predicates never abort.
// The return is only -1, 0, or +1.
[[nodiscard]] inline int incircle_sign(const Point2D& a, const Point2D& b, const Point2D& c,
                                       const Point2D& d) noexcept {
    assert(std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(b.x) && std::isfinite(b.y) &&
           std::isfinite(c.x) && std::isfinite(c.y) && std::isfinite(d.x) && std::isfinite(d.y));
    assert(std::abs(a.x) <= policy::MAX_COORDINATE && std::abs(a.y) <= policy::MAX_COORDINATE &&
           std::abs(b.x) <= policy::MAX_COORDINATE && std::abs(b.y) <= policy::MAX_COORDINATE &&
           std::abs(c.x) <= policy::MAX_COORDINATE && std::abs(c.y) <= policy::MAX_COORDINATE &&
           std::abs(d.x) <= policy::MAX_COORDINATE && std::abs(d.y) <= policy::MAX_COORDINATE);

    const double m = std::fmax(std::fmax(max_abs_coord(a), max_abs_coord(b)),
                               std::fmax(max_abs_coord(c), max_abs_coord(d)));
    const int k = common_scale_exp(m);
    const Point2D as = scaled_point(a, k);
    const Point2D bs = scaled_point(b, k);
    const Point2D cs = scaled_point(c, k);
    const Point2D ds = scaled_point(d, k);
    if (!four_incircle_fast(as, bs, cs, ds)) {
        return incircle_sign_cold(a, b, c, d);
    }

    const double adx = as.x - ds.x;
    const double ady = as.y - ds.y;
    const double bdx = bs.x - ds.x;
    const double bdy = bs.y - ds.y;
    const double cdx = cs.x - ds.x;
    const double cdy = cs.y - ds.y;
    const double bdxcdy = bdx * cdy;
    const double cdxbdy = cdx * bdy;
    const double cdxady = cdx * ady;
    const double adxcdy = adx * cdy;
    const double adxbdy = adx * bdy;
    const double bdxady = bdx * ady;
    const double alift = adx * adx + ady * ady;
    const double blift = bdx * bdx + bdy * bdy;
    const double clift = cdx * cdx + cdy * cdy;
    const double det = alift * (bdxcdy - cdxbdy) + blift * (cdxady - adxcdy) + clift * (adxbdy - bdxady);
    const double permanent = (std::abs(bdxcdy) + std::abs(cdxbdy)) * alift +
                             (std::abs(cdxady) + std::abs(adxcdy)) * blift +
                             (std::abs(adxbdy) + std::abs(bdxady)) * clift;
    const double eps = std::numeric_limits<double>::epsilon() / 2.0;
    const double errbound = (10.0 + 96.0 * eps) * eps * permanent;
    if (det > errbound) {
        return 1;
    }
    if (-det > errbound) {
        return -1;
    }
    return incircle_sign_exact(as, bs, cs, ds);
}

// Orientation used by Delaunay. Fast path is the single orient_sign owner
// after an optional exact scale. Mixed tiny coordinates take the cold
// dyadic fallback. No copied orient2d.
[[nodiscard]] inline int orient_sign_scaled(const Point2D& a, const Point2D& b,
                                            const Point2D& c) noexcept {
    assert(std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(b.x) && std::isfinite(b.y) &&
           std::isfinite(c.x) && std::isfinite(c.y));
    const double m = std::fmax(max_abs_coord(a), std::fmax(max_abs_coord(b), max_abs_coord(c)));
    const int k = common_scale_exp(m);
    const Point2D as = scaled_point(a, k);
    const Point2D bs = scaled_point(b, k);
    const Point2D cs = scaled_point(c, k);
    if (!three_orient_fast(as, bs, cs)) {
        return orient_sign_cold(a, b, c);
    }
    return orient_sign(as, bs, cs);
}

}  // namespace nscad::kernel::detail::exact
