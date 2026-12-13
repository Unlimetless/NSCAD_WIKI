// Independent audit driver for nscad exact predicates.
// Oracle arithmetic does not call the production BigInt / expansion code.
#include "internal/exact_crossing.hpp"
#include "internal/tolerance.hpp"

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <numeric>
#include <vector>

using nscad::kernel::Point2D;
namespace ex = nscad::kernel::detail::exact;
namespace det = nscad::kernel::detail;
using nscad::kernel::policy::ANGLE_ABS;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

static int g_sanity_fail = 0;

static std::uint64_t bits_of(double x) {
    std::uint64_t u = 0;
    std::memcpy(&u, &x, sizeof u);
    return u;
}

static bool bit_eq(double a, double b) { return bits_of(a) == bits_of(b); }

static int64_t monotone(double x) {
    std::uint64_t u = bits_of(x);
    std::int64_t s = 0;
    std::memcpy(&s, &u, sizeof s);
    if (s < 0) {
        s = std::numeric_limits<std::int64_t>::min() - s;
    }
    return s;
}

static long long ulp_between(double a, double b) {
    if (std::isnan(a) || std::isnan(b)) {
        return -1;
    }
    const std::int64_t da = monotone(a);
    const std::int64_t db = monotone(b);
    const std::int64_t d = da >= db ? da - db : db - da;
    return static_cast<long long>(d);
}

struct Nat {
    std::vector<std::uint32_t> w;
};

static void trim_nat(Nat& a) {
    while (!a.w.empty() && a.w.back() == 0u) {
        a.w.pop_back();
    }
}

static int cmp_nat(const Nat& a, const Nat& b) {
    if (a.w.size() != b.w.size()) {
        return a.w.size() < b.w.size() ? -1 : 1;
    }
    for (std::size_t i = a.w.size(); i-- > 0;) {
        if (a.w[i] != b.w[i]) {
            return a.w[i] < b.w[i] ? -1 : 1;
        }
    }
    return 0;
}

static Nat from_u64(std::uint64_t v) {
    Nat a;
    if (v == 0u) {
        return a;
    }
    a.w.push_back(static_cast<std::uint32_t>(v));
    v >>= 32u;
    if (v != 0u) {
        a.w.push_back(static_cast<std::uint32_t>(v));
    }
    return a;
}

static Nat add_nat(Nat a, const Nat& b) {
    const std::size_t n = a.w.size() > b.w.size() ? a.w.size() : b.w.size();
    a.w.resize(n, 0u);
    std::uint64_t carry = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint64_t bv = i < b.w.size() ? b.w[i] : 0u;
        carry += static_cast<std::uint64_t>(a.w[i]) + bv;
        a.w[i] = static_cast<std::uint32_t>(carry);
        carry >>= 32u;
    }
    if (carry != 0u) {
        a.w.push_back(static_cast<std::uint32_t>(carry));
    }
    return a;
}

static Nat sub_nat(Nat a, const Nat& b) {
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < a.w.size(); ++i) {
        const std::int64_t bv = i < b.w.size() ? static_cast<std::int64_t>(b.w[i]) : 0;
        std::int64_t v = static_cast<std::int64_t>(a.w[i]) - bv - borrow;
        if (v < 0) {
            v += 0x100000000LL;
            borrow = 1;
        } else {
            borrow = 0;
        }
        a.w[i] = static_cast<std::uint32_t>(v);
    }
    trim_nat(a);
    return a;
}

static Nat shl_nat(Nat a, int bits) {
    if (bits <= 0 || a.w.empty()) {
        return a;
    }
    const int words = bits / 32;
    const int rem = bits % 32;
    if (words > 0) {
        a.w.insert(a.w.begin(), static_cast<std::size_t>(words), 0u);
    }
    if (rem > 0) {
        std::uint32_t carry = 0;
        for (std::uint32_t& word : a.w) {
            const std::uint32_t next = word >> (32 - rem);
            word = static_cast<std::uint32_t>((word << rem) | carry);
            carry = next;
        }
        if (carry != 0u) {
            a.w.push_back(carry);
        }
    }
    return a;
}

static Nat shl1_or(Nat a, int incoming) {
    std::uint32_t carry = incoming != 0 ? 1u : 0u;
    for (std::uint32_t& word : a.w) {
        const std::uint32_t next = word >> 31u;
        word = static_cast<std::uint32_t>((word << 1u) | carry);
        carry = next;
    }
    if (carry != 0u) {
        a.w.push_back(carry);
    }
    if (a.w.empty() && incoming != 0) {
        a.w.push_back(1u);
    }
    return a;
}

static int bitlen_nat(const Nat& a) {
    if (a.w.empty()) {
        return 0;
    }
    std::uint32_t top = a.w.back();
    int b = 31;
    while (b > 0 && ((top >> static_cast<unsigned>(b)) & 1u) == 0u) {
        --b;
    }
    return (static_cast<int>(a.w.size()) - 1) * 32 + b + 1;
}

static bool testbit(const Nat& a, int i) {
    if (i < 0) {
        return false;
    }
    const int w = i / 32;
    const int b = i % 32;
    if (w >= static_cast<int>(a.w.size())) {
        return false;
    }
    return ((a.w[static_cast<std::size_t>(w)] >> static_cast<unsigned>(b)) & 1u) != 0u;
}

static Nat mul_nat(const Nat& a, const Nat& b) {
    Nat out;
    if (a.w.empty() || b.w.empty()) {
        return out;
    }
    std::vector<unsigned __int128> acc(a.w.size() + b.w.size(), 0);
    for (std::size_t i = 0; i < a.w.size(); ++i) {
        for (std::size_t j = 0; j < b.w.size(); ++j) {
            acc[i + j] += static_cast<unsigned __int128>(a.w[i]) * b.w[j];
        }
    }
    unsigned __int128 spill = 0;
    for (unsigned __int128 v : acc) {
        spill += v;
        out.w.push_back(static_cast<std::uint32_t>(spill));
        spill >>= 32;
    }
    while (spill != 0) {
        out.w.push_back(static_cast<std::uint32_t>(spill));
        spill >>= 32;
    }
    trim_nat(out);
    return out;
}

static void divmod_nat(const Nat& n, const Nat& d, Nat& q, Nat& r) {
    q.w.clear();
    r.w.clear();
    const int nb = bitlen_nat(n);
    for (int i = nb - 1; i >= 0; --i) {
        r = shl1_or(r, testbit(n, i) ? 1 : 0);
        q = shl1_or(q, 0);
        if (cmp_nat(r, d) >= 0) {
            r = sub_nat(r, d);
            if (q.w.empty()) {
                q.w.push_back(1u);
            } else {
                q.w[0] |= 1u;
            }
        }
    }
    trim_nat(q);
    trim_nat(r);
}

struct Dy {
    bool neg = false;
    int pow2 = 0;
    Nat mag;
};

static Dy dy_zero() { return Dy(); }

static bool dy_is_zero(const Dy& a) { return a.mag.w.empty(); }

static Dy from_double(double x) {
    Dy t;
    if (std::fpclassify(x) == FP_ZERO) {
        return t;
    }
    int be = 0;
    const double frac = std::frexp(x, &be);
    const auto bits = static_cast<std::int64_t>(std::ldexp(frac, 53));
    const std::uint64_t abs_bits =
        bits < 0 ? static_cast<std::uint64_t>(-bits) : static_cast<std::uint64_t>(bits);
    t.mag = from_u64(abs_bits);
    t.neg = bits < 0;
    t.pow2 = be - 53;
    return t;
}

static Dy from_i64(long long v) {
    Dy t;
    if (v == 0) {
        return t;
    }
    unsigned long long abs_v = 0;
    if (v < 0) {
        t.neg = true;
        abs_v = static_cast<unsigned long long>(-v);
    } else {
        abs_v = static_cast<unsigned long long>(v);
    }
    t.mag = from_u64(abs_v);
    t.pow2 = 0;
    return t;
}

static Dy align_add(Dy a, Dy b) {
    if (dy_is_zero(a)) {
        return b;
    }
    if (dy_is_zero(b)) {
        return a;
    }
    if (a.pow2 < b.pow2) {
        Dy tmp = a;
        a = b;
        b = tmp;
    }
    a.mag = shl_nat(a.mag, a.pow2 - b.pow2);
    a.pow2 = b.pow2;
    if (a.neg == b.neg) {
        a.mag = add_nat(a.mag, b.mag);
        a.neg = a.neg && !a.mag.w.empty();
        return a;
    }
    if (cmp_nat(a.mag, b.mag) >= 0) {
        const bool neg = a.neg;
        a.mag = sub_nat(a.mag, b.mag);
        a.neg = neg && !a.mag.w.empty();
        return a;
    }
    const bool neg = b.neg;
    a.mag = sub_nat(b.mag, a.mag);
    a.neg = neg && !a.mag.w.empty();
    return a;
}

