#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <limits>
#include <vector>

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double inf = std::numeric_limits<double>::infinity();
    const std::vector<double> flat{0.0, 0.0, 0.0};

    // bulge_ring_signed_area: vertex classes the checklist marks N/A.
    {
        const std::vector<Point2D> pinf{{0.0, 0.0}, {1.0, 0.0}, {inf, 1.0}};
        std::printf("Y_BRSA_PINF %.17g\n", Geometry::bulge_ring_signed_area(pinf, flat));
        const std::vector<Point2D> ninf{{0.0, 0.0}, {1.0, 0.0}, {-inf, 1.0}};
        std::printf("Y_BRSA_NINF %.17g\n", Geometry::bulge_ring_signed_area(ninf, flat));
        const std::vector<Point2D> zero{{0.0, 0.0}, {1.0, 0.0}, {-0.0, -0.0}};
        std::printf("Y_BRSA_ZERO %.17g\n", Geometry::bulge_ring_signed_area(zero, flat));
        const std::vector<Point2D> neg{{0.0, 0.0}, {1.0, 0.0}, {-1.0, -1.0}};
        std::printf("Y_BRSA_NEG %.17g\n", Geometry::bulge_ring_signed_area(neg, flat));
        const std::vector<Point2D> maxc{{0.0, 0.0}, {1e8, 0.0}, {0.0, 1e8}};
        std::printf("Y_BRSA_MAXC %.17g\n", Geometry::bulge_ring_signed_area(maxc, flat));
    }

    // tessellate_polyline: vertex classes the checklist marks N/A.
    const std::vector<double> arc_bulges{1.0, 0.0};
    const auto poly_row = [&](const char* tag, const std::vector<Point2D>& pts) {
        const std::vector<Point2D> out = Geometry::tessellate_polyline(pts, arc_bulges, false, 0.01);
        const double lx = out.empty() ? 0.0 : out.back().x;
        const double ly = out.empty() ? 0.0 : out.back().y;
        std::printf("%s %d %.17g %.17g\n", tag, static_cast<int>(out.size()), lx, ly);
    };
    poly_row("Y_TP_PINF", std::vector<Point2D>{{0.0, 0.0}, {1.0, 0.0}, {inf, 1.0}});
    poly_row("Y_TP_NINF", std::vector<Point2D>{{0.0, 0.0}, {1.0, 0.0}, {-inf, 1.0}});
    poly_row("Y_TP_ZERO", std::vector<Point2D>{{0.0, 0.0}, {1.0, 0.0}, {-0.0, -0.0}});
    poly_row("Y_TP_NEG", std::vector<Point2D>{{0.0, 0.0}, {1.0, 0.0}, {-1.0, -1.0}});
    poly_row("Y_TP_MAXC", std::vector<Point2D>{{0.0, 0.0}, {1e8, 0.0}, {0.0, 1e8}});

    // tessellate_polyline: bulge classes the checklist marks N/A.
    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    const auto bulge_row = [&](const char* tag, double b) {
        const std::vector<double> bl{b};
        const std::vector<Point2D> out = Geometry::tessellate_polyline(two, bl, false, 0.01);
        std::printf("%s %d\n", tag, static_cast<int>(out.size()));
    };
    bulge_row("Y_TPB_PINF", inf);
    bulge_row("Y_TPB_NINF", -inf);
    bulge_row("Y_TPB_PZERO", 0.0);
    bulge_row("Y_TPB_NZERO", -0.0);

    // offset_polygon_variable: polygon vertex classes the checklist marks N/A.
    {
        const std::vector<double> insets{0.1, 0.1, 0.1, 0.1};
        const std::vector<Point2D> zero_poly{{-0.0, -0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
        const std::vector<Point2D> r1 = Geometry::offset_polygon_variable(zero_poly, insets);
        std::printf("Y_OPV_ZERO %d\n", static_cast<int>(r1.size()));
        const std::vector<Point2D> neg_poly{{0.0, 0.0}, {1.0, 0.0}, {1.0, -1.0}, {0.0, -1.0}};
        const std::vector<Point2D> r2 = Geometry::offset_polygon_variable(neg_poly, insets);
        const double fx = r2.empty() ? 0.0 : r2.front().x;
        const double fy = r2.empty() ? 0.0 : r2.front().y;
        std::printf("Y_OPV_NEG %d %.17g %.17g\n", static_cast<int>(r2.size()), fx, fy);
    }
    return 0;
}
