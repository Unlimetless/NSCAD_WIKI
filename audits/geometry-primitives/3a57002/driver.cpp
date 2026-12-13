// Isolated oracle driver for geometry-primitives (Point2D, Bounds2D,
// header contracts). Production Point.cpp and Bounds.cpp are compiled
// in; Geometry:: analytic bodies are not.
#include "nscad/geometry.hpp"

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

using nscad::kernel::Bounds2D;
using nscad::kernel::DEFAULT_RESOLVE_BUDGET;
using nscad::kernel::EPSILON;
using nscad::kernel::GEOMETRIC_TOLERANCE;
using nscad::kernel::Geometry;
using nscad::kernel::KernelError;
using nscad::kernel::MAX_COORDINATE;
using nscad::kernel::MAX_EXPLODE_DEPTH;
using nscad::kernel::MAX_RESOLVE_DEPTH;
using nscad::kernel::PI;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::ResolveBudget;
using nscad::kernel::TextHAlign;
using nscad::kernel::TextVAlign;
using nscad::kernel::TWO_PI;
using nscad::kernel::policy::ANGLE_EPS;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::to_string;

static_assert(std::numeric_limits<double>::is_iec559);
static_assert(std::numeric_limits<double>::radix == 2);
static_assert(static_cast<int>(TextHAlign::Left) == 0);
static_assert(static_cast<int>(TextHAlign::Center) == 1);
static_assert(static_cast<int>(TextHAlign::Right) == 2);
static_assert(static_cast<int>(TextVAlign::Baseline) == 0);
static_assert(static_cast<int>(TextVAlign::Bottom) == 1);
static_assert(static_cast<int>(TextVAlign::Middle) == 2);
static_assert(static_cast<int>(TextVAlign::Top) == 3);
static_assert(static_cast<unsigned>(KernelError::None) == 0);
static_assert(static_cast<unsigned>(KernelError::DegeneratePolygon) == 26);
static_assert(static_cast<unsigned>(KernelError::SingularTransform) == 27);
static_assert(static_cast<unsigned>(KernelError::InvalidTolerance) == 28);
static_assert(static_cast<unsigned>(KernelError::UnknownPattern) == 29);
static_assert(static_cast<unsigned>(KernelError::InvalidHatchScale) == 30);
static_assert(static_cast<unsigned>(KernelError::InvalidDimStyle) == 31);
static_assert(static_cast<unsigned>(KernelError::InvalidTextStyle) == 32);
static_assert(static_cast<unsigned>(KernelError::InvalidLinetype) == 33);
static_assert(static_cast<unsigned>(KernelError::InvalidConstraint) == 34);
static_assert(static_cast<unsigned>(KernelError::SelfIntersectingPolygon) == 35);
static_assert(static_cast<unsigned>(KernelError::BooleanTopologyError) == 36);
static_assert(static_cast<unsigned>(KernelError::EntityLimitExceeded) == 37);
static_assert(static_cast<unsigned>(KernelError::PersistenceFailed) == 38);
static_assert(static_cast<unsigned>(KernelError::InvalidAttributeDefId) == 39);
static_assert(static_cast<unsigned>(KernelError::LayerInUse) == 40);
static_assert(static_cast<unsigned>(KernelError::InvalidLayerName) == 41);
static_assert(static_cast<unsigned>(KernelError::InvalidLayerProperty) == 42);
static_assert(static_cast<unsigned>(KernelError::InvalidEntityProperty) == 43);
static_assert(static_cast<unsigned>(KernelError::InvalidAttributeDef) == 44);
static_assert(static_cast<unsigned>(KernelError::DimStyleConflict) == 45);
static_assert(static_cast<unsigned>(KernelError::DimPointNotOnLine) == 46);
static_assert(static_cast<unsigned>(KernelError::EntityInUse) == 47);
static_assert(static_cast<unsigned>(KernelError::BlockCycle) == 48);
static_assert(static_cast<unsigned>(KernelError::AttributeDefInUse) == 49);
static_assert(static_cast<unsigned>(KernelError::HistoryEmpty) == 50);
static_assert(static_cast<unsigned>(KernelError::NoIntersection) == 51);
static_assert(static_cast<unsigned>(KernelError::OutOfReach) == 52);
static_assert(static_cast<unsigned>(KernelError::InvalidSemanticField) == 53);
static_assert(static_cast<unsigned>(KernelError::InsertShear) == 54);
static_assert(MAX_EXPLODE_DEPTH == 64);
static_assert(MAX_RESOLVE_DEPTH == MAX_EXPLODE_DEPTH);
static_assert(DEFAULT_RESOLVE_BUDGET == 1000000u);
static_assert(EPSILON == ANGLE_EPS);
static_assert(GEOMETRIC_TOLERANCE == GEOMETRIC_EPS);
static_assert(MAX_COORDINATE == nscad::kernel::policy::MAX_COORDINATE);

static double vd(double x) {
    volatile double t = x;
    return t;
}

static std::uint64_t bits(double x) {
    std::uint64_t u = 0;
    std::memcpy(&u, &x, sizeof u);
    return u;
}

// Double-double (hi + lo), about 106 bits. Sum and product of two doubles
// are exact. pi is Machin's formula, not the kernel constant.
struct DD {
    double hi;
    double lo;
};

static DD two_sum(double a, double b) {
    const double s = a + b;
    const double bp = s - a;
    const double e = (a - (s - bp)) + (b - bp);
    return {s, e};
}

