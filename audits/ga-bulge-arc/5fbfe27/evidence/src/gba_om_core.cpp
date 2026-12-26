// Oracle-math probe for ga-bulge-arc F01-F08.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <span>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

const char* kind_name(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return "straight";
    }
    if (k == BulgeKind::Arc) {
        return "arc";
    }
    return "degenerate";
}

void dump_case(const char* id, Point2D p1, Point2D p2, double bulge) {
    const BulgeKind kind = Geometry::bulge_kind(p1, p2, bulge);
    const bool is_arc = Geometry::is_arc_bulge(p1, p2, bulge);
    BulgeArc arc{};
    const bool hit = Geometry::bulge_arc(p1, p2, bulge, arc);
    Point2D center{};
    double radius = 0.0;
    double start_angle = 0.0;
    double end_angle = 0.0;
    const bool to_hit = Geometry::bulge_to_arc(p1, p2, bulge, center, radius, start_angle, end_angle);
    const Point2D mid = Geometry::bulge_midpoint(p1, p2, bulge);
    const double length = Geometry::bulge_segment_length(p1, p2, bulge);
    const double area = Geometry::bulge_segment_area(p1, p2, bulge);
    const double chord = p1.distance_to(p2);
    std::printf(
        "CASE %s p1x=%.17g p1y=%.17g p2x=%.17g p2y=%.17g bulge=%.17g kind=%s is_arc=%d "
        "arc_hit=%d radius=%.17g cx=%.17g cy=%.17g start=%.17g sweep=%.17g mx=%.17g my=%.17g "
        "to_hit=%d to_cx=%.17g to_cy=%.17g to_r=%.17g to_start=%.17g to_end=%.17g "
        "mid_x=%.17g mid_y=%.17g length=%.17g area=%.17g chord=%.17g\n",
        id, p1.x, p1.y, p2.x, p2.y, bulge, kind_name(kind), is_arc ? 1 : 0, hit ? 1 : 0,
        arc.radius, arc.center.x, arc.center.y, arc.start_angle, arc.sweep, arc.midpoint.x,
        arc.midpoint.y, to_hit ? 1 : 0, center.x, center.y, radius, start_angle, end_angle, mid.x,
        mid.y, length, area, chord);
    g_sink = g_sink + area + length + mid.x;
}

}  // namespace

int main() {
    dump_case("unit_semi", pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0));
    dump_case("half", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.5));
    dump_case("neg_semi", pt(0.0, 0.0), pt(2.0, 0.0), vol(-1.0));
    dump_case("neg_pts", pt(-3.0, -4.0), pt(0.0, 0.0), vol(1.0));
    dump_case("envelope", pt(-1.0e8, 0.0), pt(1.0e8, 0.0), vol(1.0));
    dump_case("straight0", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.0));
    dump_case("tiny_sagitta", pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0e-7));
    dump_case("above_eps", pt(0.0, 0.0), pt(2.0, 0.0), vol(2.0e-6));
    dump_case("short_chord", pt(0.0, 0.0), pt(1.0e-7, 0.0), vol(100.0));
    dump_case("coincident", pt(1.0, 2.0), pt(1.0, 2.0), vol(1.0));
    dump_case("quarter", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.41421356237309503));

    const std::vector<Point2D> square{pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const std::vector<double> bulges_semi{vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
    const std::vector<double> bulges_zero{vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
    const double ring_semi =
        Geometry::bulge_ring_signed_area(std::span<const Point2D>(square),
                                         std::span<const double>(bulges_semi));
    const double ring_zero =
        Geometry::bulge_ring_signed_area(std::span<const Point2D>(square),
                                         std::span<const double>(bulges_zero));
    const double poly_area = Geometry::signed_area(std::span<const Point2D>(square));
    std::printf("RING square_semi ring=%.17g poly=%.17g\n", ring_semi, poly_area);
    std::printf("RING square_zero ring=%.17g poly=%.17g\n", ring_zero, poly_area);
    std::printf("SINK %.17g\n", g_sink);
    return 0;
}
