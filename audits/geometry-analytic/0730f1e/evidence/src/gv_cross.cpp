#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"

#include <cstdio>
#include <limits>

namespace {
void show(const char* tag, int ok, const nscad::kernel::Point2D& p) {
    std::printf("%s %d %.17g %.17g\n", tag, ok, p.x, p.y);
}
}  // namespace

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // F1: shallow in-segment crossing at MAX_COORDINATE.
    {
        const Point2D p1{0.0, 0.0}, p2{1e8, 0.0}, p3{0.0, 1.0}, p4{1e8, -1.0};
        Point2D out{7.25, -7.25};
        const bool ok = Geometry::intersect_lines(p1, p2, p3, p4, out);
        show("F1_SHALLOW_LINES", ok ? 1 : 0, out);
        Point2D out2{7.25, -7.25};
        const bool ok2 = Geometry::intersect_segments(p1, p2, p3, p4, out2);
        show("F1_SHALLOW_SEGS", ok2 ? 1 : 0, out2);
    }
    // F1: clear 20 m crossing on the same base.
    {
        const Point2D p1{0.0, 0.0}, p2{1e8, 0.0}, p3{0.0, 20.0}, p4{1e8, -20.0};
        Point2D out{7.25, -7.25};
        const bool ok = Geometry::intersect_lines(p1, p2, p3, p4, out);
        show("F1_CLEAR_LINES", ok ? 1 : 0, out);
        Point2D out2{7.25, -7.25};
        const bool ok2 = Geometry::intersect_segments(p1, p2, p3, p4, out2);
        show("F1_CLEAR_SEGS", ok2 ? 1 : 0, out2);
    }
    // F1: true parallel 1 m offset.
    {
        const Point2D p1{0.0, 0.0}, p2{1e8, 0.0}, p3{0.0, 1.0}, p4{1e8, 1.0};
        Point2D out{7.25, -7.25};
        const bool ok = Geometry::intersect_lines(p1, p2, p3, p4, out);
        show("F1_PAR_LINES", ok ? 1 : 0, out);
        Point2D out2{7.25, -7.25};
        const bool ok2 = Geometry::intersect_segments(p1, p2, p3, p4, out2);
        show("F1_PAR_SEGS", ok2 ? 1 : 0, out2);
    }
    // F2: crossing 50 m past a 1e8 segment.
    {
        const Point2D p1{0.0, 0.0}, p2{1e8, 0.0}, p3{100000050.0, -1.0}, p4{100000050.0, 1.0};
        Point2D out{7.25, -7.25};
        const bool ok = Geometry::intersect_segments(p1, p2, p3, p4, out);
        show("F2_PASTLONG", ok ? 1 : 0, out);
        const Point2D d1 = p2 - p1;
        const Point2D d2 = p4 - p3;
        const double det = d1.cross(d2);
        const double t = (p3 - p1).cross(d2) / det;
        const double len = d1.length();
        const bool helper = nscad::kernel::detail::param_on_segment(t, len);
        std::printf("F2_PASTLONG_T %.17g %.17g %d\n", t, (t - 1.0) * len, helper ? 1 : 0);
    }
    // F2: crossing 2^-20 m past a 1/64 m segment.
    {
        const double x = 0.015625 + 9.5367431640625e-07;
        const Point2D p1{0.0, 0.0}, p2{0.015625, 0.0}, p3{x, -1.0}, p4{x, 1.0};
        Point2D out{7.25, -7.25};
        const bool ok = Geometry::intersect_segments(p1, p2, p3, p4, out);
        show("F2_PASTSHORT", ok ? 1 : 0, out);
        const Point2D d1 = p2 - p1;
        const Point2D d2 = p4 - p3;
        const double det = d1.cross(d2);
        const double t = (p3 - p1).cross(d2) / det;
        const double len = d1.length();
        const bool helper = nscad::kernel::detail::param_on_segment(t, len);
        std::printf("F2_PASTSHORT_T %.17g %.17g %d\n", t, (t - 1.0) * len, helper ? 1 : 0);
    }
    // Output preservation on failure.
    {
        const Point2D p1{nan, nan}, p2{1e8, 0.0}, p3{0.0, 1.0}, p4{1e8, -1.0};
        Point2D out{7.25, -7.25};
        const bool ok = Geometry::intersect_lines(p1, p2, p3, p4, out);
        show("OUT_LINES_NAN", ok ? 1 : 0, out);
        Point2D out2{7.25, -7.25};
        const bool ok2 = Geometry::intersect_segments(p1, p2, p3, p4, out2);
        show("OUT_SEGS_NAN", ok2 ? 1 : 0, out2);
    }
    return 0;
}
