// NSCAD 2D CAD Kernel - L2 ellipse point, box, closest point, tessellation,
// and line hits. Snap still excludes ellipse; that lock stays in
// tests/geometry/snap_engine.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

const Point2D kCenter{0.0, 0.0};
const Point2D kMajor{4.0, 0.0};
constexpr double kRatio = 0.5;

[[nodiscard]] bool on_ellipse(const Point2D& p, const Point2D& center, const Point2D& major,
                              double ratio) {
    const double a = major.length();
    const Point2D u_hat = major / a;
    const Point2D v_hat{-u_hat.y, u_hat.x};
    const Point2D rel = p - center;
    const double alpha = rel.dot(u_hat) / a;
    const double beta = rel.dot(v_hat) / (a * ratio);
    return std::fabs(alpha * alpha + beta * beta - 1.0) <= 1e-9;
}

} // namespace

TEST_CASE(EllipseL2_PointAtAxisEnds) {
    const Point2D p0 = Geometry::ellipse_point(kCenter, kMajor, kRatio, 0.0);
    const Point2D p90 = Geometry::ellipse_point(kCenter, kMajor, kRatio, 0.5 * PI);
    ASSERT_NEAR(p0.x, 4.0, 1e-12);
    ASSERT_NEAR(p0.y, 0.0, 1e-12);
    ASSERT_NEAR(p90.x, 0.0, 1e-12);
    ASSERT_NEAR(p90.y, 2.0, 1e-12);
    return true;
}

TEST_CASE(EllipseL2_PointLargeAngleIsFinite) {
    const double t = 1048576.0 + 10.0;
    const Point2D p = Geometry::ellipse_point(kCenter, kMajor, kRatio, t);
    ASSERT_TRUE(std::isfinite(p.x) && std::isfinite(p.y));
    ASSERT_TRUE(on_ellipse(p, kCenter, kMajor, kRatio));
    return true;
}

TEST_CASE(EllipseL2_PointRejectsDegenerate) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D bad = Geometry::ellipse_point(kCenter, {1.0e-6, 0.0}, kRatio, 0.0);
    ASSERT_TRUE(std::isnan(bad.x) && std::isnan(bad.y));
    const Point2D nan_t = Geometry::ellipse_point(kCenter, kMajor, kRatio, nan);
    ASSERT_TRUE(std::isnan(nan_t.x) && std::isnan(nan_t.y));
    return true;
}

TEST_CASE(EllipseL2_BoundsZeroMajorIsCenterPoint) {
    const Bounds2D b = Geometry::ellipse_bounds({3.0, 4.0}, {1.0e-6, 0.0}, 0.5, 0.0, 0.0);
    ASSERT_NEAR(b.min_pt.x, 3.0, 1e-12);
    ASSERT_NEAR(b.min_pt.y, 4.0, 1e-12);
    ASSERT_NEAR(b.max_pt.x, 3.0, 1e-12);
    ASSERT_NEAR(b.max_pt.y, 4.0, 1e-12);
    CadEntity e;
    e.become(EntityType::Ellipse);
    e.center_pt() = {3.0, 4.0};
    e.major_axis() = {1.0e-6, 0.0};
    e.axis_ratio() = 0.5;
    const Bounds2D live = e.bounds();
    ASSERT_NEAR(live.min_pt.x, 3.0, 1e-12);
    ASSERT_NEAR(live.max_pt.x, 3.0, 1e-12);
    ASSERT_NEAR(live.min_pt.y, 4.0, 1e-12);
    ASSERT_NEAR(live.max_pt.y, 4.0, 1e-12);
    return true;
}

TEST_CASE(EllipseL2_ClosestPointOnAxisAligned) {
    const Point2D right = Geometry::closest_point_on_ellipse({10.0, 0.0}, kCenter, kMajor, kRatio);
    const Point2D top = Geometry::closest_point_on_ellipse({0.0, 10.0}, kCenter, kMajor, kRatio);
    ASSERT_NEAR(right.x, 4.0, 1e-9);
    ASSERT_NEAR(right.y, 0.0, 1e-9);
    ASSERT_NEAR(top.x, 0.0, 1e-9);
    ASSERT_NEAR(top.y, 2.0, 1e-9);
    return true;
}

TEST_CASE(EllipseL2_ClosestPointPartialArcDropsToEndpoint) {
    const Point2D q = Geometry::closest_point_on_ellipse({-10.0, 0.0}, kCenter, kMajor, kRatio,
                                                         -0.5 * PI, 0.5 * PI);
    ASSERT_NEAR(q.x, 0.0, 1e-9);
    ASSERT_TRUE(std::fabs(std::fabs(q.y) - 2.0) <= 1e-9);
    return true;
}

