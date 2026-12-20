#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
void si(const char* id, const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    Point2D hit{7.0, 7.0};
    const bool ok = Geometry::intersect_segments(p1, p2, p3, p4, hit);
    std::printf("si_%s ok=%d x=%.17g y=%.17g\n", id, ok ? 1 : 0, hit.x, hit.y);
}
void so(const char* id, const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    const bool r = Geometry::segments_overlap(p1, p2, p3, p4);
    std::printf("so_%s overlap=%s\n", id, r ? "true" : "false");
}
void di(const char* id, const Point2D& a, const Point2D& b) {
    std::printf("dist_%s d=%.17g\n", id, Geometry::distance(a, b));
}
} // namespace

int main() {
    si("diag", Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0});
    si("unit_cross", Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});
    si("endpoint_touch", Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 2.0});
    si("t_junction", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{5.0, 5.0});
    si("miss_1e6_start", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0});
    si("miss_1e6_end", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0});
    si("miss_0p1_half_um", Point2D{0.0, 0.0}, Point2D{0.1, 0.0}, Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0});
    si("miss_1e8_end", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE + 0.5, -1.0}, Point2D{MAX_COORDINATE + 0.5, 1.0});
    si("miss_10km_5mm", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0});
    si("miss_1m_half_um", Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0});
    si("short_5e7", Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0});
    si("env_cross", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{0.0, -1.0}, Point2D{0.0, 1.0});
    so("ov_finite", Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, 0.0});
    so("ov_100_1_ab", Point2D{0.0, 0.0}, Point2D{100.0, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8});
    so("ov_100_1_ba", Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{100.0, 0.0});
    so("ov_1e6_1_ab", Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8});
    so("ov_1e6_1_ba", Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{1e6, 0.0});
    so("ov_touch", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{10.0, 0.0}, Point2D{20.0, 0.0});
    so("ov_disjoint", Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{12.0, 0.0}, Point2D{20.0, 0.0});
    so("ov_gap_5mm", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0});
    so("ov_gap_half_um", Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.0000005, 0.0}, Point2D{20000.0, 0.0});
    so("ov_env", Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0});
    so("ov_dmax_end", Point2D{-1.0, 0.0}, Point2D{std::numeric_limits<double>::max(), 0.0}, Point2D{0.0, 0.0}, Point2D{0.5, 0.0});
    di("hatch_0p5_d_p1", Point2D{0.0, 0.0}, Point2D{-0.5, 0.0});
    di("hatch_0p5_d_q1", Point2D{-0.5, -1.0}, Point2D{0.0, 0.0});
    di("hatch_end_only_d_q1", Point2D{20.0, 1.0}, Point2D{10.0, 0.0});
    di("hatch_end_only_d_q2", Point2D{10.0, 5e-7}, Point2D{10.0, 0.0});
    return 0;
}
