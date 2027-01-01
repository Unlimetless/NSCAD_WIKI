// Tests for src/edit/EditTrim.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "internal/partial_bulge.hpp"
#include <bit>
#include <cstdint>
#include <limits>
#include <vector>

using namespace nscad::kernel;

TEST_CASE(Edit_TrimLineToCutter) {
    CadDatabase db;
    const uint64_t target = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t cutter = db.add_line({6.0, -5.0}, {6.0, 5.0});
    ASSERT_TRUE(db.trim_entity(target, {cutter}, {9.0, 0.0}));
    const CadEntity* line = db.get_entity(target);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(line->end_pt().x, 6.0, 1e-6);
    ASSERT_NEAR(line->end_pt().y, 0.0, 1e-6);
    return true;
}

TEST_CASE(Edit_ExtendLineToCutter) {
    CadDatabase db;
    const uint64_t target = db.add_line({0.0, 0.0}, {4.0, 0.0});
    const uint64_t cutter = db.add_line({8.0, -5.0}, {8.0, 5.0});
    ASSERT_TRUE(db.extend_entity(target, {cutter}, {4.0, 0.0}));
    const CadEntity* line = db.get_entity(target);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->end_pt().x, 8.0, 1e-6);
    ASSERT_NEAR(line->end_pt().y, 0.0, 1e-6);
    ASSERT_NEAR(line->start_pt().x, 0.0, 1e-6);
    return true;
}

TEST_CASE(Edit_TrimCircleBecomesTheArcThatMissesThePick) {
    CadDatabase db;
    const uint64_t circle = db.add_circle({0.0, 0.0}, 5.0);
    const uint64_t upright = db.add_line({0.0, -6.0}, {0.0, 6.0});
    const uint64_t flat = db.add_line({-6.0, 0.0}, {6.0, 0.0});
    ASSERT_TRUE(circle > 0 && upright > 0 && flat > 0);
    ASSERT_TRUE(db.trim_entity(circle, {upright, flat}, {3.0, 3.0}));
    const CadEntity* arc = db.get_entity(circle);
    ASSERT_TRUE(arc != nullptr);
    ASSERT_EQ(arc->type(), EntityType::Arc);
    ASSERT_NEAR(arc->center_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(arc->radius(), 5.0, 1e-9);
    ASSERT_NEAR(arc->start_angle(), PI * 0.5, 1e-9);
    ASSERT_NEAR(arc->end_angle(), PI * 2.0, 1e-9);
    return true;
}

TEST_CASE(Edit_TrimArcDropsTheSideThatHoldsThePick) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    const uint64_t cutter = db.add_line({5.0, -2.0}, {5.0, 12.0});
    const double pick_ang = PI / 18.0;
    ASSERT_TRUE(arc > 0 && cutter > 0);
    ASSERT_TRUE(db.trim_entity(arc, {cutter}, {10.0 * std::cos(pick_ang), 10.0 * std::sin(pick_ang)}));
    const CadEntity* kept = db.get_entity(arc);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->radius(), 10.0, 1e-9);
    ASSERT_NEAR(kept->start_angle(), PI / 3.0, 1e-9);
    ASSERT_NEAR(kept->end_angle(), PI * 0.5, 1e-9);
    return true;
}

TEST_CASE(Edit_TrimBetweenTwoHitsKeepsBothOuterPieces) {
    CadDatabase db;
    const uint64_t target = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t cutter = db.add_circle({5.0, 0.0}, 2.0);
    ASSERT_TRUE(target > 0 && cutter > 0);
    ASSERT_TRUE(db.trim_entity(target, {cutter}, {5.0, 0.0}));
    const CadEntity* kept = db.get_entity(target);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->start_pt().x, 7.0, 1e-9);
    ASSERT_NEAR(kept->start_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(kept->end_pt().x, 10.0, 1e-9);
    bool other = false;
    for (const CadEntity& ent : db.entities()) {
        if (ent.id == target || ent.id == cutter) continue;
        if (ent.type() == EntityType::Line &&
            ent.start_pt().nearly_equals({0.0, 0.0}, 1e-9) &&
            ent.end_pt().nearly_equals({3.0, 0.0}, 1e-9)) {
            other = true;
        }
    }
    ASSERT_TRUE(other);
    return true;
}

