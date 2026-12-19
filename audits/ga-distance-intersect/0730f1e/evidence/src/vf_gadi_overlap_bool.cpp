// Independent verifier probe 6: segments_overlap booleans printed for the reference oracle.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void ov(const char* tag, bool b) { std::printf("%s overlap=%s\n", tag, b ? "true" : "false"); }
} // namespace

int main() {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    ov("O pair_overlap", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    ov("O pair_disjoint", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("O pair_touch", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{4.0, 0.0}, Point2D{6.0, 0.0}));
    ov("O long_gap_5mm", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.005, 0.0}, Point2D{10001.0, 0.0}));
    ov("O long_gap_0p5um", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.0000005, 0.0}, Point2D{10001.0, 0.0}));
    ov("O long_gap_2um", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.000002, 0.0}, Point2D{10001.0, 0.0}));
    ov("O tiny_len", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0}, Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0}));
    ov("O c8_forward_100", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8}));
    ov("O c8_swapped_100", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8}, Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    ov("O nan_p4_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{nan_v, 0.0}));
    return 0;
}
