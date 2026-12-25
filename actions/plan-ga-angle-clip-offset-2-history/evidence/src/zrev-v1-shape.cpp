// Reviewer post-fix probe 2 (zrev-v1): independent ring shapes on the Q5 tree.
#include "kernel.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

int main() {
    const std::vector<Point2D> tri{{0.0, 0.0}, {8.0, 0.0}, {0.0, 6.0}};
    const std::vector<Point2D> pent{{0.0, 0.0}, {8.0, 0.0}, {8.0, 4.0}, {4.0, 8.0}, {0.0, 4.0}};
    const std::vector<Point2D> pent_cw{{0.0, 4.0}, {4.0, 8.0}, {8.0, 4.0}, {8.0, 0.0}, {0.0, 0.0}};
    const std::vector<Point2D> rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};

    std::printf("ORACLE sa_tri area=%.0f\n", Geometry::signed_area(tri));
    std::printf("ORACLE sa_pent area=%.0f\n", Geometry::signed_area(pent));
    std::printf("ORACLE sa_pent_cw area=%.0f\n", Geometry::signed_area(pent_cw));

    const std::vector<double> in2{2.0, 2.0, 2.0, 2.0};
    const std::vector<Point2D> r = Geometry::offset_polygon_variable(rect, in2);
    std::printf("off_rect size=%zu empty=%d\n", r.size(), r.empty() ? 1 : 0);
    if (r.size() == 4) {
        std::printf("ORACLE off_rect v0_x=%.17g v0_y=%.17g v1_x=%.17g v1_y=%.17g\n",
                    r[0].x, r[0].y, r[1].x, r[1].y);
    }

    const std::vector<double> in1{1.0, 1.0, 1.0};
    const std::vector<Point2D> t = Geometry::offset_polygon_variable(tri, in1);
    std::printf("off_tri size=%zu empty=%d\n", t.size(), t.empty() ? 1 : 0);
    for (std::size_t i = 0; i < t.size(); ++i) {
        std::printf("off_tri v%zu=%.17g,%.17g\n", i, t[i].x, t[i].y);
    }

    std::printf("angle_tri value=%.17g\n", Geometry::angle(Point2D{0.0, 0.0}, Point2D{8.0, 6.0}));
    return 0;
}
