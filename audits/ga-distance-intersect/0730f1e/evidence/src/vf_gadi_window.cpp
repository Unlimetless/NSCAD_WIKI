// Independent verifier probe 3: the parameter window of intersect_segments and segments_overlap,
// compared with the length-scaled kernel helper detail::param_on_segment.
#include "nscad/geometry.hpp"
#include "internal/tolerance.hpp"
#include <cstdio>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::detail::param_on_segment;

namespace {
void seg(const char* tag, bool ok, const Point2D& p) {
    std::printf("%s ok=%d out=(%.17g,%.17g)\n", tag, ok ? 1 : 0, p.x, p.y);
}
void ov(const char* tag, bool b, bool helper) {
    std::printf("%s flag=%d helper=%d\n", tag, b ? 1 : 0, helper ? 1 : 0);
}
} // namespace

int main() {
    // (a) 0.5 m before the start of a 1e6 m segment: exact parameter -0.5/1e6 = -5e-7
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0e6, 0.0},
                                                   Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, o);
        seg("W long_start_miss", k, o);
        std::printf("W long_start_helper param_on_segment=%d\n",
                    param_on_segment(-0.5 / 1.0e6, 1.0e6) ? 1 : 0);
    }
    // (b) 0.5 um before the start of a 1 m segment: exact parameter -5e-7
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                   Point2D{-5.0e-7, -1.0}, Point2D{-5.0e-7, 1.0}, o);
        seg("W short_start_miss", k, o);
        std::printf("W short_start_helper param_on_segment=%d\n",
                    param_on_segment(-5.0e-7, 1.0) ? 1 : 0);
    }
    // (c) 5 mm before the start of a 1 m segment: exact parameter -5e-3
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                   Point2D{-5.0e-3, -1.0}, Point2D{-5.0e-3, 1.0}, o);
        seg("W short_far_miss", k, o);
        std::printf("W short_far_helper param_on_segment=%d\n",
                    param_on_segment(-5.0e-3, 1.0) ? 1 : 0);
    }
    // (d) 0.5 m past the end of a 1e6 m segment: exact parameter 1 + 0.5/1e6
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0e6, 0.0},
                                                   Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, o);
        seg("W long_end_miss", k, o);
        std::printf("W long_end_helper param_on_segment=%d\n",
                    param_on_segment(1.0 + 0.5 / 1.0e6, 1.0e6) ? 1 : 0);
    }
    // (e) segments_overlap, 5 mm gap after a 10000 m segment
    ov("W ov_gap_5mm",
       Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                  Point2D{10000.005, 0.0}, Point2D{10001.0, 0.0}),
       param_on_segment(1.0 + 0.005 / 10000.0, 10000.0));
    // (f) segments_overlap, 0.5 um gap after a 10000 m segment
    ov("W ov_gap_0p5um",
       Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                  Point2D{10000.0000005, 0.0}, Point2D{10001.0, 0.0}),
       param_on_segment(1.0 + 0.0000005 / 10000.0, 10000.0));
    // (g) segments_overlap, 2 um gap after a 10000 m segment
    ov("W ov_gap_2um",
       Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                  Point2D{10000.000002, 0.0}, Point2D{10001.0, 0.0}),
       param_on_segment(1.0 + 0.000002 / 10000.0, 10000.0));
    // (h) segments_overlap on a 5e-7 m segment, which is_zero rejects
    ov("W ov_tiny_len",
       Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0},
                                  Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0}),
       param_on_segment(0.5, 5.0e-7));
    // (i) intersect_segments still intersects a 5e-7 m segment
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0},
                                                   Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}, o);
        seg("W seg_tiny_len", k, o);
    }
    return 0;
}
