#include "kernel.h"
#include "internal/tolerance.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
volatile double vnan = std::numeric_limits<double>::quiet_NaN();
volatile double vinf = std::numeric_limits<double>::infinity();
volatile double vmax = std::numeric_limits<double>::max();
}

static void show(const char* tag, bool ok, const Point2D& hit) {
    std::printf("%s ret=%d hit=(%.17g, %.17g)\n", tag, ok ? 1 : 0, hit.x, hit.y);
}

static void seg(const char* tag, const Point2D& p1, const Point2D& p2,
                const Point2D& p3, const Point2D& p4) {
    Point2D hit{7.0, 7.0};
    const bool ok = Geometry::intersect_segments(p1, p2, p3, p4, hit);
    show(tag, ok, hit);
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();
    const Point2D d31 = p3 - p1;
    const double t = d31.cross(d2) / det;
    const double u = d31.cross(d1) / det;
    std::printf("  t=%.17g u=%.17g len1=%.17g len2=%.17g on_t=%d on_u=%d\n",
                t, u, len1, len2,
                detail::param_on_segment(t, len1) ? 1 : 0,
                detail::param_on_segment(u, len2) ? 1 : 0);
}

static void ovl(const char* tag, const Point2D& p1, const Point2D& p2,
                const Point2D& p3, const Point2D& p4) {
    const bool a = Geometry::segments_overlap(p1, p2, p3, p4);
    const bool b = Geometry::segments_overlap(p3, p4, p1, p2);
    std::printf("%s fwd=%d rev=%d\n", tag, a ? 1 : 0, b ? 1 : 0);
}

