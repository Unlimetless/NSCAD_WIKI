// Independent verifier probe 8: the class-2 (Inf) cells of closest_point_on_segment and
// distance_to_segment on the audit base segment (0,0)-(10,0) with query (5,10).
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void pt(const char* tag, const Point2D& p) {
    std::printf("%s pt=(%.17g,%.17g) finite=%d\n", tag, p.x, p.y,
                (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0);
}
void val(const char* tag, double v) {
    std::printf("%s val=%.17g finite=%d\n", tag, v, std::isfinite(v) ? 1 : 0);
}
} // namespace

int main() {
    const double inf_v = std::numeric_limits<double>::infinity();
    const double ninf_v = -inf_v;
    const Point2D q{5.0, 10.0};
    const Point2D origin{0.0, 0.0};
    const Point2D ten0{10.0, 0.0};

    // F03.pt.C2 on the base segment (0,0)-(10,0)
    pt("C F03pt pinf_x", Geometry::closest_point_on_segment(Point2D{inf_v, 0.0}, origin, ten0));
    pt("C F03pt ninf_x", Geometry::closest_point_on_segment(Point2D{ninf_v, 0.0}, origin, ten0));
    pt("C F03pt pinf_y", Geometry::closest_point_on_segment(Point2D{0.0, inf_v}, origin, ten0));
    pt("C F03pt ninf_y", Geometry::closest_point_on_segment(Point2D{0.0, ninf_v}, origin, ten0));

    // F03.seg_a.C2 with query (5,10) and seg_b (10,0)
    pt("C F03a pinf_x", Geometry::closest_point_on_segment(q, Point2D{inf_v, 0.0}, ten0));
    pt("C F03a ninf_x", Geometry::closest_point_on_segment(q, Point2D{ninf_v, 0.0}, ten0));
    pt("C F03a pinf_y", Geometry::closest_point_on_segment(q, Point2D{0.0, inf_v}, ten0));
    pt("C F03a ninf_y", Geometry::closest_point_on_segment(q, Point2D{0.0, ninf_v}, ten0));

    // F03.seg_b.C2 with query (5,10) and seg_a (0,0)
    pt("C F03b pinf_x", Geometry::closest_point_on_segment(q, origin, Point2D{inf_v, 0.0}));
    pt("C F03b ninf_x", Geometry::closest_point_on_segment(q, origin, Point2D{ninf_v, 0.0}));
    pt("C F03b pinf_y", Geometry::closest_point_on_segment(q, origin, Point2D{10.0, inf_v}));
    pt("C F03b ninf_y", Geometry::closest_point_on_segment(q, origin, Point2D{10.0, ninf_v}));

    // F04.seg_a.C2 and F04.seg_b.C2 with query (5,10)
    val("C F04a pinf_x", Geometry::distance_to_segment(q, Point2D{inf_v, 0.0}, ten0));
    val("C F04a ninf_x", Geometry::distance_to_segment(q, Point2D{ninf_v, 0.0}, ten0));
    val("C F04a pinf_y", Geometry::distance_to_segment(q, Point2D{0.0, inf_v}, ten0));
    val("C F04a ninf_y", Geometry::distance_to_segment(q, Point2D{0.0, ninf_v}, ten0));
    val("C F04b pinf_x", Geometry::distance_to_segment(q, origin, Point2D{inf_v, 0.0}));
    val("C F04b ninf_x", Geometry::distance_to_segment(q, origin, Point2D{ninf_v, 0.0}));
    val("C F04b pinf_y", Geometry::distance_to_segment(q, origin, Point2D{10.0, inf_v}));
    val("C F04b ninf_y", Geometry::distance_to_segment(q, origin, Point2D{10.0, ninf_v}));
    return 0;
}
