// Independent reviewer probe, ga-distance-intersect batch 2 (zrev-v1-measure).
// Written from plan-v1.md claims only; no planner driver was copied.
#include "kernel.h"
#include "internal/tolerance.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {

void num(char* buf, std::size_t n, double v) {
    if (std::isnan(v)) { std::snprintf(buf, n, "nan"); return; }
    if (std::isinf(v)) { std::snprintf(buf, n, v > 0.0 ? "inf" : "-inf"); return; }
    std::snprintf(buf, n, "%.17g", v);
}

void show(const char* tag, bool ok, const Point2D& h) {
    char bx[64];
    char by[64];
    num(bx, sizeof bx, h.x);
    num(by, sizeof by, h.y);
    const int kept = (std::abs(h.x - 7.0) <= 0.0 && std::abs(h.y - 7.0) <= 0.0) ? 1 : 0;
    std::printf("%s ok=%d x=%s y=%s preserved=%d\n", tag, ok ? 1 : 0, bx, by, kept);
}

void ov(const char* tag, bool v) { std::printf("%s overlap=%s\n", tag, v ? "true" : "false"); }

void par(const char* tag, double t, double len) {
    char bt[64];
    num(bt, sizeof bt, t);
    std::printf("%s t=%s on=%d\n", tag, bt, detail::param_on_segment(t, len) ? 1 : 0);
}

} // namespace

