// Independent audit driver for nscad::kernel::policy.
// Oracles do not call std::floor / std::ceil. Libm is printed only as a cross-check.
#include "kernel.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>

namespace pol = nscad::kernel::policy;
using nscad::kernel::KernelError;
using nscad::kernel::Transform2D;

static int g_fails = 0;

static void fail(const char* msg) {
    std::printf("FAIL %s\n", msg);
    ++g_fails;
}

static uint64_t bits_of(double v) {
    uint64_t b = 0;
    std::memcpy(&b, &v, sizeof(b));
    return b;
}

static double from_bits(uint64_t b) {
    double v = 0;
    std::memcpy(&v, &b, sizeof(v));
    return v;
}

static void print_hex(const char* name, double v) {
    std::printf("HEX %s %.21g bits=%016llx\n", name, v,
                static_cast<unsigned long long>(bits_of(v)));
}

// Floor of a finite double, by IEEE-754 binary64 fields. Returns false when
// the mathematical floor is outside int64.
static bool oracle_floor(double v, int64_t& out) {
    const uint64_t b = bits_of(v);
    const int sign = static_cast<int>(b >> 63);
    const int exp = static_cast<int>((b >> 52) & 0x7FF);
    const uint64_t frac = b & 0x000FFFFFFFFFFFFFULL;
    if (exp == 0x7FF) return false;
    if (exp == 0) {
        if (sign && frac != 0) out = -1;
        else out = 0;
        return true;
    }
    const int e = exp - 1023;
    const uint64_t significand = (uint64_t{1} << 52) | frac;
    if (e >= 63) {
        if (sign && e == 63 && frac == 0) {
            out = std::numeric_limits<int64_t>::min();
            return true;
        }
        return false;
    }
    if (e >= 52) {
        const uint64_t ip = significand << static_cast<unsigned>(e - 52);
        if (!sign) {
            out = static_cast<int64_t>(ip);
        } else if (ip == (uint64_t{1} << 63)) {
            out = std::numeric_limits<int64_t>::min();
        } else {
            out = -static_cast<int64_t>(ip);
        }
        return true;
    }
    if (e >= 0) {
        const unsigned shift = static_cast<unsigned>(52 - e);
        uint64_t ip = significand >> shift;
        const uint64_t lost = significand & ((uint64_t{1} << shift) - 1);
        if (sign && lost != 0) ++ip;
        if (!sign) out = static_cast<int64_t>(ip);
        else out = -static_cast<int64_t>(ip);
        return true;
    }
    if (!sign) out = 0;
    else out = -1;
    return true;
}

static bool oracle_integral(double v) {
    int64_t f = 0;
    if (!oracle_floor(v, f)) return false;
    int64_t fm = 0;
    if (!oracle_floor(-v, fm)) return false;
    return f == -fm || (f == 0 && fm == 0);
}

// ceil(v) = floor(v)+1 when v is not an integer. Both results are inside
// int64 for every finite v whose magnitude is at most 2^53.
static bool oracle_ceil(double v, int64_t& out) {
    int64_t f = 0;
    if (!oracle_floor(v, f)) return false;
    if (oracle_integral(v)) {
        out = f;
        return true;
    }
    if (f == std::numeric_limits<int64_t>::max()) return false;
    out = f + 1;
    return true;
}

static const int64_t kSentinel64 = static_cast<int64_t>(0x123456789ABCDEFLL);
static const std::size_t kSentinelSz = static_cast<std::size_t>(0xABCDE042u);

static void check_floor64(double v, const char* tag) {
    int64_t expect = 0;
    const bool fit = std::isfinite(v) && oracle_floor(v, expect);
    const bool in_range = fit && expect >= -static_cast<int64_t>(pol::MAX_SAFE_INTEGRAL) &&
                          expect <= static_cast<int64_t>(pol::MAX_SAFE_INTEGRAL);
    int64_t out = kSentinel64;
    const bool ok = pol::checked_floor_to_int64(v, out);
    if (ok != in_range) {
        std::printf("FAIL floor64 %s ok=%d expect_accept=%d v=%.21g\n", tag, (int)ok, (int)in_range, v);
        ++g_fails;
        return;
    }
    if (ok && out != expect) {
        std::printf("FAIL floor64 %s out=%lld expect=%lld v=%.21g\n", tag,
                    static_cast<long long>(out), static_cast<long long>(expect), v);
        ++g_fails;
        return;
    }
    if (!ok && out != kSentinel64) {
        std::printf("FAIL floor64 %s clobbered sentinel\n", tag);
        ++g_fails;
    }
}

static void check_ceil64(double v, const char* tag) {
    int64_t expect = 0;
    const bool fit = std::isfinite(v) && oracle_ceil(v, expect);
    const bool in_range = fit && expect >= -static_cast<int64_t>(pol::MAX_SAFE_INTEGRAL) &&
                          expect <= static_cast<int64_t>(pol::MAX_SAFE_INTEGRAL);
    int64_t out = kSentinel64;
    const bool ok = pol::checked_ceil_to_int64(v, out);
    if (ok != in_range) {
        std::printf("FAIL ceil64 %s ok=%d expect_accept=%d v=%.21g\n", tag, (int)ok, (int)in_range, v);
        ++g_fails;
        return;
    }
    if (ok && out != expect) {
        std::printf("FAIL ceil64 %s out=%lld expect=%lld v=%.21g\n", tag,
                    static_cast<long long>(out), static_cast<long long>(expect), v);
        ++g_fails;
        return;
    }
    if (!ok && out != kSentinel64) {
        std::printf("FAIL ceil64 %s clobbered sentinel\n", tag);
        ++g_fails;
    }
}

