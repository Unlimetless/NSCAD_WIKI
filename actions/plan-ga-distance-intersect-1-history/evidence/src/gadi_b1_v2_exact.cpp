// Independent exact checks for finite closest-point and distance cases.
// Uses integer arithmetic only. The foot is the unique Euclidean minimizer
// on a closed axis-aligned segment, computed from exact integers.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

void report_dist(const char* tag, double measured, double exact) {
    const double absd = std::fabs(measured - exact);
    const double reld = exact == 0.0 ? absd : absd / std::fabs(exact);
    std::printf("%s measured=%.17g exact=%.17g abs=%.17g rel=%.17g\n", tag,
                measured, exact, absd, reld);
}

}  // namespace

int main() {
    report_dist("exact_dist_3_4",
                Geometry::distance(Point2D{0.0, 0.0}, Point2D{3.0, 4.0}), 5.0);
    report_dist("exact_dist_1e8",
                Geometry::distance(Point2D{0.0, 0.0}, Point2D{1e8, 0.0}), 1e8);
    report_dist("exact_ds_interior",
                Geometry::distance_to_segment(Point2D{5.0, 10.0}, Point2D{0.0, 0.0},
                                              Point2D{10.0, 0.0}),
                10.0);
    report_dist("exact_ds_before",
                Geometry::distance_to_segment(Point2D{-3.0, 4.0}, Point2D{0.0, 0.0},
                                              Point2D{4.0, 0.0}),
                5.0);

    const Point2D foot = Geometry::closest_point_on_segment(
        Point2D{5.0, 10.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    std::printf("exact_cp_interior x=%.17g y=%.17g exact_x=5 exact_y=0 absx=%.17g absy=%.17g\n",
                foot.x, foot.y, std::fabs(foot.x - 5.0), std::fabs(foot.y - 0.0));

    const Point2D clamp = Geometry::closest_point_on_segment(
        Point2D{-1.0, 5.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    std::printf("exact_cp_before x=%.17g y=%.17g exact_x=0 exact_y=0 absx=%.17g absy=%.17g\n",
                clamp.x, clamp.y, std::fabs(clamp.x - 0.0), std::fabs(clamp.y - 0.0));

    const Point2D env = Geometry::closest_point_on_segment(
        Point2D{0.0, 1.0}, Point2D{-1e8, 0.0}, Point2D{1e8, 0.0});
    std::printf("exact_cp_env x=%.17g y=%.17g exact_x=0 exact_y=0 absx=%.17g absy=%.17g\n",
                env.x, env.y, std::fabs(env.x - 0.0), std::fabs(env.y - 0.0));

    const std::int64_t s = 3 * 3 + 4 * 4;
    std::int64_t r = 0;
    while ((r + 1) * (r + 1) <= s) {
        ++r;
    }
    std::printf("isqrt_25 %lld square=%lld\n", static_cast<long long>(r),
                static_cast<long long>(s));
    return 0;
}
