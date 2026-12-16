#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <limits>
#include <vector>

int main() {
    using nscad::kernel::BulgeArc;
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    std::printf("DIST_345 %.17g\n", Geometry::distance(Point2D{0.0, 0.0}, Point2D{3.0, 4.0}));
    std::printf("DIST_LARGE %.17g\n",
                Geometry::distance(Point2D{1e8, 1e8}, Point2D{100000003.0, 100000004.0}));

    const std::vector<Point2D> sq{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> cw{{0.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}, {1.0, 0.0}};
    const std::vector<Point2D> tri{{0.0, 0.0}, {4.0, 0.0}, {0.0, 3.0}};
    const std::vector<Point2D> far{{1e8, 1e8}, {100000001.0, 1e8}, {100000001.0, 100000001.0}, {1e8, 100000001.0}};
    std::printf("AREA_SQ %.17g\n", Geometry::signed_area(sq));
    std::printf("AREA_CW %.17g\n", Geometry::signed_area(cw));
    std::printf("AREA_TRI %.17g\n", Geometry::signed_area(tri));
    std::printf("AREA_FAR %.17g\n", Geometry::signed_area(far));

    Point2D out{7.25, -7.25};
    const bool xl = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{1.0, 1.0}, Point2D{0.0, 1.0},
                                              Point2D{1.0, 0.0}, out);
    std::printf("XLINES_OK %d\n", xl ? 1 : 0);
    std::printf("XLINES_PT %.17g %.17g\n", out.x, out.y);
    Point2D out2{7.25, -7.25};
    const bool xs = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 1.0}, Point2D{0.0, 1.0},
                                                 Point2D{1.0, 0.0}, out2);
    std::printf("XSEGS_OK %d\n", xs ? 1 : 0);
    std::printf("XSEGS_PT %.17g %.17g\n", out2.x, out2.y);

    std::printf("OV_MID %d\n", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{4.0, 0.0},
                                                            Point2D{12.0, 0.0}) ? 1 : 0);
    std::printf("OV_GAP %d\n", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{12.0, 0.0},
                                                            Point2D{20.0, 0.0}) ? 1 : 0);
    std::printf("OV_OFF %d\n", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{0.0, 1.0},
                                                            Point2D{10.0, 1.0}) ? 1 : 0);

    Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
    int count = 99;
    const bool cc = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
    std::printf("CC_UNIT_OK %d\n", cc ? 1 : 0);
    std::printf("CC_UNIT_COUNT %d\n", count);
    std::printf("CC_UNIT_LEFT %.17g %.17g\n", i1.x, i1.y);
    std::printf("CC_UNIT_RIGHT %.17g %.17g\n", i2.x, i2.y);

    BulgeArc arc;
    const bool bp = Geometry::bulge_arc(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1.0, arc);
    std::printf("BULGE_POS_OK %d\n", bp ? 1 : 0);
    std::printf("BULGE_POS_CENTER %.17g %.17g\n", arc.center.x, arc.center.y);
    std::printf("BULGE_POS_RADIUS %.17g\n", arc.radius);
    std::printf("BULGE_POS_MID %.17g %.17g\n", arc.midpoint.x, arc.midpoint.y);
    const Point2D negmid = Geometry::bulge_midpoint(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, -1.0);
    std::printf("BULGE_NEG_MID %.17g %.17g\n", negmid.x, negmid.y);

    BulgeArc flat;
    const bool bf = Geometry::bulge_arc(Point2D{0.0, 0.0}, Point2D{1000.0, 0.0}, 1e-6, flat);
    std::printf("BULGE_FLAT_OK %d\n", bf ? 1 : 0);
    std::printf("BULGE_FLAT_CENTER %.17g %.17g\n", flat.center.x, flat.center.y);
    std::printf("BULGE_FLAT_RADIUS %.17g\n", flat.radius);
    std::printf("BULGE_FLAT_MID %.17g %.17g\n", flat.midpoint.x, flat.midpoint.y);

    const std::vector<double> insets{0.1, 0.1, 0.1, 0.1};
    const std::vector<Point2D> off = Geometry::offset_polygon_variable(sq, insets);
    std::printf("OFF_N %d\n", static_cast<int>(off.size()));
    for (std::size_t i = 0; i < off.size(); ++i) {
        std::printf("OFF_V%d %.17g %.17g\n", static_cast<int>(i), off[i].x, off[i].y);
    }

    const std::vector<Point2D> one{{0.0, 0.0}};
    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    const std::vector<Point2D> nanv{{0.0, 0.0}, {1.0, 0.0}, {nan, 1.0}};
    std::printf("AREA_EMPTY %.17g\n", Geometry::signed_area(std::vector<Point2D>{}));
    std::printf("AREA_ONE %.17g\n", Geometry::signed_area(one));
    std::printf("AREA_TWO %.17g\n", Geometry::signed_area(two));
    std::printf("AREA_NAN %.17g\n", Geometry::signed_area(nanv));
    return 0;
}