int main() {
    volatile double vnan = std::numeric_limits<double>::quiet_NaN();
    volatile double vinf = std::numeric_limits<double>::infinity();
    const double nan_v = vnan;
    const double inf_v = vinf;
    const double dmax = std::numeric_limits<double>::max();
    const double env = MAX_COORDINATE;

    Point2D h{7.0, 7.0};
    bool ok = Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                        Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, h);
    show("il_ovf_nan", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1e308, 1.0},
                                   Point2D{0.0, 0.0}, Point2D{1.0, 2.0}, h);
    show("il_ovf_inf", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_lines(Point2D{nan_v, 0.0}, Point2D{2.0, 2.0},
                                   Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, h);
    show("il_nan_p1", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                   Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, h);
    show("il_parallel", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                      Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, h);
    show("is_ovf_nan", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                   Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, h);
    show("il_diag", ok, h);

    Point2D alias{0.0, 0.0};
    ok = Geometry::intersect_lines(alias, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, alias);
    show("il_alias_p1", ok, alias);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_lines(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                   Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, h);
    show("il_dmax_cross", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                      Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, h);
    show("is_dmax_cross", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0},
                                      Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, h);
    show("is_dmax_p2", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_lines(Point2D{-env, 0.0}, Point2D{env, 0.0},
                                   Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, h);
    show("il_env_cross", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{-env, 0.0}, Point2D{env, 0.0},
                                      Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, h);
    show("is_env_cross", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                      Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, h);
    show("is_1e6_miss_start", ok, h);
    par("param_1e6_miss_start", -0.5 / 1e6, 1e6);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                      Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, h);
    show("is_1e6_miss_end", ok, h);
    par("param_1e6_miss_end", 1000000.5 / 1e6, 1e6);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.1, 0.0},
                                      Point2D{0.1000005, -1.0}, Point2D{0.1000005, 1.0}, h);
    show("is_0p1_half_um", ok, h);
    par("param_0p1_half_um", 0.1000005 / 0.1, 0.1);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{-env, 0.0}, Point2D{env, 0.0},
                                      Point2D{env + 0.5, -1.0}, Point2D{env + 0.5, 1.0}, h);
    show("is_1e8_miss_end", ok, h);
    par("param_1e8_miss_end", (2.0 * env + 0.5) / (2.0 * env), 2.0 * env);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                      Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, h);
    show("is_10km_5mm", ok, h);
    par("param_10km_5mm", -0.005 / 10000.0, 10000.0);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                      Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}, h);
    show("is_1m_half_um", ok, h);
    par("param_1m_half_um", -5e-7, 1.0);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 5.0}, Point2D{10.0, 5.0},
                                      Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, h);
    show("is_unit_cross", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 0.0},
                                      Point2D{2.0, 0.0}, Point2D{2.0, 2.0}, h);
    show("is_endpoint_touch", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                      Point2D{5.0, 0.0}, Point2D{5.0, 5.0}, h);
    show("is_t_junction", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{1.0, 1.0}, Point2D{1.0, 1.0},
                                      Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, h);
    show("is_zero_on_diag", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{1.0, 0.0}, Point2D{1.0, 0.0},
                                      Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, h);
    show("is_zero_on_horiz", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.0, 0.0},
                                      Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, h);
    show("is_zero_at_end", ok, h);

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0},
                                      Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}, h);
    show("is_short_5e7", ok, h);
    ov("ov_short_5e7", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0},
                                                  Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}));

    h = Point2D{7.0, 7.0};
    ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                      Point2D{2.0, 0.0}, Point2D{3.0, 0.0}, h);
    show("is_collinear_overlap", ok, h);
    ov("ov_collinear_overlap", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                         Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));

    par("param_zero_len", 0.5, 0.0);

    ov("ov_finite", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_nan_p1x", Geometry::segments_overlap(Point2D{nan_v, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_nan_p1y", Geometry::segments_overlap(Point2D{0.0, nan_v}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_nan_p2x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{nan_v, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_nan_p2y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, nan_v},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_nan_p3x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{nan_v, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_nan_p3y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, nan_v}, Point2D{3.0, 0.0}));
    ov("ov_nan_p4x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{nan_v, 0.0}));
    ov("ov_nan_p4y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, nan_v}));
    ov("ov_inf_p1x", Geometry::segments_overlap(Point2D{inf_v, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_inf_p2x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{inf_v, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_inf_p3x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{inf_v, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_inf_p4x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{inf_v, 0.0}));
    ov("ov_inf_p3y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, inf_v}, Point2D{3.0, 0.0}));
    ov("ov_inf_p4y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, inf_v}));

    ov("ov_100_1_ab", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                                Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ov("ov_100_1_ba", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                                Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    ov("ov_1e6_1_ab", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                                Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ov("ov_1e6_1_ba", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                                Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
    ov("ov_touch", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                             Point2D{10.0, 0.0}, Point2D{20.0, 0.0}));
    ov("ov_disjoint", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                Point2D{12.0, 0.0}, Point2D{20.0, 0.0}));
    ov("ov_gap_5mm", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                               Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0}));
    ov("ov_gap_half_um", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                                  Point2D{10000.0000005, 0.0}, Point2D{20000.0, 0.0}));
    ov("ov_env", Geometry::segments_overlap(Point2D{-env, 0.0}, Point2D{env, 0.0},
                                           Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    ov("ov_dmax_end", Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0},
                                                Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
    ov("ov_opp_dmax", Geometry::segments_overlap(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    ov("ov_10m_near", Geometry::segments_overlap(Point2D{0.0, -4.0}, Point2D{10.0, -4.0},
                                                Point2D{0.0, -4.0 + 1e-6}, Point2D{10.0, -4.0 + 1e-6}));

    // rings_meet fallback distances for the 1e6 end miss (HatchLoops.cpp:35-37).
    const double fb_a = Geometry::distance_to_segment(Point2D{0.0, 0.0}, Point2D{1000000.5, -1.0},
                                                      Point2D{1000000.5, 1.0});
    const double fb_b = Geometry::distance_to_segment(Point2D{1000000.5, -1.0}, Point2D{0.0, 0.0},
                                                      Point2D{1e6, 0.0});
    char fa[64];
    char fb[64];
    num(fa, sizeof fa, fb_a);
    num(fb, sizeof fb, fb_b);
    std::printf("fallback_1e6_end d_p1_to_b=%s d_q1_to_a=%s\n", fa, fb);

    // Post-fix clamp values of the plan's new-test expectations, computed exactly here.
    {
        const Point2D a{0.0, 0.0};
        const Point2D b{0.1, 0.0};
        const Point2D r = a + (b - a) * 1.0;
        show("postfix_0p1_clamped_hit", true, r);
    }
    {
        const Point2D a{0.0, 0.0};
        const Point2D b{1.0, 0.0};
        const Point2D r = a + (b - a) * 0.0;
        show("postfix_1m_clamped_hit", true, r);
    }

    char ge[64];
    char mc[64];
    num(ge, sizeof ge, policy::GEOMETRIC_EPS);
    num(mc, sizeof mc, MAX_COORDINATE);
    std::printf("consts GEOMETRIC_EPS=%s MAX_COORDINATE=%s\n", ge, mc);
    return 0;
}
