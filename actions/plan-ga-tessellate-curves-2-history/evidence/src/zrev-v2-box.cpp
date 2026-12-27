#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;

namespace {
const char* kind_name(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return "Straight";
    }
    if (k == BulgeKind::Arc) {
        return "Arc";
    }
    return "Degenerate";
}

void dump_box(const char* tag, const Bounds2D& box) {
    std::printf("%s empty=%d minx=%.17g miny=%.17g maxx=%.17g maxy=%.17g\n",
                tag, box.is_empty() ? 1 : 0, box.min_pt.x, box.min_pt.y, box.max_pt.x, box.max_pt.y);
}

void dump_pin(const char* tag, double measured, double expected) {
    const double diff = std::abs(measured - expected);
    std::printf("%s measured=%.17g expected=%.17g abs=%.17g match=%d\n",
                tag, measured, expected, diff, diff == 0.0 ? 1 : 0);
}
} // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double dmax = std::numeric_limits<double>::max();
    const Point2D origin{0.0, 0.0};
    const Point2D two{2.0, 0.0};

    dump_box("v2_box_nan_bulge", Geometry::arc_segment_bounds(origin, two, qnan));
    dump_box("v2_box_pinf_bulge", Geometry::arc_segment_bounds(origin, two, pinf));
    dump_box("v2_box_ninf_bulge", Geometry::arc_segment_bounds(origin, two, ninf));
    dump_box("v2_box_nan_p1", Geometry::arc_segment_bounds(Point2D{qnan, 0.0}, two, 1.0));
    dump_box("v2_box_inf_p1", Geometry::arc_segment_bounds(Point2D{pinf, 0.0}, two, 1.0));
    dump_box("v2_box_ninf_p2", Geometry::arc_segment_bounds(origin, Point2D{ninf, 0.0}, 1.0));
    dump_box("v2_box_dbl_max_p2", Geometry::arc_segment_bounds(origin, Point2D{dmax, 0.0}, 1.0));
    dump_box("v2_box_1e300_bulge", Geometry::arc_segment_bounds(origin, two, 1.0e300));
    dump_box("v2_box_overflow_chord",
             Geometry::arc_segment_bounds(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0));

    const Bounds2D straight = Geometry::arc_segment_bounds(origin, two, 0.0);
    dump_box("v2_box_straight", straight);
    dump_pin("v2_pin_straight_minx", straight.min_pt.x, 0.0);
    dump_pin("v2_pin_straight_maxx", straight.max_pt.x, 2.0);
    dump_pin("v2_pin_straight_miny", straight.min_pt.y, 0.0);
    dump_pin("v2_pin_straight_maxy", straight.max_pt.y, 0.0);

    const Bounds2D short_deg =
        Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1.0e-6, 0.0}, 3.0);
    dump_box("v2_box_short_deg", short_deg);
    dump_pin("v2_pin_short_minx", short_deg.min_pt.x, 0.0);
    dump_pin("v2_pin_short_maxx", short_deg.max_pt.x, 1.0e-6);
    dump_pin("v2_pin_short_miny", short_deg.min_pt.y, 0.0);
    dump_pin("v2_pin_short_maxy", short_deg.max_pt.y, 0.0);

    const Bounds2D semi = Geometry::arc_segment_bounds(origin, two, 1.0);
    dump_box("v2_box_semicircle", semi);
    dump_pin("v2_pin_semi_minx", semi.min_pt.x, 0.0);
    dump_pin("v2_pin_semi_miny", semi.min_pt.y, -1.0);
    dump_pin("v2_pin_semi_maxx", semi.max_pt.x, 2.0);
    dump_pin("v2_pin_semi_maxy", semi.max_pt.y, 0.0);

    dump_box("v2_box_sagitta_eps", Geometry::arc_segment_bounds(origin, two, GEOMETRIC_EPS));
    dump_box("v2_box_sagitta_above", Geometry::arc_segment_bounds(origin, two, 2.0 * GEOMETRIC_EPS));
    dump_box("v2_box_short_below",
             Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0}, 3.0));
    dump_box("v2_box_len_ext",
             Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1.0e-4, 0.0}, 3.0));

    dump_box("v2_box_env_pos",
             Geometry::arc_segment_bounds(Point2D{1.0e8, 0.0}, Point2D{1.0e8 + 2.0, 0.0}, 1.0));
    dump_box("v2_box_env_neg",
             Geometry::arc_segment_bounds(Point2D{-1.0e8, 0.0}, Point2D{-1.0e8 + 2.0, 0.0}, 1.0));

    const BulgeKind kind_dmax = Geometry::bulge_kind(origin, Point2D{dmax, 0.0}, 1.0);
    BulgeArc arc_dmax;
    const bool arc_ok_dmax = Geometry::bulge_arc(origin, Point2D{dmax, 0.0}, 1.0, arc_dmax);
    std::printf("v2_kind_dbl_max_p2 kind=%s bulge_arc_ok=%d\n",
                kind_name(kind_dmax), arc_ok_dmax ? 1 : 0);

    const BulgeKind kind_nan = Geometry::bulge_kind(origin, two, qnan);
    std::printf("v2_kind_nan_bulge kind=%s\n", kind_name(kind_nan));

    const BulgeKind kind_1e300 = Geometry::bulge_kind(origin, two, 1.0e300);
    BulgeArc arc_1e300;
    const bool arc_ok_1e300 = Geometry::bulge_arc(origin, two, 1.0e300, arc_1e300);
    std::printf("v2_kind_1e300_bulge kind=%s bulge_arc_ok=%d\n",
                kind_name(kind_1e300), arc_ok_1e300 ? 1 : 0);

    const BulgeKind kind_overflow =
        Geometry::bulge_kind(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);
    std::printf("v2_kind_overflow_chord kind=%s\n", kind_name(kind_overflow));
    return 0;
}
