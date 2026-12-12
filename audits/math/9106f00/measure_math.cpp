#include "nscad/math.hpp"
#include "math/TrigReduce.hpp"
#include "internal/angle_reduce.hpp"

#include <bit>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace nm = nscad::kernel::math;
namespace nd = nscad::kernel::detail;
namespace md = nscad::kernel::math::detail;
using nscad::kernel::MAX_COORDINATE;
using nscad::kernel::PI;
using nscad::kernel::TWO_PI;

static std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

static double from_bits(std::uint64_t u) {
    return std::bit_cast<double>(u);
}

static std::uint64_t ulp_distance(double a, double b) {
    std::int64_t ia = std::bit_cast<std::int64_t>(a);
    std::int64_t ib = std::bit_cast<std::int64_t>(b);
    if ((static_cast<std::uint64_t>(ia) & UINT64_C(0x7fffffffffffffff)) == 0 &&
        (static_cast<std::uint64_t>(ib) & UINT64_C(0x7fffffffffffffff)) == 0) {
        return 0;
    }
    if (ia < 0) {
        ia = std::numeric_limits<std::int64_t>::min() - ia;
    }
    if (ib < 0) {
        ib = std::numeric_limits<std::int64_t>::min() - ib;
    }
    const std::int64_t diff = ia - ib;
    return static_cast<std::uint64_t>(diff < 0 ? -diff : diff);
}

static void emit1(FILE* f, const char* tag, double x, double y) {
    if (f == nullptr) {
        return;
    }
    std::fprintf(f, "%s %016llx %016llx\n", tag,
                 static_cast<unsigned long long>(bits_of(x)),
                 static_cast<unsigned long long>(bits_of(y)));
}

static void emit2(FILE* f, const char* tag, double a, double b, double y) {
    if (f == nullptr) {
        return;
    }
    std::fprintf(f, "%s %016llx %016llx %016llx\n", tag,
                 static_cast<unsigned long long>(bits_of(a)),
                 static_cast<unsigned long long>(bits_of(b)),
                 static_cast<unsigned long long>(bits_of(y)));
}

static void emit_reduce(FILE* f, double x) {
    if (f == nullptr) {
        return;
    }
    double r_hi = 0.0;
    double r_lo = 0.0;
    const std::int64_t n = md::reduce_pio2(std::fabs(x), r_hi, r_lo);
    std::fprintf(f, "REDUCE %016llx %lld %016llx %016llx\n",
                 static_cast<unsigned long long>(bits_of(x)),
                 static_cast<long long>(n),
                 static_cast<unsigned long long>(bits_of(r_hi)),
                 static_cast<unsigned long long>(bits_of(r_lo)));
}

static bool both_finite(double a, double b) {
    return std::isfinite(a) && std::isfinite(b);
}

struct Worst {
    std::uint64_t ulp;
    double arg;
    int nonfinite;
    int samples;
};

static void consider(Worst& w, double arg, double got, double ref) {
    w.samples += 1;
    if (!both_finite(got, ref)) {
        const bool same_inf = (got == ref) && !std::isnan(got) && !std::isnan(ref);
        const bool both_nan = std::isnan(got) && std::isnan(ref);
        if (!same_inf && !both_nan) {
            w.nonfinite += 1;
        }
        return;
    }
    const std::uint64_t u = ulp_distance(got, ref);
    if (u > w.ulp) {
        w.ulp = u;
        w.arg = arg;
    }
}

