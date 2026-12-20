// Numeric hits and overlap flags for the batch 2 reference oracle.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

void print_hit(const char* tag, bool ok, const Point2D& hit) {
    std::printf("%s ok=%d x=%.17g y=%.17g\n", tag, ok ? 1 : 0, hit.x, hit.y);
}

void print_ov(const char* tag, bool v) {
    std::printf("%s overlap=%s\n", tag, v ? "true" : "false");
}

}  // namespace

int main() {
    Point2D hit{0.0, 0.0};
    print_hit("diag", Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                               Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("unit_cross", Geometry::intersect_segments(Point2D{0.0, 5.0}, Point2D{10.0, 5.0},
                                                        Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("endpoint_touch", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 0.0},
                                                            Point2D{2.0, 0.0}, Point2D{2.0, 2.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("t_junction", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                        Point2D{5.0, 0.0}, Point2D{5.0, 5.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("miss_1e6_start", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                                            Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("miss_1e6_end", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                                          Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, hit), hit);
    hit = Point2D{7.0, 7.0};
    print_hit("miss_0p1_half_um", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.1, 0.0},
                                                              Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("miss_1e8_end", Geometry::intersect_segments(
                                  Point2D{-nscad::kernel::policy::MAX_COORDINATE, 0.0},
                                  Point2D{nscad::kernel::policy::MAX_COORDINATE, 0.0},
                                  Point2D{nscad::kernel::policy::MAX_COORDINATE + 0.5, -1.0},
                                  Point2D{nscad::kernel::policy::MAX_COORDINATE + 0.5, 1.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("miss_10km_5mm", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                                           Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("miss_1m_half_um", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                             Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("short_5e7", Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0},
                                                       Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}, hit), hit);
    hit = Point2D{0.0, 0.0};
    print_hit("env_cross", Geometry::intersect_segments(
                               Point2D{-nscad::kernel::policy::MAX_COORDINATE, 0.0},
                               Point2D{nscad::kernel::policy::MAX_COORDINATE, 0.0},
                               Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit), hit);

    print_ov("ov_finite", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                    Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    print_ov("ov_100_1_ab", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                                      Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    print_ov("ov_100_1_ba", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                                      Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    print_ov("ov_1e6_1_ab", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                                      Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    print_ov("ov_1e6_1_ba", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                                      Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
    print_ov("ov_touch", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                   Point2D{10.0, 0.0}, Point2D{20.0, 0.0}));
    print_ov("ov_disjoint", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                      Point2D{12.0, 0.0}, Point2D{20.0, 0.0}));
    print_ov("ov_gap_5mm", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                                     Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0}));
    print_ov("ov_gap_half_um", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                                         Point2D{10000.0 + 5e-7, 0.0}, Point2D{20000.0, 0.0}));
    print_ov("ov_env", Geometry::segments_overlap(
                           Point2D{-nscad::kernel::policy::MAX_COORDINATE, 0.0},
                           Point2D{nscad::kernel::policy::MAX_COORDINATE, 0.0},
                           Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    std::printf("hatch_0p5_d_p1=%.17g\n",
                Geometry::distance_to_segment(Point2D{0.0, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}));
    std::printf("hatch_0p5_d_q1=%.17g\n",
                Geometry::distance_to_segment(Point2D{-0.5, -1.0}, Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
    std::printf("hatch_end_only_d_q1=%.17g\n",
                Geometry::distance_to_segment(Point2D{20.0, 1.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    std::printf("hatch_end_only_d_q2=%.17g\n",
                Geometry::distance_to_segment(Point2D{10.0, 5e-7}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    return 0;
}