static Dy mul_dy(const Dy& a, const Dy& b) {
    Dy r;
    r.pow2 = a.pow2 + b.pow2;
    if (dy_is_zero(a) || dy_is_zero(b)) {
        r.neg = false;
        r.mag.w.clear();
        return r;
    }
    r.neg = a.neg != b.neg;
    r.mag = mul_nat(a.mag, b.mag);
    r.neg = r.neg && !r.mag.w.empty();
    return r;
}

static int sign_dy(const Dy& a) {
    if (dy_is_zero(a)) {
        return 0;
    }
    return a.neg ? -1 : 1;
}

static bool dy_to_double(const Dy& a, double& out) {
    if (dy_is_zero(a)) {
        out = 0.0;
        return true;
    }
    if (bitlen_nat(a.mag) > 53) {
        return false;
    }
    std::uint64_t sig = 0;
    if (!a.mag.w.empty()) {
        sig = a.mag.w[0];
    }
    if (a.mag.w.size() > 1u) {
        sig |= static_cast<std::uint64_t>(a.mag.w[1]) << 32u;
    }
    const double mag = std::ldexp(static_cast<double>(sig), a.pow2);
    out = a.neg ? -mag : mag;
    return std::isfinite(mag);
}

// Round mag(n)/mag(d) * 2^extra to nearest-even.
static double round_ratio(Nat n, Nat d, int extra, bool neg) {
    if (n.w.empty()) {
        return 0.0;
    }
    if (extra > 0) {
        n = shl_nat(n, extra);
    } else if (extra < 0) {
        d = shl_nat(d, -extra);
    }
    const int bn = bitlen_nat(n);
    const int bd = bitlen_nat(d);
    const int s = 56 - (bn - bd);
    int scale = 0;
    if (s > 0) {
        n = shl_nat(n, s);
        scale = -s;
    } else if (s < 0) {
        d = shl_nat(d, -s);
        scale = -s;
    }
    Nat q;
    Nat r;
    divmod_nat(n, d, q, r);
    if (bitlen_nat(q) > 120) {
        ++g_sanity_fail;
        std::printf("oracle_round_q_too_wide bits=%d\n", bitlen_nat(q));
        return std::numeric_limits<double>::quiet_NaN();
    }
    unsigned __int128 qv = 0;
    if (!q.w.empty()) {
        qv = q.w[0];
    }
    if (q.w.size() > 1u) {
        qv |= static_cast<unsigned __int128>(q.w[1]) << 32u;
    }
    if (q.w.size() > 2u) {
        qv |= static_cast<unsigned __int128>(q.w[2]) << 64u;
    }
    if (q.w.size() > 3u) {
        qv |= static_cast<unsigned __int128>(q.w[3]) << 96u;
    }
    bool sticky = !r.w.empty();
    while (qv >= (static_cast<unsigned __int128>(1) << 54u)) {
        sticky = sticky || ((qv & 1u) != 0u);
        qv >>= 1u;
        ++scale;
    }
    while (qv != 0 && qv < (static_cast<unsigned __int128>(1) << 53u)) {
        r = shl1_or(r, 0);
        int bit = 0;
        if (cmp_nat(r, d) >= 0) {
            r = sub_nat(std::move(r), d);
            bit = 1;
        }
        qv = (qv << 1u) | static_cast<unsigned __int128>(bit);
        --scale;
        sticky = !r.w.empty();
        if (scale < -20000) {
            break;
        }
    }
    if (qv >= (static_cast<unsigned __int128>(1) << 53u)) {
        unsigned __int128 mant = qv >> 1u;
        const bool round_bit = (qv & 1u) != 0u;
        ++scale;
        if (round_bit && (sticky || (mant & 1u) != 0u)) {
            ++mant;
            if (mant == (static_cast<unsigned __int128>(1) << 53u)) {
                mant >>= 1u;
                ++scale;
            }
        }
        qv = mant;
    }
    double mag = std::ldexp(static_cast<double>(qv), scale);
    if (neg) {
        mag = -mag;
    }
    return mag;
}

static double round_dy_div(const Dy& num, const Dy& den) {
    const bool neg = num.neg != den.neg;
    return round_ratio(num.mag, den.mag, num.pow2 - den.pow2, neg && !num.mag.w.empty());
}

static int orient_oracle(double ax, double ay, double bx, double by, double cx, double cy) {
    const Dy dx1 = align_add(from_double(bx), from_double(-ax));
    const Dy dy1 = align_add(from_double(by), from_double(-ay));
    const Dy dx2 = align_add(from_double(cx), from_double(-ax));
    const Dy dy2 = align_add(from_double(cy), from_double(-ay));
    Dy right = mul_dy(dy1, dx2);
    if (!dy_is_zero(right)) {
        right.neg = !right.neg;
    }
    return sign_dy(align_add(mul_dy(dx1, dy2), right));
}

static __int128 i128_cross(long long ax, long long ay, long long bx, long long by, long long cx,
                           long long cy) {
    const __int128 dx1 = static_cast<__int128>(bx) - ax;
    const __int128 dy1 = static_cast<__int128>(by) - ay;
    const __int128 dx2 = static_cast<__int128>(cx) - ax;
    const __int128 dy2 = static_cast<__int128>(cy) - ay;
    return dx1 * dy2 - dy1 * dx2;
}

static int i128_sign(__int128 v) {
    if (v < 0) {
        return -1;
    }
    if (v > 0) {
        return 1;
    }
    return 0;
}

static Nat nat_from_i128(unsigned __int128 v) {
    Nat a;
    for (int i = 0; i < 4 && v != 0; ++i) {
        a.w.push_back(static_cast<std::uint32_t>(v));
        v >>= 32u;
    }
    return a;
}

static Dy from_i128(__int128 v) {
    Dy t;
    if (v == 0) {
        return t;
    }
    unsigned __int128 abs_v = 0;
    if (v < 0) {
        t.neg = true;
        abs_v = static_cast<unsigned __int128>(-v);
    } else {
        abs_v = static_cast<unsigned __int128>(v);
    }
    t.mag = nat_from_i128(abs_v);
    t.pow2 = 0;
    return t;
}

static double round_i128(__int128 num, __int128 den) {
    const bool neg = (num < 0) != (den < 0);
    auto mag = [](__int128 v) -> unsigned __int128 {
        if (v < 0) {
            return static_cast<unsigned __int128>(-v);
        }
        return static_cast<unsigned __int128>(v);
    };
    return round_ratio(nat_from_i128(mag(num)), nat_from_i128(mag(den)), 0, neg && num != 0);
}

static std::uint64_t g_rng = 1;

static std::uint64_t rng() {
    g_rng = g_rng * 6364136223846793005ull + 1ull;
    return g_rng;
}

static long long rng_coord() {
    const std::uint64_t span = 200000001ull;
    const std::uint64_t u = rng() % span;
    return static_cast<long long>(u) - 100000000LL;
}

static void expect_true(bool cond, const char* name) {
    if (!cond) {
        ++g_sanity_fail;
        std::printf("oracle_sanity_fail %s\n", name);
    }
}

static double round_u128_quot(unsigned __int128 q, unsigned __int128 rem, unsigned __int128 den) {
    // real = q + rem/den, q fits in 128 bits, den > 0. Independent of Nat.
    if (q == 0 && rem == 0) {
        return 0.0;
    }
    int scale = 0;
    bool sticky = rem != 0;
    const unsigned __int128 one = 1;
    while (q >= (one << 54u)) {
        sticky = sticky || ((q & 1u) != 0u);
        q >>= 1u;
        ++scale;
    }
    while (q != 0 && q < (one << 53u)) {
        const unsigned __int128 rem2 = rem << 1u;
        int bit = 0;
        if (rem2 >= den) {
            rem = rem2 - den;
            bit = 1;
        } else {
            rem = rem2;
        }
        q = (q << 1u) | static_cast<unsigned>(bit);
        --scale;
        sticky = rem != 0;
    }
    if (q >= (one << 53u)) {
        unsigned __int128 mant = q >> 1u;
        const bool round_bit = (q & 1u) != 0u;
        ++scale;
        if (round_bit && (sticky || (mant & 1u) != 0u)) {
            ++mant;
            if (mant == (one << 53u)) {
                mant >>= 1u;
                ++scale;
            }
        }
        q = mant;
    }
    return std::ldexp(static_cast<double>(q), scale);
}

