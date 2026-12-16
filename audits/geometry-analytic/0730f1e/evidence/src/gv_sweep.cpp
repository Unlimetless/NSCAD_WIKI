#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>

int main() {
    using nscad::kernel::BulgeArc;
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;

    const Point2D p1{0.0, 0.0};
    const Point2D p2{1.0, 0.0};

    BulgeArc pos;
    const bool ok_pos = Geometry::bulge_arc(p1, p2, 1.0, pos);
    std::printf("SWEEP_POS_OK %d\n", ok_pos ? 1 : 0);
    std::printf("SWEEP_POS_SWEEP %.17g\n", pos.sweep);
    std::printf("SWEEP_POS_START %.17g\n", pos.start_angle);
    std::printf("SWEEP_POS_LEN %.17g\n", Geometry::bulge_segment_length(p1, p2, 1.0));
    Point2D c{7.25, -7.25};
    double r = 7.25, s = 7.25, e = 7.25;
    const bool ok_b2a = Geometry::bulge_to_arc(p1, p2, 1.0, c, r, s, e);
    std::printf("SWEEP_POS_B2A %d\n", ok_b2a ? 1 : 0);
    std::printf("SWEEP_POS_END %.17g\n", e);

    BulgeArc neg;
    const bool ok_neg = Geometry::bulge_arc(p1, p2, -1.0, neg);
    std::printf("SWEEP_NEG_OK %d\n", ok_neg ? 1 : 0);
    std::printf("SWEEP_NEG_SWEEP %.17g\n", neg.sweep);
    std::printf("SWEEP_NEG_START %.17g\n", neg.start_angle);
    std::printf("SWEEP_NEG_LEN %.17g\n", Geometry::bulge_segment_length(p1, p2, -1.0));
    Point2D c2{7.25, -7.25};
    double r2 = 7.25, s2 = 7.25, e2 = 7.25;
    const bool ok_b2a2 = Geometry::bulge_to_arc(p1, p2, -1.0, c2, r2, s2, e2);
    std::printf("SWEEP_NEG_B2A %d\n", ok_b2a2 ? 1 : 0);
    std::printf("SWEEP_NEG_END %.17g\n", e2);

    std::printf("AREA_POS %.17g\n", Geometry::bulge_segment_area(p1, p2, 1.0));
    std::printf("AREA_NEG %.17g\n", Geometry::bulge_segment_area(p1, p2, -1.0));
    return 0;
}
