// Isolated audit driver for nscad/include/nscad/policy.hpp.
// Oracles use integer arithmetic (unsigned __int128 / multi-limb), not std::floor
// and not the policy functions under test.
#include "nscad/policy.hpp"
#include "nscad/transform2d.hpp"

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {

int g_overflow = 0;

struct Nat {
    static constexpr int N = 160;
    uint32_t w[N]{};

    void clear() {
        for (int i = 0; i < N; ++i) w[i] = 0;
    }
    int top_bit() const {
        for (int i = N - 1; i >= 0; --i) {
            if (w[i] != 0) return i * 32 + 31 - __builtin_clz(w[i]);
        }
        return -1;
    }
    int bit(int i) const {
        if (i < 0 || i >= N * 32) return 0;
        return (w[i >> 5] >> (i & 31)) & 1;
    }
    void set_bit(int i) {
        if (i < 0 || i >= N * 32) {
            g_overflow = 1;
            return;
        }
        w[i >> 5] |= 1u << (i & 31);
    }
    int cmp(const Nat& o) const {
        for (int i = N - 1; i >= 0; --i) {
            if (w[i] < o.w[i]) return -1;
            if (w[i] > o.w[i]) return 1;
        }
        return 0;
    }
    void add_small(uint32_t v) {
        uint64_t c = v;
        for (int i = 0; i < N && c; ++i) {
            uint64_t s = (uint64_t)w[i] + c;
            w[i] = (uint32_t)s;
            c = s >> 32;
        }
        if (c) g_overflow = 1;
    }
    void add(const Nat& o) {
        uint64_t c = 0;
        for (int i = 0; i < N; ++i) {
            uint64_t s = (uint64_t)w[i] + o.w[i] + c;
            w[i] = (uint32_t)s;
            c = s >> 32;
        }
        if (c) g_overflow = 1;
    }
    void sub(const Nat& o) {
        uint32_t b = 0;
        for (int i = 0; i < N; ++i) {
            uint64_t ww = w[i];
            uint64_t oo = (uint64_t)o.w[i] + b;
            if (ww < oo) {
                w[i] = (uint32_t)((1ull << 32) + ww - oo);
                b = 1;
            } else {
                w[i] = (uint32_t)(ww - oo);
                b = 0;
            }
        }
        if (b) g_overflow = 1;
    }
    void sub_small(uint32_t v) {
        Nat t;
        t.add_small(v);
        sub(t);
    }
    void mul_small(uint32_t m) {
        uint64_t c = 0;
        for (int i = 0; i < N; ++i) {
            uint64_t s = (uint64_t)w[i] * m + c;
            w[i] = (uint32_t)s;
            c = s >> 32;
        }
        if (c) g_overflow = 1;
    }
    void shl1() {
        uint32_t c = 0;
        for (int i = 0; i < N; ++i) {
            uint32_t n = w[i] >> 31;
            w[i] = (w[i] << 1) | c;
            c = n;
        }
        if (c) g_overflow = 1;
    }
    void shr1() {
        uint32_t c = 0;
        for (int i = N - 1; i >= 0; --i) {
            uint32_t n = w[i] & 1u;
            w[i] = (w[i] >> 1) | (c << 31);
            c = n;
        }
    }
    void shl_words(int k) {
        if (k <= 0) return;
        if (k >= N) {
            g_overflow = 1;
            clear();
            return;
        }
        for (int i = N - 1; i >= k; --i) w[i] = w[i - k];
        for (int i = 0; i < k; ++i) w[i] = 0;
    }
    void divmod(const Nat& den, Nat& quot, Nat& rem) const {
        quot.clear();
        rem.clear();
        if (den.top_bit() < 0) {
            g_overflow = 1;
            return;
        }
        const int tb = top_bit();
        for (int i = tb; i >= 0; --i) {
            rem.shl1();
            if (bit(i)) rem.w[0] |= 1u;
            if (rem.cmp(den) >= 0) {
                rem.sub(den);
                quot.w[i >> 5] |= 1u << (i & 31);
            }
        }
    }
};

Nat mul_nat(const Nat& a, const Nat& b) {
    Nat r;
    for (int i = 0; i < Nat::N; ++i) {
        if (a.w[i] == 0) continue;
        uint64_t carry = 0;
        for (int j = 0; i + j < Nat::N; ++j) {
            uint64_t cur = (uint64_t)r.w[i + j] + (uint64_t)a.w[i] * b.w[j] + carry;
            r.w[i + j] = (uint32_t)cur;
            carry = cur >> 32;
        }
        if (carry) g_overflow = 1;
    }
    return r;
}

uint64_t dbl_bits(double x) {
    uint64_t u = 0;
    std::memcpy(&u, &x, sizeof(u));
    return u;
}

double dbl_from_bits(uint64_t u) {
    double x = 0;
    std::memcpy(&x, &u, sizeof(x));
    return x;
}

int ulp_distance(double a, double b) {
    if (a == b) return 0;
    uint64_t ua = dbl_bits(a);
    uint64_t ub = dbl_bits(b);
    auto mag = [](uint64_t u) -> int64_t {
        if (u & (1ull << 63)) return (int64_t)((1ull << 63) - (u & ((1ull << 63) - 1)));
        return (int64_t)(u | (1ull << 63));
    };
    int64_t d = mag(ua) - mag(ub);
    if (d < 0) d = -d;
    if (d > 1000000000ll) return 1000000000;
    return (int)d;
}

double nat_scaled_to_double(const Nat& quot, int shift, int& ok) {
    const int p = quot.top_bit();
    if (p < 0) {
        ok = 1;
        return 0.0;
    }
    uint64_t sig = 0;
    for (int b = 0; b <= 52; ++b) {
        if (quot.bit(p - b)) sig |= 1ull << (52 - b);
    }
    const int round_at = p - 53;
    int round = quot.bit(round_at);
    int sticky = 0;
    for (int i = 0; i < round_at; ++i) {
        if (quot.bit(i)) {
            sticky = 1;
            break;
        }
    }
    if (round && (sticky || (sig & 1ull))) sig += 1ull;
    int exp = p - shift;
    if (sig == (1ull << 53)) {
        sig >>= 1;
        exp += 1;
    }
    if (sig < (1ull << 52) || exp > 1023 || exp < -1022) {
        ok = 0;
        return 0.0;
    }
    const uint64_t frac = sig - (1ull << 52);
    const uint64_t bits = ((uint64_t)(exp + 1023) << 52) | frac;
    ok = 1;
    return dbl_from_bits(bits);
}

bool parse_decimal(const char* s, Nat& coef, int& exp10) {
    coef.clear();
    if (*s == '+') ++s;
    int frac = -1;
    int digits = 0;
    while (*s && *s != 'e' && *s != 'E') {
        if (*s == '.') {
            if (frac >= 0) return false;
            frac = 0;
            ++s;
            continue;
        }
        if (*s < '0' || *s > '9') return false;
        coef.mul_small(10);
        coef.add_small((uint32_t)(*s - '0'));
        if (frac >= 0) ++frac;
        ++digits;
        ++s;
    }
    int e = 0;
    if (*s == 'e' || *s == 'E') {
        ++s;
        int es = 1;
        if (*s == '+') ++s;
        else if (*s == '-') {
            es = -1;
            ++s;
        }
        if (*s < '0' || *s > '9') return false;
        while (*s >= '0' && *s <= '9') {
            e = e * 10 + (*s - '0');
            ++s;
        }
        e *= es;
    }
    if (*s != 0 || digits == 0) return false;
    exp10 = e - (frac < 0 ? 0 : frac);
    return true;
}

double round_decimal(const char* s, int& ok) {
    Nat coef;
    int exp10 = 0;
    if (!parse_decimal(s, coef, exp10)) {
        ok = 0;
        return 0;
    }
    constexpr int SHIFT = 4096;
    Nat numer = coef;
    Nat denom;
    denom.add_small(1);
    if (exp10 >= 0) {
        for (int i = 0; i < exp10; ++i) numer.mul_small(10);
    } else {
        for (int i = 0; i < -exp10; ++i) denom.mul_small(10);
    }
    numer.shl_words(SHIFT / 32);
    Nat quot, rem;
    numer.divmod(denom, quot, rem);
    return nat_scaled_to_double(quot, SHIFT, ok);
}

Nat isqrt_nat(const Nat& n) {
    Nat x;
    const int p = n.top_bit();
    if (p < 0) return x;
    x.set_bit(p / 2 + 1);
    for (int iter = 0; iter < 16; ++iter) {
        Nat q, r;
        n.divmod(x, q, r);
        x.add(q);
        x.shr1();
        if (x.top_bit() < 0) x.add_small(1);
    }
    for (int iter = 0; iter < 6; ++iter) {
        Nat sq = mul_nat(x, x);
        const int c = sq.cmp(n);
        if (c > 0) {
            x.sub_small(1);
            continue;
        }
        Nat xp = x;
        xp.add_small(1);
        Nat sq2 = mul_nat(xp, xp);
        if (sq2.cmp(n) <= 0) {
            x = xp;
            continue;
        }
        break;
    }
    return x;
}

double inv_sqrt2_ref(int& ok) {
    Nat n;
    n.set_bit(513); // 2^513
    Nat s = isqrt_nat(n);
    Nat sq = mul_nat(s, s);
    Nat sp = s;
    sp.add_small(1);
    Nat sq2 = mul_nat(sp, sp);
    if (!(sq.cmp(n) <= 0 && sq2.cmp(n) > 0)) {
        ok = 0;
        return 0;
    }
    // s ~= sqrt(2)*2^256 = (1/sqrt(2)) * 2^257
    return nat_scaled_to_double(s, 257, ok);
}

// Independent 1e-6: 10^-6 = 2^-6 / 5^6, so 1e-6 * 2^73 = 2^67 / 15625.
double ref_1e_6(int& ok) {
    const unsigned __int128 den = 15625;
    const unsigned __int128 num = (unsigned __int128)1 << 67; // = 1e-6 * 2^73
    const unsigned __int128 q = num / den;
    const unsigned __int128 r = num % den;
    // q is about 2^53.06. Highest bit p, unbiased exponent p - 73.
    int p = 0;
    unsigned __int128 t = q;
    while (t > 1) {
        t >>= 1;
        ++p;
    }
    int exp = p - 73;
    const int rshift = p - 53;
    if (rshift < 0) {
        ok = 0;
        return 0;
    }
    unsigned __int128 w = q >> rshift;
    int round = (int)(w & 1);
    const int sticky =
        (r != 0) || (rshift > 0 && (q & (((unsigned __int128)1 << rshift) - 1)) != 0);
    // bits below the round bit are the low (rshift-1) bits plus remainder
    uint64_t sig53 = (uint64_t)(w >> 1);
    if (round && (sticky || (sig53 & 1ull))) sig53 += 1ull;
    if (sig53 == (1ull << 53)) {
        sig53 >>= 1;
        exp += 1;
    }
    if (sig53 < (1ull << 52)) {
        ok = 0;
        return 0;
    }
    const uint64_t frac = sig53 - (1ull << 52);
    ok = 1;
    return dbl_from_bits(((uint64_t)(exp + 1023) << 52) | frac);
}

struct Conv {
    bool ok;
    int64_t i;
    uint64_t u;
};

// Mathematical floor (do_ceil=false) or ceil, then the policy range rule.
// to_size rejects every negative, including values in (-1, 0) whose ceil is 0.
// -0 is accepted as 0. Non-finite inputs are rejected.
Conv oracle_convert(double x, bool do_ceil, bool to_size, uint64_t size_max) {
    Conv c{false, 0, 0};
    const uint64_t b = dbl_bits(x);
    const int sign = (int)((b >> 63) & 1);
    const int expf = (int)((b >> 52) & 2047);
    const uint64_t frac = b & ((1ull << 52) - 1);
    if (expf == 2047) return c;
    if (expf == 0 && frac == 0) {
        c.ok = true;
        return c;
    }
    if (to_size && sign) return c;

    bool frac_nz = false;
    bool too_big = false;
    uint64_t ipart = 0;
    if (expf == 0) {
        frac_nz = true;
    } else {
        const int exp = expf - 1023;
        if (exp < 0) {
            frac_nz = true;
        } else if (exp >= 63) {
            too_big = true;
        } else if (exp >= 52) {
            ipart = (frac | (1ull << 52)) << (exp - 52);
        } else {
            const uint64_t sig = frac | (1ull << 52);
            const int sh = 52 - exp;
            ipart = sig >> sh;
            frac_nz = (sig & ((1ull << sh) - 1)) != 0;
        }
    }
    uint64_t mag = ipart;
    if (frac_nz && ((do_ceil && !sign) || (!do_ceil && sign))) {
        if (mag == UINT64_MAX) too_big = true;
        else mag += 1;
    }
    if (too_big) return c;
    const uint64_t limit = 1ull << 53;
    if (!to_size) {
        if (mag > limit) return c;
        c.ok = true;
        c.i = sign ? -(int64_t)mag : (int64_t)mag;
        return c;
    }
    if (mag > size_max) return c;
    c.ok = true;
    c.u = mag;
    return c;
}

int flag_mask_after(bool result) {
    volatile bool sink = result;
    const int f = std::fetestexcept(FE_ALL_EXCEPT);
    if (sink) {
        // keep the load
    }
    return f;
}

void print_flags(const char* name, int f) {
    std::printf(
        "%s flags=%d inexact=%d invalid=%d divbyzero=%d overflow=%d underflow=%d\n",
        name, f, (f & FE_INEXACT) ? 1 : 0, (f & FE_INVALID) ? 1 : 0,
        (f & FE_DIVBYZERO) ? 1 : 0, (f & FE_OVERFLOW) ? 1 : 0, (f & FE_UNDERFLOW) ? 1 : 0);
}

// atan(1/den) * 10^18, truncated toward zero. Error is far below 1e-6 on pi.
__int128 atan_recip(int den) {
    constexpr __int128 SCALE = (__int128)1000000000000000000LL;
    const __int128 x = SCALE / den;
    __int128 term = x;
    __int128 sum = term;
    // term_k = term_{k-1} * (-x^2) * (2k-1) / (2k+1)
    for (int k = 1; k < 50; ++k) {
        term = term * x / SCALE;
        term = term * x / SCALE;
        term = -term * (2 * k - 1) / (2 * k + 1);
        if (term == 0) break;
        sum += term;
    }
    return sum;
}

} // namespace

