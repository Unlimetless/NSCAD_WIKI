#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <vector>

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;

    const std::vector<Point2D> none{};
    const std::vector<Point2D> one{{0.0, 0.0}};
    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    const std::vector<Point2D> three{{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}};

    const std::vector<double> flat2{0.0, 0.0};
    const std::vector<double> arc2{1.0, 1.0};
    const std::vector<double> arc2b{1.0};
    const std::vector<double> flat3{0.0, 0.0, 0.0};

    std::printf("RING_NONE %.17g\n", Geometry::bulge_ring_signed_area(none, flat2));
    std::printf("RING_ONE %.17g\n", Geometry::bulge_ring_signed_area(one, flat2));
    std::printf("RING_TWO_FLAT %.17g\n", Geometry::bulge_ring_signed_area(two, flat2));
    std::printf("RING_TWO_ARC %.17g\n", Geometry::bulge_ring_signed_area(two, arc2));
    std::printf("RING_TWO_ARC_SHORT %.17g\n", Geometry::bulge_ring_signed_area(two, arc2b));
    std::printf("RING_THREE_FLAT %.17g\n", Geometry::bulge_ring_signed_area(three, flat3));
    return 0;
}
