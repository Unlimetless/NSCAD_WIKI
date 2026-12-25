// Reviewer post-fix probe, unit ga-angle-clip-offset batch 1, plan-v1.md.
// Local re-implementation of the plan Q5 replacement bodies (ACT-GEOMETRY-044,
// 045, 046, 047). Prints the post-fix values that the plan and its tests claim.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "math/TrigPayneHanek.hpp"
#include "math/TrigReduce.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <utility>

using namespace nscad::kernel;

namespace {

const char* tf(bool b) noexcept { return b ? "true" : "false"; }

// ---- post-fix normalize_angle (plan Q5) ------------------------------------

void rev_chunk(double& hi, double& lo, double c) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, c, s, e);
    hi = s;
    lo += e;
}

void rev_quarters(int q, double r_hi, double r_lo, double& hi, double& lo) noexcept {
    hi = r_hi;
    lo = r_lo;
    const double qn = static_cast<double>(q);
    rev_chunk(hi, lo, qn * math::detail::PIO2_1);
    rev_chunk(hi, lo, qn * math::detail::PIO2_2);
    rev_chunk(hi, lo, qn * math::detail::PIO2_3);
    rev_chunk(hi, lo, qn * math::detail::PIO2_3T);
    math::detail::two_sum(hi, lo, hi, lo);
}

bool rev_pair_negative(double hi, double lo) noexcept {
    return hi < 0.0 || (hi <= 0.0 && lo < 0.0);
}

bool rev_pair_zero(double hi, double lo) noexcept {
    return !(hi > 0.0 || lo > 0.0 || hi < 0.0 || lo < 0.0);
}

double rev_pair_to_double(double hi, double lo) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, lo, s, e);
    return s + e;
}