int main() {
    // ---- item 2: output preservation on intersect_lines failure
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                                  Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit);
        show("il_overflow_a", ok, hit);
    }
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1e308, 1.0},
                                                  Point2D{0.0, 0.0}, Point2D{1.0, 2.0}, hit);
        show("il_overflow_b", ok, hit);
    }
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{vnan, 0.0}, Point2D{2.0, 2.0},
                                                  Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit);
        show("il_nan_p1x", ok, hit);
    }
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                  Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, hit);
        show("il_parallel", ok, hit);
    }
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_segments(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                                     Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit);
        show("is_nanbypass", ok, hit);
    }
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                                  Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit);
        show("il_diagonal", ok, hit);
    }
    {
        Point2D p1{0.0, 0.0};
        const bool ok = Geometry::intersect_lines(p1, Point2D{2.0, 2.0},
                                                  Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, p1);
        show("il_alias_p1", ok, p1);
    }
    // ---- item 3: envelope
    {
        const double dmax = vmax;
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                  Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        show("il_dmax_cross", ok, hit);
        hit = Point2D{7.0, 7.0};
        const bool ok2 = Geometry::intersect_segments(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                      Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        show("is_dmax_cross", ok2, hit);
        hit = Point2D{7.0, 7.0};
        const bool ok3 = Geometry::intersect_segments(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0},
                                                      Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        show("is_dmax_start", ok3, hit);
        hit = Point2D{7.0, 7.0};
        const bool ok4 = Geometry::intersect_lines(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
                                                   Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        show("il_env_cross", ok4, hit);
        hit = Point2D{7.0, 7.0};
        const bool ok5 = Geometry::intersect_segments(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
                                                      Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        show("is_env_cross", ok5, hit);
    }
    // ---- item 4: length-scaled window
    seg("is_miss_1e6_start", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0});
    seg("is_miss_1e6_end", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0});
    seg("is_miss_env_end", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
        Point2D{MAX_COORDINATE + 0.5, -1.0}, Point2D{MAX_COORDINATE + 0.5, 1.0});
    seg("is_miss_10km", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0});
    seg("is_miss_0p1", Point2D{0.0, 0.0}, Point2D{0.1, 0.0}, Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0});
    seg("is_miss_1m", Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0});
    seg("is_unit_cross", Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});
    std::printf("param_on_segment(0.5, 0.0)=%d\n", detail::param_on_segment(0.5, 0.0) ? 1 : 0);
    std::printf("param_on_segment(1.000005, 0.1)=%d\n", detail::param_on_segment(1.000005, 0.1) ? 1 : 0);
    std::printf("param_on_segment(-5e-7, 1.0)=%d\n", detail::param_on_segment(-5e-7, 1.0) ? 1 : 0);
    // ---- item 5: degeneracy
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.0, 0.0},
                                                     Point2D{1.0, 1.0}, Point2D{2.0, 2.0}, hit);
        show("is_zero_len", ok, hit);
        seg("is_short_cross", Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0});
        ovl("ovl_short_pair", Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0});
        ovl("ovl_collinear_overlap", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0});
    }
    // ---- item 6: non-finite overlap
    {
        const Point2D a1{0.0, 0.0};
        const Point2D a2{4.0, 0.0};
        const Point2D b1{2.0, 0.0};
        const Point2D b2{3.0, 0.0};
        const double nan = vnan;
        const double inf = vinf;
        std::printf("ovl_finite=%d\n", Geometry::segments_overlap(a1, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_nan_p1x=%d\n", Geometry::segments_overlap(Point2D{nan, 0.0}, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_nan_p1y=%d\n", Geometry::segments_overlap(Point2D{0.0, nan}, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_nan_p2x=%d\n", Geometry::segments_overlap(a1, Point2D{nan, 0.0}, b1, b2) ? 1 : 0);
        std::printf("ovl_nan_p2y=%d\n", Geometry::segments_overlap(a1, Point2D{4.0, nan}, b1, b2) ? 1 : 0);
        std::printf("ovl_nan_p3x=%d\n", Geometry::segments_overlap(a1, a2, Point2D{nan, 0.0}, b2) ? 1 : 0);
        std::printf("ovl_nan_p3y=%d\n", Geometry::segments_overlap(a1, a2, Point2D{2.0, nan}, b2) ? 1 : 0);
        std::printf("ovl_nan_p4x=%d\n", Geometry::segments_overlap(a1, a2, b1, Point2D{nan, 0.0}) ? 1 : 0);
        std::printf("ovl_nan_p4y=%d\n", Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, nan}) ? 1 : 0);
        std::printf("ovl_pinf_p1x=%d\n", Geometry::segments_overlap(Point2D{inf, 0.0}, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_ninf_p1x=%d\n", Geometry::segments_overlap(Point2D{-inf, 0.0}, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_pinf_p2x=%d\n", Geometry::segments_overlap(a1, Point2D{inf, 0.0}, b1, b2) ? 1 : 0);
        std::printf("ovl_ninf_p2x=%d\n", Geometry::segments_overlap(a1, Point2D{-inf, 0.0}, b1, b2) ? 1 : 0);
        std::printf("ovl_pinf_p3x=%d\n", Geometry::segments_overlap(a1, a2, Point2D{inf, 0.0}, b2) ? 1 : 0);
        std::printf("ovl_ninf_p3x=%d\n", Geometry::segments_overlap(a1, a2, Point2D{-inf, 0.0}, b2) ? 1 : 0);
        std::printf("ovl_pinf_p4x=%d\n", Geometry::segments_overlap(a1, a2, b1, Point2D{inf, 0.0}) ? 1 : 0);
        std::printf("ovl_ninf_p4x=%d\n", Geometry::segments_overlap(a1, a2, b1, Point2D{-inf, 0.0}) ? 1 : 0);
        std::printf("ovl_pinf_p1y=%d\n", Geometry::segments_overlap(Point2D{0.0, inf}, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_pinf_p2y=%d\n", Geometry::segments_overlap(a1, Point2D{4.0, inf}, b1, b2) ? 1 : 0);
        std::printf("ovl_pinf_p3y=%d\n", Geometry::segments_overlap(a1, a2, Point2D{2.0, inf}, b2) ? 1 : 0);
        std::printf("ovl_pinf_p4y=%d\n", Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, inf}) ? 1 : 0);
        std::printf("ovl_ninf_p1y=%d\n", Geometry::segments_overlap(Point2D{0.0, -inf}, a2, b1, b2) ? 1 : 0);
        std::printf("ovl_ninf_p4y=%d\n", Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, -inf}) ? 1 : 0);
    }
    // ---- item 7: swap symmetry
    {
        const Point2D A1{0.0, 0.0};
        const Point2D A2{100.0, 0.0};
        const Point2D B1{0.0, 0.0};
        const Point2D B2{1.0, 5e-8};
        ovl("ovl_100_1", A1, A2, B1, B2);
        const Point2D d1 = A2 - A1;
        const Point2D d2 = B2 - B1;
        std::printf("  dist4_fwd=%.17g dist4_rev=%.17g\n",
                    std::abs((B2 - A1).cross(d1)) / d1.length(),
                    std::abs((A2 - B1).cross(d2)) / d2.length());
        ovl("ovl_1e6_1", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, B1, B2);
        const Point2D e1 = Point2D{1e6, 0.0} - Point2D{0.0, 0.0};
        std::printf("  dist4_fwd=%.17g dist4_rev=%.17g\n",
                    std::abs((B2 - Point2D{0.0, 0.0}).cross(e1)) / e1.length(),
                    std::abs((Point2D{1e6, 0.0} - B1).cross(d2)) / d2.length());
        ovl("ovl_10m_collinear", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0});
        ovl("ovl_endpoint_touch", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{10.0, 0.0}, Point2D{20.0, 0.0});
        ovl("ovl_disjoint", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{12.0, 0.0}, Point2D{20.0, 0.0});
        ovl("ovl_10km_gap5mm", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0});
        ovl("ovl_10km_gap0p5um", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.0000005, 0.0}, Point2D{20000.0, 0.0});
    }
    // ---- item 8: dmax intermediates
    {
        const double dmax = vmax;
        std::printf("ovl_dmax_end=%d\n",
                    Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0},
                                               Point2D{0.0, 0.0}, Point2D{0.5, 0.0}) ? 1 : 0);
        std::printf("ovl_dmax_opposite=%d\n",
                    Geometry::segments_overlap(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                               Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}) ? 1 : 0);
        std::printf("ovl_env_span=%d\n",
                    Geometry::segments_overlap(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
                                               Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}) ? 1 : 0);
    }
    // ---- hatch fallback distances of the 1e6 miss pair
    {
        const Point2D p1{0.0, 0.0};
        const Point2D p2{1e6, 0.0};
        const Point2D q1{-0.5, -1.0};
        const Point2D q2{-0.5, 1.0};
        std::printf("hatch_dist_p1_q=%0.17g hatch_dist_q1_p=%0.17g\n",
                    Geometry::distance_to_segment(p1, q1, q2),
                    Geometry::distance_to_segment(q1, p1, p2));
    }
    // ---- reviewer check: cutter outside the envelope that crosses inside the window
    seg("is_out_of_envelope_cutter_crossing", Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{5.0, 1e9}, Point2D{5.0, -1e9});
    {
        Point2D hit{7.0, 7.0};
        const bool ok = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                  Point2D{5.0, 1e9}, Point2D{5.0, -1e9}, hit);
        show("il_out_of_envelope_cutter_crossing", ok, hit);
    }
    return 0;
}