TEST_CASE(Edit_ExtendPolylineGrowsTheNearerEnd) {
    CadDatabase db;
    const uint64_t poly = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}});
    const uint64_t back = db.add_line({-3.0, -5.0}, {-3.0, 5.0});
    ASSERT_TRUE(poly > 0 && back > 0);
    ASSERT_TRUE(db.extend_entity(poly, {back}, {0.0, 0.0}));
    const CadEntity* grown = db.get_entity(poly);
    ASSERT_TRUE(grown != nullptr);
    ASSERT_EQ(grown->points().size(), std::size_t{3});
    ASSERT_NEAR(grown->points()[0].x, -3.0, 1e-9);
    ASSERT_NEAR(grown->points()[0].y, 0.0, 1e-9);
    ASSERT_NEAR(grown->points()[1].x, 4.0, 1e-9);
    ASSERT_NEAR(grown->points()[2].y, 3.0, 1e-9);

    const uint64_t line = db.add_line({2.0, 0.0}, {6.0, 0.0});
    const uint64_t stop = db.add_line({0.0, -2.0}, {0.0, 2.0});
    ASSERT_TRUE(line > 0 && stop > 0);
    ASSERT_TRUE(db.extend_entity(line, {stop}, {2.0, 0.0}));
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 6.0, 1e-9);
    return true;
}

TEST_CASE(Edit_TrimLineByAnArcKeepsBothOuterPieces) {
    CadDatabase db;
    const uint64_t target = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t arc = db.add_arc({5.0, 0.0}, 2.0, -0.5, PI + 0.5);
    ASSERT_TRUE(target > 0 && arc > 0);
    ASSERT_TRUE(db.trim_entity(target, {arc}, {5.0, 0.0}));
    const CadEntity* kept = db.get_entity(target);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->start_pt().x, 7.0, 1e-9);
    ASSERT_NEAR(kept->start_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(kept->end_pt().x, 10.0, 1e-9);
    bool other = false;
    for (const CadEntity& ent : db.entities()) {
        if (ent.id == target || ent.id == arc) continue;
        if (ent.type() == EntityType::Line &&
            ent.start_pt().nearly_equals({0.0, 0.0}, 1e-9) &&
            ent.end_pt().nearly_equals({3.0, 0.0}, 1e-9)) {
            other = true;
        }
    }
    ASSERT_TRUE(other);
    return true;
}

TEST_CASE(Edit_ExtendGrowsTheFarEnd) {
    CadDatabase db;
    const uint64_t line = db.add_line({2.0, 0.0}, {6.0, 0.0});
    const uint64_t upright = db.add_line({10.0, -2.0}, {10.0, 2.0});
    ASSERT_TRUE(line > 0 && upright > 0);
    ASSERT_TRUE(db.extend_entity(line, {upright}, {6.0, 0.0}));
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 1e-9);

    const uint64_t poly = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}});
    const uint64_t flat = db.add_line({-2.0, 7.0}, {8.0, 7.0});
    ASSERT_TRUE(poly > 0 && flat > 0);
    ASSERT_TRUE(db.extend_entity(poly, {flat}, {4.0, 3.0}));
    const CadEntity* grown = db.get_entity(poly);
    ASSERT_TRUE(grown != nullptr);
    ASSERT_EQ(grown->points().size(), std::size_t{3});
    ASSERT_NEAR(grown->points()[0].x, 0.0, 1e-9);
    ASSERT_NEAR(grown->points()[1].y, 0.0, 1e-9);
    ASSERT_NEAR(grown->points()[2].x, 4.0, 1e-9);
    ASSERT_NEAR(grown->points()[2].y, 7.0, 1e-9);
    return true;
}

