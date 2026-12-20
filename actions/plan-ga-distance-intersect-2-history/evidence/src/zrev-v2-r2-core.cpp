#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();
const double DMAX = std::numeric_limits<double>::max();

int preserved(const Point2D& h) {
    const bool fin = std::isfinite(h.x) && std::isfinite(h.y);
    const bool same = !(h.x < 7.0) && !(h.x > 7.0) && !(h.y < 7.0) && !(h.y > 7.0);
    return (fin && same) ? 1 : 0;
}

void il(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    Point2D hit{7.0, 7.0};
    const bool ok = Geometry::intersect_lines(p1, p2, p3, p4, hit);
    std::printf("%s ok=%d hit=(%.17g,%.17g) preserved=%d\n", tag, ok ? 1 : 0, hit.x, hit.y, preserved(hit));
}

void iseg(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    Point2D hit{7.0, 7.0};
    const bool ok = Geometry::intersect_segments(p1, p2, p3, p4, hit);
    std::printf("%s ok=%d hit=(%.17g,%.17g) preserved=%d\n", tag, ok ? 1 : 0, hit.x, hit.y, preserved(hit));
}

void ov(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    const bool r = Geometry::segments_overlap(p1, p2, p3, p4);
    std::printf("%s %d\n", tag, r ? 1 : 0);
}

void param(const char* tag, double t, double len) {
    const bool on = detail::param_on_segment(t, len);
    std::printf("%s t=%.17g len=%.17g on=%d\n", tag, t, len, on ? 1 : 0);
}

double tparam(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const Point2D d31 = p3 - p1;
    return d31.cross(d2) / det;
}
} // namespace