static DD quick_two_sum(double a, double b) {
    const double s = a + b;
    const double e = b - (s - a);
    return {s, e};
}

static DD dd_add(DD a, DD b) {
    const DD s = two_sum(a.hi, b.hi);
    const DD t = two_sum(a.lo, b.lo);
    const double c = s.lo + t.hi;
    const DD v = quick_two_sum(s.hi, c);
    const double w = t.lo + v.lo;
    return quick_two_sum(v.hi, w);
}

static DD dd_sub(DD a, DD b) { return dd_add(a, {-b.hi, -b.lo}); }

static DD two_prod(double a, double b) {
    const double p = a * b;
    const double e = std::fma(a, b, -p);
    return {p, e};
}

static DD dd_mul(DD a, DD b) {
    const DD p = two_prod(a.hi, b.hi);
    const double e1 = std::fma(a.hi, b.lo, p.lo);
    const double e2 = std::fma(a.lo, b.hi, e1);
    const double e3 = std::fma(a.lo, b.lo, e2);
    return quick_two_sum(p.hi, e3);
}

static DD dd_div(DD a, DD b) {
    const double q0 = a.hi / b.hi;
    const DD r0 = dd_sub(a, dd_mul(b, {q0, 0.0}));
    const double q1 = r0.hi / b.hi;
    const DD r1 = dd_sub(r0, dd_mul(b, {q1, 0.0}));
    const double q2 = r1.hi / b.hi;
    return quick_two_sum(q0, q1 + q2);
}

static DD dd_sqrt(DD a) {
    if (a.hi == 0.0 && a.lo == 0.0) {
        return {0.0, 0.0};
    }
    DD y{std::sqrt(a.hi), 0.0};
    for (int i = 0; i < 3; ++i) {
        const DD corr = dd_div(dd_sub(a, dd_mul(y, y)), dd_add(y, y));
        y = dd_add(y, corr);
    }
    return y;
}

static DD dd_atan_unit(DD x) {
    const DD x2 = dd_mul(x, x);
    DD term = x;
    DD sum = x;
    for (int n = 1; n <= 40; ++n) {
        term = dd_mul(term, x2);
        const DD t = dd_div(term, {static_cast<double>(2 * n + 1), 0.0});
        sum = (n % 2) != 0 ? dd_sub(sum, t) : dd_add(sum, t);
    }
    return sum;
}

static DD dd_pi() {
    const DD a = dd_atan_unit(dd_div({1.0, 0.0}, {5.0, 0.0}));
    const DD b = dd_atan_unit(dd_div({1.0, 0.0}, {239.0, 0.0}));
    return dd_sub(dd_mul({16.0, 0.0}, a), dd_mul({4.0, 0.0}, b));
}

static DD real_1e_6() { return dd_div(dd_div({1.0, 0.0}, {64.0, 0.0}), {15625.0, 0.0}); }

static DD real_1e_9() { return dd_div(dd_div({1.0, 0.0}, {512.0, 0.0}), {1953125.0, 0.0}); }

static double dd_abs_mag(DD d) {
    if (d.hi == 0.0) {
        return std::fabs(d.lo);
    }
    return std::fabs(d.hi + d.lo);
}

static void report(const char* name, double got, DD truth) {
    const double rounded = truth.hi + truth.lo;
    const int cr = static_cast<int>(bits(got) == bits(rounded));
    if (std::isnan(got)) {
        std::printf("%s got=NaN cr=%d\n", name, cr);
        return;
    }
    if (std::isinf(got)) {
        std::printf("%s got=%sInf cr=%d\n", name, std::signbit(got) ? "-" : "+", cr);
        return;
    }
    const DD diff = dd_sub({got, 0.0}, truth);
    const double err = dd_abs_mag(diff);
    if (diff.hi == 0.0 && diff.lo == 0.0) {
        std::printf("%s bit_exact got=%.17g %a\n", name, got, got);
        return;
    }
    double mag = std::fabs(got);
    if (mag == 0.0) {
        mag = std::fabs(rounded);
    }
    if (mag == 0.0) {
        std::printf("%s got=0 %a cr=%d abs_err=%.6g\n", name, got, cr, err);
        return;
    }
    int exp2 = 0;
    std::frexp(mag, &exp2);
    const double ulp = std::ldexp(1.0, exp2 - 53);
    std::printf("%s got=%.17g %a cr=%d abs_err=%.6g ulp=%.4f\n", name, got, got, cr, err, err / ulp);
}

static void report(const char* name, double got, double truth) { report(name, got, DD{truth, 0.0}); }

static void print_pt(const char* name, Point2D p) {
    std::printf("%s x=%a sx=%d nanx=%d infx=%d y=%a sy=%d nany=%d infy=%d\n",
                name, p.x, static_cast<int>(std::signbit(p.x)), static_cast<int>(std::isnan(p.x)),
                static_cast<int>(std::isinf(p.x)), p.y, static_cast<int>(std::signbit(p.y)),
                static_cast<int>(std::isnan(p.y)), static_cast<int>(std::isinf(p.y)));
}

static void flags(const char* name) {
    const int f = std::fetestexcept(FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW);
    std::printf("%s fe_invalid=%d fe_divbyzero=%d fe_overflow=%d fe_underflow=%d\n", name,
                (f & FE_INVALID) != 0, (f & FE_DIVBYZERO) != 0, (f & FE_OVERFLOW) != 0, (f & FE_UNDERFLOW) != 0);
    std::feclearexcept(FE_ALL_EXCEPT);
}