static void sanity_oracle() {
    expect_true(bit_eq(round_ratio(from_u64(1), from_u64(1), 0, false), 1.0), "1/1");
    expect_true(bit_eq(round_ratio(from_u64(1), from_u64(2), 0, false), 0.5), "1/2");
    expect_true(bit_eq(round_ratio(from_u64(1), from_u64(3), 0, false), 1.0 / 3.0), "1/3");
    expect_true(bit_eq(round_ratio(from_u64(2), from_u64(3), 0, false), 2.0 / 3.0), "2/3");
    expect_true(bit_eq(round_ratio(from_u64(1), from_u64(10), 0, false), 1.0 / 10.0), "1/10");
    const unsigned __int128 tie_n = (static_cast<unsigned __int128>(1) << 53u) + 1u;
    const unsigned __int128 tie_d = static_cast<unsigned __int128>(1) << 53u;
    expect_true(bit_eq(round_ratio(nat_from_i128(tie_n), nat_from_i128(tie_d), 0, false), 1.0),
                "tie_even_to_1");
    // (2^53+3)/2^53 = 1 + 3*2^-53, the midpoint between 1+2^-52 and 1+2^-51.
    // The even neighbor is 1+2^-51.
    const unsigned __int128 up_n = (static_cast<unsigned __int128>(1) << 53u) + 3u;
    const double tie_even_above = 1.0 + std::ldexp(1.0, -51);
    expect_true(bit_eq(round_ratio(nat_from_i128(up_n), nat_from_i128(tie_d), 0, false), tie_even_above),
                "tie_even_above_1");
    const double next1 = std::nextafter(1.0, std::numeric_limits<double>::infinity());
    const unsigned __int128 above_n = (static_cast<unsigned __int128>(1) << 54u) + 3u;
    const unsigned __int128 above_d = static_cast<unsigned __int128>(1) << 54u;
    expect_true(bit_eq(round_ratio(nat_from_i128(above_n), nat_from_i128(above_d), 0, false), next1),
                "round_up_to_next1");
    // (2^53+1)/2^52 = 2 + 2^-52, the midpoint between 2 and the next double. Ties to even: 2.
    const unsigned __int128 mid_d = static_cast<unsigned __int128>(1) << 52u;
    expect_true(bit_eq(round_ratio(nat_from_i128(tie_n), nat_from_i128(mid_d), 0, false), 2.0),
                "tie_even_to_2");

    int small_mismatch = 0;
    for (int i = 0; i < 2000; ++i) {
        const std::uint64_t a = (rng() % ((1ull << 53u) - 1ull)) + 1ull;
        const std::uint64_t b = (rng() % ((1ull << 53u) - 1ull)) + 1ull;
        const double got = round_ratio(from_u64(a), from_u64(b), 0, false);
        const double ref = static_cast<double>(a) / static_cast<double>(b);
        if (!bit_eq(got, ref)) {
            ++small_mismatch;
        }
    }
    expect_true(small_mismatch == 0, "small_div_matches_ieee");

    const unsigned __int128 n80 = static_cast<unsigned __int128>(1) << 80u;
    const unsigned __int128 q80 = n80 / 3u;
    const unsigned __int128 r80 = n80 % 3u;
    const double via_u128 = round_u128_quot(q80, r80, 3u);
    const double via_nat = round_ratio(nat_from_i128(n80), from_u64(3), 0, false);
    expect_true(bit_eq(via_u128, via_nat), "div_2_80_over_3");

    const double samples[] = {1.0, -2.0, 1e8, -1e8, std::ldexp(1.0, -400), 0.1, -0.1, 3.0};
    for (double s : samples) {
        double back = 0.0;
        expect_true(dy_to_double(from_double(s), back) && bit_eq(back, s), "from_double_roundtrip");
    }
    const __int128 det1 = i128_cross(0, 0, 99999999LL, 100000000LL, 99999998LL, 99999999LL);
    expect_true(det1 == 1, "constructed_det_is_1");
    expect_true(orient_oracle(0, 0, 99999999.0, 100000000.0, 99999998.0, 99999999.0) == 1,
                "dy_det_matches_i128");
    expect_true(bit_eq(round_i128(1, 3), 1.0 / 3.0), "i128_one_third");
}

static ex::ExactTerm term_u64(std::uint64_t v, int pow2, bool neg) {
    ex::ExactTerm t;
    t.mag = ex::big_from_u64(v);
    t.mag.neg = neg && v != 0u;
    t.pow2 = pow2;
    return t;
}

static bool limbs_eq(const std::vector<std::uint32_t>& a, const Nat& b) {
    Nat c;
    c.w = a;
    trim_nat(c);
    return cmp_nat(c, b) == 0;
}

static int g_two_sum_fail = 0;
static int g_two_prod_fail = 0;
static int g_two_pairs = 0;

static void check_pair(double a, double b) {
    double x = 0.0;
    double y = 0.0;
    ex::two_sum(a, b, x, y);
    const int sum_sign = sign_dy(align_add(align_add(from_double(x), from_double(y)),
                                           align_add(from_double(-a), from_double(-b))));
    if (sum_sign != 0) {
        ++g_two_sum_fail;
    }
    ex::two_prod(a, b, x, y);
    Dy prod = mul_dy(from_double(a), from_double(b));
    if (!dy_is_zero(prod)) {
        prod.neg = !prod.neg;
    }
    const int prod_sign = sign_dy(align_add(align_add(from_double(x), from_double(y)), prod));
    if (prod_sign != 0) {
        ++g_two_prod_fail;
    }
    ++g_two_pairs;
}

static int filter_sign(const Point2D& a, const Point2D& b, const Point2D& c, bool& decided) {
    const double eps = std::numeric_limits<double>::epsilon() / 2.0;
    const double det_left = (b.x - a.x) * (c.y - a.y);
    const double det_right = (b.y - a.y) * (c.x - a.x);
    const double detv = det_left - det_right;
    const double bound = (3.0 + 16.0 * eps) * eps * (std::fabs(det_left) + std::fabs(det_right));
    if (detv > bound) {
        decided = true;
        return 1;
    }
    if (-detv > bound) {
        decided = true;
        return -1;
    }
    decided = false;
    return 0;
}

static int g_orient_int_trials = 0;
static int g_orient_int_mismatch = 0;
static int g_filter_unsound = 0;
static int g_exact_path_trials = 0;
static int g_exact_path_mismatch = 0;
static int g_orient_dy_trials = 0;
static int g_orient_dy_mismatch = 0;
static int g_collinear_nonzero = 0;
static int g_collinear_trials = 0;

static void check_orient_int(long long ax, long long ay, long long bx, long long by, long long cx,
                             long long cy) {
    const Point2D a{static_cast<double>(ax), static_cast<double>(ay)};
    const Point2D b{static_cast<double>(bx), static_cast<double>(by)};
    const Point2D c{static_cast<double>(cx), static_cast<double>(cy)};
    const int truth = i128_sign(i128_cross(ax, ay, bx, by, cx, cy));
    const int got = ex::orient_sign(a, b, c);
    ++g_orient_int_trials;
    if (got != truth) {
        ++g_orient_int_mismatch;
    }
    bool decided = false;
    const int filt = filter_sign(a, b, c, decided);
    if (decided) {
        if (filt != truth) {
            ++g_filter_unsound;
        }
    } else {
        ++g_exact_path_trials;
        if (got != truth) {
            ++g_exact_path_mismatch;
        }
    }
    if (truth == 0) {
        ++g_collinear_trials;
        if (got != 0) {
            ++g_collinear_nonzero;
        }
    }
}

static void check_orient_dy(double ax, double ay, double bx, double by, double cx, double cy) {
    const int truth = orient_oracle(ax, ay, bx, by, cx, cy);
    const int got = ex::orient_sign(Point2D{ax, ay}, Point2D{bx, by}, Point2D{cx, cy});
    ++g_orient_dy_trials;
    if (got != truth) {
        ++g_orient_dy_mismatch;
    }
}

static int g_seg_mismatch = 0;
static int g_seg_trials = 0;

static bool on_seg_int(long long ax, long long ay, long long bx, long long by, long long cx,
                       long long cy) {
    const long long minx = ax < bx ? ax : bx;
    const long long maxx = ax > bx ? ax : bx;
    const long long miny = ay < by ? ay : by;
    const long long maxy = ay > by ? ay : by;
    return minx <= cx && cx <= maxx && miny <= cy && cy <= maxy;
}

static bool segments_oracle(long long ax, long long ay, long long bx, long long by, long long cx,
                            long long cy, long long dx, long long dy) {
    if ((ax > bx ? ax : bx) < (cx < dx ? cx : dx) || (cx > dx ? cx : dx) < (ax < bx ? ax : bx) ||
        (ay > by ? ay : by) < (cy < dy ? cy : dy) || (cy > dy ? cy : dy) < (ay < by ? ay : by)) {
        return false;
    }
    const int o1 = i128_sign(i128_cross(ax, ay, bx, by, cx, cy));
    const int o2 = i128_sign(i128_cross(ax, ay, bx, by, dx, dy));
    const int o3 = i128_sign(i128_cross(cx, cy, dx, dy, ax, ay));
    const int o4 = i128_sign(i128_cross(cx, cy, dx, dy, bx, by));
    if (o1 * o2 < 0 && o3 * o4 < 0) {
        return true;
    }
    return (o1 == 0 && on_seg_int(ax, ay, bx, by, cx, cy)) ||
           (o2 == 0 && on_seg_int(ax, ay, bx, by, dx, dy)) ||
           (o3 == 0 && on_seg_int(cx, cy, dx, dy, ax, ay)) ||
           (o4 == 0 && on_seg_int(cx, cy, dx, dy, bx, by));
}

