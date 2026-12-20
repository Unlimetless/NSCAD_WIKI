// Independent reviewer probe 2, ga-distance-intersect batch 2 (zrev-v1-ov2).
#include "kernel.h"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
void ov(const char* tag, bool v) { std::printf("%s overlap=%s\n", tag, v ? "true" : "false"); }
}

int main() {
    volatile double vinf = std::numeric_limits<double>::infinity();
    const double inf_v = vinf;
    const double ninf_v = -vinf;

    // 10 m near-collinear pair of near_collinear_contract.cpp (below_clip edge pair).
    const Point2D a1{10.0, 0.0};
    const Point2D a2{0.0, 0.0};
    const double eps = policy::GEOMETRIC_EPS;
    const double rise = 10.0 * 1e-9;
    const double below = 0.5 * eps;
    const Point2D b1{0.0, below};
    const Point2D b2{10.0, below + rise};
    ov("ov_10m_near_ab", Geometry::segments_overlap(a1, a2, b1, b2));
    ov("ov_10m_near_ba", Geometry::segments_overlap(b1, b2, a1, a2));

    // exact-boundary clip of the same contract test.
    const Point2D e1{0.0, eps - rise};
    const Point2D e2{10.0, eps};
    ov("ov_10m_exact_ab", Geometry::segments_overlap(a1, a2, e1, e2));
    ov("ov_10m_exact_ba", Geometry::segments_overlap(e1, e2, a1, a2));

    // above-boundary clip (one ULP above eps).
    const double above = std::nextafter(eps, 1.0);
    const Point2D g1{0.0, above};
    const Point2D g2{10.0, above + rise};
    ov("ov_10m_above_ab", Geometry::segments_overlap(a1, a2, g1, g2));
    ov("ov_10m_above_ba", Geometry::segments_overlap(g1, g2, a1, a2));

    // cross_clip of the same contract test.
    const double half_rise = 0.5 * rise;
    const Point2D c1{0.0, half_rise};
    const Point2D c2{10.0, -half_rise};
    ov("ov_10m_cross_ab", Geometry::segments_overlap(a1, a2, c1, c2));
    ov("ov_10m_cross_ba", Geometry::segments_overlap(c1, c2, a1, a2));

    // non-finite -Inf coordinates on every slot.
    ov("ov_ninf_p1x", Geometry::segments_overlap(Point2D{ninf_v, 0.0}, Point2D{4.0, 0.0},
                                                Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_ninf_p2x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{ninf_v, 0.0},
                                                Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_ninf_p3x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                Point2D{ninf_v, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_ninf_p4x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                Point2D{2.0, 0.0}, Point2D{ninf_v, 0.0}));
    ov("ov_ninf_p1y", Geometry::segments_overlap(Point2D{0.0, ninf_v}, Point2D{4.0, 0.0},
                                                Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_ninf_p2y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, ninf_v},
                                                Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_ninf_p3y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                Point2D{2.0, ninf_v}, Point2D{3.0, 0.0}));
    ov("ov_ninf_p4y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                Point2D{2.0, 0.0}, Point2D{3.0, ninf_v}));
    ov("ov_inf_p1y", Geometry::segments_overlap(Point2D{0.0, inf_v}, Point2D{4.0, 0.0},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_inf_p2y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, inf_v},
                                               Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));

    // signed zero and negative-coordinate overlap.
    ov("ov_signed_zero", Geometry::segments_overlap(Point2D{-0.0, -0.0}, Point2D{4.0, 0.0},
                                                  Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    ov("ov_neg", Geometry::segments_overlap(Point2D{-4.0, 0.0}, Point2D{0.0, 0.0},
                                           Point2D{-3.0, 0.0}, Point2D{-2.0, 0.0}));
    return 0;
}