static int exact90() {
    int value_fail = 0;
    int samples = 0;
    int sin_neg_zero = 0;
    int sin_pos_zero_on_negative = 0;
    double first_bad = 0.0;
    auto check = [&](double deg) {
        samples += 1;
        const double s = nm::sin_deg(deg);
        const double c = nm::cos_deg(deg);
        double ss = 0.0;
        double cc = 0.0;
        nm::sincos_deg(deg, ss, cc);
        if (bits_of(ss) != bits_of(s) || bits_of(cc) != bits_of(c)) {
            value_fail += 1;
            if (value_fail == 1) {
                first_bad = deg;
            }
        }
        const double qdeg = std::fabs(deg);
        const int q = static_cast<int>(qdeg / 90.0) & 3;
        double es = 0.0;
        double ec = 1.0;
        if (q == 1) {
            es = 1.0;
            ec = 0.0;
        } else if (q == 2) {
            es = 0.0;
            ec = -1.0;
        } else if (q == 3) {
            es = -1.0;
            ec = 0.0;
        }
        if (std::signbit(deg)) {
            es = -es;
        }
        if (ec != c) {
            value_fail += 1;
            if (first_bad == 0.0) {
                first_bad = deg;
            }
        }
        if (es == 0.0) {
            if (!(s == 0.0)) {
                value_fail += 1;
                if (first_bad == 0.0) {
                    first_bad = deg;
                }
            } else if (std::signbit(s)) {
                sin_neg_zero += 1;
            } else if (std::signbit(deg)) {
                sin_pos_zero_on_negative += 1;
            }
        } else if (bits_of(s) != bits_of(es)) {
            value_fail += 1;
            if (first_bad == 0.0) {
                first_bad = deg;
            }
        }
    };
    for (double deg = 0.0; deg <= 1000000000.0; deg += 90.0) {
        check(deg);
    }
    for (double deg = -90.0; deg >= -1000000000.0; deg -= 90.0) {
        check(deg);
    }
    std::printf("EXACT90 samples=%d value_fail=%d sin_neg_zero=%d sin_pos_zero_on_negative=%d first_bad_hex=%016llx\n",
                samples, value_fail, sin_neg_zero, sin_pos_zero_on_negative,
                static_cast<unsigned long long>(bits_of(first_bad)));
    return value_fail;
}

