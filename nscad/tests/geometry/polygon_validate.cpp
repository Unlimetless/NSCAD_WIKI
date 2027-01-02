// Tests for src/polygon/PolygonValidate.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "internal/arrangement.hpp"
#include "internal/loop_width.hpp"
#include "nscad/precision.hpp"

#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

TEST_CASE(Polygon_IsSimpleDetection) {
    // Simple convex ring
    Polygon2D rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};
    ASSERT_TRUE(rect.is_simple());

    // Simple concave (L-shaped) ring
    Polygon2D l_shape{{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {5.0, 5.0}, {5.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(l_shape.is_simple());

    // Bow-tie (self-crossing) ring
    Polygon2D bowtie{{0.0, 0.0}, {20.0, 0.0}, {0.0, 20.0}, {20.0, 20.0}};
    ASSERT_FALSE(bowtie.is_simple());

    // Degenerate rings are not simple
    Polygon2D degenerate{{0.0, 0.0}, {10.0, 0.0}};
    ASSERT_FALSE(degenerate.is_simple());

    return true;
}

TEST_CASE(Polygon_ExactGeometricEpsEdgeCountsAsZeroLength) {
    // An edge of exact length GEOMETRIC_EPS has length_sq == MIN_LEN_SQ and
    // must count as zero-length under the closed (<=) boundary rule.
    Polygon2D poly{
        {0.0, 0.0}, {policy::GEOMETRIC_EPS, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_EQ(poly.vertex_count_without_zero_length_edges(), std::size_t{4});
    return true;
}

TEST_CASE(Database_ClosedPolylineExactEpsPointsIsDegenerate) {
    // Three closed vertices all within closed GEOMETRIC_EPS (length_sq == MIN_LEN_SQ)
    // coincide to one point and must be refused as DegeneratePolyline.
    CadDatabase db;
    const uint64_t id = db.add_polyline(
        {{0.0, 0.0}, {policy::GEOMETRIC_EPS, 0.0}, {0.0, policy::GEOMETRIC_EPS}}, true);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    return true;
}

TEST_CASE(Database_AddArcExactAngleEpsIsDegenerate) {
    // Arc span must be strictly greater than ANGLE_EPS; exact ANGLE_EPS is DegenerateArc.
    CadDatabase db;
    ASSERT_EQ(db.add_arc({0.0, 0.0}, 5.0, 0.0, policy::ANGLE_EPS), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegenerateArc);
    ASSERT_TRUE(db.add_arc({0.0, 0.0}, 5.0, 0.0, 2.0 * policy::ANGLE_EPS) > 0);
    return true;
}

namespace {

double scan_loop_width(const std::vector<Point2D>& loop) {
    const std::size_t n = loop.size();
    double best = 0.0;
    bool any = false;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = loop[i];
        const Point2D& b = loop[(i + 1) % n];
        const Point2D dir = b - a;
        const double len = dir.length();
        if (!(len > 0.0)) {
            continue;
        }
        double reach = 0.0;
        for (const Point2D& p : loop) {
            const double dist = std::abs((p - a).cross(dir)) / len;
            if (dist > reach) {
                reach = dist;
            }
        }
        if (!any || reach < best) {
            best = reach;
            any = true;
        }
    }
    return any ? best : 0.0;
}

std::vector<Point2D> circle_pts(std::size_t n, double r) {
    std::vector<Point2D> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        v.push_back(Point2D{r * std::cos(t), r * std::sin(t)});
    }
    return v;
}

}  // namespace

TEST_CASE(Polygon_IsSimpleFifteenThousandGon) {
    const Polygon2D huge(circle_pts(15000, 10.0));
    const auto t0 = std::chrono::steady_clock::now();
    ASSERT_TRUE(huge.is_simple());
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    ASSERT_TRUE(ms <= 400.0);
    return true;
}

TEST_CASE(Polygon_LoopWidthHullPathBitEqualToScan) {
    const std::size_t sizes[] = {65, 128, 1000};
    for (const std::size_t n : sizes) {
        const std::vector<Point2D> pts = circle_pts(n, 10.0);
        const double scanned = scan_loop_width(pts);
        const double hulled = detail::loop_width(pts);
        ASSERT_EQ(std::bit_cast<std::uint64_t>(hulled), std::bit_cast<std::uint64_t>(scanned));
    }
    std::vector<Point2D> star;
    star.reserve(80);
    for (std::size_t i = 0; i < 80; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / 80.0;
        const double r = (i % 2) != 0 ? 6.0 : 10.0;
        star.push_back(Point2D{r * std::cos(t), r * std::sin(t)});
    }
    ASSERT_EQ(std::bit_cast<std::uint64_t>(detail::loop_width(star)),
              std::bit_cast<std::uint64_t>(scan_loop_width(star)));
    return true;
}

TEST_CASE(Polygon_RingSideIndexBucketKeepsEpsNeighbour) {
    const std::vector<Point2D> ell{{0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0},
                                   {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}};
    const arrangement::RingSideIndex index(ell);
    const int on = index.dir_on_segment(Point2D{6.0, 2.0}, Point2D{2.0, 2.0});
    const int below =
        index.dir_on_segment(Point2D{6.0, 2.0 - 0.5e-6}, Point2D{2.0, 2.0 - 0.5e-6});
    ASSERT_TRUE(on != 0);
    ASSERT_EQ(below, on);

    const std::vector<Point2D> square{{0.0, 0.0}, {6.0, 0.0}, {6.0, 6.0}, {0.0, 6.0}};
    const arrangement::RingSideIndex box(square);
    ASSERT_TRUE(box.winding_at(Point2D{3.0, 3.0}) != 0);
    ASSERT_TRUE(box.dir_on_segment(Point2D{0.0, 0.0}, Point2D{6.0, 0.0}) != 0);
    ASSERT_TRUE(box.dir_on_segment(Point2D{1.0, 6.0}, Point2D{5.0, 6.0}) != 0);
    ASSERT_TRUE(box.dir_on_segment(Point2D{0.0, 1.0}, Point2D{0.0, 2.0}) != 0);
    return true;
}
