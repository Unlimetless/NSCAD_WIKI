// Close-out driver for the short-chord Degenerate endpoint-sum overflow pin.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {

void print_pt(const char* tag, const Point2D& p) {
    std::printf("%s x=%.17g y=%.17g nanx=%d nany=%d infx=%d infy=%d\n",
                tag, p.x, p.y,
                std::isnan(p.x) ? 1 : 0, std::isnan(p.y) ? 1 : 0,
                std::isinf(p.x) ? 1 : 0, std::isinf(p.y) ? 1 : 0);
}

void print_len(const char* tag, double v) {
    std::printf("%s v=%.17g nan=%d inf=%d\n",
                tag, v, std::isnan(v) ? 1 : 0, std::isinf(v) ? 1 : 0);
}

}  // namespace

int main() {
    const Point2D deg_a{1.5e308, 0.0};
    const Point2D deg_b{1.5e308, 5e-7};
    const BulgeKind kind = Geometry::bulge_kind(deg_a, deg_b, 5.0);
    const Point2D mid = Geometry::bulge_midpoint(deg_a, deg_b, 5.0);
    const double len = Geometry::bulge_segment_length(deg_a, deg_b, 5.0);
    std::printf("sum_ovf_deg kind=%d is_arc=%d\n",
                static_cast<int>(kind),
                Geometry::is_arc_bulge(deg_a, deg_b, 5.0) ? 1 : 0);
    print_pt("sum_ovf_deg_mid", mid);
    print_len("sum_ovf_deg_len", len);
    std::printf("sum_ovf_deg_len_pin pin=%.17g\n", 5e-7);

    const Point2D sum_a{1.5e308, 0.0};
    const Point2D sum_b{1.5e308, 0.0};
    std::printf("sum_ovf_straight kind=%d\n",
                static_cast<int>(Geometry::bulge_kind(sum_a, sum_b, 0.0)));
    print_pt("sum_ovf_straight_mid", Geometry::bulge_midpoint(sum_a, sum_b, 0.0));
    print_len("sum_ovf_straight_len", Geometry::bulge_segment_length(sum_a, sum_b, 0.0));

    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    print_pt("nan_bulge_mid", Geometry::bulge_midpoint(p1, p2, nan));
    print_len("nan_bulge_len", Geometry::bulge_segment_length(p1, p2, nan));
    print_pt("straight0_mid", Geometry::bulge_midpoint(p1, p2, 0.0));
    print_len("straight0_len", Geometry::bulge_segment_length(p1, p2, 0.0));
    return 0;
}
