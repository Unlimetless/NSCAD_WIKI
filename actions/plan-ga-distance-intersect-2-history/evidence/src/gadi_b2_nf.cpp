// Per-argument non-finite inputs for ga-distance-intersect batch 2.
#include "nscad/geometry.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_nan = std::numeric_limits<double>::quiet_NaN();
volatile double g_inf = std::numeric_limits<double>::infinity();
volatile double g_ninf = -std::numeric_limits<double>::infinity();

double nan_v() { return g_nan; }
double inf_v() { return g_inf; }
double ninf_v() { return g_ninf; }

void print_pt(const char* tag, bool ok, const Point2D& hit, const Point2D& before) {
    const int preserved =
        (std::bit_cast<std::uint64_t>(hit.x) == std::bit_cast<std::uint64_t>(before.x) &&
         std::bit_cast<std::uint64_t>(hit.y) == std::bit_cast<std::uint64_t>(before.y))
            ? 1
            : 0;
    std::printf("%s ok=%d hit=(%.17g,%.17g) preserved=%d\n",
                tag, ok ? 1 : 0, hit.x, hit.y, preserved);
}

void print_bool(const char* tag, bool v) {
    std::printf("%s %d\n", tag, v ? 1 : 0);
}

}  // namespace

int main() {
    const Point2D seed{7.0, 7.0};
    const Point2D a{0.0, 0.0};
    const Point2D b{2.0, 2.0};
    const Point2D c{0.0, 2.0};
    const Point2D d{2.0, 0.0};

    {
        Point2D hit = seed;
        print_pt("il_nan_p1x", Geometry::intersect_lines(Point2D{nan_v(), 0.0}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p1y", Geometry::intersect_lines(Point2D{0.0, nan_v()}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p2x", Geometry::intersect_lines(a, Point2D{nan_v(), 2.0}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p2y", Geometry::intersect_lines(a, Point2D{2.0, nan_v()}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p3x", Geometry::intersect_lines(a, b, Point2D{nan_v(), 2.0}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p3y", Geometry::intersect_lines(a, b, Point2D{0.0, nan_v()}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p4x", Geometry::intersect_lines(a, b, c, Point2D{nan_v(), 0.0}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_nan_p4y", Geometry::intersect_lines(a, b, c, Point2D{2.0, nan_v()}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p1x", Geometry::intersect_lines(Point2D{inf_v(), 0.0}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p1x", Geometry::intersect_lines(Point2D{ninf_v(), 0.0}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p1y", Geometry::intersect_lines(Point2D{0.0, inf_v()}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p1y", Geometry::intersect_lines(Point2D{0.0, ninf_v()}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p2x", Geometry::intersect_lines(a, Point2D{inf_v(), 2.0}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p2x", Geometry::intersect_lines(a, Point2D{ninf_v(), 2.0}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p2y", Geometry::intersect_lines(a, Point2D{2.0, inf_v()}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p2y", Geometry::intersect_lines(a, Point2D{2.0, ninf_v()}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p3x", Geometry::intersect_lines(a, b, Point2D{inf_v(), 2.0}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p3x", Geometry::intersect_lines(a, b, Point2D{ninf_v(), 2.0}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p3y", Geometry::intersect_lines(a, b, Point2D{0.0, inf_v()}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p3y", Geometry::intersect_lines(a, b, Point2D{0.0, ninf_v()}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p4x", Geometry::intersect_lines(a, b, c, Point2D{inf_v(), 0.0}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p4x", Geometry::intersect_lines(a, b, c, Point2D{ninf_v(), 0.0}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_inf_p4y", Geometry::intersect_lines(a, b, c, Point2D{2.0, inf_v()}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("il_ninf_p4y", Geometry::intersect_lines(a, b, c, Point2D{2.0, ninf_v()}, hit), hit, seed);
    }

    {
        Point2D hit = seed;
        print_pt("is_nan_p1x", Geometry::intersect_segments(Point2D{nan_v(), 0.0}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p1y", Geometry::intersect_segments(Point2D{0.0, nan_v()}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p2x", Geometry::intersect_segments(a, Point2D{nan_v(), 2.0}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p2y", Geometry::intersect_segments(a, Point2D{2.0, nan_v()}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p3x", Geometry::intersect_segments(a, b, Point2D{nan_v(), 2.0}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p3y", Geometry::intersect_segments(a, b, Point2D{0.0, nan_v()}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p4x", Geometry::intersect_segments(a, b, c, Point2D{nan_v(), 0.0}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_nan_p4y", Geometry::intersect_segments(a, b, c, Point2D{2.0, nan_v()}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_inf_p1x", Geometry::intersect_segments(Point2D{inf_v(), 0.0}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_ninf_p1x", Geometry::intersect_segments(Point2D{ninf_v(), 0.0}, b, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_inf_p2y", Geometry::intersect_segments(a, Point2D{2.0, inf_v()}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_ninf_p2y", Geometry::intersect_segments(a, Point2D{2.0, ninf_v()}, c, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_inf_p3x", Geometry::intersect_segments(a, b, Point2D{inf_v(), 2.0}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_ninf_p3x", Geometry::intersect_segments(a, b, Point2D{ninf_v(), 2.0}, d, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_inf_p4y", Geometry::intersect_segments(a, b, c, Point2D{2.0, inf_v()}, hit), hit, seed);
    }
    {
        Point2D hit = seed;
        print_pt("is_ninf_p4y", Geometry::intersect_segments(a, b, c, Point2D{2.0, ninf_v()}, hit), hit, seed);
    }

    const Point2D o1{0.0, 0.0};
    const Point2D o2{4.0, 0.0};
    const Point2D o3{2.0, 0.0};
    const Point2D o4{3.0, 0.0};
    print_bool("ov_inf_p1y", Geometry::segments_overlap(Point2D{0.0, inf_v()}, o2, o3, o4));
    print_bool("ov_inf_p2y", Geometry::segments_overlap(o1, Point2D{4.0, inf_v()}, o3, o4));
    print_bool("ov_ninf_p1x", Geometry::segments_overlap(Point2D{ninf_v(), 0.0}, o2, o3, o4));
    print_bool("ov_ninf_p2x", Geometry::segments_overlap(o1, Point2D{ninf_v(), 0.0}, o3, o4));
    return 0;
}
