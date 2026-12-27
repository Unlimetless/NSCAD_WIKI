#include "nscad/geometry.hpp"

#include <cstdio>

using nscad::kernel::BulgeArc;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

int main() {
    BulgeArc arc;
    const bool ok = Geometry::bulge_arc(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0, arc);
    std::printf("bulge_arc_semi ok=%d radius=%.17g center_x=%.17g center_y=%.17g arc_mid_x=%.17g arc_mid_y=%.17g\n",
                ok ? 1 : 0, arc.radius, arc.center.x, arc.center.y, arc.midpoint.x, arc.midpoint.y);

    Point2D i1{};
    Point2D i2{};
    int count = 0;
    const bool hit = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                       i1, i2, count);
    std::printf("circle_circle_unit ok=%d count=%d left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n",
                hit ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    return 0;
}
