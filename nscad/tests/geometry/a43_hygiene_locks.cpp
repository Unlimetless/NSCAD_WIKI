// A4.3 lock tests: public contracts, budget overflow, and snap nearest-point.
#include "test_framework.h"
#include "kernel.h"
#include "internal/arc_angle.hpp"
#include "internal/refint.hpp"
#include "internal/work_budget.hpp"
#include "nscad/precision.hpp"

#include <cmath>
#include <limits>
#include <vector>

using namespace nscad::kernel;

TEST_CASE(Geometry_SignedAreaNonFiniteIsNaN) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D pts[] = {{0.0, 0.0}, {1.0, 0.0}, {nan, 1.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(pts)));
    return true;
}

TEST_CASE(Polygon_SignedAreaNonFiniteIsZero) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    Polygon2D poly{{{0.0, 0.0}, {1.0, 0.0}, {nan, 1.0}}};
    ASSERT_EQ(poly.signed_area(), 0.0);
    return true;
}

TEST_CASE(Geometry_IsAngleOnArcKeepsAngleEps) {
    const double start = 0.0;
    const double end = 0.5 * PI;
    const double inside = end + 0.5 * policy::ANGLE_EPS;
    const double outside = end + 2.0 * policy::ANGLE_EPS;
    ASSERT_TRUE(Geometry::is_angle_on_arc(inside, start, end));
    ASSERT_FALSE(Geometry::is_angle_on_arc(outside, start, end));
    // Radius-scaled membership is a different contract: r = 1e6 m
    // gives a tighter angular slack than ANGLE_EPS.
    ASSERT_FALSE(detail::angle_on_arc(outside, start, end, 1e6));
    ASSERT_TRUE(detail::angle_on_arc_tol(inside, start, end, policy::ANGLE_EPS));
    return true;
}

TEST_CASE(Hatch_PatternNameCaseInsensitiveAscii) {
    const PatternTable& table = PatternTable::instance();
    ASSERT_TRUE(table.has("solid"));
    ASSERT_TRUE(table.has("SOLID"));
    ASSERT_TRUE(table.get("ansi31") != nullptr);
    ASSERT_TRUE(table.get("ANSI31") != nullptr);
    return true;
}

TEST_CASE(HatchLoops_BudgetCapOneReturns55) {
    CadDatabase db;
    const uint64_t a = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}}, true);
    const uint64_t b = db.add_polyline({{6.0, 0.0}, {10.0, 0.0}, {10.0, 4.0}, {6.0, 4.0}}, true);
    ASSERT_TRUE(a != 0);
    ASSERT_TRUE(b != 0);
    const CadEntity* bounds[] = {db.get_entity(a), db.get_entity(b)};
    std::vector<const CadEntity*> boundaries{bounds[0], bounds[1]};
    std::vector<PolygonWithHoles> loops;
    detail::WorkBudget tight{0, 1, false};
    KernelError err = KernelError::None;
    {
        detail::BudgetScope scope(tight);
        err = detail::hatch_loops(boundaries, loops);
    }
    ASSERT_EQ(err, KernelError::WorkBudgetExceeded);
    ASSERT_TRUE(tight.exceeded);
    return true;
}

TEST_CASE(Polygon_OffsetBudgetCapOneReturnsEmpty) {
    const Polygon2D square{{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}};
    detail::WorkBudget tight{0, 1, false};
    Polygon2D over;
    {
        detail::BudgetScope scope(tight);
        over = offset(square, 1.0, 4.0);
    }
    ASSERT_TRUE(over.empty());
    ASSERT_TRUE(tight.exceeded);
    const Polygon2D kept = offset(square, 1.0, 4.0);
    ASSERT_TRUE(!kept.empty());
    return true;
}

TEST_CASE(EditOffset_OpenPolylineBudgetCapOneReturns55) {
    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 4.0}}, false);
    ASSERT_TRUE(id != 0);
    detail::WorkBudget tight{0, 1, false};
    std::vector<uint64_t> over;
    {
        detail::BudgetScope scope(tight);
        over = db.offset_entity(id, 1.0);
    }
    ASSERT_TRUE(over.empty());
    ASSERT_EQ(db.last_error(), KernelError::WorkBudgetExceeded);
    ASSERT_TRUE(tight.exceeded);
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    return true;
}

TEST_CASE(EditOffset_OpenChainCrossBudgetOverflowReturns55) {
    CadDatabase db;
    const uint64_t id = db.add_polyline(
        {{0.0, 0.0}, {10.0, 0.0}, {10.0, 6.0}, {16.0, 6.0}, {16.0, 12.0}}, false);
    ASSERT_TRUE(id != 0);
    const std::vector<uint64_t> kept = db.offset_entity(id, 1.0);
    ASSERT_EQ(kept.size(), std::size_t{1});
    const CadEntity* out = db.get_entity(kept[0]);
    ASSERT_TRUE(out != nullptr);
    ASSERT_TRUE(out->points().size() >= 4);

    detail::WorkBudget tight{0, 1, false};
    std::vector<uint64_t> over;
    {
        detail::BudgetScope scope(tight);
        over = db.offset_entity(id, 1.0);
    }
    ASSERT_TRUE(over.empty());
    ASSERT_EQ(db.last_error(), KernelError::WorkBudgetExceeded);
    ASSERT_TRUE(tight.exceeded);
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    return true;
}

TEST_CASE(Snap_ClosestOnSegmentKeepsMinLenSqRule) {
    CadEntity line;
    line.id = 1;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0e-7, 0.0};
    const CadEntity* candidates[] = {&line};
    SnapEngine engine(SNAP_NEAREST, 1.0);
    const SnapResult res = engine.snap(Point2D{5.0e-8, 1.0e-8}, candidates);
    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Nearest);
    ASSERT_TRUE(res.point.exact_equal(line.start_pt()));
    return true;
}

TEST_CASE(Ellipse_SplitKeepsLineAndCircleHits) {
    Point2D i1{};
    Point2D i2{};
    int count = 0;
    ASSERT_TRUE(Geometry::intersect_line_ellipse(
        {-2.0, 0.0}, {2.0, 0.0}, {0.0, 0.0}, {1.0, 0.0}, 0.5, 0.0, 0.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    Point2D hits[4];
    int n = 0;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse(
        {0.0, 0.0}, 0.75, {0.0, 0.0}, {1.0, 0.0}, 0.5, 0.0, 0.0, hits, n));
    ASSERT_TRUE(n >= 2);
    return true;
}

TEST_CASE(Edit_TrimAndExtendStillHit) {
    CadDatabase db;
    const uint64_t target = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t cutter = db.add_line({6.0, -5.0}, {6.0, 5.0});
    ASSERT_TRUE(db.trim_entity(target, {cutter}, {9.0, 0.0}));
    const CadEntity* trimmed = db.get_entity(target);
    ASSERT_TRUE(trimmed != nullptr);
    ASSERT_NEAR(trimmed->end_pt().x, 6.0, 1e-9);
    const uint64_t line = db.add_line({0.0, 2.0}, {4.0, 2.0});
    const uint64_t wall = db.add_line({8.0, 0.0}, {8.0, 4.0});
    ASSERT_TRUE(db.extend_entity(line, {wall}, {4.0, 2.0}));
    const CadEntity* extended = db.get_entity(line);
    ASSERT_TRUE(extended != nullptr);
    ASSERT_NEAR(extended->end_pt().x, 8.0, 1e-9);
    return true;
}
