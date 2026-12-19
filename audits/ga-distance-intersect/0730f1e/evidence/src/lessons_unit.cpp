// Lessons-pass probe for unit ga-distance-intersect.
// Measures Geometry.cpp patterns named by LES-POLICY-006/007/009/011 and LES-MATH-009.
#include "kernel.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::TESSELLATION_CHORD_ERROR;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    g_sink = x;
    return g_sink;
}

void print_d(const char* name, double v) {
    std::printf("%s %.17g %a\n", name, v, v);
}

void print_pt(const char* name, const Point2D& p) {
    std::printf("%s %.17g %.17g %a %a\n", name, p.x, p.y, p.x, p.y);
}

double chord_sagitta(const Point2D& center, double radius, const Point2D& a, const Point2D& b) {
    const Point2D mid{(a.x + b.x) * 0.5, (a.y + b.y) * 0.5};
    const double dx = mid.x - center.x;
    const double dy = mid.y - center.y;
    const double dist = std::sqrt(dx * dx + dy * dy);
    return radius - dist;
}

double max_tess_sagitta(const std::vector<Point2D>& pts, const Point2D& center, double radius) {
    double worst = 0.0;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const double s = chord_sagitta(center, radius, pts[i], pts[i + 1]);
        if (s > worst) {
            worst = s;
        }
    }
    return worst;
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // Unit functions: distance / closest / distance_to_segment / intersections / overlap.
    const Point2D a{vol(0.0), vol(0.0)};
    const Point2D b{vol(3.0), vol(4.0)};
    print_d("distance_3_4", Geometry::distance(a, b));
    print_d("distance_to_3_4", a.distance_to(b));
    print_d("sqrt_25", std::sqrt(vol(25.0)));

    const Point2D q{vol(5.0), vol(10.0)};
    const Point2D sa{vol(0.0), vol(0.0)};
    const Point2D sb{vol(10.0), vol(0.0)};
    const Point2D closest = Geometry::closest_point_on_segment(q, sa, sb);
    print_pt("closest_q_on_x10", closest);
    print_d("distance_to_segment_q", Geometry::distance_to_segment(q, sa, sb));

    Point2D hit{};
    const bool lines_ok = Geometry::intersect_lines(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(2.0), vol(2.0)},
                                                    Point2D{vol(0.0), vol(2.0)}, Point2D{vol(2.0), vol(0.0)}, hit);
    std::printf("intersect_lines_cross %d\n", lines_ok ? 1 : 0);
    print_pt("intersect_lines_hit", hit);

    hit = Point2D{vol(7.0), vol(7.0)};
    const bool segs_ok = Geometry::intersect_segments(Point2D{vol(0.0), vol(5.0)}, Point2D{vol(10.0), vol(5.0)},
                                                      Point2D{vol(5.0), vol(0.0)}, Point2D{vol(5.0), vol(10.0)}, hit);
    std::printf("intersect_segments_cross %d\n", segs_ok ? 1 : 0);
    print_pt("intersect_segments_hit", hit);

    // LES-POLICY-006 unit clamp: t slightly past 1 but inside 1+GEOMETRIC_EPS.
    hit = Point2D{vol(7.0), vol(7.0)};
    const double past = vol(10.0 + 5.0e-7);
    const bool clamp_ok = Geometry::intersect_segments(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10.0), vol(0.0)},
                                                       Point2D{past, vol(-1.0)}, Point2D{past, vol(1.0)}, hit);
    std::printf("intersect_segments_clamp_window %d\n", clamp_ok ? 1 : 0);
    print_pt("intersect_segments_clamp_hit", hit);
    print_d("clamp_hit_minus_p2x", hit.x - 10.0);
    print_d("unclamped_x", past);

    hit = Point2D{vol(7.0), vol(7.0)};
    const double far = vol(10.0 + 2.0e-6);
    const bool far_ok = Geometry::intersect_segments(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10.0), vol(0.0)},
                                                     Point2D{far, vol(-1.0)}, Point2D{far, vol(1.0)}, hit);
    std::printf("intersect_segments_beyond_eps %d\n", far_ok ? 1 : 0);
    print_pt("intersect_segments_beyond_hit_preserved", hit);

    std::printf("segments_overlap_touch %d\n",
                Geometry::segments_overlap(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10.0), vol(0.0)},
                                           Point2D{vol(10.0), vol(0.0)}, Point2D{vol(20.0), vol(0.0)})
                    ? 1
                    : 0);
    std::printf("segments_overlap_disjoint %d\n",
                Geometry::segments_overlap(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10.0), vol(0.0)},
                                           Point2D{vol(12.0), vol(0.0)}, Point2D{vol(20.0), vol(0.0)})
                    ? 1
                    : 0);

    // Same-file Geometry.cpp sites named by the lessons (outside the unit functions).
    const Point2D p1{vol(0.0), vol(0.0)};
    const Point2D p2{vol(2.0), vol(0.0)};
    const double chord_error_tiny = vol(1.0e-9);
    const auto tiny = Geometry::tessellate_bulge(p1, p2, vol(2.0e-6), chord_error_tiny);
    std::printf("tessellate_tiny_sagitta_count %zu\n", tiny.size());

    const double radius = vol(1000.0);
    const double half = radius / std::sqrt(vol(2.0));
    const Point2D q1{vol(0.0), vol(0.0)};
    const Point2D q2{half, half};
    const double bulge_quarter = vol(0.41421356237309503);  // tan(pi/8)
    BulgeArc arc{};
    const bool arc_ok = Geometry::bulge_arc(q1, q2, bulge_quarter, arc);
    std::printf("bulge_arc_quarter %d\n", arc_ok ? 1 : 0);
    print_d("bulge_arc_radius", arc.radius);
    print_pt("bulge_arc_center", arc.center);
    const auto tess_r1000 = Geometry::tessellate_bulge(q1, q2, bulge_quarter, TESSELLATION_CHORD_ERROR);
    std::printf("tessellate_r1000_count %zu\n", tess_r1000.size());
    print_d("tessellate_r1000_max_sagitta", max_tess_sagitta(tess_r1000, arc.center, arc.radius));
    print_d("tessellate_r1000_bound", TESSELLATION_CHORD_ERROR);

    const double r_big = vol(1.0e8);
    const double half_big = r_big / std::sqrt(vol(2.0));
    const Point2D b1{vol(0.0), vol(0.0)};
    const Point2D b2{half_big, half_big};
    BulgeArc arc_big{};
    const bool arc_big_ok = Geometry::bulge_arc(b1, b2, bulge_quarter, arc_big);
    std::printf("bulge_arc_r1e8 %d\n", arc_big_ok ? 1 : 0);
    print_d("bulge_arc_r1e8_radius", arc_big.radius);
    const auto tess_cap = Geometry::tessellate_bulge(b1, b2, bulge_quarter, TESSELLATION_CHORD_ERROR);
    std::printf("tessellate_r1e8_count %zu\n", tess_cap.size());
    print_d("tessellate_r1e8_max_sagitta", max_tess_sagitta(tess_cap, arc_big.center, arc_big.radius));

    const std::vector<Point2D> poly_pts{q1, q2};
    const std::vector<double> poly_bulge{bulge_quarter};
    const auto poly_open = Geometry::tessellate_polyline(poly_pts, poly_bulge, false, TESSELLATION_CHORD_ERROR);
    std::printf("tessellate_polyline_open_count %zu\n", poly_open.size());
    std::printf("tessellate_bulge_vs_polyline_open %zu %zu\n", tess_r1000.size(), poly_open.size());

    const auto nan_tol = Geometry::tessellate_bulge(p1, p2, vol(0.5), nan);
    std::printf("tessellate_nan_tol_count %zu\n", nan_tol.size());
    const auto zero_tol = Geometry::tessellate_bulge(p1, p2, vol(0.5), vol(0.0));
    std::printf("tessellate_zero_tol_count %zu\n", zero_tol.size());
    const auto ok_tol = Geometry::tessellate_bulge(p1, p2, vol(0.5), TESSELLATION_CHORD_ERROR);
    std::printf("tessellate_ok_tol_count %zu\n", ok_tol.size());

    print_d("normalize_angle_neg_half_pi", Geometry::normalize_angle(vol(-1.5707963267948966)));
    print_d("fmod_neg_half_pi", std::fmod(vol(-1.5707963267948966), vol(6.283185307179586)));
    print_d("geometric_eps", GEOMETRIC_EPS);
    return 0;
}
