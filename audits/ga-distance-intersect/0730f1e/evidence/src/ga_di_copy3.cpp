// chord_distance endpoint DBL_MIN underflow through simplify_dp.
#include "nscad/geometry.hpp"
#include "nscad/simplify.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Point2D;
using nscad::kernel::simplify_dp;

static volatile double g_sink = 0.0;

static double vol(double x) {
    g_sink = x;
    return g_sink;
}

static Point2D vp(double x, double y) {
    return Point2D{vol(x), vol(y)};
}

int main() {
    const double dmin = std::numeric_limits<double>::min();
    const std::vector<Point2D> pts = {vp(0.0, 0.0), vp(-dmin, 0.0), vp(1.0, 0.0)};
    const auto r = simplify_dp(pts, 0.0);
    std::printf("chord_end_dmin err=%d n=%zu\n", static_cast<int>(r.error), r.points.size());
    const std::vector<Point2D> ok = {vp(0.0, 0.0), vp(-1.0e-3, 0.0), vp(1.0, 0.0)};
    const auto rok = simplify_dp(ok, 0.0);
    std::printf("chord_end_mm err=%d n=%zu\n", static_cast<int>(rok.error), rok.points.size());
    return 0;
}