int main() {
    using nscad::kernel::policy::ANGLE_ABS;
    using nscad::kernel::policy::ANGLE_EPS;
    using nscad::kernel::policy::AREA_EPS;
    using nscad::kernel::policy::DENOM_EPS;
    using nscad::kernel::policy::DET_EPS;
    using nscad::kernel::policy::DIM_CHAIN_MERGE_DIST;
    using nscad::kernel::policy::GEOMETRIC_EPS;
    using nscad::kernel::policy::INV_SQRT_2;
    using nscad::kernel::policy::MAX_COORDINATE;
    using nscad::kernel::policy::MAX_DOCUMENT_BYTES;
    using nscad::kernel::policy::MAX_ENTITY_ID;
    using nscad::kernel::policy::MAX_HATCH_EDGE_TESTS;
    using nscad::kernel::policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE;
    using nscad::kernel::policy::MAX_HATCH_SEGMENTS;
    using nscad::kernel::policy::MAX_JSON_DEPTH;
    using nscad::kernel::policy::MAX_JSON_VALUES;
    using nscad::kernel::policy::MAX_SAFE_INTEGRAL;
    using nscad::kernel::policy::MAX_SEMANTIC_BYTES;
    using nscad::kernel::policy::MAX_SIZE_FROM_DOUBLE;
    using nscad::kernel::policy::MAX_UNDO_BYTES;
    using nscad::kernel::policy::MIN_ARC_STEP_RAD;
    using nscad::kernel::policy::MIN_LEN_SQ;
    using nscad::kernel::policy::NORMALIZATION_EPS;
    using nscad::kernel::policy::PARALLEL_REL_TOL;
    using nscad::kernel::policy::TESSELLATION_CHORD_ERROR;
    using nscad::kernel::policy::TEXT_WIDTH_FACTOR;
    using nscad::kernel::policy::UNDERFLOW_EPS;
    using nscad::kernel::policy::checked_ceil_to_int64;
    using nscad::kernel::policy::checked_ceil_to_size;
    using nscad::kernel::policy::checked_floor_to_int64;
    using nscad::kernel::policy::checked_floor_to_size;
    using nscad::kernel::policy::checked_stream_size;
    using nscad::kernel::policy::is_zero;
    using nscad::kernel::policy::nearly_equal;

    std::printf("arch_size_t=%zu\n", sizeof(std::size_t));
    std::printf("dbl_mant_digits=%d\n", std::numeric_limits<double>::digits);
    std::printf("ldbl_mant_digits=%d\n", std::numeric_limits<long double>::digits);
    std::printf("streamoff_bytes=%zu\n", sizeof(std::streamoff));
    std::printf("long_long_bytes=%zu\n", sizeof(long long));

    int ok = 0;
    const double one = round_decimal("1", ok);
    const double half = round_decimal("0.5", ok);
    const double tenth = round_decimal("0.1", ok);
    int ok6 = 0;
    const double ref6 = ref_1e_6(ok6);
    const int sanity = (g_overflow == 0 && ok && ok6 && one == 1.0 && half == 0.5 &&
                        dbl_bits(tenth) == 0x3fb999999999999aull && ref6 == GEOMETRIC_EPS)
                           ? 1
                           : 0;
    std::printf("oracle_sanity=%d overflow=%d one_ok=%d half_ok=%d tenth_bits=%llx ref_1e-6_match=%d\n",
                sanity, g_overflow, one == 1.0 ? 1 : 0, half == 0.5 ? 1 : 0,
                (unsigned long long)dbl_bits(tenth), ref6 == GEOMETRIC_EPS ? 1 : 0);
    if (!sanity) return 1;

    struct Item {
        const char* name;
        double value;
        const char* decimal;
    };
    const Item items[] = {
        {"MAX_COORDINATE", MAX_COORDINATE, "1e8"},
        {"GEOMETRIC_EPS", GEOMETRIC_EPS, "1e-6"},
        {"ANGLE_EPS", ANGLE_EPS, "1e-9"},
        {"PARALLEL_REL_TOL", PARALLEL_REL_TOL, "1e-7"},
        {"MIN_LEN_SQ", MIN_LEN_SQ, "1e-12"},
        {"DET_EPS", DET_EPS, "1e-12"},
        {"AREA_EPS", AREA_EPS, "1e-5"},
        {"DENOM_EPS", DENOM_EPS, "1e-15"},
        {"NORMALIZATION_EPS", NORMALIZATION_EPS, "1e-18"},
        {"UNDERFLOW_EPS", UNDERFLOW_EPS, "1e-300"},
        {"MIN_ARC_STEP_RAD", MIN_ARC_STEP_RAD, "0.01"},
        {"TESSELLATION_CHORD_ERROR", TESSELLATION_CHORD_ERROR, "0.01"},
        {"TEXT_WIDTH_FACTOR", TEXT_WIDTH_FACTOR, "0.6"},
        {"DIM_CHAIN_MERGE_DIST", DIM_CHAIN_MERGE_DIST, "1e-3"},
        {"INV_SQRT_2_DECIMAL", INV_SQRT_2, "0.70710678118654752440"},
        {"MAX_SAFE_INTEGRAL", MAX_SAFE_INTEGRAL, "9007199254740992"},
        {"literal_1e-14", 1e-14, "1e-14"},
    };
    for (const Item& it : items) {
        int rok = 0;
        const double ref = round_decimal(it.decimal, rok);
        const int ulp = (rok && std::isfinite(ref) && std::isfinite(it.value)) ? ulp_distance(it.value, ref) : -1;
        std::printf("const %s ulp=%d bits=%llx ref_bits=%llx\n", it.name, ulp,
                    (unsigned long long)dbl_bits(it.value), (unsigned long long)dbl_bits(ref));
    }

    int inv_ok = 0;
    const double inv_ref = inv_sqrt2_ref(inv_ok);
    std::printf("inv_sqrt2_integer_ulp=%d inv_ok=%d overflow=%d\n",
                (inv_ok ? ulp_distance(INV_SQRT_2, inv_ref) : -1), inv_ok, g_overflow);

    const double prod = GEOMETRIC_EPS * GEOMETRIC_EPS;
    std::printf("geometric_eps_squared_vs_min_len_sq_ulp=%d\n", ulp_distance(prod, MIN_LEN_SQ));
    const double angle_abs_div = GEOMETRIC_EPS / MAX_COORDINATE;
    std::printf("angle_abs_vs_quotient_ulp=%d\n", ulp_distance(ANGLE_ABS, angle_abs_div));
    std::printf("angle_abs_vs_1e-14_ulp=%d\n", ulp_distance(ANGLE_ABS, 1e-14));
    const double ulp_max = std::nextafter(MAX_COORDINATE, std::numeric_limits<double>::infinity()) - MAX_COORDINATE;
    const double ulp_ref = dbl_from_bits(0x3e50000000000000ull); // 2^-26
    std::printf("ulp_at_max_coordinate=%.17g ulp_vs_2em26=%d eps_over_ulp=%.17g\n", ulp_max,
                ulp_distance(ulp_max, ulp_ref), GEOMETRIC_EPS / ulp_max);
    const double cross = GEOMETRIC_EPS / PARALLEL_REL_TOL;
    std::printf("parallel_crossover_metres=%.17g exact_10=%d\n", cross, cross == 10.0 ? 1 : 0);

    const double dbl_min = std::numeric_limits<double>::min();
    const double dbl_den = std::numeric_limits<double>::denorm_min();
    std::printf("underflow_eps_over_dbl_min=%.17g underflow_is_normal=%d denorm_min=%.17g\n",
                UNDERFLOW_EPS / dbl_min, std::isnormal(UNDERFLOW_EPS) ? 1 : 0, dbl_den);

    // Degree value of ANGLE_EPS. pi from Machin, scale 1e18.
    const __int128 pi_s = 16 * atan_recip(5) - 4 * atan_recip(239);
    const __int128 pi_ref = (__int128)3141592653589793238LL;
    __int128 pi_err = pi_s - pi_ref;
    if (pi_err < 0) pi_err = -pi_err;
    std::printf("machin_pi_1e18_abs_err=%lld\n", (long long)pi_err);

    // 1e-9 rad * 180/pi degrees, scaled: deg * 1e18 = 180e9 * 1e18 / pi_s wait
    // deg = 180 * 1e-9 / pi = 180e9 / pi_s   because pi = pi_s/1e18 and 180e-9 = 180e9/1e18
    // 180 * 1e-9 = 1.8e-7 = 180000000000 / 1e18
    // deg = (180000000000 / 1e18) / (pi_s / 1e18) = 180000000000 / pi_s
    // Report deg * 1e20 so the digits past 5.73e-8 are visible: 5.729...e-8 * 1e20 = 5.729...e12
    const __int128 deg_1e20 = (__int128)180000000000LL * (__int128)1000000000000000000LL / pi_s * 100;
    // 180e9 / pi_s is deg. * 1e20 = 180e9 * 1e20 / pi_s = 180e29 / pi_s.
    // 180e9 fits. 1e20 does not fit in the intermediate if multiplied first carelessly.
    // deg*1e20 = 180000000000 * 1e20 / pi_s = 1.8e31 / pi_s.
    const __int128 num_deg = (__int128)180000000000LL * (__int128)10000000000LL; // 1.8e21
    // want * 1e20 / 1? Let's compute deg*1e16 = 180e9 * 1e16 / pi_s = 180e25 / pi_s
    const __int128 deg_1e16 = (__int128)180000000000LL * (__int128)10000000000000000LL / pi_s;
    std::printf("angle_eps_degrees_1e16=%lld\n", (long long)deg_1e16);
    (void)deg_1e20;
    (void)num_deg;

    // Quarter-circle steps at the minimum angle.
    const uint64_t step_bits = dbl_bits(MIN_ARC_STEP_RAD);
    const int step_expf = (int)((step_bits >> 52) & 2047);
    const uint64_t step_sig = (step_bits & ((1ull << 52) - 1)) | (1ull << 52);
    const int step_e = step_expf - 1023 - 52; // value = step_sig * 2^step_e
    // (pi/2) / step = pi_s / 1e18 / (2 * step_sig * 2^step_e)
    // step_e is negative.
    const int shift = -step_e;
    unsigned __int128 ratio_num = (unsigned __int128)pi_s;
    ratio_num <<= (unsigned)shift;
    unsigned __int128 ratio_den = (unsigned __int128)1000000000000000000ULL * 2u * step_sig;
    const unsigned __int128 qsteps = ratio_num / ratio_den;
    const unsigned __int128 rsteps = ratio_num % ratio_den;
    const unsigned __int128 csteps = qsteps + (rsteps ? 1 : 0);
    std::printf("quarter_circle_steps_ceil=%llu remainder_nonzero=%d\n",
                (unsigned long long)csteps, rsteps != 0 ? 1 : 0);

    // Sagitta at MAX_COORDINATE when the step is clamped to MIN_ARC_STEP_RAD.
    // 1 - cos(x), x = stored_step/2, fixed point 2^60 via the exact significand.
    const double half_step = MIN_ARC_STEP_RAD * 0.5;
    const uint64_t hb = dbl_bits(half_step);
    const int hexpf = (int)((hb >> 52) & 2047);
    const uint64_t hsig = (hb & ((1ull << 52) - 1)) | (1ull << 52);
    const int he = hexpf - 1023; // half = hsig * 2^(he-52)
    const int hshift = 60 - (52 - he); // hsig << hshift = half * 2^60, expect hshift==0 or small
    unsigned __int128 x60 = hsig;
    if (hshift >= 0) x60 <<= hshift;
    else x60 >>= -hshift;
    unsigned __int128 x2 = (x60 * x60) >> 60; // x^2 * 2^60
    __int128 term = (__int128)x2 / 2; // last series term, x^2/2 * 2^60
    __int128 acc = term;
    // remaining terms of 1-cos: -x^4/24 + x^6/720 - ...
    // recurrence from x^2/2!: next = prev * (-x^2) / ((n+1)(n+2)) with n = 2,4,6,...
    int n = 2;
    __int128 bound = term < 0 ? -term : term;
    for (int k = 0; k < 8; ++k) {
        term = -term * (__int128)x2 / ((__int128)1 << 60);
        term = term / (n + 1);
        term = term / (n + 2);
        if (term == 0) break;
        bound = term < 0 ? -term : term;
        acc += term;
        n += 2;
    }
    const unsigned __int128 one_cos = (unsigned __int128)(acc < 0 ? -acc : acc);
    const unsigned __int128 sag_fp = one_cos * (unsigned __int128)100000000ULL;
    // sag_fp = sagitta * 2^60. Report millionths of a metre.
    const unsigned __int128 sag_u6 = (sag_fp * 1000000u) >> 60;
    const unsigned __int128 err_u6 = ((unsigned __int128)100000000ULL * 1000000u) >> 60;
    std::printf("sagitta_at_max_micro_m=%llu sagitta_trunc_micro_m=%llu taylor_last_term=%lld half_shift=%d\n",
                (unsigned long long)sag_u6, (unsigned long long)err_u6, (long long)bound, hshift);

    // r where the 0.01 rad clamp starts: r = chord / (1-cos(half)).
    const uint64_t cb = dbl_bits(TESSELLATION_CHORD_ERROR);
    const int cexpf = (int)((cb >> 52) & 2047);
    const uint64_t csig = (cb & ((1ull << 52) - 1)) | (1ull << 52);
    const int ce = cexpf - 1023 - 52;
    const int rshift = ce + 60;
    unsigned __int128 rnum = csig;
    if (rshift >= 0) rnum <<= rshift;
    else rnum >>= -rshift;
    const unsigned __int128 r_micro = (rnum * 1000000u) / one_cos;
    std::printf("chord_clamp_radius_micro_m=%llu\n", (unsigned long long)r_micro);

    // Conversion oracle.
    const uint64_t size_max = (uint64_t)MAX_SIZE_FROM_DOUBLE;
    const double samples[] = {
        0.0,
        -0.0,
        0.1,
        -0.1,
        1.0,
        -1.0,
        1.5,
        -1.5,
        2.5,
        -2.5,
        7.0,
        -7.0,
        std::nextafter(0.0, 1.0),
        std::nextafter(0.0, -1.0),
        std::numeric_limits<double>::denorm_min(),
        -std::numeric_limits<double>::denorm_min(),
        std::numeric_limits<double>::min(),
        -std::numeric_limits<double>::min(),
        (double)(1ull << 51) + 0.5,
        -((double)(1ull << 51) + 0.5),
        MAX_SAFE_INTEGRAL,
        -MAX_SAFE_INTEGRAL,
        std::nextafter(MAX_SAFE_INTEGRAL, 0.0),
        std::nextafter(MAX_SAFE_INTEGRAL, 1e300),
        std::nextafter(-MAX_SAFE_INTEGRAL, 0.0),
        std::nextafter(-MAX_SAFE_INTEGRAL, -1e300),
        4294967295.0,
        4294967295.75,
        4294967296.0,
        4294967295.5,
        5e9,
        1e16,
        1e300,
        -1e300,
        std::numeric_limits<double>::max(),
        -std::numeric_limits<double>::max(),
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
    };
    int mismatches = 0;
    int compared = 0;
    auto check_one = [&](double v) {
        const Conv fl = oracle_convert(v, false, false, size_max);
        const Conv cl = oracle_convert(v, true, false, size_max);
        const Conv fs = oracle_convert(v, false, true, size_max);
        const Conv cs = oracle_convert(v, true, true, size_max);
        int64_t i = 0x1234567890abcdefLL;
        const int64_t i0 = i;
        const bool fok = checked_floor_to_int64(v, i);
        if (fok != fl.ok || (fok && i != fl.i) || (!fok && i != i0)) ++mismatches;
        i = i0;
        const bool cok = checked_ceil_to_int64(v, i);
        if (cok != cl.ok || (cok && i != cl.i) || (!cok && i != i0)) ++mismatches;
        std::size_t s = (std::size_t)0x1111222233334444ULL;
        const std::size_t s0 = s;
        const bool fso = checked_floor_to_size(v, s);
        if (fso != fs.ok || (fso && (uint64_t)s != fs.u) || (!fso && s != s0)) ++mismatches;
        s = s0;
        const bool cso = checked_ceil_to_size(v, s);
        if (cso != cs.ok || (cso && (uint64_t)s != cs.u) || (!cso && s != s0)) ++mismatches;
        compared += 4;
    };
    for (double v : samples) check_one(v);
    for (int e = -20; e <= 60; ++e) {
        double base = std::ldexp(1.0, e);
        check_one(base);
        check_one(-base);
        check_one(std::nextafter(base, 0.0));
        check_one(base + std::ldexp(1.0, e - 2));
        check_one(-(base + std::ldexp(1.0, e - 2)));
    }
    std::printf("convert_compared=%d convert_mismatches=%d\n", compared, mismatches);

    // Explicit boundary rows used in the report.
    auto show_i = [&](const char* name, double v, bool ceil) {
        int64_t i = 42;
        const bool okv = ceil ? checked_ceil_to_int64(v, i) : checked_floor_to_int64(v, i);
        const Conv o = oracle_convert(v, ceil, false, size_max);
        std::printf("%s ok=%d out=%lld preserved_on_fail=%d oracle_ok=%d oracle=%lld\n", name, okv ? 1 : 0,
                    (long long)i, (!okv && i == 42) ? 1 : 0, o.ok ? 1 : 0, (long long)o.i);
    };
    auto show_s = [&](const char* name, double v, bool ceil) {
        std::size_t s = 77;
        const bool okv = ceil ? checked_ceil_to_size(v, s) : checked_floor_to_size(v, s);
        const Conv o = oracle_convert(v, ceil, true, size_max);
        std::printf("%s ok=%d out=%llu preserved_on_fail=%d oracle_ok=%d oracle=%llu\n", name, okv ? 1 : 0,
                    (unsigned long long)s, (!okv && s == 77) ? 1 : 0, o.ok ? 1 : 0, (unsigned long long)o.u);
    };
    show_i("floor_m0", -0.0, false);
    show_i("ceil_m2_5", -2.5, true);
    show_i("floor_m2_5", -2.5, false);
    show_s("ceil_size_m0", -0.0, true);
    show_s("ceil_size_neg_sub", std::nextafter(0.0, -1.0), true);
    show_s("floor_size_neg_sub", std::nextafter(0.0, -1.0), false);
    show_s("ceil_size_pos_sub", std::numeric_limits<double>::denorm_min(), true);
    show_s("floor_size_pos_sub", std::numeric_limits<double>::denorm_min(), false);
    show_s("ceil_size_neg_half", -0.5, true);
    show_i("floor_safe", MAX_SAFE_INTEGRAL, false);
    show_i("floor_above_safe", std::nextafter(MAX_SAFE_INTEGRAL, 1e300), false);
    show_i("floor_neg_safe", -MAX_SAFE_INTEGRAL, false);
    show_i("floor_below_neg_safe", std::nextafter(-MAX_SAFE_INTEGRAL, -1e300), false);

    // Sticky flags. Failure paths and one inexact success.
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile bool zq = is_zero(std::numeric_limits<double>::quiet_NaN());
    print_flags("is_zero_qnan", flag_mask_after(zq));
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile double sn = std::numeric_limits<double>::signaling_NaN();
    volatile bool zs = is_zero(sn);
    print_flags("is_zero_snan", flag_mask_after(zs));
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile bool zi = is_zero(std::numeric_limits<double>::infinity());
    print_flags("is_zero_inf", flag_mask_after(zi));
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile bool zz = is_zero(0.0);
    print_flags("is_zero_zero", flag_mask_after(zz));
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile bool ne = nearly_equal(std::numeric_limits<double>::infinity(),
                                    std::numeric_limits<double>::infinity());
    print_flags("nearly_equal_inf_inf", flag_mask_after(ne));
    std::feclearexcept(FE_ALL_EXCEPT);
    int64_t sink_i = 5;
    volatile bool fr = checked_floor_to_int64(std::numeric_limits<double>::quiet_NaN(), sink_i);
    print_flags("floor_int_qnan", flag_mask_after(fr));
    std::printf("floor_int_qnan_out=%lld\n", (long long)sink_i);
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile bool fr25 = checked_floor_to_int64(2.5, sink_i);
    print_flags("floor_int_2_5", flag_mask_after(fr25));
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile bool fr2 = checked_floor_to_int64(2.0, sink_i);
    print_flags("floor_int_2", flag_mask_after(fr2));
    sink_i = 99;
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile double sn2 = std::numeric_limits<double>::signaling_NaN();
    volatile bool frs = checked_floor_to_int64(sn2, sink_i);
    print_flags("floor_int_snan", flag_mask_after(frs));
    std::printf("floor_int_snan_ok=%d out=%lld\n", frs ? 1 : 0, (long long)sink_i);
    std::printf("is_zero_snan_result=%d\n", zs ? 1 : 0);

    // nearly_equal / is_zero contract rows.
    const double past = std::nextafter(GEOMETRIC_EPS, 2.0);
    std::printf("nearly_equal_equal=%d\n", nearly_equal(1.0, 1.0) ? 1 : 0);
    std::printf("nearly_equal_boundary=%d\n", nearly_equal(0.0, GEOMETRIC_EPS) ? 1 : 0);
    std::printf("nearly_equal_past=%d\n", nearly_equal(0.0, past) ? 1 : 0);
    std::printf("nearly_equal_neg_zero=%d\n", nearly_equal(0.0, -0.0) ? 1 : 0);
    std::printf("nearly_equal_qnan=%d\n", nearly_equal(std::numeric_limits<double>::quiet_NaN(),
                                                      std::numeric_limits<double>::quiet_NaN())
                                             ? 1
                                             : 0);
    std::printf("nearly_equal_inf=%d\n", nearly_equal(std::numeric_limits<double>::infinity(),
                                                     std::numeric_limits<double>::infinity())
                                            ? 1
                                            : 0);
    std::printf("nearly_equal_inf_eps=%d\n",
                nearly_equal(1.0, 2.0, std::numeric_limits<double>::infinity()) ? 1 : 0);
    std::printf("nearly_equal_neg_eps=%d\n", nearly_equal(1.0, 1.0, -1.0) ? 1 : 0);
    std::printf("nearly_equal_neg_zero_eps=%d\n", nearly_equal(1.0, 1.0, -0.0) ? 1 : 0);
    std::printf("is_zero_eps=%d\n", is_zero(GEOMETRIC_EPS) ? 1 : 0);
    std::printf("is_zero_past=%d\n", is_zero(past) ? 1 : 0);
    std::printf("is_zero_neg_zero=%d\n", is_zero(-0.0) ? 1 : 0);
    std::printf("is_zero_neg_eps=%d\n", is_zero(0.0, -1.0) ? 1 : 0);
    std::printf("is_zero_denorm_exact=%d\n",
                is_zero(std::numeric_limits<double>::denorm_min(), 0.0) ? 1 : 0);
    const double sum = (MAX_COORDINATE + GEOMETRIC_EPS) - MAX_COORDINATE;
    std::printf("max_plus_eps_minus_max=%.17g nearly=%d\n", sum,
                nearly_equal(MAX_COORDINATE, MAX_COORDINATE + GEOMETRIC_EPS) ? 1 : 0);

    // normalized vs MIN_LEN_SQ at the 1 um vector.
    nscad::kernel::Point2D unit_edge{GEOMETRIC_EPS, 0.0};
    const double ls = unit_edge.length_sq();
    const double len = unit_edge.length();
    const nscad::kernel::Point2D nrm = unit_edge.normalized();
    std::printf("len_sq_vs_min_ulp=%d length_vs_eps_ulp=%d is_zero_len=%d lt_min=%d norm_x=%.17g norm_y=%.17g\n",
                ulp_distance(ls, MIN_LEN_SQ), ulp_distance(len, GEOMETRIC_EPS), is_zero(len) ? 1 : 0,
                ls < MIN_LEN_SQ ? 1 : 0, nrm.x, nrm.y);

    // Thin trapezoid whose area equals 0.75*GEOMETRIC_EPS and whose short edge is 2 um.
    const double s = 0.5;
    const double h = 2.0 * GEOMETRIC_EPS;
    const double pts_x[4] = {0.0, s, s, s * 0.5};
    const double pts_y[4] = {0.0, 0.0, h, h};
    double area_sum = 0.0;
    for (int i = 1; i + 1 < 4; ++i) {
        const double ux = pts_x[i] - pts_x[0];
        const double uy = pts_y[i] - pts_y[0];
        const double vx = pts_x[i + 1] - pts_x[0];
        const double vy = pts_y[i + 1] - pts_y[0];
        area_sum += ux * vy - uy * vx;
    }
    const double area = 0.5 * area_sum;
    const double avg_x = (pts_x[0] + pts_x[1] + pts_x[2] + pts_x[3]) / 4.0;
    const double avg_y = (pts_y[0] + pts_y[1] + pts_y[2] + pts_y[3]) / 4.0;
    const double true_x = (11.0 / 18.0) * s;
    const double true_y = (4.0 / 9.0) * h;
    std::printf("trap_area=%.17g area_is_zero=%d height_is_zero=%d height_m=%.17g\n", area,
                is_zero(area) ? 1 : 0, is_zero(h) ? 1 : 0, h);
    std::printf("trap_vertex_avg_x=%.17g true_cx=%.17g err_x=%.17g err_y=%.17g\n", avg_x, true_x,
                avg_x - true_x, avg_y - true_y);
    const double edge_sq = h * h;
    std::printf("trap_short_edge_sq_lt_min=%d short_edge_sq_gt_min=%d\n", edge_sq < MIN_LEN_SQ ? 1 : 0,
                edge_sq > MIN_LEN_SQ ? 1 : 0);

    // Determinant predicates at |det| == DET_EPS.
    nscad::kernel::Transform2D on_bound(DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0);
    const double det_on = on_bound.determinant();
    const int invertible = on_bound.is_invertible() ? 1 : 0;
    const int inverse_rejects = (std::fabs(det_on) < DET_EPS) ? 1 : 0;
    std::printf("det_on_bound=%.17g det_minus_eps_ulp=%d is_invertible=%d inverse_rejects=%d\n", det_on,
                ulp_distance(det_on, DET_EPS), invertible, inverse_rejects);
    nscad::kernel::Transform2D below(std::nextafter(DET_EPS, 0.0), 0.0, 0.0, 0.0, 1.0, 0.0);
    nscad::kernel::Transform2D above(std::nextafter(DET_EPS, 1.0), 0.0, 0.0, 0.0, 1.0, 0.0);
    std::printf("det_below_invertible=%d det_below_inverse_rejects=%d\n", below.is_invertible() ? 1 : 0,
                std::fabs(below.determinant()) < DET_EPS ? 1 : 0);
    std::printf("det_above_invertible=%d det_above_inverse_rejects=%d\n", above.is_invertible() ? 1 : 0,
                std::fabs(above.determinant()) < DET_EPS ? 1 : 0);

    // Mathematical zero identities whose computed difference may exceed DENOM_EPS.
    int ident_hits = 0;
    double ident_worst = 0;
    auto ident = [&](double a, double b) {
        const double d = std::fabs(a - b);
        if (d > ident_worst) ident_worst = d;
        if (d > DENOM_EPS) ++ident_hits;
    };
    const double A = MAX_COORDINATE;
    const double B = 3.0;
    ident((A + B) * (A - B), A * A - B * B);
    ident(A * A, (A * 0.5) * (A * 2.0));
    ident((A + 1.0) * (A - 1.0), A * A - 1.0);
    ident(std::nextafter(A, 0.0) * A, A * std::nextafter(A, 0.0));
    std::printf("ident_hits_above_denom_eps=%d ident_worst_abs=%.17g denom_eps=%.17g ulp_over_denom=%.17g\n",
                ident_hits, ident_worst, DENOM_EPS, ulp_max / DENOM_EPS);

    // Stream size.
    std::size_t out = 12345;
    const bool neg = checked_stream_size(-1, MAX_DOCUMENT_BYTES, out);
    std::printf("stream_neg_ok=%d stream_neg_out=%zu\n", neg ? 1 : 0, out);
    out = 12345;
    const bool z = checked_stream_size(0, 0, out);
    std::printf("stream_zero_max0_ok=%d out=%zu\n", z ? 1 : 0, out);
    out = 12345;
    const bool at = checked_stream_size((long long)MAX_DOCUMENT_BYTES, MAX_DOCUMENT_BYTES, out);
    std::printf("stream_at_cap_ok=%d out=%zu\n", at ? 1 : 0, out);
    out = 12345;
    const bool over = checked_stream_size((long long)MAX_DOCUMENT_BYTES + 1, MAX_DOCUMENT_BYTES, out);
    std::printf("stream_over_cap_ok=%d out=%zu\n", over ? 1 : 0, out);
    out = 12345;
    const bool llmin = checked_stream_size(LLONG_MIN, UINT64_MAX, out);
    std::printf("stream_llong_min_ok=%d out=%zu\n", llmin ? 1 : 0, out);
    const int size_guard_dead =
        ((unsigned long long)LLONG_MAX < (unsigned long long)SIZE_MAX) ? 1 : 0;
    std::printf("stream_size_guard_dead_on_this_host=%d\n", size_guard_dead);

    const int dos_ok =
        (MAX_UNDO_BYTES == (std::size_t)256 * 1024u * 1024u &&
         MAX_DOCUMENT_BYTES == 256ull * 1024ull * 1024ull &&
         MAX_JSON_VALUES == (std::size_t)4 * 1024u * 1024u &&
         MAX_JSON_DEPTH == 128 && MAX_ENTITY_ID == ((1ull << 53) - 1) &&
         MAX_SAFE_INTEGRAL == (double)(1ull << 53) &&
         MAX_HATCH_SCANLINES_PER_PATTERN_LINE == 10000 && MAX_HATCH_SEGMENTS == 1000000 &&
         MAX_HATCH_EDGE_TESTS == 100000000 && MAX_SEMANTIC_BYTES == 8192)
            ? 1
            : 0;
    std::printf("dos_integers_exact=%d undo_bytes=%zu document_bytes=%llu json_values=%zu entity_id=%llu\n",
                dos_ok, MAX_UNDO_BYTES, (unsigned long long)MAX_DOCUMENT_BYTES, MAX_JSON_VALUES,
                (unsigned long long)MAX_ENTITY_ID);
    const int k_diff_fits = ((1ull << 54) < (uint64_t)INT64_MAX) ? 1 : 0;
    std::printf("scanline_index_span_fits_int64=%d\n", k_diff_fits);
    return mismatches == 0 ? 0 : 2;
}