static void check_floor_size(double v, const char* tag) {
    int64_t fl = 0;
    const bool fit = std::isfinite(v) && oracle_floor(v, fl);
    const double bound = pol::MAX_SIZE_FROM_DOUBLE;
    const bool in_range = fit && v >= 0.0 && fl >= 0 &&
                          static_cast<double>(fl) <= bound;
    std::size_t out = kSentinelSz;
    const bool ok = pol::checked_floor_to_size(v, out);
    if (ok != in_range) {
        std::printf("FAIL floorsz %s ok=%d expect_accept=%d v=%.21g\n", tag, (int)ok, (int)in_range, v);
        ++g_fails;
        return;
    }
    if (ok && out != static_cast<std::size_t>(fl)) {
        std::printf("FAIL floorsz %s out=%llu expect=%lld\n", tag,
                    static_cast<unsigned long long>(out), static_cast<long long>(fl));
        ++g_fails;
        return;
    }
    if (!ok && out != kSentinelSz) {
        std::printf("FAIL floorsz %s clobbered\n", tag);
        ++g_fails;
    }
}

static void check_ceil_size(double v, const char* tag) {
    int64_t cl = 0;
    const bool fit = std::isfinite(v) && oracle_ceil(v, cl);
    const double bound = pol::MAX_SIZE_FROM_DOUBLE;
    // The implementation rejects every v < 0 before rounding, including
    // values in (-1, 0) whose mathematical ceiling is 0.
    const bool in_range = fit && v >= 0.0 && cl >= 0 &&
                          static_cast<double>(cl) <= bound;
    std::size_t out = kSentinelSz;
    const bool ok = pol::checked_ceil_to_size(v, out);
    if (ok != in_range) {
        std::printf("FAIL ceilsz %s ok=%d expect_accept=%d v=%.21g\n", tag, (int)ok, (int)in_range, v);
        ++g_fails;
        return;
    }
    if (ok && out != static_cast<std::size_t>(cl)) {
        std::printf("FAIL ceilsz %s out=%llu expect=%lld\n", tag,
                    static_cast<unsigned long long>(out), static_cast<long long>(cl));
        ++g_fails;
        return;
    }
    if (!ok && out != kSentinelSz) {
        std::printf("FAIL ceilsz %s clobbered\n", tag);
        ++g_fails;
    }
}

static void check_all(double v, const char* tag) {
    check_floor64(v, tag);
    check_ceil64(v, tag);
    check_floor_size(v, tag);
    check_ceil_size(v, tag);
}

// floor(sqrt(2^121)) = floor(2^60 * sqrt(2)), Newton in integer arithmetic.
static __int128 isqrt_2_pow_121() {
    const __int128 target = (__int128)1 << 121;
    __int128 x = (__int128)1 << 61;
    for (int i = 0; i < 12; ++i) {
        x = (x + target / x) >> 1;
    }
    while (x * x > target) --x;
    while ((x + 1) * (x + 1) <= target) ++x;
    return x;
}

// atan(1/n) * 10^scale_digits, truncated series. Absolute error is a few
// units in the last place of the scaled integer (see the report).
static __int128 pow10_i(int n) {
    __int128 s = 1;
    for (int i = 0; i < n; ++i) s *= 10;
    return s;
}

static __int128 atan_recip_scaled(int n, __int128 scale) {
    __int128 sum = 0;
    __int128 npow = n;
    int sign = 1;
    const __int128 limit = ((__int128)1) << 120;
    for (int k = 1; k < 500; k += 2) {
        __int128 t = scale / npow;
        if (t == 0) break;
        t /= k;
        if (t == 0) break;
        if (sign > 0) sum += t;
        else sum -= t;
        sign = -sign;
        const __int128 step = (__int128)n * n;
        if (npow > limit / step) break;
        npow *= step;
    }
    return sum;
}

static std::string fixed6(double v) {
    char buf[64];
    const auto res = std::to_chars(buf, buf + sizeof(buf), v, std::chars_format::fixed, 6);
    if (res.ec != std::errc{}) return std::string("to_chars_fail");
    return std::string(buf, res.ptr);
}

namespace nscad::kernel::math {
void sincos(double, double& s, double& c) {
    s = 0.0;
    c = 1.0;
    std::fprintf(stderr, "UNEXPECTED sincos call\n");
}
}  // namespace nscad::kernel::math