static void check_segments(long long ax, long long ay, long long bx, long long by, long long cx,
                           long long cy, long long dx, long long dy) {
    const bool truth = segments_oracle(ax, ay, bx, by, cx, cy, dx, dy);
    const bool got = ex::segments_meet(Point2D{static_cast<double>(ax), static_cast<double>(ay)},
                                       Point2D{static_cast<double>(bx), static_cast<double>(by)},
                                       Point2D{static_cast<double>(cx), static_cast<double>(cy)},
                                       Point2D{static_cast<double>(dx), static_cast<double>(dy)});
    ++g_seg_trials;
    if (got != truth) {
        ++g_seg_mismatch;
    }
}

static int g_cross_trials = 0;
static int g_cross_miss = 0;
static int g_cross_false = 0;
static int g_cross_ulp_bad = 0;
static long long g_cross_max_ulp = 0;
static double g_cross_max_abs = 0.0;
static double g_cross_max_rat_abs = 0.0;
static int g_cross_rat_nonfinite = 0;
static int g_axis_exact = 0;
static int g_axis_trials = 0;

static bool proper_int(long long ax, long long ay, long long bx, long long by, long long cx,
                       long long cy, long long dx, long long dy) {
    const int o1 = i128_sign(i128_cross(ax, ay, bx, by, cx, cy));
    const int o2 = i128_sign(i128_cross(ax, ay, bx, by, dx, dy));
    const int o3 = i128_sign(i128_cross(cx, cy, dx, dy, ax, ay));
    const int o4 = i128_sign(i128_cross(cx, cy, dx, dy, bx, by));
    return o1 * o2 < 0 && o3 * o4 < 0;
}

static void consider_abs(double err) {
    const double a = std::fabs(err);
    if (a > g_cross_max_abs) {
        g_cross_max_abs = a;
    }
}

static double rational_abs_error(__int128 num, __int128 den, double hit) {
    if (den == 0 || !std::isfinite(hit)) {
        return std::numeric_limits<double>::infinity();
    }
    Dy h = from_double(hit);
    Dy n = from_i128(num);
    Dy d = from_i128(den);
    Dy prod = mul_dy(h, d);
    if (!dy_is_zero(n)) {
        n.neg = !n.neg;
    }
    const Dy diff = align_add(prod, n);
    if (dy_is_zero(diff)) {
        return 0.0;
    }
    return std::fabs(round_dy_div(diff, d));
}

static void check_crossing_int(long long ax, long long ay, long long bx, long long by, long long cx,
                               long long cy, long long dx, long long dy, bool axis) {
    const bool truth = proper_int(ax, ay, bx, by, cx, cy, dx, dy);
    Point2D hit{42.0, -7.0};
    const bool got = ex::exact_proper_crossing(
        Point2D{static_cast<double>(ax), static_cast<double>(ay)},
        Point2D{static_cast<double>(bx), static_cast<double>(by)},
        Point2D{static_cast<double>(cx), static_cast<double>(cy)},
        Point2D{static_cast<double>(dx), static_cast<double>(dy)}, hit);
    ++g_cross_trials;
    if (truth && !got) {
        ++g_cross_miss;
        return;
    }
    if (!truth && got) {
        ++g_cross_false;
        return;
    }
    if (!truth || !got) {
        return;
    }
    const __int128 dax = static_cast<__int128>(bx) - ax;
    const __int128 day = static_cast<__int128>(by) - ay;
    const __int128 dbx = static_cast<__int128>(dx) - cx;
    const __int128 dby = static_cast<__int128>(dy) - cy;
    const __int128 den = dax * dby - day * dbx;
    const __int128 dpx = static_cast<__int128>(cx) - ax;
    const __int128 dpy = static_cast<__int128>(cy) - ay;
    const __int128 num_a = dpx * dby - dpy * dbx;
    const __int128 hx = static_cast<__int128>(ax) * den + dax * num_a;
    const __int128 hy = static_cast<__int128>(ay) * den + day * num_a;
    const double rx = round_i128(hx, den);
    const double ry = round_i128(hy, den);
    const long long ux = ulp_between(hit.x, rx);
    const long long uy = ulp_between(hit.y, ry);
    const long long u = ux > uy ? ux : uy;
    if (u > g_cross_max_ulp) {
        g_cross_max_ulp = u;
    }
    if (u != 0) {
        ++g_cross_ulp_bad;
    }
    const Dy den_d = from_i64(0); // placeholder to keep type used in abs via i128 path
    (void)den_d;
    const double err_x = std::fabs(hit.x - rx);
    const double err_y = std::fabs(hit.y - ry);
    consider_abs(err_x);
    consider_abs(err_y);
    const double rat_x = rational_abs_error(hx, den, hit.x);
    const double rat_y = rational_abs_error(hy, den, hit.y);
    if (!std::isfinite(rat_x) || !std::isfinite(rat_y)) {
        ++g_cross_rat_nonfinite;
    } else {
        if (rat_x > g_cross_max_rat_abs) {
            g_cross_max_rat_abs = rat_x;
        }
        if (rat_y > g_cross_max_rat_abs) {
            g_cross_max_rat_abs = rat_y;
        }
    }
    if (axis) {
        ++g_axis_trials;
        if (bit_eq(hit.x, rx) && bit_eq(hit.y, ry)) {
            ++g_axis_exact;
        }
    }
}

static double ulp_of(double x) {
    const double a = std::fabs(x);
    if (std::fpclassify(a) == FP_ZERO || !std::isfinite(a)) {
        return 0.0;
    }
    const double up = std::nextafter(a, std::numeric_limits<double>::infinity());
    return up - a;
}

