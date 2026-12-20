#include "nscad/geometry.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>

using namespace nscad::kernel;

// Independent closed-form integer checks for rational/integer projection cases.
// For segment on the x-axis [ax, bx] x {0} and query (qx, qy):
//   closest foot is (clamp(qx, min(ax,bx), max(ax,bx)), 0).
// Distance from (5,10) to (5,0) is |10 - 0| = 10; from (-3,4) to (0,0) is isqrt(9+16) = 5.
int main() {
    auto clamp_i = [](std::int64_t x, std::int64_t lo, std::int64_t hi) noexcept -> std::int64_t {
        return x < lo ? lo : (x > hi ? hi : x);
    };

    const Point2D cp_int = Geometry::closest_point_on_segment({5.0, 10.0}, {0.0, 0.0}, {10.0, 0.0});
    const double ex_int_x = static_cast<double>(clamp_i(5, 0, 10));
    std::printf("cp_interior x=%.17g y=%.17g ref_x=%.17g ref_y=0 absx=%.17g absy=%.17g\n",
                cp_int.x, cp_int.y, ex_int_x, std::abs(cp_int.x - ex_int_x), std::abs(cp_int.y));

    const Point2D cp_bef = Geometry::closest_point_on_segment({-1.0, 5.0}, {0.0, 0.0}, {10.0, 0.0});
    const double ex_bef_x = static_cast<double>(clamp_i(-1, 0, 10));
    std::printf("cp_before x=%.17g y=%.17g ref_x=%.17g ref_y=0 absx=%.17g absy=%.17g\n",
                cp_bef.x, cp_bef.y, ex_bef_x, std::abs(cp_bef.x - ex_bef_x), std::abs(cp_bef.y));

    const Point2D cp_env = Geometry::closest_point_on_segment({0.0, 1.0}, {-1e8, 0.0}, {1e8, 0.0});
    const double ex_env_x = static_cast<double>(clamp_i(0, -100000000, 100000000));
    std::printf("cp_env x=%.17g y=%.17g ref_x=%.17g ref_y=0 absx=%.17g absy=%.17g\n",
                cp_env.x, cp_env.y, ex_env_x, std::abs(cp_env.x - ex_env_x), std::abs(cp_env.y));

    const double ds_int = Geometry::distance_to_segment({5.0, 10.0}, {0.0, 0.0}, {10.0, 0.0});
    std::printf("ds_interior val=%.17g ref=10 abs=%.17g\n", ds_int, std::abs(ds_int - 10.0));

    const double ds_bef = Geometry::distance_to_segment({-3.0, 4.0}, {0.0, 0.0}, {4.0, 0.0});
    const std::int64_t r2 = (-3) * (-3) + 4 * 4;
    std::int64_t r = 0;
    while ((r + 1) * (r + 1) <= r2) {
        ++r;
    }
    std::printf("ds_before val=%.17g ref=%lld r2=%lld abs=%.17g\n",
                ds_bef, static_cast<long long>(r), static_cast<long long>(r2),
                std::abs(ds_bef - static_cast<double>(r)));
    return 0;
}