TEST_CASE(EllipseL2_TessellatePartialKeepsEnds) {
    const std::vector<Point2D> pts =
        Geometry::tessellate_ellipse(kCenter, kMajor, kRatio, -0.5 * PI, 0.5 * PI, 0.01);
    ASSERT_TRUE(pts.size() >= 3);
    ASSERT_NEAR(pts.front().x, 0.0, 1e-12);
    ASSERT_NEAR(pts.front().y, -2.0, 1e-12);
    ASSERT_NEAR(pts.back().x, 0.0, 1e-12);
    ASSERT_NEAR(pts.back().y, 2.0, 1e-12);
    return true;
}

TEST_CASE(EllipseL2_TessellateFullClosedAtLeastFour) {
    const std::vector<Point2D> coarse =
        Geometry::tessellate_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, 100.0);
    ASSERT_EQ(coarse.size(), std::size_t{4});
    ASSERT_TRUE(coarse.front().distance_to(coarse.back()) > policy::GEOMETRIC_EPS);
    const std::vector<Point2D> fine =
        Geometry::tessellate_ellipse(kCenter, kMajor, kRatio);
    ASSERT_TRUE(fine.size() >= 4);
    ASSERT_TRUE(fine.size() <= 256);
    ASSERT_TRUE(fine.front().distance_to(fine.back()) > policy::GEOMETRIC_EPS);
    return true;
}

TEST_CASE(EllipseL2_TessellateRejectsNonPositiveChordError) {
    ASSERT_TRUE(Geometry::tessellate_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, 0.0).empty());
    ASSERT_TRUE(Geometry::tessellate_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, -1.0).empty());
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_TRUE(Geometry::tessellate_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, nan).empty());
    return true;
}