static void specials() {
    const double p0 = 0.0;
    const double m0 = -0.0;
    const double pinf = std::numeric_limits<double>::infinity();
    const double minf = -pinf;
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double snan = from_bits(UINT64_C(0x7ff4000000000000));
    const double over = std::nextafter(1048576.0, 2.0e6);
    const double over_deg = std::nextafter(1.0e9, 2.0e9);
    const double sub = from_bits(UINT64_C(0x0000000000000001));
    const double maxd = std::numeric_limits<double>::max();

    auto show = [](const char* name, double y) {
        std::printf("SPECIAL %s bits=%016llx\n", name,
                    static_cast<unsigned long long>(bits_of(y)));
    };
    show("sin(+0)", nm::sin(p0));
    show("sin(-0)", nm::sin(m0));
    show("cos(+0)", nm::cos(p0));
    show("cos(-0)", nm::cos(m0));
    show("tan(+0)", nm::tan(p0));
    show("tan(-0)", nm::tan(m0));
    show("atan(+0)", nm::atan(p0));
    show("atan(-0)", nm::atan(m0));
    show("asin(+0)", nm::asin(p0));
    show("asin(-0)", nm::asin(m0));
    show("sin_deg(+0)", nm::sin_deg(p0));
    show("sin_deg(-0)", nm::sin_deg(m0));
    show("cos_deg(90)", nm::cos_deg(90.0));
    show("sin_deg(180)", nm::sin_deg(180.0));
    show("sin_deg(-180)", nm::sin_deg(-180.0));
    show("cos_deg(-180)", nm::cos_deg(-180.0));
    show("hypot(+0,+0)", nm::hypot(p0, p0));
    show("hypot(-0,-0)", nm::hypot(m0, m0));
    show("hypot(-3,0)", nm::hypot(-3.0, p0));
    show("atan2(+0,+0)", nm::atan2(p0, p0));
    show("atan2(-0,+0)", nm::atan2(m0, p0));
    show("atan2(+0,-0)", nm::atan2(p0, m0));
    show("atan2(-0,-0)", nm::atan2(m0, m0));
    show("atan2(+1,+0)", nm::atan2(1.0, p0));
    show("atan2(-1,-0)", nm::atan2(-1.0, m0));
    show("atan2(+inf,+inf)", nm::atan2(pinf, pinf));
    show("atan2(+inf,-inf)", nm::atan2(pinf, minf));
    show("atan2(-inf,+inf)", nm::atan2(minf, pinf));
    show("atan2(-inf,-inf)", nm::atan2(minf, minf));
    show("atan2(+1,+inf)", nm::atan2(1.0, pinf));
    show("atan2(-1,+inf)", nm::atan2(-1.0, pinf));
    show("atan2(+1,-inf)", nm::atan2(1.0, minf));
    show("atan2(-1,-inf)", nm::atan2(-1.0, minf));
    show("atan(+inf)", nm::atan(pinf));
    show("atan(-inf)", nm::atan(minf));
    show("sin(+inf)", nm::sin(pinf));
    show("sin(nan)", nm::sin(qnan));
    show("sin(snan)", nm::sin(snan));
    show("cos(+inf)", nm::cos(pinf));
    show("tan(+inf)", nm::tan(pinf));
    show("tan(nan)", nm::tan(qnan));
    show("asin(1)", nm::asin(1.0));
    show("asin(-1)", nm::asin(-1.0));
    show("asin(nextafter1)", nm::asin(std::nextafter(1.0, 2.0)));
    show("acos(1)", nm::acos(1.0));
    show("acos(-1)", nm::acos(-1.0));
    show("acos(nextafter1)", nm::acos(std::nextafter(1.0, 2.0)));
    show("hypot(inf,nan)", nm::hypot(pinf, qnan));
    show("hypot(nan,inf)", nm::hypot(qnan, pinf));
    show("hypot(nan,1)", nm::hypot(qnan, 1.0));
    show("hypot(snan,1)", nm::hypot(snan, 1.0));
    show("hypot(max,max)", nm::hypot(maxd, maxd));
    show("hypot(sub,sub)", nm::hypot(sub, sub));
    show("hypot(sub,0)", nm::hypot(sub, p0));
    show("sin(over_2^20)", nm::sin(over));
    show("sin(-over_2^20)", nm::sin(-over));
    show("cos(over_2^20)", nm::cos(over));
    show("tan(over_2^20)", nm::tan(over));
    show("sin_deg(over_1e9)", nm::sin_deg(over_deg));
    show("atan2(nan,inf)", nm::atan2(qnan, pinf));
    show("atan2(inf,nan)", nm::atan2(pinf, qnan));

    double os = 1.0;
    double oc = 2.0;
    nm::sincos(qnan, os, oc);
    std::printf("PRESERVE sincos_nan sin=%016llx cos=%016llx\n",
                static_cast<unsigned long long>(bits_of(os)),
                static_cast<unsigned long long>(bits_of(oc)));
    os = 1.0;
    oc = 2.0;
    nm::sincos_deg(qnan, os, oc);
    std::printf("PRESERVE sincos_deg_nan sin=%016llx cos=%016llx\n",
                static_cast<unsigned long long>(bits_of(os)),
                static_cast<unsigned long long>(bits_of(oc)));
    os = 1.0;
    oc = 2.0;
    nm::sincos(pinf, os, oc);
    std::printf("PRESERVE sincos_inf sin=%016llx cos=%016llx\n",
                static_cast<unsigned long long>(bits_of(os)),
                static_cast<unsigned long long>(bits_of(oc)));

    const double nan_ref = md::quiet_nan();
    std::printf("QUIET_NAN bits=%016llx\n",
                static_cast<unsigned long long>(bits_of(nan_ref)));

    double s = 0.0;
    double e = 0.0;
    md::two_sum(0x1p53, 1.0, s, e);
    std::printf("TWOSUM a=2^53 b=1 s=%016llx e=%016llx\n",
                static_cast<unsigned long long>(bits_of(s)),
                static_cast<unsigned long long>(bits_of(e)));
    md::two_sum(1.0, 0x1p53, s, e);
    std::printf("TWOSUM a=1 b=2^53 s=%016llx e=%016llx\n",
                static_cast<unsigned long long>(bits_of(s)),
                static_cast<unsigned long long>(bits_of(e)));
    md::two_sum(1.0, -1.0, s, e);
    std::printf("TWOSUM a=1 b=-1 s=%016llx e=%016llx\n",
                static_cast<unsigned long long>(bits_of(s)),
                static_cast<unsigned long long>(bits_of(e)));

    const double bound = 1048576.0;
    std::printf("RLARGE bound_preserved=%d just_over_hex=%016llx fmod_hex=%016llx nan_is_nan=%d inf_is_nan=%d neg0_preserved=%d\n",
                bits_of(nd::reduce_large_angle(bound)) == bits_of(bound) ? 1 : 0,
                static_cast<unsigned long long>(bits_of(nd::reduce_large_angle(over))),
                static_cast<unsigned long long>(bits_of(std::fmod(over, TWO_PI))),
                std::isnan(nd::reduce_large_angle(qnan)) ? 1 : 0,
                std::isnan(nd::reduce_large_angle(pinf)) ? 1 : 0,
                bits_of(nd::reduce_large_angle(m0)) == bits_of(m0) ? 1 : 0);

    std::printf("CONST max_deg_equals_1e9=%d max_rad_equals_2_20=%d max_coordinate_hex=%016llx\n",
                bits_of(from_bits(md::MAX_DEG_BITS)) == bits_of(1.0e9) ? 1 : 0,
                bits_of(from_bits(md::MAX_RAD_BITS)) == bits_of(1048576.0) ? 1 : 0,
                static_cast<unsigned long long>(bits_of(MAX_COORDINATE)));
    std::printf("CONST pi_vs_2stored=%d two_pi_hex=%016llx two_times_pi_hex=%016llx ulp=%llu\n",
                bits_of(PI) == bits_of(from_bits(UINT64_C(0x400921fb54442d18))) ? 1 : 0,
                static_cast<unsigned long long>(bits_of(TWO_PI)),
                static_cast<unsigned long long>(bits_of(2.0 * PI)),
                static_cast<unsigned long long>(ulp_distance(TWO_PI, 2.0 * PI)));
}