static Point2D div_value(Point2D p, double s) {
    const double sv = vd(s);
    std::feclearexcept(FE_ALL_EXCEPT);
    return p / sv;
}

static Point2D div_assign(Point2D p, double s) {
    const double sv = vd(s);
    std::feclearexcept(FE_ALL_EXCEPT);
    p /= sv;
    return p;
}

static bool contains_max(double edge, double x) {
    const Bounds2D a(Point2D{edge - 1.0, 0.0}, Point2D{edge, 1.0});
    return a.contains(Point2D{x, 0.5});
}

static bool contains_min(double edge, double x) {
    const Bounds2D a(Point2D{edge, 0.0}, Point2D{edge + 1.0, 1.0});
    return a.contains(Point2D{x, 0.5});
}

static bool gap_hits(double edge, double gap) {
    const Bounds2D a(Point2D{edge - 1.0, 0.0}, Point2D{edge, 1.0});
    const Bounds2D b(Point2D{edge + gap, 0.0}, Point2D{edge + gap + 1.0, 1.0});
    return a.intersects(b);
}

static void search_contains_max(const char* tag, double edge) {
    double lo = edge;
    double hi = edge + 1e-3;
    const int lo0 = static_cast<int>(contains_max(edge, lo));
    const int hi0 = static_cast<int>(contains_max(edge, hi));
    for (int i = 0; i < 80; ++i) {
        const double mid = lo + (hi - lo) * 0.5;
        if (!(mid > lo && mid < hi)) {
            break;
        }
        if (contains_max(edge, mid)) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const DD truth = dd_add({edge, 0.0}, real_1e_6());
    const double err = dd_abs_mag(dd_sub({lo, 0.0}, truth));
    std::printf("contains_max %s edge=%a last_in=%a first_out=%a last_ok=%d first_ok=%d on_edge=%d far=%d abs_err_m=%.6g\n",
                tag, edge, lo, hi, static_cast<int>(contains_max(edge, lo)), static_cast<int>(contains_max(edge, hi)), lo0, hi0,
                err);
}

static void search_contains_min(const char* tag, double edge) {
    double lo = edge - 1e-3;
    double hi = edge;
    const int far = static_cast<int>(contains_min(edge, lo));
    const int on = static_cast<int>(contains_min(edge, hi));
    for (int i = 0; i < 80; ++i) {
        const double mid = lo + (hi - lo) * 0.5;
        if (!(mid > lo && mid < hi)) {
            break;
        }
        if (contains_min(edge, mid)) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    const DD truth = dd_sub({edge, 0.0}, real_1e_6());
    const double err = dd_abs_mag(dd_sub({hi, 0.0}, truth));
    std::printf("contains_min %s edge=%a last_in=%a first_out=%a last_ok=%d first_ok=%d on_edge=%d far=%d abs_err_m=%.6g\n",
                tag, edge, hi, lo, static_cast<int>(contains_min(edge, hi)), static_cast<int>(contains_min(edge, lo)), on, far,
                err);
}

static void search_gap(const char* tag, double edge) {
    double lo = 0.0;
    double hi = 1e-3;
    const int touch = static_cast<int>(gap_hits(edge, 0.0));
    const int far = static_cast<int>(gap_hits(edge, hi));
    for (int i = 0; i < 80; ++i) {
        const double mid = lo + (hi - lo) * 0.5;
        if (!(mid > lo && mid < hi)) {
            break;
        }
        if (gap_hits(edge, mid)) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const double err = dd_abs_mag(dd_sub({lo, 0.0}, real_1e_6()));
    std::printf("intersects_gap %s edge=%a last_true=%a first_false=%a true_ok=%d false_ok=%d touch0=%d far=%d abs_err_m=%.6g\n",
                tag, edge, lo, hi, static_cast<int>(gap_hits(edge, lo)), static_cast<int>(gap_hits(edge, hi)), touch, far,
                err);
}

int main() {
    std::feclearexcept(FE_ALL_EXCEPT);
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double snan = std::numeric_limits<double>::signaling_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const DD qpi = dd_pi();
    const DD qtwo = dd_add(qpi, qpi);
    const double pi_round = qpi.hi + qpi.lo;
    const double two_round = qtwo.hi + qtwo.lo;
    const unsigned long long k_pi = 0x400921fb54442d18ULL;
    std::printf("pi_oracle_known=%d pi_lo=%a two_lo=%a\n", static_cast<int>(bits(pi_round) == k_pi), qpi.lo, qtwo.lo);
    report("PI", PI, qpi);
    report("TWO_PI", TWO_PI, qtwo);
    report("TWO_PI_vs_2PI", TWO_PI, dd_add({PI, 0.0}, {PI, 0.0}));
    std::printf("PI_bits=%llx TWO_PI_bits=%llx rounded_pi_bits=%llx rounded_2pi_bits=%llx PI_eq_rounded=%d TWO_PI_eq_rounded=%d TWO_PI_eq_2PI=%d\n",
                static_cast<unsigned long long>(bits(PI)), static_cast<unsigned long long>(bits(TWO_PI)),
                static_cast<unsigned long long>(bits(pi_round)), static_cast<unsigned long long>(bits(two_round)),
                static_cast<int>(bits(PI) == bits(pi_round)), static_cast<int>(bits(TWO_PI) == bits(two_round)),
                static_cast<int>(bits(TWO_PI) == bits(PI * 2.0)));
    report("GEOMETRIC_TOLERANCE", GEOMETRIC_TOLERANCE, real_1e_6());
    report("EPSILON", EPSILON, real_1e_9());
    report("MAX_COORDINATE", MAX_COORDINATE, 1e8);

    report("deg180", Geometry::deg_to_rad(vd(180.0)), qpi);
    std::printf("deg180_eq_PI=%d\n", static_cast<int>(bits(Geometry::deg_to_rad(vd(180.0))) == bits(PI)));
    report("deg90", Geometry::deg_to_rad(vd(90.0)), dd_mul(qpi, {0.5, 0.0}));
    report("deg45", Geometry::deg_to_rad(vd(45.0)), dd_mul(qpi, {0.25, 0.0}));
    report("deg0", Geometry::deg_to_rad(vd(0.0)), 0.0);
    report("deg_neg90", Geometry::deg_to_rad(vd(-90.0)), dd_mul(qpi, {-0.5, 0.0}));
    report("deg_1e8", Geometry::deg_to_rad(vd(1e8)), dd_div(dd_mul(qpi, {1e8, 0.0}), {180.0, 0.0}));
    report("rad_to_deg_PI", Geometry::rad_to_deg(vd(PI)), dd_div(dd_mul({PI, 0.0}, {180.0, 0.0}), qpi));
    report("roundtrip_45", Geometry::rad_to_deg(Geometry::deg_to_rad(vd(45.0))), 45);
    const double dnan = Geometry::deg_to_rad(vd(qnan));
    const double dinf = Geometry::deg_to_rad(vd(pinf));
    std::printf("deg_nan nan=%d deg_inf inf=%d sign=%d\n", static_cast<int>(std::isnan(dnan)), static_cast<int>(std::isinf(dinf)),
                static_cast<int>(std::signbit(dinf)));
    const double rnan = Geometry::rad_to_deg(vd(qnan));
    const double rinf = Geometry::rad_to_deg(vd(ninf));
    std::printf("rad_nan nan=%d rad_ninf inf=%d sign=%d\n", static_cast<int>(std::isnan(rnan)), static_cast<int>(std::isinf(rinf)),
                static_cast<int>(std::signbit(rinf)));

    const Point2D p34{3.0, 4.0};
    report("len_3_4", p34.length(), 5);
    report("len_sq_3_4", p34.length_sq(), 25);
    report("dist_3_4", p34.distance_to(Point2D{0.0, 0.0}), 5);
    report("dist_sq_3_4", p34.distance_to_sq(Point2D{0.0, 0.0}), 25);
    const Point2D n34 = p34.normalized();
    report("norm_3_4_x", n34.x, dd_div({3.0, 0.0}, {5.0, 0.0}));
    report("norm_3_4_y", n34.y, dd_div({4.0, 0.0}, {5.0, 0.0}));
    report("norm_3_4_len", n34.length(), 1.0);
    const Point2D n11 = Point2D{vd(1.0), vd(1.0)}.normalized();
    const DD inv_sqrt2 = dd_div({1.0, 0.0}, dd_sqrt({2.0, 0.0}));
    report("norm_1_1_x", n11.x, inv_sqrt2);
    report("norm_1_1_y", n11.y, inv_sqrt2);
    const Point2D big{vd(1e8), vd(1e8)};
    const DD sum_1e8 = dd_add(two_prod(1e8, 1e8), two_prod(1e8, 1e8));
    report("len_1e8", big.length(), dd_sqrt(sum_1e8));
    report("len_sq_1e8", big.length_sq(), sum_1e8);
    report("dist_1e8", big.distance_to(Point2D{0.0, 0.0}), dd_sqrt(sum_1e8));
    const double near_x = std::nextafter(1e8, 0.0);
    const Point2D amax{vd(1e8), vd(0.0)};
    const Point2D bum{vd(near_x), vd(0.0)};
    report("dist_1ulp_at_1e8", amax.distance_to(bum), two_sum(1e8, -near_x));
    const Point2D p01{vd(0.1), vd(0.2)};
    const DD t01 = dd_sqrt(dd_add(two_prod(0.1, 0.1), two_prod(0.2, 0.2)));
    report("len_0p1_0p2", p01.length(), t01);

    const Point2D z = Point2D{vd(0.0), vd(-0.0)}.normalized();
    print_pt("norm_zero", z);
    const Point2D on_eps = Point2D{vd(GEOMETRIC_EPS), vd(0.0)}.normalized();
    print_pt("norm_at_eps", on_eps);
    const double past = std::nextafter(GEOMETRIC_EPS, 1.0);
    const Point2D on_past = Point2D{vd(past), vd(0.0)}.normalized();
    report("norm_past_eps_x", on_past.x, 1);
    report("norm_past_eps_y", on_past.y, 0);
    const Point2D diag{vd(GEOMETRIC_EPS), vd(GEOMETRIC_EPS)};
    const Point2D nd = diag.normalized();
    const int near_diag = static_cast<int>(diag.nearly_equals(Point2D{0.0, 0.0}));
    const DD diag_truth = dd_sqrt(dd_add(two_prod(GEOMETRIC_EPS, GEOMETRIC_EPS), two_prod(GEOMETRIC_EPS, GEOMETRIC_EPS)));
    report("diag_len", diag.length(), diag_truth);
    report("diag_norm_x", nd.x, inv_sqrt2);
    std::printf("diag_nearly_origin=%d diag_norm_is_zero=%d\n", near_diag,
                static_cast<int>(nd.x == 0.0 && nd.y == 0.0));
    const Point2D axis{vd(GEOMETRIC_EPS), vd(0.0)};
    std::printf("axis_eps_nearly_origin=%d axis_eps_norm_zero=%d past_nearly_origin=%d\n",
                static_cast<int>(axis.nearly_equals(Point2D{0.0, 0.0})),
                static_cast<int>(on_eps.x == 0.0 && on_eps.y == 0.0),
                static_cast<int>(Point2D{past, 0.0}.nearly_equals(Point2D{0.0, 0.0})));

    double collapse_x = 1.0;
    double collapse_prev = 1.0;
    for (int i = 0; i < 1200; ++i) {
        const Point2D u = Point2D{vd(collapse_x), vd(0.0)}.normalized();
        if (u.x == 0.0 && u.y == 0.0) {
            std::printf("norm_collapse_axis first=%a prev=%a\n", collapse_x, collapse_prev);
            break;
        }
        collapse_prev = collapse_x;
        collapse_x *= 2.0;
        if (!std::isfinite(collapse_x)) {
            std::printf("norm_collapse_axis none\n");
            break;
        }
    }
    double both = 1.0;
    double both_prev = 1.0;
    for (int i = 0; i < 1200; ++i) {
        const Point2D u = Point2D{vd(both), vd(both)}.normalized();
        if (u.x == 0.0 && u.y == 0.0) {
            std::printf("norm_collapse_both first=%a prev=%a\n", both, both_prev);
            break;
        }
        both_prev = both;
        both *= 2.0;
        if (!std::isfinite(both)) {
            std::printf("norm_collapse_both none\n");
            break;
        }
    }
    print_pt("norm_nan", Point2D{vd(qnan), vd(0.0)}.normalized());
    print_pt("norm_inf", Point2D{vd(pinf), vd(0.0)}.normalized());
    const double v200 = vd(1e200);
    const double vtiny = vd(1e-200);
    print_pt("norm_1e200", Point2D{v200, vd(0.0)}.normalized());
    const double len200 = Point2D{v200, vd(0.0)}.length();
    std::printf("len_1e200 inf=%d sign=%d truth=%a\n", static_cast<int>(std::isinf(len200)), static_cast<int>(std::signbit(len200)), v200);
    report("len_1e-200", Point2D{vtiny, vd(0.0)}.length(), vtiny);
    print_pt("norm_1e-200", Point2D{vtiny, vd(0.0)}.normalized());

    const Point2D neg{vd(-3.0), vd(4.0)};
    print_pt("div_nan", div_value(neg, qnan));
    flags("div_nan");
    print_pt("divas_nan", div_assign(neg, qnan));
    flags("divas_nan");
    print_pt("div_snan", div_value(neg, snan));
    flags("div_snan");
    print_pt("divas_snan", div_assign(neg, snan));
    flags("divas_snan");
    print_pt("div_pinf", div_value(neg, pinf));
    flags("div_pinf");
    print_pt("divas_pinf", div_assign(neg, pinf));
    flags("divas_pinf");
    print_pt("div_ninf", div_value(neg, ninf));
    flags("div_ninf");
    print_pt("divas_ninf", div_assign(neg, ninf));
    flags("divas_ninf");
    print_pt("div_zero", div_value(neg, 0.0));
    flags("div_zero");
    print_pt("divas_zero", div_assign(neg, 0.0));
    flags("divas_zero");
    print_pt("div_negzero", div_value(neg, -0.0));
    flags("div_negzero");
    print_pt("divas_negzero", div_assign(neg, -0.0));
    flags("divas_negzero");
    print_pt("div_nan_num", div_value(Point2D{vd(qnan), vd(1.0)}, 0.0));
    print_pt("divas_nan_num", div_assign(Point2D{vd(qnan), vd(1.0)}, 0.0));
    print_pt("div_inf_num", div_value(Point2D{vd(pinf), vd(-4.0)}, pinf));
    print_pt("divas_inf_num", div_assign(Point2D{vd(pinf), vd(-4.0)}, pinf));
    print_pt("div_tiny", div_value(Point2D{vd(1.0), vd(-2.0)}, 1e-320));
    flags("div_tiny");
    print_pt("divas_tiny", div_assign(Point2D{vd(1.0), vd(-2.0)}, 1e-320));
    flags("divas_tiny");
    report("div3_x", (Point2D{vd(1.0), vd(1.0)} / vd(3.0)).x, dd_div({1.0, 0.0}, {3.0, 0.0}));
    const Point2D src{vd(-3.0), vd(4.0)};
    const Point2D quo = src / vd(0.0);
    std::printf("div_preserves_source=%d\n", static_cast<int>(bits(src.x) == bits(-3.0) && bits(src.y) == bits(4.0)));
    (void)quo;

    Point2D acc{vd(0.1), vd(0.2)};
    const Point2D add = acc + Point2D{vd(0.3), vd(0.4)};
    report("add_x", add.x, two_sum(0.1, 0.3));
    report("add_y", add.y, two_sum(0.2, 0.4));
    const Point2D sub = Point2D{vd(1.0), vd(-2.0)} - Point2D{vd(0.5), vd(0.5)};
    report("sub_x", sub.x, 0.5);
    report("sub_y", sub.y, -2.5);
    print_pt("neg_zero", -Point2D{vd(0.0), vd(-0.0)});
    const Point2D per = Point2D{vd(1e8), vd(-3e7)}.perpendicular();
    report("perp_x", per.x, 3e7);
    report("perp_y", per.y, 1e8);
    const Point2D pv{vd(1e8), vd(-3e7)};
    const DD ls_pv = dd_add(two_prod(1e8, 1e8), two_prod(-3e7, -3e7));
    report("dot_perp", pv.dot(pv.perpendicular()), 0.0);
    report("cross_perp", pv.cross(pv.perpendicular()), ls_pv);
    std::printf("cross_perp_eq_len_sq=%d\n", static_cast<int>(bits(pv.cross(pv.perpendicular())) == bits(pv.length_sq())));
    const Point2D pv2{vd(0.1), vd(-0.2)};
    const DD ls_pv2 = dd_add(two_prod(0.1, 0.1), two_prod(-0.2, -0.2));
    report("dot_perp_small", pv2.dot(pv2.perpendicular()), 0.0);
    report("cross_perp_small", pv2.cross(pv2.perpendicular()), ls_pv2);
    report("dot_self", pv.dot(pv), ls_pv);
    report("cross_self", pv.cross(pv), 0.0);
    const Point2D scaled = vd(2.0) * pv;
    const Point2D scaled_r = pv * vd(2.0);
    std::printf("scalar_commutative=%d\n", static_cast<int>(bits(scaled.x) == bits(scaled_r.x) && bits(scaled.y) == bits(scaled_r.y)));
    Point2D mut = pv;
    mut += Point2D{vd(1.0), vd(1.0)};
    mut -= Point2D{vd(1.0), vd(1.0)};
    std::printf("add_sub_restores=%d\n", static_cast<int>(bits(mut.x) == bits(pv.x) && bits(mut.y) == bits(pv.y)));
    Point2D huge{vd(1e308), vd(-1e308)};
    huge += Point2D{vd(1e308), vd(-1e308)};
    print_pt("add_overflow", huge);

    const Point2D origin{0.0, 0.0};
    std::feclearexcept(FE_ALL_EXCEPT);
    std::printf("near_same=%d near_neg_tol=%d near_nan_tol=%d near_pinf_tol_far=%d near_ninf_tol=%d near_pos0_neg0=%d\n",
                static_cast<int>(origin.nearly_equals(origin, vd(1e-6))),
                static_cast<int>(origin.nearly_equals(origin, vd(-1.0))),
                static_cast<int>(origin.nearly_equals(origin, vd(qnan))),
                static_cast<int>(origin.nearly_equals(Point2D{vd(1e8), vd(-1e8)}, vd(pinf))),
                static_cast<int>(origin.nearly_equals(origin, vd(ninf))),
                static_cast<int>(Point2D{vd(0.0), vd(0.0)}.nearly_equals(Point2D{vd(-0.0), vd(-0.0)}, vd(0.0))));
    flags("near_after");
    const Point2D infp{vd(pinf), vd(0.0)};
    std::printf("near_inf_self_finite_tol=%d near_inf_self_pinf_tol=%d near_inf_origin_pinf_tol=%d exact_inf_self=%d exact_nan_self=%d exact_pos0_neg0=%d\n",
                static_cast<int>(infp.nearly_equals(infp, vd(1e-6))),
                static_cast<int>(infp.nearly_equals(infp, vd(pinf))),
                static_cast<int>(infp.nearly_equals(origin, vd(pinf))),
                static_cast<int>(infp.exact_equal(Point2D{pinf, 0.0})),
                static_cast<int>(Point2D{qnan, 0.0}.exact_equal(Point2D{qnan, 0.0})),
                static_cast<int>(Point2D{0.0, 0.0}.exact_equal(Point2D{-0.0, -0.0})));
    std::feclearexcept(FE_ALL_EXCEPT);
    const int near_nan_pt = static_cast<int>(Point2D{vd(qnan), vd(1.0)}.nearly_equals(Point2D{vd(qnan), vd(1.0)}, vd(1e-6)));
    flags("near_nan_point");
    std::printf("near_nan_point=%d\n", near_nan_pt);
    const double past_tol = std::nextafter(1e-6, 1.0);
    std::printf("near_exact_tol=%d near_past_tol=%d\n",
                static_cast<int>(origin.nearly_equals(Point2D{vd(1e-6), vd(0.0)}, vd(1e-6))),
                static_cast<int>(origin.nearly_equals(Point2D{vd(past_tol), vd(0.0)}, vd(1e-6))));

    std::feclearexcept(FE_ALL_EXCEPT);
    const Bounds2D nan_box(Point2D{vd(qnan), vd(0.0)}, Point2D{vd(1.0), vd(1.0)});
    flags("ctor_nan");
    const Bounds2D inf_box(Point2D{vd(0.0), vd(0.0)}, Point2D{vd(pinf), vd(1.0)});
    const Bounds2D unit(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    std::printf("ctor_nan_empty=%d ctor_inf_empty=%d ctor_nan_intersects=%d ctor_width=%a\n",
                static_cast<int>(nan_box.is_empty()), static_cast<int>(inf_box.is_empty()),
                static_cast<int>(nan_box.intersects(unit)), nan_box.width());
    Bounds2D grow;
    std::feclearexcept(FE_ALL_EXCEPT);
    grow.expand(Point2D{vd(qnan), vd(0.0)});
    flags("expand_pt_nan");
    const int still_empty = static_cast<int>(grow.is_empty());
    grow.expand(Point2D{vd(1.0), vd(2.0)});
    grow.expand(Point2D{vd(pinf), vd(0.0)});
    std::printf("expand_pt_ignored_nan_empty=%d after_finite_empty=%d minx=%a miny=%a maxx=%a maxy=%a\n", still_empty,
                static_cast<int>(grow.is_empty()), grow.min_pt.x, grow.min_pt.y, grow.max_pt.x, grow.max_pt.y);

    Bounds2D poisoned;
    poisoned.empty = false;
    poisoned.min_pt = Point2D{qnan, qnan};
    poisoned.max_pt = Point2D{qnan, qnan};
    Bounds2D receiver;
    receiver.expand(poisoned);
    std::printf("expand_box_copy empty=%d finite_min=%d finite_max=%d intersects_unit=%d contains_origin=%d contains_nanpt=%d\n",
                static_cast<int>(receiver.is_empty()),
                static_cast<int>(std::isfinite(receiver.min_pt.x) && std::isfinite(receiver.min_pt.y)),
                static_cast<int>(std::isfinite(receiver.max_pt.x) && std::isfinite(receiver.max_pt.y)),
                static_cast<int>(receiver.intersects(unit)),
                static_cast<int>(receiver.contains(origin)),
                static_cast<int>(receiver.contains(Point2D{qnan, 0.0})));
    std::printf("poison_direct intersects_unit=%d unit_intersects_poison=%d poison_contains_origin=%d poison_contains_self=%d\n",
                static_cast<int>(poisoned.intersects(unit)), static_cast<int>(unit.intersects(poisoned)),
                static_cast<int>(poisoned.contains(origin)), static_cast<int>(poisoned.contains(poisoned)));
    Bounds2D kept = unit;
    kept.expand(poisoned);
    std::printf("expand_poison_onto_finite unchanged=%d\n",
                static_cast<int>(bits(kept.min_pt.x) == bits(unit.min_pt.x) && bits(kept.min_pt.y) == bits(unit.min_pt.y) &&
                                 bits(kept.max_pt.x) == bits(unit.max_pt.x) && bits(kept.max_pt.y) == bits(unit.max_pt.y) &&
                                 kept.empty == unit.empty));
    Bounds2D one_nan;
    one_nan.empty = false;
    one_nan.min_pt = Point2D{0.0, 0.0};
    one_nan.max_pt = Point2D{qnan, 1.0};
    Bounds2D copied;
    copied.expand(one_nan);
    std::printf("expand_one_nan_corner empty=%d intersects_unit=%d contains_origin=%d max_finite=%d\n",
                static_cast<int>(copied.is_empty()), static_cast<int>(copied.intersects(unit)),
                static_cast<int>(copied.contains(origin)), static_cast<int>(std::isfinite(copied.max_pt.x)));

    const Bounds2D empty;
    const Point2D ec = empty.center();
    std::printf("empty_center x=%a y=%a width=%a height=%a area=%a contains_origin=%d contains_empty=%d intersects_unit=%d\n",
                ec.x, ec.y, empty.width(), empty.height(), empty.area(), static_cast<int>(empty.contains(origin)),
                static_cast<int>(empty.contains(empty)), static_cast<int>(empty.intersects(unit)));
    const Bounds2D point_box(Point2D{0.0, 0.0}, Point2D{0.0, 0.0});
    std::printf("point_box empty=%d width=%a contains_origin=%d contains_tol=%d contains_past=%d\n",
                static_cast<int>(point_box.is_empty()), point_box.width(), static_cast<int>(point_box.contains(origin)),
                static_cast<int>(point_box.contains(Point2D{1e-6, 1e-6})),
                static_cast<int>(point_box.contains(Point2D{past_tol, 0.0})));
    report("center_0p1_0p2_x", Bounds2D(Point2D{0.1, 0.3}, Point2D{0.2, 0.4}).center().x, dd_mul(two_sum(0.1, 0.2), {0.5, 0.0}));
    report("center_0p1_0p2_y", Bounds2D(Point2D{0.1, 0.3}, Point2D{0.2, 0.4}).center().y, dd_mul(two_sum(0.3, 0.4), {0.5, 0.0}));
    const double nmax = std::nextafter(1e8, 2e8);
    report("center_1e8_x", Bounds2D(Point2D{1e8, 0.0}, Point2D{nmax, 1.0}).center().x, dd_mul(two_sum(1e8, nmax), {0.5, 0.0}));
    report("area_1e8", Bounds2D(Point2D{0.0, 0.0}, Point2D{1e8, 1e8}).area(), two_prod(1e8, 1e8));
    report("area_0p1", Bounds2D(Point2D{0.0, 0.0}, Point2D{0.1, 0.1}).area(), two_prod(0.1, 0.1));
    report("width_unit", unit.width(), 1);
    report("height_unit", unit.height(), 1);
    Bounds2D reset_me = unit;
    reset_me.reset();
    std::printf("reset empty=%d minx=%a maxx=%a\n", static_cast<int>(reset_me.is_empty()), reset_me.min_pt.x, reset_me.max_pt.x);

    search_contains_max("0", 0.0);
    search_contains_max("1e8", 1e8);
    search_contains_min("0", 0.0);
    search_contains_min("-1e8", -1e8);
    search_gap("0", 0.0);
    search_gap("1e8", 1e8);
    search_gap("-1e8", -1e8);
    std::printf("contains_nan=%d contains_inf=%d\n", static_cast<int>(unit.contains(Point2D{qnan, 0.0})),
                static_cast<int>(unit.contains(Point2D{pinf, 0.0})));
    const Bounds2D inner(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    const Bounds2D grown(Point2D{-1e-6, -1e-6}, Point2D{1.0 + 1e-6, 1.0 + 1e-6});
    const Bounds2D past_box(Point2D{-past_tol, -past_tol}, Point2D{1.0 + past_tol, 1.0 + past_tol});
    std::printf("contains_box_equal=%d contains_box_at_tol=%d contains_box_past_tol=%d contains_box_empty=%d\n",
                static_cast<int>(unit.contains(inner)), static_cast<int>(unit.contains(grown)),
                static_cast<int>(unit.contains(past_box)), static_cast<int>(unit.contains(empty)));

    ResolveBudget budget;
    const int c0 = static_cast<int>(budget.try_consume(0));
    const std::size_t rem_after_zero = budget.remaining;
    const int ov_after_zero = static_cast<int>(budget.overflow);
    const int c_all = static_cast<int>(budget.try_consume(budget.remaining));
    const std::size_t rem_exact = budget.remaining;
    const int ov_exact = static_cast<int>(budget.overflow);
    const int c_more = static_cast<int>(budget.try_consume(1));
    const int c_zero_when_empty = static_cast<int>(budget.try_consume(0));
    std::printf("budget zero_ok=%d rem_after_zero=%zu ov0=%d exact_ok=%d rem_exact=%zu ov_exact=%d more_ok=%d rem_more=%zu ov_more=%d zero_on_empty=%d ov_sticky=%d\n",
                c0, rem_after_zero, ov_after_zero, c_all, rem_exact, ov_exact, c_more, budget.remaining,
                static_cast<int>(budget.overflow), c_zero_when_empty, static_cast<int>(budget.overflow));
    ResolveBudget mid;
    mid.remaining = 5;
    const int wipe = static_cast<int>(mid.try_consume(6));
    std::printf("budget_wipe ok=%d rem=%zu ov=%d\n", wipe, mid.remaining, static_cast<int>(mid.overflow));
    ResolveBudget budget_max;
    const int huge_c = static_cast<int>(budget_max.try_consume(static_cast<std::size_t>(-1)));
    std::printf("budget_size_max ok=%d rem=%zu ov=%d\n", huge_c, budget_max.remaining, static_cast<int>(budget_max.overflow));
    ResolveBudget sticky;
    sticky.remaining = 0;
    sticky.overflow = true;
    sticky.remaining = 10;
    const int cleared = static_cast<int>(sticky.try_consume(1));
    std::printf("budget_overflow_not_cleared ok=%d rem=%zu ov=%d\n", cleared, sticky.remaining, static_cast<int>(sticky.overflow));

    int name_match = 0;
    int name_miss = 0;
    const char* prefixes[55] = {
        "None", "InvalidCoordinates", "CoordinateOutOfRange", "InvalidRadius", "DegeneratePolyline", "DegenerateArc",
        "InvalidTextHeight", "EmptyLayerName", "DegenerateDimension", "DuplicateEntityId", "UnknownBlock", "InvalidBlockName",
        "DegenerateEllipse", "InvalidEntityId", "ResolveBudgetExceeded", "InvalidEntityType", "UnknownEntity", "BlockInUse",
        "InvalidCallback", "TransactionPartiallyReverted", "UnknownLayer", "LayerLocked", "NestedTransaction", "TransactionActive",
        "NoActiveTransaction", "DegenerateLine", "DegeneratePolygon", "SingularTransform", "InvalidTolerance", "UnknownPattern",
        "InvalidHatchScale", "InvalidDimStyle", "InvalidTextStyle", "InvalidLinetype", "InvalidConstraint", "SelfIntersectingPolygon",
        "BooleanTopologyError", "EntityLimitExceeded", "PersistenceFailed", "InvalidAttributeDefId", "LayerInUse", "InvalidLayerName",
        "InvalidLayerProperty", "InvalidEntityProperty", "InvalidAttributeDef", "DimStyleConflict", "DimPointNotOnLine", "EntityInUse",
        "BlockCycle", "AttributeDefInUse", "HistoryEmpty", "NoIntersection", "OutOfReach", "InvalidSemanticField", "InsertShear"};
    for (unsigned i = 0; i <= 54; ++i) {
        const char* s = to_string(static_cast<KernelError>(i));
        const char* p = prefixes[i];
        bool ok = true;
        for (std::size_t k = 0; p[k] != '\0'; ++k) {
            if (s[k] != p[k]) {
                ok = false;
                break;
            }
        }
        if (ok) {
            ++name_match;
        } else {
            ++name_miss;
            std::printf("to_string_miss i=%u got=%s\n", i, s);
        }
    }
    std::printf("to_string match=%d miss=%d unknown55=%s unknown255=%s oor=%s\n", name_match, name_miss,
                to_string(static_cast<KernelError>(55)), to_string(static_cast<KernelError>(255)),
                to_string(KernelError::CoordinateOutOfRange));

    Polygon2D poly;
    std::printf("poly_default empty=%d size=%zu\n", static_cast<int>(poly.empty()), poly.size());
    poly.add_vertex(Point2D{qnan, 1e9});
    std::printf("poly_add_nan empty=%d size=%zu x_nan=%d x=%a\n", static_cast<int>(poly.empty()), poly.size(),
                static_cast<int>(std::isnan(poly[0].x)), poly[0].x);
    Polygon2D listed{Point2D{1.0, 2.0}, Point2D{3.0, 4.0}, Point2D{-5.0, 6.0}};
    std::printf("poly_init size=%zu x0=%a y2=%a\n", listed.size(), listed[0].x, listed[2].y);
    std::vector<Point2D> raw{Point2D{8.0, 9.0}};
    Polygon2D moved(std::move(raw));
    std::printf("poly_move size=%zu x=%a src_size=%zu\n", moved.size(), moved[0].x, raw.size());

    return 0;
}