TEST_CASE(Edit_APickOnTheCenterAndAnEllipseLeaveTheLine) {
    CadDatabase db;
    const uint64_t circle = db.add_circle({0.0, 0.0}, 5.0);
    const uint64_t cutter = db.add_line({0.0, -10.0}, {0.0, 10.0});
    ASSERT_TRUE(circle > 0 && cutter > 0);
    ASSERT_FALSE(db.trim_entity(circle, {cutter}, {0.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_TRUE(db.get_entity(circle)->type() == EntityType::Circle);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 5.0, 1e-9);

    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t oval = db.add_ellipse({5.0, 0.0}, {2.0, 0.0}, 0.5);
    ASSERT_TRUE(line > 0 && oval > 0);
    ASSERT_TRUE(db.trim_entity(line, {oval}, {5.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 7.0, 1e-6);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(db.get_entity(oval)->axis_ratio(), 0.5, 1e-9);
    bool left = false;
    for (const CadEntity& ent : db.entities()) {
        if (ent.id == line || ent.id == oval || ent.id == circle || ent.id == cutter) continue;
        if (ent.type() == EntityType::Line &&
            ent.start_pt().nearly_equals({0.0, 0.0}, 1e-6) &&
            ent.end_pt().nearly_equals({3.0, 0.0}, 1e-6)) {
            left = true;
        }
    }
    ASSERT_TRUE(left);
    return true;
}

TEST_CASE(Edit_ExtendRefusesAMissingIdAndAPickPastTheNumbers) {
    CadDatabase db;
    ASSERT_FALSE(db.extend_entity(99, {}, {1.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);

    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(line > 0);
    ASSERT_FALSE(db.extend_entity(line, {}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);
    return true;
}

TEST_CASE(Edit_TheNearerCutterWinsAndAZeroEndStays) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t far = db.add_line({-4.0, -5.0}, {-4.0, 5.0});
    const uint64_t near = db.add_line({-1.0, -5.0}, {-1.0, 5.0});
    ASSERT_TRUE(line > 0 && far > 0 && near > 0);
    ASSERT_TRUE(db.extend_entity(line, {far, near}, {1.0, 0.0}));
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, -1.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->start_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    const uint64_t flat = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 0.0}});
    ASSERT_TRUE(flat > 0);
    ASSERT_FALSE(db.extend_entity(flat, {near}, {10.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(db.get_entity(flat)->points().size(), std::size_t{3});
    ASSERT_NEAR(db.get_entity(flat)->points()[0].x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(flat)->points()[2].x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(flat)->points()[2].y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Edit_TheNearerFarCutterWinsAndAZeroChamferStays) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t far = db.add_line({16.0, -5.0}, {16.0, 5.0});
    const uint64_t near = db.add_line({12.0, -5.0}, {12.0, 5.0});
    ASSERT_TRUE(line > 0 && far > 0 && near > 0);
    ASSERT_TRUE(db.extend_entity(line, {far, near}, {9.0, 0.0}));
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 12.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 1e-9);

    const uint64_t east = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t north = db.add_line({0.0, 0.0}, {0.0, 10.0});
    ASSERT_TRUE(east > 0 && north > 0);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_EQ(db.chamfer_lines(east, north, 2.0, 0.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_EQ(db.chamfer_lines(east, north, 2.0, nan), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(east)->end_pt().x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(north)->end_pt().y, 10.0, 1e-9);
    return true;
}

namespace {
std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}
} // namespace

TEST_CASE(PartialBulge_SweepAbove2To22IsNan) {
  using nscad::kernel::detail::quarter_sweep_bulge;
  const double at_boundary = 4194304.0;
  const double finite = quarter_sweep_bulge(at_boundary, 0.0, 1.0);
  ASSERT_TRUE(std::isfinite(finite));

  const double over = std::nextafter(4194304.0, 1e300);
  const double nan_pos = quarter_sweep_bulge(over, 0.0, 1.0);
  ASSERT_TRUE(std::isnan(nan_pos));
  const double nan_neg = quarter_sweep_bulge(-over, 0.0, 1.0);
  ASSERT_TRUE(std::isnan(nan_neg));

  const double wired = quarter_sweep_bulge(PI * 0.5, 0.0, 0.5);
  const double direct = math::tan(PI / 16.0);
  ASSERT_EQ(bits_of(wired), bits_of(direct));
  return true;
}

TEST_CASE(EditTrim_ShallowCutterOnLongLineTrims) {
  // 100 m target crossed at x = 50 by a 1 m cutter at sin(theta) = 5e-8:
  // segment_parallel_tol(100, 1) = 1e-8 < 5e-8, so trim must cut at (50, 0).
  CadDatabase db;
  const uint64_t target = db.add_line({0.0, 0.0}, {100.0, 0.0});
  const uint64_t cutter = db.add_line({49.5, -2.5e-8}, {50.5, 2.5e-8});
  ASSERT_TRUE(target != 0 && cutter != 0);
  ASSERT_TRUE(db.trim_entity(target, {cutter}, {80.0, 0.0}));
  ASSERT_EQ(db.last_error(), KernelError::None);
  const CadEntity* kept = db.get_entity(target);
  ASSERT_TRUE(kept != nullptr);
  ASSERT_NEAR(kept->start_pt().x, 0.0, 1e-9);
  ASSERT_NEAR(kept->start_pt().y, 0.0, 1e-9);
  ASSERT_NEAR(kept->end_pt().x, 50.0, 1e-9);
  ASSERT_NEAR(kept->end_pt().y, 0.0, 1e-9);
  return true;
}

TEST_CASE(EditExtend_ShallowCutterOnLongLineExtends) {
  // 40 m target extended toward the same shallow 1 m cutter (sin(theta) = 5e-8):
  // segment_parallel_tol(40, 1) = 2.5e-8 < 5e-8, so extend reaches (50, 0).
  CadDatabase db;
  const uint64_t target = db.add_line({0.0, 0.0}, {40.0, 0.0});
  const uint64_t cutter = db.add_line({49.5, -2.5e-8}, {50.5, 2.5e-8});
  ASSERT_TRUE(target != 0 && cutter != 0);
  ASSERT_TRUE(db.extend_entity(target, {cutter}, {35.0, 0.0}));
  ASSERT_EQ(db.last_error(), KernelError::None);
  const CadEntity* ext = db.get_entity(target);
  ASSERT_TRUE(ext != nullptr);
  ASSERT_NEAR(ext->start_pt().x, 0.0, 1e-9);
  ASSERT_NEAR(ext->start_pt().y, 0.0, 1e-9);
  ASSERT_NEAR(ext->end_pt().x, 50.0, 1e-9);
  ASSERT_NEAR(ext->end_pt().y, 0.0, 1e-9);
  return true;
}

TEST_CASE(EditTrim_ArcCutterUsesRadiusScaledArcTolerance) {
  // Small cutter arc (r = 0.01 m, [0, PI/2]) meeting target arc transversely
  // 0.5 um (5e-5 rad <= arc_angle_tol(0.01) = 1e-4 rad) past PI/2 must cut.
  {
    CadDatabase db;
    const double r = 0.01;
    const double th = PI * 0.5 + 5e-5;
    const Point2D p{r * std::cos(th), r * std::sin(th)};
    const Point2D tc{p.x - r, p.y};
    const uint64_t cutter = db.add_arc({0.0, 0.0}, r, 0.0, PI * 0.5);
    const uint64_t target = db.add_arc(tc, r, -PI * 0.5, PI * 0.5);
    ASSERT_TRUE(cutter != 0 && target != 0);
    const Point2D pick{tc.x + r * std::cos(PI * 0.25), tc.y + r * std::sin(PI * 0.25)};
    ASSERT_TRUE(db.trim_entity(target, {cutter}, pick));
    ASSERT_EQ(db.last_error(), KernelError::None);
    const CadEntity* kept = db.get_entity(target);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->end_angle(), 0.0, 1e-4);
  }

  // Large cutter arc (r = 1e6 m, [0, PI/2]) missing target arc by 0.5 mm
  // (5e-10 rad > arc_angle_tol(1e6) = 1e-12 rad) must NOT cut.
  {
    CadDatabase db;
    const double r = 1e6;
    const double rt = 100.0;
    const double th = PI * 0.5 + 5e-10;
    const Point2D p{r * std::cos(th), r * std::sin(th)};
    const Point2D tc{p.x - rt, p.y};
    const uint64_t cutter = db.add_arc({0.0, 0.0}, r, 0.0, PI * 0.5);
    const uint64_t target = db.add_arc(tc, rt, -PI * 0.5, PI * 0.5);
    ASSERT_TRUE(cutter != 0 && target != 0);
    const Point2D pick{tc.x + rt * std::cos(PI * 0.25), tc.y + rt * std::sin(PI * 0.25)};
    ASSERT_FALSE(db.trim_entity(target, {cutter}, pick));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
  }
  return true;
}

TEST_CASE(Edit_TrimFullEllipseByLineCircleArcAndEllipse) {
    CadDatabase db;
    const uint64_t oval = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    const uint64_t upright = db.add_line({0.0, -4.0}, {0.0, 4.0});
    ASSERT_TRUE(oval > 0 && upright > 0);
    ASSERT_FALSE(db.trim_entity(oval, {upright}, {0.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_TRUE(db.get_entity(oval)->type() == EntityType::Ellipse);
    ASSERT_NEAR(db.get_entity(oval)->start_angle(), 0.0, 1e-12);
    ASSERT_NEAR(db.get_entity(oval)->end_angle(), 0.0, 1e-12);

    ASSERT_TRUE(db.trim_entity(oval, {upright}, {4.0, 0.0}));
    const CadEntity* kept = db.get_entity(oval);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_EQ(kept->type(), EntityType::Ellipse);
    ASSERT_NEAR(kept->start_angle(), PI * 0.5, 1e-9);
    ASSERT_NEAR(kept->end_angle(), PI * 1.5, 1e-9);

    CadDatabase circles;
    const uint64_t target = circles.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 1.0);
    const uint64_t cutter = circles.add_circle({4.0, 0.0}, 4.0);
    ASSERT_TRUE(target > 0 && cutter > 0);
    ASSERT_TRUE(circles.trim_entity(target, {cutter}, {4.0, 0.0}));
    ASSERT_EQ(circles.get_entity(target)->type(), EntityType::Ellipse);
    ASSERT_TRUE(circles.get_entity(target)->end_angle() > circles.get_entity(target)->start_angle());

    CadDatabase arcs;
    const uint64_t arc_target = arcs.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    const uint64_t arc = arcs.add_arc({0.0, 0.0}, 3.0, 0.0, PI);
    ASSERT_TRUE(arc_target > 0 && arc > 0);
    ASSERT_TRUE(arcs.trim_entity(arc_target, {arc}, {4.0, 0.0}));
    ASSERT_EQ(arcs.get_entity(arc_target)->type(), EntityType::Ellipse);

    CadDatabase pair;
    const uint64_t first = pair.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    const uint64_t second = pair.add_ellipse({2.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(first > 0 && second > 0);
    ASSERT_TRUE(pair.trim_entity(first, {second}, {4.0, 0.0}));
    ASSERT_EQ(pair.get_entity(first)->type(), EntityType::Ellipse);
    return true;
}

TEST_CASE(Edit_TrimPickProjectsOntoTheThinEllipse) {
    CadDatabase db;
    const uint64_t oval = db.add_ellipse({0.0, 0.0}, {10.0, 0.0}, 0.1);
    const uint64_t cutter = db.add_line({2.0, -2.0}, {2.0, 2.0});
    ASSERT_TRUE(oval > 0 && cutter > 0);
    ASSERT_TRUE(db.trim_entity(oval, {cutter}, {0.5, 0.0}));
    const CadEntity* kept = db.get_entity(oval);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_EQ(kept->type(), EntityType::Ellipse);
    const Point2D mid = Geometry::ellipse_point(
        kept->center_pt(), kept->major_axis(), kept->axis_ratio(),
        0.5 * (kept->start_angle() + kept->end_angle()));
    ASSERT_TRUE(mid.x > 2.0);
    return true;
}

TEST_CASE(Edit_TrimPartialEllipseKeepsBothOuterPieces) {
    CadDatabase db;
    const uint64_t oval = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5, 0.0, PI);
    const uint64_t left = db.add_line({-2.0, -1.0}, {-2.0, 3.0});
    const uint64_t right = db.add_line({2.0, -1.0}, {2.0, 3.0});
    ASSERT_TRUE(oval > 0 && left > 0 && right > 0);
    const Point2D pick = Geometry::ellipse_point({0.0, 0.0}, {4.0, 0.0}, 0.5, PI * 0.5);
    ASSERT_TRUE(db.trim_entity(oval, {left, right}, pick));
    const CadEntity* kept = db.get_entity(oval);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_EQ(kept->type(), EntityType::Ellipse);
    int pieces = 0;
    for (const CadEntity& ent : db.entities()) {
        if (ent.type() == EntityType::Ellipse) ++pieces;
    }
    ASSERT_EQ(pieces, 2);
    return true;
}

TEST_CASE(Edit_TrimPartialEllipseStartPickKeepsTheFarHalf) {
    CadDatabase db;
    const double s = 0.20;
    const double span = 1.0;
    const uint64_t oval = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5, s, s + span);
    const double tm = s + 0.5;
    const Point2D mid = Geometry::ellipse_point({0.0, 0.0}, {4.0, 0.0}, 0.5, tm);
    const Point2D tangent{-4.0 * std::sin(tm), 2.0 * std::cos(tm)};
    const Point2D normal{-tangent.y, tangent.x};
    const double nlen = std::sqrt(normal.x * normal.x + normal.y * normal.y);
    const uint64_t cutter = db.add_line(
        {mid.x + 3.0 * normal.x / nlen, mid.y + 3.0 * normal.y / nlen},
        {mid.x - 3.0 * normal.x / nlen, mid.y - 3.0 * normal.y / nlen});
    const Point2D pick = Geometry::ellipse_point({0.0, 0.0}, {4.0, 0.0}, 0.5, s - 0.1);
    ASSERT_TRUE(oval > 0 && cutter > 0);
    ASSERT_TRUE(db.trim_entity(oval, {cutter}, pick));
    const CadEntity* kept = db.get_entity(oval);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_EQ(kept->type(), EntityType::Ellipse);
    ASSERT_NEAR(kept->start_angle(), s + 0.5, 1e-6);
    ASSERT_NEAR(kept->end_angle(), s + span, 1e-6);
    return true;
}

TEST_CASE(Edit_TrimEllipseRefusesACollapsedRemainder) {
    CadDatabase db;
    const uint64_t oval = db.add_ellipse({0.0, 0.0}, {1.0e8, 0.0}, 0.5);
    const double t = 4.0e-10;
    const double x = 1.0e8 * std::cos(t);
    const uint64_t cutter = db.add_line({x, -1.0}, {x, 1.0});
    ASSERT_TRUE(oval > 0 && cutter > 0);
    ASSERT_FALSE(db.trim_entity(oval, {cutter}, {1.0e8, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_NEAR(db.get_entity(oval)->start_angle(), 0.0, 1e-12);
    ASSERT_NEAR(db.get_entity(oval)->end_angle(), 0.0, 1e-12);
    return true;
}

TEST_CASE(Edit_ExtendLineToEllipseAndOffsetStillRefusesEllipse) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {2.0, 0.0});
    const uint64_t oval = db.add_ellipse({5.0, 0.0}, {2.0, 0.0}, 0.5);
    ASSERT_TRUE(line > 0 && oval > 0);
    ASSERT_TRUE(db.extend_entity(line, {oval}, {2.0, 0.0}));
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 3.0, 1e-6);
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 1e-6);

    ASSERT_TRUE(db.offset_entity(oval, 1.0).empty());
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityType);
    ASSERT_EQ(db.get_entity(oval)->type(), EntityType::Ellipse);
    return true;
}