static void identities() {
    int sin_odd = 0;
    int cos_even = 0;
    int sincos_mismatch = 0;
    int deg_mismatch = 0;
    int reduce_id = 0;
    std::uint64_t pyth = 0;
    const int steps = 20001;
    for (int i = 0; i < steps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(steps - 1);
        const double x = -1048576.0 + 2.0 * 1048576.0 * t;
        const double sp = nm::sin(x);
        const double cp = nm::cos(x);
        const double sn = nm::sin(-x);
        const double cn = nm::cos(-x);
        if (bits_of(sn) != bits_of(-sp)) {
            sin_odd += 1;
        }
        if (bits_of(cn) != bits_of(cp)) {
            cos_even += 1;
        }
        double ss = 0.0;
        double cc = 0.0;
        nm::sincos(x, ss, cc);
        if (bits_of(ss) != bits_of(sp) || bits_of(cc) != bits_of(cp)) {
            sincos_mismatch += 1;
        }
        const double n2 = sp * sp + cp * cp;
        const std::uint64_t u = ulp_distance(n2, 1.0);
        if (u > pyth) {
            pyth = u;
        }
        if (bits_of(nm::sin(nd::reduce_large_angle(x))) != bits_of(sp) ||
            bits_of(nm::cos(nd::reduce_large_angle(x))) != bits_of(cp)) {
            reduce_id += 1;
        }
    }
    for (int i = 0; i <= 3600; ++i) {
        const double deg = -180.0 + 0.1 * static_cast<double>(i);
        double ss = 0.0;
        double cc = 0.0;
        nm::sincos_deg(deg, ss, cc);
        if (bits_of(ss) != bits_of(nm::sin_deg(deg)) || bits_of(cc) != bits_of(nm::cos_deg(deg))) {
            deg_mismatch += 1;
        }
    }
    std::printf("IDENT samples=%d sin_odd_mismatch=%d cos_even_mismatch=%d sincos_mismatch=%d deg_mismatch=%d pyth_max_ulp=%llu reduce_id_mismatch=%d\n",
                steps, sin_odd, cos_even, sincos_mismatch, deg_mismatch,
                static_cast<unsigned long long>(pyth), reduce_id);
}

