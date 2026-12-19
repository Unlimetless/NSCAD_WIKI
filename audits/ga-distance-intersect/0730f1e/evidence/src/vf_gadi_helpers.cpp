// Independent verifier probe 9: helpers-pass measurements and closest_on_segment comparison.
#include "nscad/geometry.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/tolerance.hpp"
#include <cstdio>
#include <cmath>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::detail::param_on_segment;
using nscad::kernel::internal::closest_on_segment;

namespace {
void fin(const char* tag, const Point2D& p) {
    std::printf("%s x_finite=%d y_finite=%d x=%.17g y=%.17g\n", tag,
                std::isfinite(p.x) ? 1 : 0, std::isfinite(p.y) ? 1 : 0, p.x, p.y);
}
void seg(const char* tag, bool ok, const Point2D& p, bool helper) {
    std::printf("%s ok=%d out=(%.17g,%.17g) helper=%d\n", tag, ok ? 1 : 0, p.x, p.y, helper ? 1 : 0);
}
} // namespace

int main() {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    {
        Point2D o{7.0, 7.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                                   Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, o);
        seg("H long_10000", k, o, param_on_segment(-0.005 / 10000.0, 10000.0));
    }
    {
        Point2D o{7.0, 7.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                   Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, o);
        seg("H control_5mm", k, o, param_on_segment(-0.005, 1.0));
    }
    {
        Point2D o{7.0, 7.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                   Point2D{-5.0e-7, -1.0}, Point2D{-5.0e-7, 1.0}, o);
        seg("H control_0p5um", k, o, param_on_segment(-5.0e-7, 1.0));
    }
    {
        const Point2D g = Geometry::closest_point_on_segment(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
        fin("H geom_nan", g);
        const Point2D h = closest_on_segment(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
        fin("H helper_nan", h);
        const Point2D g2 = Geometry::closest_point_on_segment(Point2D{1.0, 2.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0});
        fin("H geom_ctrl", g2);
        const Point2D h2 = closest_on_segment(Point2D{1.0, 2.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0});
        fin("H helper_ctrl", h2);
    }
    {
        Point2D o{7.0, 7.0};
        const bool lines_ok =
            Geometry::intersect_lines(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{1.0, 1.0}, o);
        Point2D o2{7.0, 7.0};
        const bool segs_ok = Geometry::intersect_segments(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                         Point2D{1.0, 1.0}, o2);
        const bool ov =
            Geometry::segments_overlap(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{1.0, 0.0});
        const double dist = Geometry::distance(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0});
        const Point2D cp =
            Geometry::closest_point_on_segment(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
        const double dseg = Geometry::distance_to_segment(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
        std::printf("H nan_gate lines=%d segs=%d overlap=%d dist_fin=%d closest_fin=%d dseg_fin=%d\n",
                    lines_ok ? 1 : 0, segs_ok ? 1 : 0, ov ? 1 : 0, std::isfinite(dist) ? 1 : 0,
                    (std::isfinite(cp.x) && std::isfinite(cp.y)) ? 1 : 0, std::isfinite(dseg) ? 1 : 0);
    }
    return 0;
}