int main() {
    // intersect_lines
    il("il_nan_bypass", Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0});
    il("il_overflow_write", Point2D{1e308, 0.0}, Point2D{1e308, 1.0}, Point2D{0.0, 0.0}, Point2D{1.0, 2.0});
    il("il_nan_p1", Point2D{NaN, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0});
    il("il_parallel", Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{1.0, 0.0}, Point2D{3.0, 2.0});
    il("il_diag", Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0});
    {
        Point2D p1{0.0, 0.0};
        const bool ok = Geometry::intersect_lines(p1, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, p1);
        std::printf("il_alias_p1 ok=%d hit=(%.17g,%.17g)\n", ok ? 1 : 0, p1.x, p1.y);
    }
    il("il_dmax_cross", Point2D{-DMAX, 0.0}, Point2D{DMAX, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    il("il_env_cross", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});

    // intersect_segments
    iseg("is_nan_bypass", Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0});
    iseg("is_dmax_cross", Point2D{-DMAX, 0.0}, Point2D{DMAX, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    iseg("is_env_cross", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    iseg("is_dmax_p2", Point2D{-1.0, 0.0}, Point2D{DMAX, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    iseg("is_1e6_miss_start", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0});
    iseg("is_1e6_miss_end", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0});
    iseg("is_0p1_half_um", Point2D{0.0, 0.0}, Point2D{0.1, 0.0}, Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0});
    iseg("is_1e8_miss_end", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE + 0.5, -1.0}, Point2D{MAX_COORDINATE + 0.5, 1.0});
    iseg("is_10km_5mm", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0});
    iseg("is_1m_half_um", Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0});
    iseg("is_unit_cross", Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});
    iseg("is_endpoint_touch", Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 2.0});
    iseg("is_t_junction", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{5.0, 5.0});
    iseg("is_zero_on_seg", Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{1.0, 1.0}, Point2D{1.0, 1.0});
    iseg("is_zero_on_horiz", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{5.0, 0.0});
    iseg("is_zero_at_end", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{10.0, 0.0}, Point2D{10.0, 0.0});
    iseg("is_short_5e7_cross", Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0});
    iseg("is_collinear_overlap", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0});

    // segments_overlap
    ov("ov_short_5e7", Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0});
    ov("ov_collinear_overlap", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0});
    ov("ov_finite", Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, 0.0});
    const Point2D a1{0.0, 0.0};
    const Point2D a2{4.0, 0.0};
    const Point2D b1{2.0, 0.0};
    const Point2D b2{3.0, 0.0};
    ov("ov_nan_p1x", Point2D{NaN, 0.0}, a2, b1, b2);
    ov("ov_nan_p1y", Point2D{0.0, NaN}, a2, b1, b2);
    ov("ov_nan_p2x", a1, Point2D{NaN, 0.0}, b1, b2);
    ov("ov_nan_p2y", a1, Point2D{4.0, NaN}, b1, b2);
    ov("ov_nan_p3x", a1, a2, Point2D{NaN, 0.0}, b2);
    ov("ov_nan_p3y", a1, a2, Point2D{2.0, NaN}, b2);
    ov("ov_nan_p4x", a1, a2, b1, Point2D{NaN, 0.0});
    ov("ov_nan_p4y", a1, a2, b1, Point2D{3.0, NaN});
    ov("ov_inf_p1x", Point2D{Inf, 0.0}, a2, b1, b2);
    ov("ov_ninf_p1x", Point2D{-Inf, 0.0}, a2, b1, b2);
    ov("ov_inf_p2x", a1, Point2D{Inf, 0.0}, b1, b2);
    ov("ov_ninf_p2x", a1, Point2D{-Inf, 0.0}, b1, b2);
    ov("ov_inf_p3x", a1, a2, Point2D{Inf, 0.0}, b2);
    ov("ov_ninf_p3x", a1, a2, Point2D{-Inf, 0.0}, b2);
    ov("ov_inf_p4x", a1, a2, b1, Point2D{Inf, 0.0});
    ov("ov_ninf_p4x", a1, a2, b1, Point2D{-Inf, 0.0});
    ov("ov_inf_p1y", Point2D{0.0, Inf}, a2, b1, b2);
    ov("ov_inf_p2y", a1, Point2D{4.0, Inf}, b1, b2);
    ov("ov_inf_p3y", a1, a2, Point2D{2.0, Inf}, b2);
    ov("ov_inf_p4y", a1, a2, b1, Point2D{3.0, Inf});
    ov("ov_ninf_p1y", Point2D{0.0, -Inf}, a2, b1, b2);
    ov("ov_ninf_p2y", a1, Point2D{4.0, -Inf}, b1, b2);
    ov("ov_ninf_p3y", a1, a2, Point2D{2.0, -Inf}, b2);
    ov("ov_ninf_p4y", a1, a2, b1, Point2D{3.0, -Inf});
    ov("ov_100_1_ab", Point2D{0.0, 0.0}, Point2D{100.0, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8});
    ov("ov_100_1_ba", Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{100.0, 0.0});
    ov("ov_1e6_1_ab", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8});
    ov("ov_1e6_1_ba", Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{1e6, 0.0});
    ov("ov_10m_near_ab", Point2D{10.0, 0.0}, Point2D{0.0, 0.0}, Point2D{0.0, 5e-7}, Point2D{10.0, 5e-7 + 1e-8});
    ov("ov_10m_near_ba", Point2D{0.0, 5e-7}, Point2D{10.0, 5e-7 + 1e-8}, Point2D{10.0, 0.0}, Point2D{0.0, 0.0});
    ov("ov_touch", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{10.0, 0.0}, Point2D{20.0, 0.0});
    ov("ov_touch_rev", Point2D{10.0, 0.0}, Point2D{20.0, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    ov("ov_disjoint", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{12.0, 0.0}, Point2D{20.0, 0.0});
    ov("ov_parallel_sep", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{0.0, 5.0}, Point2D{10.0, 5.0});
    ov("ov_corner", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{0.0, 0.0}, Point2D{0.0, 10.0});
    ov("ov_gap_5mm_10km", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0});
    ov("ov_gap_half_um_10km", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.0000005, 0.0}, Point2D{20000.0, 0.0});
    ov("ov_opp_dmax", Point2D{-DMAX, 0.0}, Point2D{DMAX, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0});
    ov("ov_dmax_far", Point2D{-DMAX, 0.0}, Point2D{DMAX, 0.0}, Point2D{1e300, 0.0}, Point2D{2e300, 0.0});
    ov("ov_dmax_end", Point2D{-1.0, 0.0}, Point2D{DMAX, 0.0}, Point2D{0.0, 0.0}, Point2D{0.5, 0.0});
    ov("ov_env_span", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0});
    ov("ov_signed_zero", Point2D{-0.0, 0.0}, Point2D{10.0, -0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0});
    ov("ov_neg", Point2D{-20.0, -5.0}, Point2D{-10.0, -5.0}, Point2D{-15.0, -5.0}, Point2D{-5.0, -5.0});

    // param_on_segment on the kernel parameters of the window cases
    param("param_1e6_miss_start", tparam(Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}), 1e6);
    param("param_1e6_miss_end", tparam(Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}), 1e6);
    param("param_1e8_miss_end", tparam(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE + 0.5, -1.0}, Point2D{MAX_COORDINATE + 0.5, 1.0}), 2.0 * MAX_COORDINATE);
    param("param_10km_5mm", tparam(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}), 10000.0);
    param("param_0p1_half_um", tparam(Point2D{0.0, 0.0}, Point2D{0.1, 0.0}, Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0}), 0.1);
    param("param_1m_half_um", tparam(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}), 1.0);
    param("param_zero_len", 0.5, 0.0);

    // rings_meet fallback distances
    {
        const Point2D p1{0.0, 0.0};
        const Point2D p2{1e6, 0.0};
        const Point2D q1{-0.5, -1.0};
        const Point2D q2{-0.5, 1.0};
        iseg("hatch_0p5_cross", p1, p2, q1, q2);
        std::printf("hatch_0p5_d_p1=%.17g hatch_0p5_d_q1=%.17g\n", Geometry::distance_to_segment(p1, q1, q2), Geometry::distance_to_segment(q1, p1, p2));
        std::printf("hatch_0p5_d_p2=%.17g hatch_0p5_d_q2=%.17g\n", Geometry::distance_to_segment(p2, q1, q2), Geometry::distance_to_segment(q2, p1, p2));
    }
    {
        const Point2D p1{0.0, 0.0};
        const Point2D p2{10.0, 0.0};
        const Point2D q1{20.0, 1.0};
        const Point2D q2{10.0, 5e-7};
        iseg("hatch_end_only_cross", p1, p2, q1, q2);
        std::printf("hatch_end_only_d_p1=%.17g hatch_end_only_d_q1=%.17g\n", Geometry::distance_to_segment(p1, q1, q2), Geometry::distance_to_segment(q1, p1, p2));
        std::printf("hatch_end_only_d_p2=%.17g hatch_end_only_d_q2=%.17g\n", Geometry::distance_to_segment(p2, q1, q2), Geometry::distance_to_segment(q2, p1, p2));
    }
    std::printf("GEOMETRIC_EPS=%.17g MAX_COORDINATE=%.17g\n", policy::GEOMETRIC_EPS, policy::MAX_COORDINATE);
    return 0;
}