static void libm_and_domain(FILE* tsv) {
    Worst wsin{};
    Worst wcos{};
    Worst wtan{};
    Worst wasin{};
    Worst wacos{};
    Worst watan{};
    Worst watan2{};
    Worst whyp{};
    double max_abs_r = 0.0;
    double max_r_at = 0.0;
    int r_over_pio4 = 0;
    const double pio4 = from_bits(UINT64_C(0x3fe921fb54442d18));
    const double pio2 = from_bits(UINT64_C(0x3ff921fb54442d18));

    auto track_reduce = [&](double x) {
        double r_hi = 0.0;
        double r_lo = 0.0;
        (void)md::reduce_pio2(std::fabs(x), r_hi, r_lo);
        const double a = std::fabs(r_hi);
        if (a > max_abs_r) {
            max_abs_r = a;
            max_r_at = x;
        }
        if (a > pio4) {
            r_over_pio4 += 1;
        }
    };

    for (int k = 0; k <= 667544; ++k) {
        const double x0 = static_cast<double>(k) * pio2;
        const double x1 = (static_cast<double>(k) + 0.5) * pio2;
        const double xs[2] = {x0, x1};
        for (double x : xs) {
            if (!(std::fabs(x) <= 1048576.0)) {
                continue;
            }
            consider(wsin, x, nm::sin(x), std::sin(x));
            consider(wcos, x, nm::cos(x), std::cos(x));
            consider(wtan, x, nm::tan(x), std::tan(x));
            track_reduce(x);
            if (k % 500 == 0 && x == x0) {
                emit1(tsv, "SIN", x, nm::sin(x));
                emit1(tsv, "COS", x, nm::cos(x));
                emit1(tsv, "TAN", x, nm::tan(x));
                emit_reduce(tsv, x);
            }
        }
    }

    for (int i = 0; i < 200000; ++i) {
        const double t = static_cast<double>(i) / 199999.0;
        const double x = -100.0 + 200.0 * t;
        consider(wsin, x, nm::sin(x), std::sin(x));
        consider(wcos, x, nm::cos(x), std::cos(x));
        consider(wtan, x, nm::tan(x), std::tan(x));
        consider(watan, x, nm::atan(x), std::atan(x));
    }
    for (int i = 0; i < 200000; ++i) {
        const double x = -1.0 + 2.0 * (static_cast<double>(i) / 199999.0);
        consider(wasin, x, nm::asin(x), std::asin(x));
        consider(wacos, x, nm::acos(x), std::acos(x));
    }
    for (int iy = 0; iy < 300; ++iy) {
        const double y = -20.0 + 40.0 * (static_cast<double>(iy) / 299.0);
        for (int ix = 0; ix < 300; ++ix) {
            const double x = -20.0 + 40.0 * (static_cast<double>(ix) / 299.0);
            consider(watan2, x, nm::atan2(y, x), std::atan2(y, x));
            consider(whyp, x, nm::hypot(x, y), std::hypot(x, y));
        }
    }

    auto dump_worst = [&](const char* name, const Worst& w) {
        std::printf("LIBM %s samples=%d max_ulp=%llu arg=%016llx nonfinite_mismatch=%d\n",
                    name, w.samples,
                    static_cast<unsigned long long>(w.ulp),
                    static_cast<unsigned long long>(bits_of(w.arg)),
                    w.nonfinite);
    };
    dump_worst("sin", wsin);
    dump_worst("cos", wcos);
    dump_worst("tan", wtan);
    dump_worst("asin", wasin);
    dump_worst("acos", wacos);
    dump_worst("atan", watan);
    dump_worst("atan2", watan2);
    dump_worst("hypot", whyp);
    std::printf("REDUCE_BOUND max_abs_rhi_hex=%016llx at_hex=%016llx over_pio4=%d pio4_hex=%016llx\n",
                static_cast<unsigned long long>(bits_of(max_abs_r)),
                static_cast<unsigned long long>(bits_of(max_r_at)),
                r_over_pio4,
                static_cast<unsigned long long>(bits_of(pio4)));

    if (std::fabs(wsin.arg) <= 1048576.0) {
        emit1(tsv, "SIN", wsin.arg, nm::sin(wsin.arg));
        emit1(tsv, "COS", wsin.arg, nm::cos(wsin.arg));
    }
    if (std::fabs(wcos.arg) <= 1048576.0) {
        emit1(tsv, "SIN", wcos.arg, nm::sin(wcos.arg));
        emit1(tsv, "COS", wcos.arg, nm::cos(wcos.arg));
    }
    if (std::fabs(wtan.arg) <= 1048576.0) {
        emit1(tsv, "TAN", wtan.arg, nm::tan(wtan.arg));
    }
}