int main() {
    std::printf("PLATFORM size_t=%zu long_long=%zu long_double=%zu streamoff=%zu ldouble_digits=%d\n",
                sizeof(std::size_t), sizeof(long long), sizeof(long double), sizeof(std::streamoff),
                std::numeric_limits<long double>::digits);
    std::printf("PLATFORM DBL_MIN=%.21g DBL_TRUE_MIN=%.21g DBL_MAX=%.21g eps=%.21g\n",
                std::numeric_limits<double>::min(), std::numeric_limits<double>::denorm_min(),
                std::numeric_limits<double>::max(), std::numeric_limits<double>::epsilon());

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double snan = from_bits(0x7FF0000000000001ULL);
    const double inf = std::numeric_limits<double>::infinity();
    const double nzero = from_bits(0x8000000000000000ULL);
    const double pzero = 0.0;

    check_all(nan, "qnan");
    check_all(snan, "snan");
    check_all(inf, "+inf");
    check_all(-inf, "-inf");
    check_all(pzero, "+0");
    check_all(nzero, "-0");
    check_all(std::numeric_limits<double>::min(), "dbl_min");
    check_all(std::numeric_limits<double>::denorm_min(), "true_min");
    check_all(-std::numeric_limits<double>::denorm_min(), "-true_min");
    check_all(std::numeric_limits<double>::max(), "dbl_max");
    check_all(-std::numeric_limits<double>::max(), "-dbl_max");
    check_all(1e300, "1e300");
    check_all(-1e300, "-1e300");
    check_all(1e-320, "1e-320");
    check_all(-1e-320, "-1e-320");
    check_all(pol::MAX_SAFE_INTEGRAL, "2^53");
    check_all(-pol::MAX_SAFE_INTEGRAL, "-2^53");
    check_all(std::nextafter(pol::MAX_SAFE_INTEGRAL, inf), "next_above_2^53");
    check_all(std::nextafter(pol::MAX_SAFE_INTEGRAL, 0.0), "next_below_2^53");
    check_all(std::nextafter(-pol::MAX_SAFE_INTEGRAL, -inf), "next_below_-2^53");
    check_all(std::nextafter(-pol::MAX_SAFE_INTEGRAL, 0.0), "next_above_-2^53");
    check_all(std::ldexp(1.0, 54), "2^54");
    check_all(-std::ldexp(1.0, 54), "-2^54");
    check_all(std::ldexp(1.0, 63), "2^63");
    check_all(-std::ldexp(1.0, 63), "-2^63");
    check_all(pol::MAX_COORDINATE, "max_coord");
    check_all(-0.5, "-0.5");
    check_all(0.5, "0.5");
    check_all(-1.0, "-1");
    check_all(1.0, "1");
    check_all(-1.0 + std::numeric_limits<double>::epsilon(), "just_above_-1");
    check_all(std::nextafter(0.0, -1.0), "neg_next_after_0");
    check_all(4294967295.0, "2^32-1");
    check_all(4294967296.0, "2^32");
    check_all(5e9, "5e9");

    int samples = 0;
    for (int e = -20; e <= 60; ++e) {
        const double base = std::ldexp(1.0, e);
        for (int k = 0; k < 16; ++k) {
            const double v = std::ldexp(static_cast<double>(k) + 0.5, e - 4);
            check_all(v, "grid");
            check_all(-v, "grid");
            check_all(base, "pow2");
            check_all(std::nextafter(base, inf), "pow2up");
            check_all(std::nextafter(base, 0.0), "pow2down");
            samples += 5;
        }
    }
    std::printf("ORACLE samples_groups=%d fails_so_far=%d\n", samples, g_fails);

    // Mathematical ceil on (-1, 0) is 0, but the size helper rejects it.
    {
        int64_t cl = 0;
        const bool got = oracle_ceil(-0.5, cl);
        std::size_t out = kSentinelSz;
        const bool ok = pol::checked_ceil_to_size(-0.5, out);
        std::printf("CEIL_SIZE_NEG v=-0.5 math_ceil=%lld oracle_ok=%d fn_ok=%d sentinel_kept=%d\n",
                    static_cast<long long>(cl), (int)got, (int)ok, (int)(out == kSentinelSz));
        int64_t iout = kSentinel64;
        const bool iok = pol::checked_ceil_to_int64(-0.5, iout);
        std::printf("CEIL_INT64_NEG v=-0.5 fn_ok=%d out=%lld\n", (int)iok, static_cast<long long>(iout));
        int64_t fout = 0;
        pol::checked_floor_to_int64(-0.5, fout);
        std::printf("FLOOR_INT64_NEG v=-0.5 out=%lld\n", static_cast<long long>(fout));
    }

    // Libm cross-check inside the safe range. A mismatch here means the
    // bit oracle and libm disagree; the policy result was already compared
    // to the oracle.
    int libm_mismatch = 0;
    for (int n = -1000; n <= 1000; ++n) {
        const double v = static_cast<double>(n) + 0.25;
        int64_t o = 0;
        oracle_floor(v, o);
        const double lf = std::floor(v);
        if (lf != static_cast<double>(o)) ++libm_mismatch;
        int64_t c = 0;
        oracle_ceil(v, c);
        const double lc = std::ceil(v);
        if (lc != static_cast<double>(c)) ++libm_mismatch;
    }
    std::printf("LIBM_CROSSCHECK mismatches=%d over 2001 half-quarters\n", libm_mismatch);

    // Stream size.
    {
        std::size_t out = kSentinelSz;
        const bool a = pol::checked_stream_size(std::numeric_limits<long long>::min(), pol::MAX_DOCUMENT_BYTES, out);
        std::printf("STREAM LLONG_MIN ok=%d sentinel_kept=%d\n", (int)a, (int)(out == kSentinelSz));
        out = kSentinelSz;
        const bool b = pol::checked_stream_size(-1, 0, out);
        std::printf("STREAM neg1 max0 ok=%d sentinel_kept=%d\n", (int)b, (int)(out == kSentinelSz));
        out = kSentinelSz;
        const bool c = pol::checked_stream_size(0, 0, out);
        std::printf("STREAM zero_at_zero_max ok=%d out=%llu\n", (int)c, static_cast<unsigned long long>(out));
        out = kSentinelSz;
        const bool d = pol::checked_stream_size(1, 0, out);
        std::printf("STREAM one_above_zero_max ok=%d sentinel_kept=%d\n", (int)d, (int)(out == kSentinelSz));
        out = kSentinelSz;
        const auto doc = pol::MAX_DOCUMENT_BYTES;
        const bool e = pol::checked_stream_size(static_cast<long long>(doc), doc, out);
        std::printf("STREAM at_doc_limit ok=%d out=%llu\n", (int)e, static_cast<unsigned long long>(out));
        out = kSentinelSz;
        const bool f = pol::checked_stream_size(static_cast<long long>(doc) + 1, doc, out);
        std::printf("STREAM one_past_doc ok=%d sentinel_kept=%d\n", (int)f, (int)(out == kSentinelSz));
        out = kSentinelSz;
        const bool g = pol::checked_stream_size(std::numeric_limits<long long>::max(),
                                                std::numeric_limits<std::uint64_t>::max(), out);
        std::printf("STREAM LLONG_MAX unlimited ok=%d out=%llu expect=%lld\n", (int)g,
                    static_cast<unsigned long long>(out),
                    static_cast<long long>(std::numeric_limits<long long>::max()));
    }

    // nearly_equal / is_zero edges.
    {
        const double eps = pol::GEOMETRIC_EPS;
        std::printf("PRED is_zero(0)=%d is_zero(-0)=%d is_zero(eps)=%d is_zero(next)=%d\n",
                    (int)pol::is_zero(0.0), (int)pol::is_zero(nzero), (int)pol::is_zero(eps),
                    (int)pol::is_zero(std::nextafter(eps, 1.0)));
        std::printf("PRED is_zero(nan)=%d is_zero(inf)=%d is_zero(-inf)=%d is_zero(0, -1)=%d\n",
                    (int)pol::is_zero(nan), (int)pol::is_zero(inf), (int)pol::is_zero(-inf),
                    (int)pol::is_zero(0.0, -1.0));
        std::printf("PRED nearly(1,1)=%d nearly(nan,nan)=%d nearly(inf,inf)=%d nearly(-inf,-inf)=%d nearly(inf,-inf)=%d\n",
                    (int)pol::nearly_equal(1.0, 1.0), (int)pol::nearly_equal(nan, nan),
                    (int)pol::nearly_equal(inf, inf), (int)pol::nearly_equal(-inf, -inf),
                    (int)pol::nearly_equal(inf, -inf));
        std::printf("PRED nearly(1,1,0)=%d nearly(1,1,-1)=%d nearly(1,1,nan)=%d nearly(0,inf,inf)=%d nearly(max,-max)=%d\n",
                    (int)pol::nearly_equal(1.0, 1.0, 0.0), (int)pol::nearly_equal(1.0, 1.0, -1.0),
                    (int)pol::nearly_equal(1.0, 1.0, nan), (int)pol::nearly_equal(0.0, inf, inf),
                    (int)pol::nearly_equal(std::numeric_limits<double>::max(),
                                           -std::numeric_limits<double>::max()));
        int ulps = 0;
        double x = pol::MAX_COORDINATE;
        while (pol::nearly_equal(pol::MAX_COORDINATE, x) && ulps < 100000) {
            x = std::nextafter(x, inf);
            ++ulps;
        }
        const double ulp = std::nextafter(pol::MAX_COORDINATE, inf) - pol::MAX_COORDINATE;
        std::printf("ULP_AT_MAX ulp=%.21g ldexp_m26=%.21g bit_eq=%d\n", ulp, std::ldexp(1.0, -26),
                    (int)(bits_of(ulp) == bits_of(std::ldexp(1.0, -26))));
        std::printf("NEARLY_SPAN_AT_MAX ulps_until_not_equal=%d last_accepted_gap=%.21g eps=%.21g ratio_eps_over_ulp=%.21g\n",
                    ulps - 1, (x == pol::MAX_COORDINATE) ? 0.0 : (std::nextafter(x, 0.0) - pol::MAX_COORDINATE),
                    eps, eps / ulp);
        std::printf("MAX_EXACT_INTEGER bit_eq_1e8=%d value=%.21g\n",
                    (int)(pol::MAX_COORDINATE == 100000000.0), pol::MAX_COORDINATE);
    }

    // Constants versus independent references.
    print_hex("MAX_COORDINATE", pol::MAX_COORDINATE);
    print_hex("GEOMETRIC_EPS", pol::GEOMETRIC_EPS);
    print_hex("ANGLE_EPS", pol::ANGLE_EPS);
    print_hex("ANGLE_ABS", pol::ANGLE_ABS);
    print_hex("literal_1e-14", 1e-14);
    print_hex("INV_SQRT_2", pol::INV_SQRT_2);
    print_hex("MIN_LEN_SQ", pol::MIN_LEN_SQ);
    print_hex("GEOMETRIC_EPS_SQ", pol::GEOMETRIC_EPS * pol::GEOMETRIC_EPS);
    print_hex("DET_EPS", pol::DET_EPS);
    print_hex("AREA_EPS", pol::AREA_EPS);
    print_hex("DENOM_EPS", pol::DENOM_EPS);
    print_hex("NORMALIZATION_EPS", pol::NORMALIZATION_EPS);
    print_hex("UNDERFLOW_EPS", pol::UNDERFLOW_EPS);
    print_hex("MIN_ARC_STEP", pol::MIN_ARC_STEP_RAD);
    print_hex("CHORD_ERR", pol::TESSELLATION_CHORD_ERROR);
    print_hex("TEXT_WIDTH", pol::TEXT_WIDTH_FACTOR);
    print_hex("CHAIN_MERGE", pol::DIM_CHAIN_MERGE_DIST);
    print_hex("MAX_SAFE", pol::MAX_SAFE_INTEGRAL);
    print_hex("pow53", std::ldexp(1.0, 53));

    std::printf("ALIAS EPSILON_eq_ANGLE_EPS=%d GEOM_TOL_eq=%d MAX_COORD_alias=%d\n",
                (int)(bits_of(nscad::kernel::EPSILON) == bits_of(pol::ANGLE_EPS)),
                (int)(bits_of(nscad::kernel::GEOMETRIC_TOLERANCE) == bits_of(pol::GEOMETRIC_EPS)),
                (int)(bits_of(nscad::kernel::MAX_COORDINATE) == bits_of(pol::MAX_COORDINATE)));
    std::printf("ANGLE_ABS_eq_quot=%d ANGLE_ABS_eq_1e-14=%d\n",
                (int)(bits_of(pol::ANGLE_ABS) == bits_of(pol::GEOMETRIC_EPS / pol::MAX_COORDINATE)),
                (int)(bits_of(pol::ANGLE_ABS) == bits_of(1e-14)));
    std::printf("MAX_SAFE_eq_ldexp53=%d as_int=%llu\n",
                (int)(bits_of(pol::MAX_SAFE_INTEGRAL) == bits_of(std::ldexp(1.0, 53))),
                static_cast<unsigned long long>(static_cast<std::uint64_t>(pol::MAX_SAFE_INTEGRAL)));
    std::printf("MAX_ENTITY_ID=%llu expect=%llu eq=%d id_plus_1_eq_safe=%d\n",
                static_cast<unsigned long long>(pol::MAX_ENTITY_ID),
                static_cast<unsigned long long>((std::uint64_t{1} << 53) - 1),
                (int)(pol::MAX_ENTITY_ID == ((std::uint64_t{1} << 53) - 1)),
                (int)(pol::MAX_ENTITY_ID + 1 == static_cast<std::uint64_t>(pol::MAX_SAFE_INTEGRAL)));
    std::printf("MAX_SIZE_FROM_DOUBLE=%.21g eq_safe=%d\n", pol::MAX_SIZE_FROM_DOUBLE,
                (int)(bits_of(pol::MAX_SIZE_FROM_DOUBLE) == bits_of(pol::MAX_SAFE_INTEGRAL)));
    std::printf("DOS undo=%llu doc=%llu json_values=%llu entities=%llu constraints_eq=%llu\n",
                static_cast<unsigned long long>(pol::MAX_UNDO_BYTES),
                static_cast<unsigned long long>(pol::MAX_DOCUMENT_BYTES),
                static_cast<unsigned long long>(pol::MAX_JSON_VALUES),
                static_cast<unsigned long long>(pol::MAX_ENTITIES),
                static_cast<unsigned long long>(pol::MAX_CONSTRAINTS));
    std::printf("DOS expect_undo=%llu expect_json=%llu undo_eq=%d doc_eq=%d json_eq=%d constraints_eq_entities=%d\n",
                256ull * 1024ull * 1024ull, 4ull * 1024ull * 1024ull,
                (int)(pol::MAX_UNDO_BYTES == 256ull * 1024ull * 1024ull),
                (int)(pol::MAX_DOCUMENT_BYTES == 256ull * 1024ull * 1024ull),
                (int)(pol::MAX_JSON_VALUES == 4ull * 1024ull * 1024ull),
                (int)(pol::MAX_CONSTRAINTS == pol::MAX_ENTITIES));
    const unsigned long long pairs = (4096ull * 4095ull) / 2ull;
    const unsigned long long one_line_tests = 10000ull * 4096ull;
    std::printf("DOS simple_pairs=%llu one_pattern_edge_tests=%llu edge_cap=%llu three_patterns=%llu\n",
                pairs, one_line_tests,
                static_cast<unsigned long long>(pol::MAX_HATCH_EDGE_TESTS),
                3ull * one_line_tests);
    // Largest n with C(n,2) <= 1e6.
    unsigned long long ncap = 1;
    while ((ncap + 1) * ncap / 2 <= pol::MAX_SNAP_PAIR_TESTS) ++ncap;
    std::printf("DOS snap_cap=%llu largest_n=%llu C=%llu\n",
                static_cast<unsigned long long>(pol::MAX_SNAP_PAIR_TESTS), ncap,
                ncap * (ncap - 1) / 2);

    // 1/sqrt(2) versus integer Newton.
    {
        const __int128 x = isqrt_2_pow_121();
        const uint64_t b = bits_of(pol::INV_SQRT_2);
        const int exp = static_cast<int>((b >> 52) & 0x7FF);
        const int e = exp - 1023;
        const uint64_t mant = (uint64_t{1} << 52) | (b & 0x000FFFFFFFFFFFFFULL);
        // Stored value = mant * 2^(e-52). Compare against x / 2^61,
        // and x/2^61 = floor(sqrt(2)*2^60) / 2^61, which is within 2^-61 below sqrt(2)/2.
        const int shift = e - 52 + 61;
        __int128 scaled = mant;
        if (shift >= 0) scaled <<= shift;
        else scaled >>= -shift;
        const __int128 diff = scaled - x;  // units of 2^-61
        const double ulp_units = 256.0;    // 2^-53 / 2^-61 = 256, ulp in [0.5, 1)
        std::printf("INV_SQRT exponent=%d diff_units_of_2^-61=%lld half_ulp_units=128 correctly_rounded_candidate=%d\n",
                    e, static_cast<long long>(diff), (int)(diff > -128 && diff < 128));
        const double sq_err = pol::INV_SQRT_2 * pol::INV_SQRT_2 - 0.5;
        std::printf("INV_SQRT square_minus_half=%.21g abs=%.21g ulps_of_0.5=%.21g\n",
                    sq_err, std::fabs(sq_err),
                    std::fabs(sq_err) / std::ldexp(1.0, -53));
        (void)ulp_units;
        // Tick length factor: sqrt(2) * INV_SQRT_2 should be 1.
        // Use the integer reference: true factor is 1, stored factor error is diff * 2^-61 * sqrt(2),
        // reported via the square residual above.
    }

    // Machin pi and the ANGLE_EPS degree comment.
    {
        const __int128 scale = pow10_i(30);
        const __int128 pi_scaled = 16 * atan_recip_scaled(5, scale) - 4 * atan_recip_scaled(239, scale);
        // Print pi as integer digits of scale 10^30.
        std::printf("MACHIN_PI_SCALED_1e30 %s\n",
                    std::to_string(static_cast<long double>(0)).c_str());
        // __int128 printing
        __int128 t = pi_scaled;
        char buf[80];
        int n = 0;
        if (t == 0) buf[n++] = '0';
        char rev[80];
        int r = 0;
        while (t > 0 && r < 78) {
            rev[r++] = static_cast<char>('0' + static_cast<int>(t % 10));
            t /= 10;
        }
        for (int i = r - 1; i >= 0; --i) buf[n++] = rev[i];
        buf[n] = 0;
        std::printf("MACHIN_PI_DIGITS %s\n", buf);
        // degree value of real 1e-9 rad, scaled by 1e30: 180 * 10^21 / pi_scaled
        const __int128 deg_scaled = (180 * pow10_i(21)) / pi_scaled;
        t = deg_scaled;
        r = 0;
        while (t > 0 && r < 78) {
            rev[r++] = static_cast<char>('0' + static_cast<int>(t % 10));
            t /= 10;
        }
        n = 0;
        for (int i = r - 1; i >= 0; --i) buf[n++] = rev[i];
        buf[n] = 0;
        std::printf("ANGLE_1e-9_DEG_SCALED_1e30 %s\n", buf);
        const double comment = 0.000057;
        const double stored_deg = pol::ANGLE_EPS * (180.0 / std::acos(-1.0));
        std::printf("ANGLE_EPS_DEG_DOUBLE %.21g comment=%.21g ratio_comment_over_true_double=%.21g\n",
                    stored_deg, comment, comment / stored_deg);
        const double comment_rad = comment * (std::acos(-1.0) / 180.0);
        std::printf("COMMENT_0.000057deg_IN_RAD %.21g ratio_to_ANGLE_EPS=%.21g\n",
                    comment_rad, comment_rad / pol::ANGLE_EPS);
    }

    // Length-floor disagreement.
    {
        const double g = pol::GEOMETRIC_EPS;
        const double g2 = g * g;
        std::printf("LEN_FLOOR g2=%.21g MIN_LEN_SQ=%.21g g2_minus_min=%.21g eq=%d\n",
                    g2, pol::MIN_LEN_SQ, g2 - pol::MIN_LEN_SQ, (int)(g2 == pol::MIN_LEN_SQ));
        std::printf("LEN_FLOOR is_zero(g)=%d collapsed_sq=%d\n",
                    (int)pol::is_zero(g), (int)(g2 < pol::MIN_LEN_SQ));
        const double below = std::nextafter(g, 0.0);
        const double b2 = below * below;
        std::printf("LEN_FLOOR next_below is_zero=%d sq=%.21g collapsed=%d\n",
                    (int)pol::is_zero(below), b2, (int)(b2 < pol::MIN_LEN_SQ));
        const double len_norm = std::sqrt(pol::NORMALIZATION_EPS);
        std::printf("NORM_EPS sqrt_approx=%.21g is_zero=%d len_sq_of_1e-8=%.21g norm_accepts_1e-8=%d geom_near_1e-8=%d\n",
                    len_norm, (int)pol::is_zero(len_norm), 1e-8 * 1e-8,
                    (int)!(1e-8 * 1e-8 < pol::NORMALIZATION_EPS),
                    (int)(std::fabs(1e-8) <= pol::GEOMETRIC_EPS));
        // A length just above the normalization floor.
        const double axis = std::nextafter(len_norm, 1.0);
        std::printf("NORM_AXIS axis=%.21g sq=%.21g below_norm=%d is_zero=%d within_geom=%d\n",
                    axis, axis * axis, (int)(axis * axis < pol::NORMALIZATION_EPS),
                    (int)pol::is_zero(axis), (int)(axis <= pol::GEOMETRIC_EPS));
        std::printf("UNDERFLOW ratio_to_DBL_MIN=%.21g catches_subnormal=%d\n",
                    pol::UNDERFLOW_EPS / std::numeric_limits<double>::min(),
                    (int)(std::numeric_limits<double>::denorm_min() < pol::UNDERFLOW_EPS &&
                          std::numeric_limits<double>::min() < pol::UNDERFLOW_EPS));
        std::printf("CROSSOVER parallel_length_m=%.21g\n",
                    pol::GEOMETRIC_EPS / pol::PARALLEL_REL_TOL);
        std::printf("DIM_MERGE over_geom=%.21g\n", pol::DIM_CHAIN_MERGE_DIST / pol::GEOMETRIC_EPS);
        std::printf("ARC_LENGTH_AT_ANGLE_EPS_R1=%.21g AT_MAX=%.21g radius_where_arc_eq_geom=%.21g\n",
                    1.0 * pol::ANGLE_EPS, pol::MAX_COORDINATE * pol::ANGLE_EPS,
                    pol::GEOMETRIC_EPS / pol::ANGLE_EPS);
    }

    // Parallel witness: 1 m segment, far endpoint moved by 0.5 um.
    {
        const double jog = 0.5e-6;
        const double det = 1.0 * jog;
        const double len2 = std::sqrt(1.0 + jog * jog);
        const double thresh = pol::PARALLEL_REL_TOL * 1.0 * len2;
        std::printf("PARALLEL jog=%.21g det=%.21g thresh=%.21g called_parallel=%d endpoints_within_geom=%d\n",
                    jog, det, thresh, (int)(std::fabs(det) <= thresh),
                    (int)(std::fabs(jog) <= pol::GEOMETRIC_EPS));
        const double lateral_at_max = pol::MAX_COORDINATE * pol::PARALLEL_REL_TOL;
        std::printf("PARALLEL lateral_at_max_coord_m=%.21g angle_rad=%.21g\n",
                    lateral_at_max, pol::PARALLEL_REL_TOL);
    }

    // Area ULP versus AREA_EPS.
    {
        int e_hit = -1;
        for (int e = 0; e < 60; ++e) {
            const double u = std::ldexp(1.0, e - 52);
            if (u > pol::AREA_EPS) {
                e_hit = e;
                break;
            }
        }
        std::printf("AREA_EPS first_binade_exp_whose_ulp_exceeds=%d side_m=%.21g ulp=%.21g\n",
                    e_hit, std::sqrt(std::ldexp(1.0, e_hit)), std::ldexp(1.0, e_hit - 52));
        const double full = (2.0 * pol::MAX_COORDINATE) * (2.0 * pol::MAX_COORDINATE);
        const double ulp_full = std::nextafter(full, inf) - full;
        std::printf("AREA full_envelope=%.21g ulp=%.21g AREA_EPS=%.21g ulps_of_eps=%.21g\n",
                    full, ulp_full, pol::AREA_EPS, pol::AREA_EPS / ulp_full);
    }

    // DET noise and the open-predicate split.
    {
        double worst = 0;
        double worst_s = 0, worst_q = 0, worst_k = 0;
        const double scales[] = {1.0, 10.0, 100.0, 1e3, 1e4, 1e6, 1e8};
        const double fracs[] = {0.0, 0.5, 1.0, 1.0 / 3.0, 0.7, std::sqrt(2.0)};
        const double ks[] = {0.1, 1.0 / 3.0, 0.5, std::sqrt(2.0), 1.0, std::nextafter(1.0, 2.0)};
        for (double s : scales) {
            for (double f : fracs) {
                for (double k : ks) {
                    const double p = s;
                    const double q = s * f;
                    const double a = p;
                    const double b = k * p;
                    const double c = q;
                    const double d = k * q;
                    const double det = a * d - b * c;
                    if (std::fabs(det) > worst) {
                        worst = std::fabs(det);
                        worst_s = s;
                        worst_q = f;
                        worst_k = k;
                    }
                }
            }
        }
        std::printf("DET_CANCEL worst_abs=%.21g over_DET_EPS=%.21g s=%.21g frac=%.21g k=%.21g\n",
                    worst, worst / pol::DET_EPS, worst_s, worst_q, worst_k);
        const double M = pol::MAX_COORDINATE;
        const double ulpM = std::nextafter(M, inf) - M;
        const double a = M, b = M, c = std::nextafter(M, 0.0), d = M;
        const double det1 = a * d - b * c;
        std::printf("DET_1ULP det=%.21g DET_EPS=%.21g ratio=%.21g entry_ulp=%.21g\n",
                    det1, pol::DET_EPS, std::fabs(det1) / pol::DET_EPS, ulpM);

        Transform2D on_threshold(pol::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0);
        bool ok = false;
        Transform2D inv = on_threshold.inverse(&ok);
        std::printf("DET_SPLIT exact det=%.21g is_invertible=%d validate=%d inverse_ok=%d inv00=%.21g\n",
                    on_threshold.determinant(), (int)on_threshold.is_invertible(),
                    (int)on_threshold.validate(), (int)ok, inv.determinant() == 0.0 ? 0.0 : inv.matrix3x3()[0]);
        // matrix3x3()[0] is m00 of the inverse.
        const auto m = inv.matrix3x3();
        std::printf("DET_SPLIT inv_m00=%.21g inv_m11=%.21g validate_is_singular=%d\n",
                    m[0], m[4], (int)(on_threshold.validate() == KernelError::SingularTransform));
        Transform2D below(std::nextafter(pol::DET_EPS, 0.0), 0.0, 0.0, 0.0, 1.0, 0.0);
        bool okb = true;
        below.inverse(&okb);
        Transform2D above(std::nextafter(pol::DET_EPS, 1.0), 0.0, 0.0, 0.0, 1.0, 0.0);
        bool oka = false;
        above.inverse(&oka);
        std::printf("DET_NEIGHBOR below_inv=%d below_is=%d above_inv=%d above_is=%d\n",
                    (int)okb, (int)below.is_invertible(), (int)oka, (int)above.is_invertible());
    }

    // Chord error forced by MIN_ARC_STEP_RAD.
    {
        const double half = pol::MIN_ARC_STEP_RAD * 0.5;
        const double x2 = half * half;
        double term = x2 / 2.0;
        double one_minus_cos = term;          // x^2/2
        term *= x2 / 12.0;                    // x^4/24
        one_minus_cos -= term;
        term *= x2 / 30.0;                    // x^6/720
        one_minus_cos += term;
        const double x8 = x2 * x2 * x2 * x2;
        const double remainder = x8 / 40320.0;
        const double libm = 1.0 - std::cos(half);
        std::printf("SAGITTA half_step=%.21g series=%.21g remainder_bound=%.21g libm=%.21g series_minus_libm=%.21g\n",
                    half, one_minus_cos, remainder, libm, one_minus_cos - libm);
        const double radii[] = {1.0, 10.0, 800.0, 1000.0, 1e4, 1e6, pol::MAX_COORDINATE};
        for (double R : radii) {
            const double forced = R * one_minus_cos;
            const double requested = pol::TESSELLATION_CHORD_ERROR;
            const double cos_half = 1.0 - requested / R;
            double needed = 0;
            if (cos_half > -1.0 && cos_half < 1.0) needed = 2.0 * std::acos(cos_half);
            std::printf("CHORD R=%.21g forced_err_m=%.21g requested=%.21g excess_m=%.21g needed_step=%.21g guard_binds=%d\n",
                        R, forced, requested, forced - requested, needed,
                        (int)(needed > 0.0 && needed < pol::MIN_ARC_STEP_RAD));
        }
        const double sweep_cap = 256.0 * pol::MIN_ARC_STEP_RAD;
        std::printf("STEP_CAP steps256_sweep_rad=%.21g pi=%.21g semicircle_steps_at_guard=%.21g\n",
                    sweep_cap, std::acos(-1.0), std::ceil(std::acos(-1.0) / pol::MIN_ARC_STEP_RAD));
    }

    // Six-decimal text versus the 1 um equality ball.
    {
        bool found = false;
        for (int i = 0; i < 20 && !found; ++i) {
            const double boundary = 1.0 + (static_cast<double>(i) + 0.5) * 1e-6;
            const double a = boundary - 0.4e-6;
            const double b = boundary + 0.4e-6;
            const double gap = b - a;
            if (!(gap <= pol::GEOMETRIC_EPS)) continue;
            const std::string sa = fixed6(a);
            const std::string sb = fixed6(b);
            if (sa != sb && pol::nearly_equal(a, b)) {
                std::printf("DIM_TEXT a=%.21g b=%.21g gap=%.21g text_a=%s text_b=%s nearly=%d\n",
                            a, b, gap, sa.c_str(), sb.c_str(), (int)pol::nearly_equal(a, b));
                found = true;
            }
        }
        if (!found) std::printf("DIM_TEXT no_witness\n");
        std::printf("DIM_PREC seventh_decimal_m=%.21g geom=%.21g seventh_over_geom=%.21g\n",
                    1e-7, pol::GEOMETRIC_EPS, 1e-7 / pol::GEOMETRIC_EPS);
    }

    // DENOM_EPS versus a 1 ulp gap at the envelope.
    {
        const double ulp = std::nextafter(pol::MAX_COORDINATE, inf) - pol::MAX_COORDINATE;
        std::printf("DENOM ulp_at_max=%.21g DENOM_EPS=%.21g ulp_over_denom=%.21g denom_over_macheps=%.21g\n",
                    ulp, pol::DENOM_EPS, ulp / pol::DENOM_EPS,
                    pol::DENOM_EPS / std::numeric_limits<double>::epsilon());
    }

    std::printf("FAILS %d\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