double rev_normalize_angle(double rad) noexcept {
    if (!std::isfinite(rad)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (rad >= 0.0 && rad < TWO_PI) {
        return rad;
    }
    if (rad < 0.0 && rad > -TWO_PI) {
        double r = rad + TWO_PI;
        if (r >= TWO_PI) {
            r = 0.0;
        }
        return r;
    }
    const bool neg = rad < 0.0;
    const double ax = std::fabs(rad);
    double r_hi = 0.0;
    double r_lo = 0.0;
    std::int64_t n = 0;
    if (ax > 1048576.0) {
        n = static_cast<std::int64_t>(math::detail::reduce_pio2_large(ax, r_hi, r_lo));
    } else {
        n = math::detail::reduce_pio2(ax, r_hi, r_lo);
    }
    const int q = static_cast<int>(n % 4);
    double hi = 0.0;
    double lo = 0.0;
    rev_quarters(q, r_hi, r_lo, hi, lo);
    double out = 0.0;
    if (!neg) {
        if (rev_pair_negative(hi, lo)) {
            rev_quarters(4, hi, lo, hi, lo);
        }
        out = rev_pair_to_double(hi, lo);
    } else if (rev_pair_zero(hi, lo)) {
        out = 0.0;
    } else if (rev_pair_negative(hi, lo)) {
        double nhi = 0.0;
        double nlo = 0.0;
        math::detail::two_sum(-hi, -lo, nhi, nlo);
        out = rev_pair_to_double(nhi, nlo);
    } else {
        double thi = 0.0;
        double tlo = 0.0;
        rev_quarters(4, 0.0, 0.0, thi, tlo);
        double s1 = 0.0;
        double e1 = 0.0;
        math::detail::two_sum(thi, -hi, s1, e1);
        double s2 = 0.0;
        double e2 = 0.0;
        math::detail::two_sum(tlo, -lo, s2, e2);
        double s3 = 0.0;
        double e3 = 0.0;
        math::detail::two_sum(s1, s2, s3, e3);
        double mhi = 0.0;
        double mlo = 0.0;
        math::detail::two_sum(s3, e1 + e2 + e3, mhi, mlo);
        out = rev_pair_to_double(mhi, mlo);
    }
    if (out >= TWO_PI) {
        out = 0.0;
    }
    if (out < 0.0) {
        out = 0.0;
    }
    return out;
}

// ---- post-fix clip_line_to_box (plan Q5) -----------------------------------

struct RevClip {
    bool hit;
    Point2D enter;
    Point2D leave;
};

bool rev_pt_finite(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

RevClip rev_clip_line_to_box(const Point2D& p1, const Point2D& p2, const Bounds2D& box) noexcept {
    const RevClip none{false, {0.0, 0.0}, {0.0, 0.0}};
    if (!rev_pt_finite(p1) || !rev_pt_finite(p2) || !rev_pt_finite(box.min_pt) || !rev_pt_finite(box.max_pt)) {
        return none;
    }
    if (box.is_empty()) {
        return none;
    }
    const double xmin = box.min_pt.x;
    const double xmax = box.max_pt.x;
    const double ymin = box.min_pt.y;
    const double ymax = box.max_pt.y;
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    double t0 = 0.0;
    double t1 = 1.0;
    auto clip_edge = [&](double p, double q) noexcept -> bool {
        if (policy::is_zero(p)) {
            if (q < 0.0) return false;
        } else if (p < 0.0) {
            const double t = q / p;
            if (t > t1) return false;
            if (t > t0) t0 = t;
        } else {
            const double t = q / p;
            if (t < t0) return false;
            if (t < t1) t1 = t;
        }
        return true;
    };
    if (!clip_edge(-dx, p1.x - xmin)) return none;
    if (!clip_edge(dx, xmax - p1.x)) return none;
    if (!clip_edge(-dy, p1.y - ymin)) return none;
    if (!clip_edge(dy, ymax - p1.y)) return none;
    Point2D enter{p1.x + t0 * dx, p1.y + t0 * dy};
    Point2D leave{p1.x + t1 * dx, p1.y + t1 * dy};
    enter.x = std::clamp(enter.x, xmin, xmax);
    enter.y = std::clamp(enter.y, ymin, ymax);
    leave.x = std::clamp(leave.x, xmin, xmax);
    leave.y = std::clamp(leave.y, ymin, ymax);
    if (!rev_pt_finite(enter) || !rev_pt_finite(leave)) {
        return none;
    }
    return RevClip{true, enter, leave};
}

// ---- post-fix extend_segment (plan Q5) -------------------------------------

std::pair<Point2D, Point2D> rev_extend_segment(const Point2D& p1, const Point2D& p2,
                                               double d1, double d2) noexcept {
    const Point2D v = p2 - p1;
    const double len = v.length();
    if (!std::isfinite(len)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {Point2D{nan, nan}, Point2D{nan, nan}};
    }
    if (policy::is_zero(len)) {
        return {p1, p2};
    }
    const Point2D u = v / len;
    return {p1 - u * d1, p2 + u * d2};
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();

    struct NaCase {
        const char* id;
        double x;
    };
    const NaCase na_cases[] = {
        {"two_pi", TWO_PI},
        {"four_pi", 2.0 * TWO_PI},
        {"neg_two_pi", -TWO_PI},
        {"neg_four_pi", -2.0 * TWO_PI},
        {"three_two_pi", 3.0 * TWO_PI},
        {"two_half_pi", 2.5 * PI},
        {"one_e6", 1.0e6},
        {"pow20", 1048576.0},
        {"pow20_plus", 1048577.0},
        {"one_e7", 1.0e7},
        {"neg_one_e7", -1.0e7},
        {"one_e8", 1.0e8},
        {"neg_one_e8", -1.0e8},
        {"one_e300", 1.0e300},
        {"neg_one_e300", -1.0e300},
        {"in_half_pi", 0.5 * PI},
        {"in_neg_pi", -PI},
        {"in_tiny_neg", -1.0e-17},
        {"in_zero", 0.0},
        {"nonfinite_nan", nan},
        {"nonfinite_inf", inf},
        {"nonfinite_ninf", -inf},
    };
    for (const NaCase& c : na_cases) {
        const double out = rev_normalize_angle(c.x);
        std::printf("na id=%s x=%.17g out=%.17g\n", c.id, c.x, out);
    }

    // ---- clip_line_to_box ----
    const Bounds2D unit_box(Point2D{-1.0, -1.0}, Point2D{1.0, 1.0});
    {
        const RevClip r = rev_clip_line_to_box(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0}, unit_box);
        std::printf("clip dbl_max_span p1x=%.17g p2x=%.17g intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    -dmax, dmax, tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        Bounds2D b(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
        b.min_pt.x = nan;
        const RevClip r = rev_clip_line_to_box(Point2D{-1.0, 5.0}, Point2D{11.0, 5.0}, b);
        std::printf("clip nan_box_minx intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        Bounds2D b(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
        b.min_pt.x = inf;
        const RevClip r = rev_clip_line_to_box(Point2D{-1.0, 5.0}, Point2D{11.0, 5.0}, b);
        std::printf("clip inf_box_minx intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        Bounds2D b(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
        b.min_pt.x = -inf;
        const RevClip r = rev_clip_line_to_box(Point2D{-1.0, 5.0}, Point2D{11.0, 5.0}, b);
        std::printf("clip ninf_box_minx intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        const RevClip r = rev_clip_line_to_box(Point2D{nan, 5.0}, Point2D{5.0, 5.0},
                                               Bounds2D(Point2D{0.0, 0.0}, Point2D{10.0, 10.0}));
        std::printf("clip nan_p1 intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        const RevClip r = rev_clip_line_to_box(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0}, unit_box);
        std::printf("clip finite_span intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        const double mc = policy::MAX_COORDINATE;
        const Bounds2D box(Point2D{-mc, -mc}, Point2D{mc, mc});
        const RevClip r = rev_clip_line_to_box(Point2D{-mc, 0.0}, Point2D{mc, 0.0}, box);
        std::printf("clip maxcoord_span enter_x=%.17g exit_x=%.17g intersects=%s\n",
                    r.enter.x, r.leave.x, tf(r.hit));
    }
    {
        const Bounds2D box(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
        const Point2D p1{0.0, 5.0};
        const Point2D p2{5.0e-7, 5.0};
        const RevClip r = rev_clip_line_to_box(p1, p2, box);
        std::printf("clip short_dx dx=%.17g intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    p2.x - p1.x, tf(r.hit), r.enter.x, r.leave.x);
    }
    {
        const Bounds2D box(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
        const Point2D p1{0.0, 5.0};
        const Point2D p2{1.5e-6, 5.0};
        const RevClip r = rev_clip_line_to_box(p1, p2, box);
        std::printf("clip above_dx dx=%.17g intersects=%s enter_x=%.17g exit_x=%.17g\n",
                    p2.x - p1.x, tf(r.hit), r.enter.x, r.leave.x);
    }

    // ---- extend_segment ----
    {
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{dmax, 0.0}, 1.0, 1.0);
        std::printf("ext dbl_max_len ax=%.17g ay=%.17g bx=%.17g by=%.17g\n",
                    e.first.x, e.first.y, e.second.x, e.second.y);
    }
    {
        const auto e = rev_extend_segment(Point2D{nan, 0.0}, Point2D{10.0, 0.0}, 1.0, 1.0);
        std::printf("ext nan_p1 ax=%.17g bx=%.17g\n", e.first.x, e.second.x);
    }
    {
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{inf, 0.0}, 1.0, 1.0);
        std::printf("ext inf_p2 ax=%.17g bx=%.17g\n", e.first.x, e.second.x);
    }
    {
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0}, 1.0, 1.0);
        std::printf("ext short_len len=%.17g ax=%.17g bx=%.17g\n", 5.0e-7, e.first.x, e.second.x);
    }
    {
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{1.0e-6, 0.0}, 1.0, 1.0);
        std::printf("ext eps_len len=%.17g ax=%.17g bx=%.17g\n", 1.0e-6, e.first.x, e.second.x);
    }
    {
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{1.5e-6, 0.0}, 1.0, 1.0);
        std::printf("ext above_len len=%.17g ax=%.17g bx=%.17g\n", 1.5e-6, e.first.x, e.second.x);
    }
    {
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 1.0, 2.0);
        std::printf("ext ok_len len=%.17g ax=%.17g bx=%.17g\n", 10.0, e.first.x, e.second.x);
    }
    {
        const double mc = policy::MAX_COORDINATE;
        const auto e = rev_extend_segment(Point2D{0.0, 0.0}, Point2D{mc, 0.0}, 1.0, 1.0);
        std::printf("ext maxcoord_len len=%.17g ax=%.17g bx=%.17g\n", mc, e.first.x, e.second.x);
    }
    return 0;
}
