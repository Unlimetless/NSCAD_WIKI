#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <limits>
#include <utility>

namespace {
void clip_row(const char* tag, const nscad::kernel::Point2D& p1, const nscad::kernel::Point2D& p2,
              const nscad::kernel::Bounds2D& box) {
    const nscad::kernel::Geometry::ClipLineResult res = nscad::kernel::Geometry::clip_line_to_box(p1, p2, box);
    std::printf("%s %d %.17g %.17g %.17g %.17g\n", tag, res.intersects ? 1 : 0, res.enter.x, res.enter.y,
                res.exit.x, res.exit.y);
}
}  // namespace

int main() {
    using nscad::kernel::Bounds2D;
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    // F7: clip_line_to_box with non-finite corners.
    const Point2D lp1{0.0, 0.5};
    const Point2D lp2{2.0, 0.5};
    {
        Bounds2D b;
        b.min_pt = Point2D{0.0, 0.0};
        b.max_pt = Point2D{1.0, 1.0};
        b.empty = false;
        clip_row("F7_FINITE", lp1, lp2, b);
        Bounds2D nan_max = b;
        nan_max.max_pt = Point2D{nan, 1.0};
        clip_row("F7_NAN_MAX", lp1, lp2, nan_max);
        Bounds2D nan_min = b;
        nan_min.min_pt = Point2D{nan, 0.0};
        clip_row("F7_NAN_MIN", lp1, lp2, nan_min);
        Bounds2D inf_max = b;
        inf_max.max_pt = Point2D{inf, 1.0};
        clip_row("F7_INF_MAX", lp1, lp2, inf_max);
        Bounds2D neginf_max = b;
        neginf_max.max_pt = Point2D{-inf, 1.0};
        clip_row("F7_NEGINF_MAX", lp1, lp2, neginf_max);
        Bounds2D empty_box;
        clip_row("F7_EMPTY", lp1, lp2, empty_box);
        clip_row("F7_NAN_LINE", Point2D{nan, 0.5}, lp2, b);
    }

    // F8: segments_overlap with non-finite endpoints.
    {
        const Point2D p1{0.0, 0.0}, p2{10.0, 0.0}, p3{4.0, 0.0}, p4{12.0, 0.0};
        const auto row = [](const char* tag, const Point2D& a, const Point2D& b, const Point2D& c, const Point2D& d) {
            const bool ok = Geometry::segments_overlap(a, b, c, d);
            std::printf("%s %d\n", tag, ok ? 1 : 0);
        };
        row("F8_FINITE", p1, p2, p3, p4);
        row("F8_P4_NAN", p1, p2, p3, Point2D{nan, nan});
        row("F8_P4_INF", p1, p2, p3, Point2D{inf, 0.0});
        row("F8_P4_NEGINF", p1, p2, p3, Point2D{-inf, 0.0});
        row("F8_P3_NAN", p1, p2, Point2D{nan, nan}, p4);
        row("F8_P3_INF", p1, p2, Point2D{inf, 0.0}, p4);
        row("F8_P3_NEGINF", p1, p2, Point2D{-inf, 0.0}, p4);
        row("F8_P1_NAN", Point2D{nan, nan}, p2, p3, p4);
        row("F8_P2_NAN", p1, Point2D{nan, nan}, p3, p4);
        row("F8_P1_INF", Point2D{inf, 0.0}, p2, p3, p4);
        row("F8_P2_INF", p1, Point2D{inf, 0.0}, p3, p4);
    }

    // F9: closest_point_on_segment with a non-finite query.
    {
        const Point2D a{0.0, 0.0}, b{1.0, 0.0};
        const Point2D cinf = Geometry::closest_point_on_segment(Point2D{inf, 0.0}, a, b);
        std::printf("F9_INF %.17g %.17g\n", cinf.x, cinf.y);
        const Point2D cneg = Geometry::closest_point_on_segment(Point2D{-inf, 0.0}, a, b);
        std::printf("F9_NEGINF %.17g %.17g\n", cneg.x, cneg.y);
        const Point2D cnan = Geometry::closest_point_on_segment(Point2D{nan, nan}, a, b);
        std::printf("F9_NAN %.17g %.17g\n", cnan.x, cnan.y);
        std::printf("F9_DIST_INF %.17g\n", Geometry::distance_to_segment(Point2D{inf, 0.0}, a, b));
        std::printf("F9_DIST_NAN %.17g\n", Geometry::distance_to_segment(Point2D{nan, nan}, a, b));
    }

    // F10: angle with signed zero and a non-finite origin.
    std::printf("F10_ZERO_ZERO %.17g\n", Geometry::angle(Point2D{0.0, 0.0}, Point2D{0.0, 0.0}));
    std::printf("F10_ZERO_NEGZERO %.17g\n", Geometry::angle(Point2D{0.0, 0.0}, Point2D{-0.0, -0.0}));
    std::printf("F10_INF_ORIGIN %.17g\n", Geometry::angle(Point2D{inf, 0.0}, Point2D{1.0, 0.0}));
    std::printf("F10_NEGINF_ORIGIN %.17g\n", Geometry::angle(Point2D{-inf, 0.0}, Point2D{1.0, 0.0}));
    std::printf("F10_NAN %.17g\n", Geometry::angle(Point2D{nan, nan}, Point2D{1.0, 0.0}));

    // F11: extend_segment with an overflowing length.
    {
        const std::pair<Point2D, Point2D> over = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{1e200, 1e200}, 1.0, 1.0);
        std::printf("F11_OVER %.17g %.17g %.17g %.17g\n", over.first.x, over.first.y, over.second.x, over.second.y);
        const std::pair<Point2D, Point2D> norm = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1.0, 2.0);
        std::printf("F11_NORM %.17g %.17g %.17g %.17g\n", norm.first.x, norm.first.y, norm.second.x, norm.second.y);
        const std::pair<Point2D, Point2D> nand = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, nan, nan);
        std::printf("F11_NAN %.17g %.17g %.17g %.17g\n", nand.first.x, nand.first.y, nand.second.x, nand.second.y);
        const std::pair<Point2D, Point2D> zero = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, 1.0, 2.0);
        std::printf("F11_ZERO %.17g %.17g %.17g %.17g\n", zero.first.x, zero.first.y, zero.second.x, zero.second.y);
    }
    return 0;
}