static double pio4_limit() {
    return from_bits(UINT64_C(0x3fe921fb54442d18));
}

static void emit_catalog(FILE* tsv) {
    const std::uint64_t unary[] = {
        UINT64_C(0x0000000000000000),
        UINT64_C(0x8000000000000000),
        UINT64_C(0x3fe0000000000000),
        UINT64_C(0x3ff0000000000000),
        UINT64_C(0x4000000000000000),
        UINT64_C(0x3fe0c152382d7365),
        UINT64_C(0x3fe921fb54442d18),
        UINT64_C(0x3ff0c152382d7365),
        UINT64_C(0x3ff921fb54442d18),
        UINT64_C(0x400921fb54442d18),
        UINT64_C(0x4012d97c7f3321d2),
        UINT64_C(0x401921fb54442d18),
        UINT64_C(0x4024000000000000),
        UINT64_C(0x4059000000000000),
        UINT64_C(0x408f400000000000),
        UINT64_C(0x40c81cd6c8b43958),
        UINT64_C(0x40f86a0000000000),
        UINT64_C(0x412e848000000000),
        UINT64_C(0x4130000000000000),
        UINT64_C(0xc130000000000000),
        UINT64_C(0x0000000000000001),
        UINT64_C(0x01a56e1fc2f8f359),
        UINT64_C(0x3fd0000000000000),
        UINT64_C(0x3e40000000000000),
        UINT64_C(0x3e3fffffffffffff),
        UINT64_C(0x3fef333333333333),
        UINT64_C(0x3fefffffffffffff),
        UINT64_C(0xbfe921fb54442d18),
        UINT64_C(0xbff921fb54442d18),
        UINT64_C(0xc00921fb54442d18),
    };
    for (std::uint64_t h : unary) {
        const double x = from_bits(h);
        if (std::fabs(x) <= 1048576.0) {
            emit1(tsv, "SIN", x, nm::sin(x));
            emit1(tsv, "COS", x, nm::cos(x));
            emit1(tsv, "TAN", x, nm::tan(x));
            emit_reduce(tsv, x);
            const double ax = std::fabs(x);
            if (ax <= pio4_limit()) {
                emit1(tsv, "KSIN", x, md::kernel_sin(x, 0.0, 0));
                emit1(tsv, "KCOS", x, md::kernel_cos(x, 0.0));
            }
        }
        if (std::fabs(x) <= 1.0) {
            emit1(tsv, "ASIN", x, nm::asin(x));
            emit1(tsv, "ACOS", x, nm::acos(x));
        }
        emit1(tsv, "ATAN", x, nm::atan(x));
    }

    const double degs[] = {
        0.0, -0.0, 30.0, 45.0, 60.0, 90.0, 120.0, 135.0, 150.0, 180.0,
        210.0, 225.0, 270.0, 315.0, 360.0, 720.0, -45.0, -90.0, -180.0,
        1.0, 0.1, 89.0, 91.0, 1.0e9, -1.0e9, 123456789.0, 45.0 + 360.0 * 1000000.0,
        30.0 + 360.0 * 12345.0
    };
    for (double deg : degs) {
        if (std::fabs(deg) <= 1.0e9) {
            emit1(tsv, "SINDEG", deg, nm::sin_deg(deg));
            emit1(tsv, "COSDEG", deg, nm::cos_deg(deg));
        }
    }

    const double hy[][2] = {
        {3.0, 4.0}, {5.0, 12.0}, {8.0, 15.0}, {7.0, 24.0}, {20.0, 21.0},
        {1.0, 1.0}, {0.0, 0.0}, {-3.0, 4.0}, {1e8, 1e8}, {1e8, 1.0},
        {1e8, 1e-8}, {1e200, 1e200}, {1e300, 1e300}, {1e-200, 1e-200},
        {1e-320, 1e-320},
        {std::numeric_limits<double>::max(), std::numeric_limits<double>::max()},
        {std::numeric_limits<double>::max(), 1.0},
        {from_bits(UINT64_C(0x1)), from_bits(UINT64_C(0x1))},
        {1.0, 0x1p-60}, {1.0, 0x1p-61}, {1.0, 0x1p-53},
        {0x1p500, 0x1p500}, {0x1p-500, 0x1p-500},
        {std::numeric_limits<double>::infinity(), 1.0},
    };
    for (const auto& p : hy) {
        emit2(tsv, "HYPOT", p[0], p[1], nm::hypot(p[0], p[1]));
    }

    const double a2[][2] = {
        {0.0, 1.0}, {0.0, -1.0}, {1.0, 0.0}, {-1.0, 0.0},
        {1.0, 1.0}, {1.0, -1.0}, {-1.0, 1.0}, {-1.0, -1.0},
        {1e-20, -1.0}, {1.0, -1e-20}, {1e300, 1e-300}, {1e-300, -1e300},
        {from_bits(UINT64_C(0x1)), 1.0}, {1.0, from_bits(UINT64_C(0x1))},
        {1e8, -1e8}, {2.0, -3.0}, {-4.0, -0.5},
        {0x1p-1074, 0x1p-1022}, {0x1p-1020, 0x1p-1070},
    };
    for (const auto& p : a2) {
        emit2(tsv, "ATAN2", p[0], p[1], nm::atan2(p[0], p[1]));
    }

    const double large[] = {
        std::nextafter(1048576.0, 2e6),
        -std::nextafter(1048576.0, 2e6),
        1.0e7, -1.0e7, 1.0e8, -1.0e8, 1.0e16, -1.0e16,
        0x1p53, -0x1p53, 1.0e20
    };
    for (double a : large) {
        const double r = nd::reduce_large_angle(a);
        emit1(tsv, "SINRED", a, nm::sin(r));
        emit1(tsv, "COSRED", a, nm::cos(r));
    }

    std::fprintf(tsv, "CONST deg_to_rad %016llx\n",
                 static_cast<unsigned long long>(bits_of(md::DEG_TO_RAD)));
    std::fprintf(tsv, "CONST two_pi %016llx\n",
                 static_cast<unsigned long long>(bits_of(TWO_PI)));
    std::fprintf(tsv, "CONST pi %016llx\n",
                 static_cast<unsigned long long>(bits_of(PI)));
}