int main() {
    std::printf("opt=%s\n", AUDIT_OPT);
    sanity_oracle();
    std::printf("oracle_sanity_fails=%d\n", g_sanity_fail);
    if (g_sanity_fail != 0) {
        return 1;
    }

    const double vals[] = {0.0, -0.0, 1.0, -1.0, 3.0, -7.0, 1e8, -1e8, 0.5, -0.5,
                           std::ldexp(1.0, -400), -std::ldexp(1.0, -400),
                           std::nextafter(1e8, 0.0), 1e-6, 2.0, 1e16};
    for (double a : vals) {
        for (double b : vals) {
            check_pair(a, b);
        }
    }
    std::printf("two_sum_fail=%d\n", g_two_sum_fail);
    std::printf("two_prod_fail=%d\n", g_two_prod_fail);
    std::printf("two_pairs=%d\n", g_two_pairs);

    double ox = 0.0;
    double oy = 0.0;
    ex::two_prod(1e8, 1e8, ox, oy);
    const Dy prod_err = align_add(align_add(from_double(ox), from_double(oy)),
                                  mul_dy(from_double(-1e8), from_double(1e8)));
    std::printf("two_prod_1e8_residual_sign=%d\n", sign_dy(prod_err));
    std::printf("two_prod_1e8_hi_bits=%llu\n", static_cast<unsigned long long>(bits_of(ox)));
    std::printf("two_prod_1e8_lo_bits=%llu\n", static_cast<unsigned long long>(bits_of(oy)));

    check_orient_int(0, 0, 1, 0, 0, 1);
    check_orient_int(0, 0, 0, 1, 1, 0);
    check_orient_int(0, 0, 5, 5, 10, 10);
    check_orient_int(0, 0, 3, 6, 50000000LL, 100000000LL);
    check_orient_int(0, 0, 99999999LL, 100000000LL, 99999998LL, 99999999LL);
    check_orient_int(0, 0, 99999999LL, 100000000LL, 99999999LL, 100000000LL);

    const long long M = 100000000LL;
    int det1_family = 0;
    for (long long k = 1; k <= 4000; ++k) {
        // (M-k)*d - M*c = 1 with d = M-k when it divides.
        const long long a = M - k;
        if (a <= 0) {
            break;
        }
        // Solve a*d equiv 1 (mod M), search d in (0, M].
        // a equiv -k (mod M), so -k*d equiv 1 (mod M).
        if (std::gcd(k, M) != 1) {
            continue;
        }
        long long inv = 0;
        // k*inv equiv 1 (mod M), then d equiv -inv (mod M).
        long long s0 = 0;
        long long s1 = 1;
        long long r0 = M;
        long long r1 = k;
        while (r1 != 0) {
            const long long q = r0 / r1;
            const long long nr = r0 - q * r1;
            const long long ns = s0 - q * s1;
            r0 = r1;
            r1 = nr;
            s0 = s1;
            s1 = ns;
        }
        inv = s0 % M;
        if (inv < 0) {
            inv += M;
        }
        long long d = (M - inv) % M;
        if (d == 0) {
            d = M;
        }
        const __int128 num = static_cast<__int128>(a) * d - 1;
        if (num % M != 0) {
            continue;
        }
        const long long c = static_cast<long long>(num / M);
        if (c < -M || c > M || d > M) {
            continue;
        }
        check_orient_int(0, 0, a, M, c, d);
        ++det1_family;
        if (det1_family >= 200) {
            break;
        }
    }
    std::printf("orient_det1_family=%d\n", det1_family);

    for (int i = 0; i < 4000; ++i) {
        check_orient_int(rng_coord(), rng_coord(), rng_coord(), rng_coord(), rng_coord(),
                         rng_coord());
    }
    for (int i = 0; i < 500; ++i) {
        const long long x = rng_coord();
        const long long y = rng_coord();
        const long long s = 1 + static_cast<long long>(rng() % 5);
        if (x > M / s || x < -M / s || y > M / s || y < -M / s) {
            continue;
        }
        check_orient_int(x, y, x + s * 3, y + s * 5, x + s * 9, y + s * 15);
    }

    const Point2D hard_a{0.0, 0.0};
    const Point2D hard_b{99999999.0, 100000000.0};
    const Point2D hard_c{99999998.0, 99999999.0};
    bool hard_decided = false;
    const double eps = std::numeric_limits<double>::epsilon() / 2.0;
    const double dl = (hard_b.x - hard_a.x) * (hard_c.y - hard_a.y);
    const double dr = (hard_b.y - hard_a.y) * (hard_c.x - hard_a.x);
    const double detv = dl - dr;
    const double bound = (3.0 + 16.0 * eps) * eps * (std::fabs(dl) + std::fabs(dr));
    const int hard_filt = filter_sign(hard_a, hard_b, hard_c, hard_decided);
    std::printf("hard_det1_float=%.17g\n", detv);
    std::printf("hard_det1_bound=%.17g\n", bound);
    std::printf("hard_det1_filter_decided=%d\n", hard_decided ? 1 : 0);
    std::printf("hard_det1_filter_sign=%d\n", hard_decided ? hard_filt : 0);
    std::printf("hard_det1_orient=%d\n", ex::orient_sign(hard_a, hard_b, hard_c));

    const double sbx = std::ldexp(99999999.0, -400);
    const double sby = std::ldexp(100000000.0, -400);
    const double scx = std::ldexp(99999998.0, -400);
    const double scy = std::ldexp(99999999.0, -400);
    std::printf("scaled_det1_in_range=%d\n",
                (ex::exact_range_ok(Point2D{0.0, 0.0}) && ex::exact_range_ok(Point2D{sbx, sby}) &&
                 ex::exact_range_ok(Point2D{scx, scy}))
                    ? 1
                    : 0);
    std::printf("scaled_det1_orient=%d\n",
                ex::orient_sign(Point2D{0.0, 0.0}, Point2D{sbx, sby}, Point2D{scx, scy}));
    std::printf("scaled_det1_oracle=%d\n", orient_oracle(0.0, 0.0, sbx, sby, scx, scy));

    const double tiny = std::ldexp(1.0, -400);
    check_orient_dy(tiny, 0.0, tiny * 2.0, 0.0, tiny, tiny);
    check_orient_dy(tiny, tiny, tiny * 2.0, tiny * 2.0, tiny * 3.0, tiny * 3.0);
    check_orient_dy(1e8, 1e8, std::nextafter(1e8, 0.0), 1e8, 1e8, std::nextafter(1e8, 2e8));

    for (int i = 0; i < 300; ++i) {
        auto draw = []() {
            for (;;) {
                const std::uint64_t sig = (rng() & ((1ull << 52u) - 1ull)) | (1ull << 52u);
                const int exp = -400 + static_cast<int>(rng() % 427);
                double v = std::ldexp(static_cast<double>(sig), exp - 52);
                if ((rng() & 1ull) != 0u) {
                    v = -v;
                }
                if (ex::exact_range_ok(Point2D{v, 0.0})) {
                    return v;
                }
            }
        };
        const double ax = draw();
        const double ay = draw();
        const double bx = draw();
        const double by = draw();
        const double cx = draw();
        const double cy = draw();
        check_orient_dy(ax, ay, bx, by, cx, cy);
    }

    std::printf("orient_int_trials=%d\n", g_orient_int_trials);
    std::printf("orient_int_mismatch=%d\n", g_orient_int_mismatch);
    std::printf("orient_filter_unsound=%d\n", g_filter_unsound);
    std::printf("orient_exact_path_trials=%d\n", g_exact_path_trials);
    std::printf("orient_exact_path_mismatch=%d\n", g_exact_path_mismatch);
    std::printf("orient_dy_trials=%d\n", g_orient_dy_trials);
    std::printf("orient_dy_mismatch=%d\n", g_orient_dy_mismatch);
    std::printf("orient_collinear_trials=%d\n", g_collinear_trials);
    std::printf("orient_collinear_nonzero=%d\n", g_collinear_nonzero);

    const double range_tiny = std::ldexp(1.0, -400);
    int range_fail = 0;
    auto expect_range = [&](double x, double y, bool want) {
        const bool got = ex::exact_range_ok(Point2D{x, y});
        if (got != want) {
            ++range_fail;
        }
    };
    expect_range(0.0, 0.0, true);
    expect_range(-0.0, -0.0, true);
    expect_range(MAX_COORDINATE, -MAX_COORDINATE, true);
    expect_range(std::nextafter(MAX_COORDINATE, 1e9), 0.0, false);
    expect_range(range_tiny, range_tiny, true);
    expect_range(std::nextafter(range_tiny, 0.0), 0.0, false);
    expect_range(-range_tiny, 0.0, true);
    expect_range(std::numeric_limits<double>::quiet_NaN(), 0.0, false);
    expect_range(std::numeric_limits<double>::infinity(), 0.0, false);
    expect_range(-std::numeric_limits<double>::infinity(), 1.0, false);
    std::printf("exact_range_ok_mismatches=%d\n", range_fail);

    volatile double nan_v = std::numeric_limits<double>::quiet_NaN();
    volatile double one_v = 1.0;
    volatile double neg0 = -0.0;
    volatile double pos0 = 0.0;
    std::feclearexcept(FE_ALL_EXCEPT);
    const bool sv_pm0 = ex::same_value(neg0, pos0);
    const int flags_pm0 = std::fetestexcept(FE_INVALID | FE_INEXACT | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW);
    std::feclearexcept(FE_ALL_EXCEPT);
    const bool sv_nn = ex::same_value(nan_v, nan_v);
    const int flags_nn = std::fetestexcept(FE_INVALID | FE_INEXACT | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW);
    std::feclearexcept(FE_ALL_EXCEPT);
    const bool sv_n1 = ex::same_value(nan_v, one_v);
    const int flags_n1 = std::fetestexcept(FE_INVALID | FE_INEXACT | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW);
    std::feclearexcept(FE_ALL_EXCEPT);
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wfloat-equal"
    const bool eq_n1 = (nan_v == one_v);
#pragma clang diagnostic pop
    const int flags_eq = std::fetestexcept(FE_INVALID | FE_INEXACT | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW);
    std::printf("same_value_pos0_neg0=%d\n", sv_pm0 ? 1 : 0);
    std::printf("same_value_pos0_neg0_flags=%d\n", flags_pm0);
    std::printf("same_value_nan_nan=%d\n", sv_nn ? 1 : 0);
    std::printf("same_value_nan_nan_flags=%d\n", flags_nn);
    std::printf("same_value_nan_one=%d\n", sv_n1 ? 1 : 0);
    std::printf("same_value_nan_one_flags=%d\n", flags_n1);
    std::printf("operator_eq_nan_one=%d\n", eq_n1 ? 1 : 0);
    std::printf("operator_eq_nan_one_flags=%d\n", flags_eq);

    std::feclearexcept(FE_ALL_EXCEPT);
    const int orient_nan = ex::orient_sign(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    const int orient_nan_flags = std::fetestexcept(FE_INVALID | FE_INEXACT | FE_OVERFLOW | FE_UNDERFLOW);
    std::printf("orient_nan_sign=%d\n", orient_nan);
    std::printf("orient_nan_flags=%d\n", orient_nan_flags);

    std::feclearexcept(FE_ALL_EXCEPT);
    const int orient_inf =
        ex::orient_sign(Point2D{std::numeric_limits<double>::infinity(), 0.0}, Point2D{0.0, 0.0},
                        Point2D{1.0, 1.0});
    std::printf("orient_inf_sign=%d\n", orient_inf);
    std::feclearexcept(FE_ALL_EXCEPT);

    const bool on_mid = ex::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{2.0, 3.0});
    const bool on_past = ex::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{6.0, 9.0});
    const bool on_vert = ex::on_closed_segment(Point2D{1.0, 0.0}, Point2D{1.0, 5.0}, Point2D{1.0, 5.0});
    const bool on_vert_off =
        ex::on_closed_segment(Point2D{1.0, 0.0}, Point2D{1.0, 5.0}, Point2D{1.0, 6.0});
    const bool on_box_not_collinear =
        ex::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{2.0, 4.0});
    std::printf("on_closed_mid=%d\n", on_mid ? 1 : 0);
    std::printf("on_closed_past=%d\n", on_past ? 1 : 0);
    std::printf("on_closed_vert_end=%d\n", on_vert ? 1 : 0);
    std::printf("on_closed_vert_past=%d\n", on_vert_off ? 1 : 0);
    std::printf("on_closed_inside_box_not_collinear=%d\n", on_box_not_collinear ? 1 : 0);

    check_segments(0, 0, 1, 1, 0, 1, 1, 0);
    check_segments(0, 0, 2, 0, 1, 0, 1, 1);
    check_segments(0, 0, 2, 0, 1, 0, 3, 0);
    check_segments(0, 0, 1, 0, 2, 0, 3, 0);
    check_segments(0, 0, 1, 0, 0, 1, 1, 2);
    check_segments(0, 0, 1, 0, 1, 0, 2, 1);
    check_segments(1, 0, 1, 0, 0, 0, 2, 0);
    check_segments(5, 5, 5, 5, 0, 0, 1, 0);
    check_segments(0, 0, 4, 2, 0, 1, 4, 1);
    for (int i = 0; i < 2000; ++i) {
        check_segments(rng_coord(), rng_coord(), rng_coord(), rng_coord(), rng_coord(), rng_coord(),
                       rng_coord(), rng_coord());
    }
    std::printf("segments_trials=%d\n", g_seg_trials);
    std::printf("segments_mismatch=%d\n", g_seg_mismatch);

    // BigInt / term primitives against the independent natural arithmetic.
    int prim_fail = 0;
    {
        ex::BigInt a = ex::big_from_u64(0);
        if (!a.limbs.empty() || a.neg) {
            ++prim_fail;
        }
        a = ex::big_from_u64(0xffffffffffffffffull);
        if (a.limbs.size() != 2u || a.limbs[0] != 0xffffffffu || a.limbs[1] != 0xffffffffu) {
            ++prim_fail;
        }
        ex::BigInt one = ex::big_from_u64(1);
        ex::BigInt two = ex::big_from_u64(2);
        ex::BigInt diff = ex::sub_abs(one, two);
        // |1| < |2|: borrow wraps. 1 - 2 = -1 mod 2^32, one limb.
        std::printf("sub_abs_1_minus_2_limb0=%u\n", diff.limbs.empty() ? 0u : diff.limbs[0]);
        std::printf("sub_abs_1_minus_2_nlimbs=%llu\n",
                    static_cast<unsigned long long>(diff.limbs.size()));
        ex::BigInt sum = ex::add_signed(ex::big_from_u64(5), ex::big_from_u64(7));
        if (sum.neg || sum.limbs.size() != 1u || sum.limbs[0] != 12u) {
            ++prim_fail;
        }
        ex::BigInt neg = ex::big_from_u64(3);
        neg.neg = true;
        ex::BigInt mixed = ex::add_signed(neg, ex::big_from_u64(10));
        if (mixed.neg || mixed.limbs.size() != 1u || mixed.limbs[0] != 7u) {
            ++prim_fail;
        }
        ex::BigInt crossed = ex::add_signed(neg, ex::big_from_u64(1));
        if (!crossed.neg || crossed.limbs.size() != 1u || crossed.limbs[0] != 2u) {
            ++prim_fail;
        }
        ex::BigInt sh = ex::shl_bits(ex::big_from_u64(1), 53);
        Nat ref = shl_nat(from_u64(1), 53);
        if (!limbs_eq(sh.limbs, ref)) {
            ++prim_fail;
        }
        ex::BigInt odd = ex::big_from_u64(5);
        ex::shr1_inplace(odd);
        if (odd.limbs.size() != 1u || odd.limbs[0] != 2u) {
            ++prim_fail;
        }
        if (ex::top_bit(ex::big_from_u64(0)) != -1) {
            ++prim_fail;
        }
        if (ex::top_bit(ex::big_from_u64(1)) != 0) {
            ++prim_fail;
        }
        if (ex::top_bit(ex::big_from_u64(1ull << 53u)) != 53) {
            ++prim_fail;
        }
        for (int i = 0; i < 100; ++i) {
            const std::uint64_t ua = rng();
            const std::uint64_t ub = rng();
            ex::BigInt ba = ex::big_from_u64(ua);
            ex::BigInt bb = ex::big_from_u64(ub);
            const int c = ex::cmp_abs(ba, bb);
            const int truth = ua < ub ? -1 : (ua > ub ? 1 : 0);
            if (c != truth) {
                ++prim_fail;
            }
            ex::BigInt s2 = ex::add_abs(ba, bb);
            const unsigned __int128 sm =
                static_cast<unsigned __int128>(ua) + static_cast<unsigned __int128>(ub);
            if (!limbs_eq(s2.limbs, nat_from_i128(sm))) {
                ++prim_fail;
            }
        }
    }
    std::printf("bigint_primitive_fails=%d\n", prim_fail);

    int mul_fail = 0;
    int mul_dense_fail = 0;
    auto check_mul = [&](const ex::ExactTerm& a, const ex::ExactTerm& b, int& slot) {
        const ex::ExactTerm p = ex::mul_term(a, b);
        Nat am;
        am.w = a.mag.limbs;
        trim_nat(am);
        Nat bm;
        bm.w = b.mag.limbs;
        trim_nat(bm);
        const Nat prod = mul_nat(am, bm);
        const bool sign_ok = p.mag.neg == ((a.mag.neg != b.mag.neg) && !prod.w.empty());
        if (p.pow2 != a.pow2 + b.pow2 || !sign_ok || !limbs_eq(p.mag.limbs, prod)) {
            ++slot;
        }
    };
    check_mul(term_u64(0, 0, false), term_u64(1, 3, false), mul_fail);
    check_mul(term_u64(1, 0, false), term_u64(1, 5, true), mul_fail);
    const std::uint64_t sig53 = (std::uint64_t{1} << 53u) - 1u;
    check_mul(term_u64(sig53, -27, false), term_u64(sig53, -27, true), mul_fail);
    check_mul(ex::term_from_double(1e8), ex::term_from_double(1e8), mul_fail);
    check_mul(ex::term_from_double(std::ldexp(1.0, -400)), ex::term_from_double(1e8), mul_fail);
    check_mul(ex::term_from_double(-1e8), ex::term_from_double(std::ldexp(1.0, -400)), mul_fail);
    ex::ExactTerm dense;
    dense.mag.limbs.assign(8, 0xffffffffu);
    dense.mag.neg = false;
    dense.pow2 = 0;
    check_mul(dense, dense, mul_dense_fail);
    std::printf("mul_term_geom_mismatch=%d\n", mul_fail);
    std::printf("mul_term_dense_mismatch=%d\n", mul_dense_fail);

    int add_fail = 0;
    auto term_matches_dy = [&](const ex::ExactTerm& t, const Dy& d) {
        if (t.pow2 != d.pow2 || t.mag.neg != (d.neg && !d.mag.w.empty()) || !limbs_eq(t.mag.limbs, d.mag)) {
            ++add_fail;
        }
    };
    const ex::ExactTerm cancelled =
        ex::add_term(ex::term_from_double(1.0), ex::term_from_double(-1.0));
    const double cancel_div = ex::div_term_to_double(cancelled, term_u64(1, 0, false));
    std::printf("add_cancel_empty=%d\n", cancelled.mag.limbs.empty() ? 1 : 0);
    std::printf("add_cancel_neg=%d\n", cancelled.mag.neg ? 1 : 0);
    std::printf("add_cancel_pow2=%d\n", cancelled.pow2);
    std::printf("add_cancel_div_bits=%llu\n", static_cast<unsigned long long>(bits_of(cancel_div)));
    term_matches_dy(ex::sub_term(ex::term_from_double(1e8), ex::term_from_double(std::ldexp(1.0, -400))),
                    align_add(from_double(1e8), from_double(-std::ldexp(1.0, -400))));
    term_matches_dy(ex::add_term(ex::term_from_double(1e8), ex::term_from_double(1.0)),
                    align_add(from_double(1e8), from_double(1.0)));
    std::printf("add_sub_term_mismatch=%d\n", add_fail);

    int roundtrip_fail = 0;
    const double rt_samples[] = {1.0,  -1.0, 1e8, -1e8, std::ldexp(1.0, -400),
                                 -0.0, 0.0,  3.0, std::ldexp((1ull << 53u) - 1ull, -27)};
    for (double s : rt_samples) {
        const ex::ExactTerm t = ex::term_from_double(s);
        const Dy d = from_double(s);
        if (t.pow2 != d.pow2 || t.mag.neg != d.neg || !limbs_eq(t.mag.limbs, d.mag)) {
            ++roundtrip_fail;
        }
    }
    volatile double neg0_rt = -0.0;
    const ex::ExactTerm neg0_term = ex::term_from_double(neg0_rt);
    std::printf("term_roundtrip_mismatch=%d\n", roundtrip_fail);
    std::printf("term_neg0_empty=%d\n", neg0_term.mag.limbs.empty() ? 1 : 0);
    std::printf("term_neg0_neg=%d\n", neg0_term.mag.neg ? 1 : 0);

    int div_fail = 0;
    auto check_div = [&](const ex::ExactTerm& n, const ex::ExactTerm& d, double expect) {
        const double got = ex::div_term_to_double(n, d);
        if (!bit_eq(got, expect)) {
            ++div_fail;
        }
    };
    check_div(term_u64(1, 0, false), term_u64(1, 0, false), 1.0);
    check_div(term_u64(1, 0, false), term_u64(2, 0, false), 0.5);
    check_div(term_u64(1, 0, false), term_u64(3, 0, false), 1.0 / 3.0);
    check_div(term_u64(2, 0, false), term_u64(3, 0, false), 2.0 / 3.0);
    check_div(term_u64(1, 0, false), term_u64(10, 0, false), 1.0 / 10.0);
    check_div(term_u64(1, 0, true), term_u64(3, 0, false), -(1.0 / 3.0));
    const std::uint64_t tie_n = (std::uint64_t{1} << 53u) + 1u;
    const std::uint64_t tie_d = std::uint64_t{1} << 53u;
    check_div(term_u64(tie_n, 0, false), term_u64(tie_d, 0, false), 1.0);
    const double next1 = std::nextafter(1.0, std::numeric_limits<double>::infinity());
    const double tie_even_above = 1.0 + std::ldexp(1.0, -51);
    check_div(term_u64((std::uint64_t{1} << 53u) + 3u, 0, false), term_u64(tie_d, 0, false),
              tie_even_above);
    check_div(term_u64((std::uint64_t{1} << 54u) + 3u, 0, false), term_u64(std::uint64_t{1} << 54u, 0, false),
              next1);
    check_div(term_u64(tie_n, 0, false), term_u64(std::uint64_t{1} << 52u, 0, false), 2.0);
    check_div(term_u64(100000000ull, 0, false), term_u64(1, 0, false), 1e8);
    const double div_1e16_7 =
        round_ratio(from_u64(10000000000000000ull), from_u64(7), 0, false);
    check_div(term_u64(10000000000000000ull, 0, false), term_u64(7, 0, false), div_1e16_7);
    const ex::ExactTerm empty_term;
    const double div_empty_num = ex::div_term_to_double(empty_term, term_u64(3, 0, true));
    const double div_empty_den = ex::div_term_to_double(term_u64(1, 0, false), empty_term);
    std::printf("div_term_mismatch=%d\n", div_fail);
    std::printf("div_empty_num_bits=%llu\n", static_cast<unsigned long long>(bits_of(div_empty_num)));
    std::printf("div_empty_den_bits=%llu\n", static_cast<unsigned long long>(bits_of(div_empty_den)));
    std::printf("div_empty_den_isfinite=%d\n", std::isfinite(div_empty_den) ? 1 : 0);
    std::printf("div_1e16_over_7=%.17g\n", div_1e16_7);

    double grow_e[4];
    std::size_t grow_n = ex::grow(grow_e, 0, 1e16);
    grow_n = ex::grow(grow_e, grow_n, 1.0);
    Dy grow_sum = dy_zero();
    for (std::size_t i = 0; i < grow_n; ++i) {
        grow_sum = align_add(grow_sum, from_double(grow_e[i]));
    }
    const Dy grow_truth = align_add(from_double(1e16), from_double(1.0));
    Dy grow_truth_neg = grow_truth;
    if (!dy_is_zero(grow_truth_neg)) {
        grow_truth_neg.neg = !grow_truth_neg.neg;
    }
    std::printf("grow_1e16_plus_1_n=%llu\n", static_cast<unsigned long long>(grow_n));
    std::printf("grow_1e16_plus_1_residual_sign=%d\n", sign_dy(align_add(grow_sum, grow_truth_neg)));
    double cancel_e[4];
    const std::size_t cancel_n = ex::grow(cancel_e, ex::grow(cancel_e, 0, 1.0), -1.0);
    std::printf("grow_cancel_n=%llu\n", static_cast<unsigned long long>(cancel_n));

    check_crossing_int(5, 0, 5, 10, 0, 7, 10, 7, true);
    check_crossing_int(0, 0, 100000000LL, 0, 0, 1, 100000000LL, -1, true);
    check_crossing_int(0, 0, M, 1, 0, 1, M, 0, false);
    check_crossing_int(0, 0, M, 1, 0, 1, M + 3, 0, false);
    check_crossing_int(0, 0, 100000000LL, 1, 0, 1, 100000003LL, 0, false);
    int random_proper = 0;
    int random_attempts = 0;
    while (random_proper < 300 && random_attempts < 20000) {
        ++random_attempts;
        const long long ax = rng_coord();
        const long long ay = rng_coord();
        const long long bx = rng_coord();
        const long long by = rng_coord();
        const long long cx = rng_coord();
        const long long cy = rng_coord();
        const long long dx = rng_coord();
        const long long dy = rng_coord();
        if (!proper_int(ax, ay, bx, by, cx, cy, dx, dy)) {
            continue;
        }
        check_crossing_int(ax, ay, bx, by, cx, cy, dx, dy, false);
        ++random_proper;
    }
    std::printf("cross_trials=%d\n", g_cross_trials);
    std::printf("cross_miss=%d\n", g_cross_miss);
    std::printf("cross_false=%d\n", g_cross_false);
    std::printf("cross_ulp_bad=%d\n", g_cross_ulp_bad);
    std::printf("cross_max_ulp=%lld\n", g_cross_max_ulp);
    std::printf("cross_max_abs_to_rounded=%.17g\n", g_cross_max_abs);
    std::printf("cross_max_abs_to_rational=%.17g\n", g_cross_max_rat_abs);
    std::printf("cross_rat_nonfinite=%d\n", g_cross_rat_nonfinite);
    std::printf("cross_axis_trials=%d\n", g_axis_trials);
    std::printf("cross_axis_exact=%d\n", g_axis_exact);
    std::printf("cross_random_proper=%d\n", random_proper);
    std::printf("cross_random_attempts=%d\n", random_attempts);

    auto probe_reject = [](const char* name, Point2D a, Point2D b, Point2D c, Point2D d) {
        Point2D hit{42.0, -7.0};
        const bool got = ex::exact_proper_crossing(a, b, c, d, hit);
        const int preserved = (bit_eq(hit.x, 42.0) && bit_eq(hit.y, -7.0)) ? 1 : 0;
        std::printf("%s_returned=%d\n", name, got ? 1 : 0);
        std::printf("%s_hit_x=%.17g\n", name, hit.x);
        std::printf("%s_hit_y=%.17g\n", name, hit.y);
        std::printf("%s_sentinel=%d\n", name, preserved);
    };
    probe_reject("sep", Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, 1.0}, Point2D{1.0, 2.0});
    probe_reject("parallel", Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, 1.0}, Point2D{2.0, 1.0});
    probe_reject("overlap", Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0});
    probe_reject("tee", Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 2.0});
    volatile double nan_hit = std::numeric_limits<double>::quiet_NaN();
    volatile double inf_hit = std::numeric_limits<double>::infinity();
    probe_reject("nan_in", Point2D{nan_hit, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    probe_reject("inf_in", Point2D{inf_hit, 0.0}, Point2D{0.0, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    probe_reject("huge", Point2D{0.0, 0.0}, Point2D{1e308, 1e308}, Point2D{0.0, 1e308}, Point2D{1e308, 0.0});

    Point2D named{0.0, 0.0};
    const bool named_ok =
        ex::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{static_cast<double>(M), 1.0},
                                  Point2D{0.0, 1.0}, Point2D{static_cast<double>(M + 3), 0.0}, named);
    const __int128 dax = static_cast<__int128>(M);
    const __int128 day = static_cast<__int128>(1);
    const __int128 dbx = static_cast<__int128>(M + 3);
    const __int128 dby = static_cast<__int128>(-1);
    const __int128 nd = dax * dby - day * dbx;
    const __int128 nnum = static_cast<__int128>(0) * dby - static_cast<__int128>(1) * dbx;
    const __int128 nhx = dax * nnum;
    const __int128 nhy = day * nnum;
    std::printf("nondyad_ok=%d\n", named_ok ? 1 : 0);
    std::printf("nondyad_x=%.17g\n", named.x);
    std::printf("nondyad_y=%.17g\n", named.y);
    std::printf("nondyad_abs_x=%.17g\n", rational_abs_error(nhx, nd, named.x));
    std::printf("nondyad_abs_y=%.17g\n", rational_abs_error(nhy, nd, named.y));
    std::printf("nondyad_half_ulp_x=%.17g\n", 0.5 * ulp_of(named.x));
    std::printf("nondyad_half_ulp_y=%.17g\n", 0.5 * ulp_of(named.y));

    Point2D axis_hit{0.0, 0.0};
    const bool axis_ok = ex::exact_proper_crossing(Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, Point2D{0.0, 7.0},
                                                   Point2D{10.0, 7.0}, axis_hit);
    std::printf("axis_ok=%d\n", axis_ok ? 1 : 0);
    std::printf("axis_x_bits_eq_5=%d\n", bit_eq(axis_hit.x, 5.0) ? 1 : 0);
    std::printf("axis_y_bits_eq_7=%d\n", bit_eq(axis_hit.y, 7.0) ? 1 : 0);

    auto measure_len = [](const char* tag, double len) {
        const double s = -GEOMETRIC_EPS / len;
        const double prod = (-s) * len;
        const Dy gap = align_add(from_double(prod), from_double(-GEOMETRIC_EPS));
        const double gap_d = dy_is_zero(gap)
                                 ? 0.0
                                 : round_ratio(gap.mag, from_u64(1), gap.pow2, gap.neg && !gap.mag.w.empty());
        const int gap_bits = bitlen_nat(gap.mag);
        const double t_edge = GEOMETRIC_EPS / len;
        std::printf("%s_len=%.17g\n", tag, len);
        std::printf("%s_s=%.17g\n", tag, s);
        std::printf("%s_prod=%.17g\n", tag, prod);
        std::printf("%s_prod_minus_eps=%.17g\n", tag, gap_d);
        std::printf("%s_gap_bits=%d\n", tag, gap_bits);
        std::printf("%s_on_s=%d\n", tag, det::param_on_segment(s, len) ? 1 : 0);
        std::printf("%s_on_out=%d\n", tag,
                    det::param_on_segment(std::nextafter(s, -1e300), len) ? 1 : 0);
        std::printf("%s_on_in=%d\n", tag, det::param_on_segment(std::nextafter(s, 0.0), len) ? 1 : 0);
        std::printf("%s_inside_at_eps=%d\n", tag, det::param_inside(t_edge, len) ? 1 : 0);
        std::printf("%s_before_at_eps=%d\n", tag, det::param_before_start(-t_edge, len) ? 1 : 0);
        std::printf("%s_after_at_eps=%d\n", tag, det::param_after_end(1.0 + t_edge, len) ? 1 : 0);
        std::printf("%s_on_at_neg_edge=%d\n", tag, det::param_on_segment(-t_edge, len) ? 1 : 0);
        std::printf("%s_same_at_edge=%d\n", tag, det::same_param(0.0, t_edge, len) ? 1 : 0);
        const double before_prod = t_edge * len;
        const double after_prod = ((1.0 + t_edge) - 1.0) * len;
        std::printf("%s_before_prod=%.17g\n", tag, before_prod);
        std::printf("%s_after_prod=%.17g\n", tag, after_prod);
    };
    measure_len("plen", 2e8);
    measure_len("phyp", std::hypot(2e8, 2e8));

    const double need = MAX_COORDINATE;
    const double thr = need - GEOMETRIC_EPS;
    const double shortfall = need - thr;
    const double reach_bias = shortfall - GEOMETRIC_EPS;
    std::printf("reach_threshold=%.17g\n", thr);
    std::printf("reach_shortfall=%.17g\n", shortfall);
    std::printf("reach_bias=%.17g\n", reach_bias);
    std::printf("reach_half_ulp_need=%.17g\n", 0.5 * ulp_of(need));
    std::printf("reach_at_thr=%d\n", det::length_reaches(thr, need) ? 1 : 0);
    const double reach_below_far = std::nextafter(thr, 0.0);
    const double reach_below_short = need - reach_below_far;
    std::printf("reach_below=%d\n", det::length_reaches(reach_below_far, need) ? 1 : 0);
    std::printf("reach_below_shortfall=%.17g\n", reach_below_short);
    std::printf("reach_below_minus_eps=%.17g\n", reach_below_short - GEOMETRIC_EPS);
    volatile double nan_len = std::numeric_limits<double>::quiet_NaN();
    volatile double inf_len = std::numeric_limits<double>::infinity();
    volatile double zero_len = 0.0;
    volatile double neg_len = -1.0;
    std::printf("reach_nan=%d\n", det::length_reaches(nan_len, need) ? 1 : 0);
    std::printf("reach_inf=%d\n", det::length_reaches(inf_len, need) ? 1 : 0);
    std::printf("param_on_len0=%d\n", det::param_on_segment(0.5, zero_len) ? 1 : 0);
    std::printf("param_inside_len0=%d\n", det::param_inside(0.5, zero_len) ? 1 : 0);
    std::printf("param_before_len0=%d\n", det::param_before_start(-1.0, zero_len) ? 1 : 0);
    std::printf("param_after_len0=%d\n", det::param_after_end(2.0, zero_len) ? 1 : 0);
    std::printf("same_param_len0=%d\n", det::same_param(0.0, 100.0, zero_len) ? 1 : 0);
    std::printf("param_on_nan=%d\n", det::param_on_segment(nan_len, 1.0) ? 1 : 0);
    std::printf("param_inside_nan=%d\n", det::param_inside(nan_len, 1.0) ? 1 : 0);
    std::printf("param_before_nan=%d\n", det::param_before_start(nan_len, 1.0) ? 1 : 0);
    std::printf("param_after_nan=%d\n", det::param_after_end(nan_len, 1.0) ? 1 : 0);
    std::printf("same_param_nan=%d\n", det::same_param(nan_len, 0.0, 1.0) ? 1 : 0);
    std::printf("param_on_neg_len=%d\n", det::param_on_segment(0.5, neg_len) ? 1 : 0);
    std::printf("param_inside_neg_len=%d\n", det::param_inside(0.5, neg_len) ? 1 : 0);

    const double arc_max = det::arc_angle_tol(MAX_COORDINATE);
    std::printf("arc_at_max_eq_angle_abs=%d\n", bit_eq(arc_max, ANGLE_ABS) ? 1 : 0);
    std::printf("arc_at_max=%.17g\n", arc_max);
    std::printf("angle_abs=%.17g\n", ANGLE_ABS);
    std::printf("arc_at_1=%.17g\n", det::arc_angle_tol(1.0));
    std::printf("arc_at_50=%.17g\n", det::arc_angle_tol(50.0));
    std::printf("arc_at_0p001=%.17g\n", det::arc_angle_tol(0.001));
    volatile double arc_r0 = 0.0;
    volatile double arc_rm = -1.0;
    volatile double arc_nan = std::numeric_limits<double>::quiet_NaN();
    volatile double arc_inf = std::numeric_limits<double>::infinity();
    volatile double arc_sub = std::numeric_limits<double>::denorm_min();
    std::printf("arc_at_0_bits=%llu\n",
                static_cast<unsigned long long>(bits_of(det::arc_angle_tol(arc_r0))));
    std::printf("arc_at_neg1=%.17g\n", det::arc_angle_tol(arc_rm));
    std::printf("arc_at_nan=%.17g\n", det::arc_angle_tol(arc_nan));
    std::printf("arc_at_inf=%.17g\n", det::arc_angle_tol(arc_inf));
    std::printf("arc_at_sub=%.17g\n", det::arc_angle_tol(arc_sub));
    std::printf("arc_nan_eq_angle_abs=%d\n", bit_eq(det::arc_angle_tol(arc_nan), ANGLE_ABS) ? 1 : 0);
    std::printf("arc_neg_eq_angle_abs=%d\n", bit_eq(det::arc_angle_tol(arc_rm), ANGLE_ABS) ? 1 : 0);

    double tsx = 0.0;
    double tsy = 0.0;
    ex::two_sum(nan_hit, 1.0, tsx, tsy);
    std::printf("two_sum_nan_x_isnan=%d\n", std::isnan(tsx) ? 1 : 0);
    std::printf("two_sum_nan_y_isnan=%d\n", std::isnan(tsy) ? 1 : 0);
    ex::two_prod(nan_hit, 1.0, tsx, tsy);
    std::printf("two_prod_nan_x_isnan=%d\n", std::isnan(tsx) ? 1 : 0);
    std::printf("two_prod_nan_y_isnan=%d\n", std::isnan(tsy) ? 1 : 0);

    const bool sp_nan = ex::same_point(Point2D{nan_hit, 0.0}, Point2D{1.0, 0.0});
    std::printf("same_point_nan_one=%d\n", sp_nan ? 1 : 0);
    std::printf("fe_invalid_bit=%d\n", FE_INVALID);

    return 0;
}