TEST_CASE(EllipseL2_LineTwoHitsTangentMiss) {
    Point2D i1;
    Point2D i2;
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_line_ellipse({-10.0, 0.0}, {10.0, 0.0}, kCenter, kMajor,
                                                 kRatio, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -4.0, 1e-9);
    ASSERT_NEAR(i2.x, 4.0, 1e-9);

    ASSERT_TRUE(Geometry::intersect_line_ellipse({-10.0, 2.0}, {10.0, 2.0}, kCenter, kMajor,
                                                 kRatio, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(i1.x, 0.0, 1e-9);
    ASSERT_NEAR(i1.y, 2.0, 1e-9);

    i1 = {7.0, 7.0};
    i2 = {8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_ellipse({-10.0, 3.0}, {10.0, 3.0}, kCenter, kMajor,
                                                  kRatio, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(i1.x, 7.0, 0.0);
    ASSERT_NEAR(i2.x, 8.0, 0.0);
    return true;
}

TEST_CASE(EllipseL2_LineRejectsNanAliasAndDegenerate) {
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(Geometry::intersect_line_ellipse({nan, 0.0}, {10.0, 0.0}, kCenter, kMajor,
                                                  kRatio, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(i1.x, 7.0, 0.0);

    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_ellipse({-10.0, 0.0}, {10.0, 0.0}, kCenter, kMajor,
                                                  kRatio, 0.0, 0.0, i1, i1, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(i1.x, 7.0, 0.0);

    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_ellipse({0.0, 0.0}, {policy::GEOMETRIC_EPS, 0.0},
                                                  kCenter, kMajor, kRatio, 0.0, 0.0, i1, i2,
                                                  count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(i1.x, 7.0, 0.0);
    return true;
}

TEST_CASE(EllipseL2_LinePartialArcFiltersAndKeepsEndpointSlack) {
    Point2D i1;
    Point2D i2;
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_line_ellipse({-10.0, 0.0}, {10.0, 0.0}, kCenter, kMajor,
                                                 kRatio, -0.5 * PI, 0.5 * PI, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(i1.x, 4.0, 1e-9);

    ASSERT_TRUE(Geometry::intersect_line_ellipse({-10.0, 2.0}, {10.0, 2.0}, kCenter, kMajor,
                                                 kRatio, -0.5 * PI, 0.5 * PI, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(i1.y, 2.0, 1e-9);
    return true;
}

TEST_CASE(EllipseL2_EnvelopeAndLowRatio) {
    const Point2D far{1.0e8, -1.0e8};
    const Point2D p = Geometry::ellipse_point(far, {10.0, 0.0}, 0.1, 0.0);
    ASSERT_NEAR(p.x, 1.0e8 + 10.0, 1e-6);
    ASSERT_NEAR(p.y, -1.0e8, 1e-6);
    const Point2D q = Geometry::closest_point_on_ellipse({1.0e8 + 20.0, -1.0e8}, far,
                                                         {10.0, 0.0}, 0.1);
    ASSERT_NEAR(q.x, 1.0e8 + 10.0, 1e-6);
    ASSERT_NEAR(q.y, -1.0e8, 1e-6);
    return true;
}

TEST_CASE(EllipseL2_ClosestPointPartialArcKeepsInteriorMinimum) {
    const Point2D q{0.0, -0.5};
    const Point2D got = Geometry::closest_point_on_ellipse(q, kCenter, kMajor, kRatio, 0.0, PI);
    ASSERT_NEAR(got.x, 0.0, 1e-9);
    ASSERT_NEAR(got.y, 2.0, 1e-9);
    ASSERT_NEAR(q.distance_to(got), 2.5, 1e-9);
    return true;
}

TEST_CASE(EllipseL2_LineFarThroughThinEllipseTwoHits) {
    Point2D i1;
    Point2D i2;
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_line_ellipse({-1.0e8, 0.0}, {-1.0e8 + 1.0, 0.0}, kCenter,
                                                 {1.0, 0.0}, 0.01, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -1.0, 1e-9);
    ASSERT_NEAR(i1.y, 0.0, 1e-9);
    ASSERT_NEAR(i2.x, 1.0, 1e-9);
    ASSERT_NEAR(i2.y, 0.0, 1e-9);
    ASSERT_TRUE(on_ellipse(i1, kCenter, {1.0, 0.0}, 0.01));
    ASSERT_TRUE(on_ellipse(i2, kCenter, {1.0, 0.0}, 0.01));
    return true;
}

TEST_CASE(EllipseL2_ClosestPointLowRatioOnEllipse) {
    const Point2D query{5.0, 1.0};
    const Point2D got =
        Geometry::closest_point_on_ellipse(query, kCenter, {10.0, 0.0}, 1.0e-10);
    ASSERT_TRUE(std::isfinite(got.x) && std::isfinite(got.y));
    ASSERT_TRUE(on_ellipse(got, kCenter, {10.0, 0.0}, 1.0e-10));
    const Point2D tiny =
        Geometry::closest_point_on_ellipse(query, kCenter, {10.0, 0.0}, 1.0e-200);
    ASSERT_TRUE(std::isfinite(tiny.x) && std::isfinite(tiny.y));
    ASSERT_NEAR(tiny.x, 5.0, 1e-9);
    ASSERT_TRUE(std::fabs(tiny.y) <= 1e-9);
    return true;
}

TEST_CASE(EllipseL2_TessellateLargeStartAngleKeepsChordError) {
    const double start = 1.0e16;
    const double end = 1.0e16 + 2.0;
    const std::vector<Point2D> pts =
        Geometry::tessellate_ellipse(kCenter, kMajor, kRatio, start, end, 0.01);
    ASSERT_TRUE(pts.size() > 3);
    ASSERT_TRUE(pts.size() <= 257);
    const double ns = Geometry::normalize_angle(start);
    const double span = 2.0;
    for (int i = 1; i < 8; ++i) {
        const double t = ns + span * (static_cast<double>(i) / 8.0);
        const Point2D sample = Geometry::ellipse_point(kCenter, kMajor, kRatio, t);
        double best = sample.distance_to(pts.front());
        for (std::size_t k = 1; k < pts.size(); ++k) {
            best = std::min(best, Geometry::distance_to_segment(sample, pts[k - 1], pts[k]));
        }
        ASSERT_TRUE(best <= 0.01 + 1e-9);
    }
    return true;
}

TEST_CASE(EllipseL2_LineLargeEllipseOneMetreTwoHits) {
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_TRUE(Geometry::intersect_line_ellipse({0.0, 0.0}, {1.0, 0.0}, kCenter,
                                                 {1.0e7, 0.0}, 0.5, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -1.0e7, 1e-6);
    ASSERT_NEAR(i1.y, 0.0, 1e-6);
    ASSERT_NEAR(i2.x, 1.0e7, 1e-6);
    ASSERT_NEAR(i2.y, 0.0, 1e-6);
    return true;
}

TEST_CASE(EllipseL2_BoundsRejectInvalidRatio) {
    ASSERT_TRUE(Geometry::ellipse_bounds(kCenter, kMajor, -0.5, 0.0, 0.5 * PI).is_empty());
    ASSERT_TRUE(Geometry::ellipse_bounds(kCenter, kMajor, 5.0, 0.0, 0.0).is_empty());
    ASSERT_TRUE(Geometry::ellipse_bounds(kCenter, kMajor, 0.0, 0.0, 0.0).is_empty());
    CadEntity e;
    e.become(EntityType::Ellipse);
    e.center_pt() = kCenter;
    e.major_axis() = kMajor;
    e.axis_ratio() = 5.0;
    ASSERT_TRUE(e.bounds().is_empty());
    return true;
}