static std::uint64_t checksum() {
    std::uint64_t h = UINT64_C(0x6a09e667f3bcc909);
    auto mix = [&](double y) {
        h ^= bits_of(y) + UINT64_C(0x9e3779b97f4a7c15) + (h << 6) + (h >> 2);
    };
    for (int i = 0; i <= 2000; ++i) {
        const double x = -1048576.0 + 1048576.0 * (static_cast<double>(i) / 1000.0);
        if (std::fabs(x) <= 1048576.0) {
            mix(nm::sin(x));
            mix(nm::cos(x));
            mix(nm::tan(x));
        }
        const double a = -1.0 + 2.0 * (static_cast<double>(i) / 2000.0);
        mix(nm::asin(a));
        mix(nm::acos(a));
        mix(nm::atan(x));
        mix(nm::atan2(a, 0.3));
        mix(nm::hypot(x, a));
        mix(nm::sin_deg(a * 180.0));
    }
    return h;
}

int main(int argc, char** argv) {
    const char* path = (argc >= 2) ? argv[1] : nullptr;
    FILE* tsv = nullptr;
    if (path != nullptr && path[0] != '-' ) {
        tsv = std::fopen(path, "w");
        if (tsv == nullptr) {
            std::fprintf(stderr, "open failed\n");
            return 1;
        }
    }
    std::printf("ENV flt_eval_method=%d\n", FLT_EVAL_METHOD);
    std::printf("CHECKSUM %016llx\n", static_cast<unsigned long long>(checksum()));
    specials();
    exact90();
    identities();
    libm_and_domain(tsv);
    emit_catalog(tsv);
    if (tsv != nullptr) {
        std::fclose(tsv);
    }
    return 0;
}
