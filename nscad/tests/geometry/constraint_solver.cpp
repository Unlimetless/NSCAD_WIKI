// NSCAD 2D CAD Kernel - Closed-Form 2D Geometric Constraints Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

// 1. Coincident: snaps an entity endpoint to match a reference point
TEST_CASE(Constraint_Coincident_TwoPointsSnap) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t id2 = db.add_line({10.5, 0.2}, {20.0, 0.0});
    ASSERT_TRUE(id1 > 0 && id2 > 0);

    Constraint c;
    c.kind = ConstraintKind::Coincident;
    c.entity_a = id2;
    c.entity_b = id1;
    c.anchor_a = {10.5, 0.2};
    c.anchor_b = {10.0, 0.0};
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());

    const auto* line2 = db.get_entity(id2);
    ASSERT_TRUE(line2 != nullptr);
    ASSERT_NEAR(line2->start_pt().x, 10.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line2->start_pt().y, 0.0, policy::GEOMETRIC_EPS);

    return true;
}

// 2. Horizontal: locks y-coordinates equal, aligns line horizontally
TEST_CASE(Constraint_Horizontal_PointsAlignY) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 5.0}, {10.0, 8.5});
    ASSERT_TRUE(id > 0);

    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    c.entity_a = id;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());

    const auto* line = db.get_entity(id);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().y, 5.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().y, 5.0, policy::GEOMETRIC_EPS);

    return true;
}

// 3. Vertical: locks x-coordinates equal, aligns line vertically
TEST_CASE(Constraint_Vertical_PointsAlignX) {
    CadDatabase db;
    const uint64_t id = db.add_line({3.0, 0.0}, {4.8, 12.0});
    ASSERT_TRUE(id > 0);

    Constraint c;
    c.kind = ConstraintKind::Vertical;
    c.entity_a = id;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());

    const auto* line = db.get_entity(id);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().x, 3.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().x, 3.0, policy::GEOMETRIC_EPS);

    return true;
}

// 4. Parallel: matches line directions so cross product is zero
TEST_CASE(Constraint_Parallel_LinesMatchSlope) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 10.0});
    const uint64_t id2 = db.add_line({0.0, 5.0}, {10.0, 8.0});
    ASSERT_TRUE(id1 > 0 && id2 > 0);

    Constraint c;
    c.kind = ConstraintKind::Parallel;
    c.entity_a = id1;
    c.entity_b = id2;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());

    const auto* l1 = db.get_entity(id1);
    const auto* l2 = db.get_entity(id2);
    ASSERT_TRUE(l1 != nullptr && l2 != nullptr);
    const Point2D d1 = l1->end_pt() - l1->start_pt();
    const Point2D d2 = l2->end_pt() - l2->start_pt();
    ASSERT_NEAR(std::abs(d1.cross(d2)), 0.0, policy::PARALLEL_REL_TOL * d1.length() * d2.length());

    return true;
}

// 5. Perpendicular: orients line so dot product with reference line is zero
TEST_CASE(Constraint_Perpendicular_DotProductZero) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t id2 = db.add_line({5.0, 0.0}, {10.0, 10.0});
    ASSERT_TRUE(id1 > 0 && id2 > 0);

    Constraint c;
    c.kind = ConstraintKind::Perpendicular;
    c.entity_a = id1;
    c.entity_b = id2;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());

    const auto* l1 = db.get_entity(id1);
    const auto* l2 = db.get_entity(id2);
    ASSERT_TRUE(l1 != nullptr && l2 != nullptr);
    const Point2D d1 = l1->end_pt() - l1->start_pt();
    const Point2D d2 = l2->end_pt() - l2->start_pt();
    ASSERT_NEAR(std::abs(d1.dot(d2)), 0.0, policy::GEOMETRIC_EPS);

    return true;
}

// 6. FixedDistance: sets distance between endpoints to target dimension
TEST_CASE(Constraint_FixedDistance_PointsSetApart) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {3.0, 4.0});
    ASSERT_TRUE(id > 0);

    Constraint c;
    c.kind = ConstraintKind::FixedDistance;
    c.entity_a = id;
    c.distance = 15.0;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());

    const auto* line = db.get_entity(id);
    ASSERT_TRUE(line != nullptr);
    const double len = line->start_pt().distance_to(line->end_pt());
    ASSERT_NEAR(len, 15.0, policy::GEOMETRIC_EPS);

    return true;
}

// 7. Empty solver returns true, add and remove update size
TEST_CASE(Constraint_EmptySolver_NoOp) {
    ConstraintSolver solver;
    ASSERT_EQ(solver.size(), std::size_t{0});
    ASSERT_TRUE(solver.empty());
    ASSERT_TRUE(solver.solve());

    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    ASSERT_TRUE(solver.add(c));
    ASSERT_EQ(solver.size(), std::size_t{1});
    ASSERT_FALSE(solver.empty());
    ASSERT_TRUE(solver.remove(0));
    ASSERT_EQ(solver.size(), std::size_t{0});
    ASSERT_TRUE(solver.empty());

    return true;
}

// 8. Solves all enabled constraints in sequence and ignores disabled constraints
TEST_CASE(Constraint_SolveAll_AppliesAllEnabled) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 2.0}, {10.0, 5.0});
    const uint64_t id2 = db.add_line({0.0, 0.0}, {6.0, 8.0});
    const uint64_t id3 = db.add_line({2.0, 0.0}, {5.0, 10.0});
    ASSERT_TRUE(id1 > 0 && id2 > 0 && id3 > 0);

    Constraint c1;
    c1.kind = ConstraintKind::Horizontal;
    c1.entity_a = id1;
    c1.enabled = true;
    ASSERT_TRUE(db.add_constraint(c1));

    Constraint c2;
    c2.kind = ConstraintKind::FixedDistance;
    c2.entity_a = id2;
    c2.distance = 20.0;
    c2.enabled = true;
    ASSERT_TRUE(db.add_constraint(c2));

    Constraint c3;
    c3.kind = ConstraintKind::Vertical;
    c3.entity_a = id3;
    c3.enabled = false;
    ASSERT_TRUE(db.add_constraint(c3));

    ASSERT_TRUE(db.solve_constraints());

    const auto* l1 = db.get_entity(id1);
    const auto* l2 = db.get_entity(id2);
    const auto* l3 = db.get_entity(id3);
    ASSERT_TRUE(l1 != nullptr && l2 != nullptr && l3 != nullptr);

    // Enabled constraints were applied
    ASSERT_NEAR(l1->start_pt().y, l1->end_pt().y, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(l2->start_pt().distance_to(l2->end_pt()), 20.0, policy::GEOMETRIC_EPS);

    // Disabled constraint was skipped
    ASSERT_FALSE(policy::nearly_equal(l3->start_pt().x, l3->end_pt().x));

    return true;
}

// 9. Coincident: an explicit target at the world origin must NOT be treated
// as "no target" (regression test for the (0,0) sentinel bug - target_point
// is now std::optional<Point2D>, so origin targets are representable).
TEST_CASE(Constraint_Coincident_TargetAtWorldOrigin) {
    ConstraintSolver solver;

    Constraint c;
    c.kind = ConstraintKind::Coincident;
    c.anchor_a = {5.0, 5.0};
    c.target_point = Point2D{0.0, 0.0};
    ASSERT_TRUE(solver.add(c));

    ASSERT_TRUE(solver.solve());

    ASSERT_EQ(solver.constraints().size(), std::size_t{1});
    const auto& solved = solver.constraints()[0];
    ASSERT_NEAR(solved.anchor_a.x, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(solved.anchor_a.y, 0.0, policy::GEOMETRIC_EPS);

    return true;
}

// 11. Contract test: the database owns the solver, so the
// solver must never cache a pointer to its owner. After the database is
// moved and the original destroyed, db2.solve_constraints() must still work
// and must still apply the constraint.
TEST_CASE(Constraint_SolveOnMovedDatabase_AppliesConstraint) {
    CadDatabase db2;
    {
        CadDatabase db;
        const uint64_t id = db.add_line({0.0, 5.0}, {10.0, 8.5});
        ASSERT_TRUE(id > 0);

        Constraint c;
        c.kind = ConstraintKind::Horizontal;
        c.entity_a = id;
        ASSERT_TRUE(db.add_constraint(c));

        db2 = std::move(db);
        ASSERT_EQ(db2.size(), 1u);
        ASSERT_EQ(db2.constraints().size(), 1u);
    }
    // The original database is destroyed here. Solving must not touch it.
    ASSERT_TRUE(db2.solve_constraints());

    const auto* line = db2.get_entity(1);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().y, 5.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().y, 5.0, policy::GEOMETRIC_EPS);

    return true;
}

// 12. Contract test: the parameterless solve() is the
// standalone point-anchor solver. It must not reach into any database and
// must not crash on a moved database.
TEST_CASE(Constraint_SolveStandalone_DoesNotTouchDatabase) {
    CadDatabase db2;
    {
        CadDatabase db;
        const uint64_t id = db.add_line({0.0, 5.0}, {10.0, 8.5});
        ASSERT_TRUE(id > 0);

        Constraint c;
        c.kind = ConstraintKind::Horizontal;
        c.entity_a = id;
        ASSERT_TRUE(db.add_constraint(c));

        db2 = std::move(db);
    }
    // The original database is destroyed here. Standalone mode must not
    // dereference it and must leave the moved-to database untouched.
    ConstraintSolver standalone = db2.constraints();
    ASSERT_TRUE(standalone.solve());

    const auto* line = db2.get_entity(1);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().y, 5.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().y, 8.5, policy::GEOMETRIC_EPS);

    return true;
}

// 10. Coincident: an unset target_point falls back to the anchor_a/anchor_b
// no-target behavior (anchor_b snaps to anchor_a).
TEST_CASE(Constraint_Coincident_NoTargetFallsBackToAnchorSnap) {
    ConstraintSolver solver;

    Constraint c;
    c.kind = ConstraintKind::Coincident;
    c.anchor_a = {3.0, 4.0};
    c.anchor_b = {9.0, 9.0};
    ASSERT_FALSE(c.target_point.has_value());
    ASSERT_TRUE(solver.add(c));

    ASSERT_TRUE(solver.solve());

    const auto& solved = solver.constraints()[0];
    ASSERT_NEAR(solved.anchor_b.x, 3.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(solved.anchor_b.y, 4.0, policy::GEOMETRIC_EPS);

    return true;
}

TEST_CASE(Constraint_AddRejectsAValueThatCannotBeACoordinate) {
    ConstraintSolver solver;
    Constraint bad;
    bad.kind = static_cast<ConstraintKind>(9);
    ASSERT_FALSE(solver.add(bad));
    ASSERT_TRUE(solver.empty());

    bad.kind = ConstraintKind::FixedDistance;
    bad.distance = -1.0;
    ASSERT_FALSE(solver.add(bad));

    bad.distance = std::nan("");
    ASSERT_FALSE(solver.add(bad));

    bad.distance = 1.0;
    bad.anchor_a = {std::nan(""), 0.0};
    ASSERT_FALSE(solver.add(bad));

    bad.anchor_a = {0.0, 0.0};
    bad.target_point = Point2D{0.0, std::numeric_limits<double>::infinity()};
    ASSERT_FALSE(solver.add(bad));
    ASSERT_TRUE(solver.empty());

    Constraint ok;
    ok.kind = ConstraintKind::Horizontal;
    ASSERT_TRUE(solver.add(ok));
    ASSERT_FALSE(solver.remove(3));
    ASSERT_TRUE(solver.remove(0));
    ASSERT_TRUE(solver.empty());
    return true;
}

TEST_CASE(Constraint_StandaloneSolve_DirectionAndLength) {
    ConstraintSolver solver;
    Constraint off;
    off.kind = ConstraintKind::Horizontal;
    off.enabled = false;
    off.anchor_a = {0.0, 1.0};
    off.anchor_b = {0.0, 9.0};
    ASSERT_TRUE(solver.add(off));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 9.0, 1e-9);

    Constraint zero;
    zero.kind = ConstraintKind::Parallel;
    zero.anchor_a = {0.0, 0.0};
    zero.anchor_b = {4.0, 0.0};
    ASSERT_TRUE(solver.add(zero));
    ASSERT_FALSE(solver.solve());
    ASSERT_NEAR(solver.constraints()[1].anchor_b.x, 4.0, 1e-9);

    solver.clear();
    Constraint para;
    para.kind = ConstraintKind::Parallel;
    para.anchor_a = {2.0, 0.0};
    para.anchor_b = {-3.0, 0.0};
    ASSERT_TRUE(solver.add(para));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, -3.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 0.0, 1e-9);

    solver.clear();
    Constraint perp;
    perp.kind = ConstraintKind::Perpendicular;
    perp.anchor_a = {4.0, 0.0};
    perp.anchor_b = {5.0, 0.0};
    ASSERT_TRUE(solver.add(perp));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 0.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 5.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_a.dot(solver.constraints()[0].anchor_b), 0.0, 1e-9);

    solver.clear();
    Constraint apart;
    apart.kind = ConstraintKind::FixedDistance;
    apart.distance = 4.0;
    apart.anchor_a = {2.0, 3.0};
    apart.anchor_b = {2.0, 3.0};
    ASSERT_TRUE(solver.add(apart));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 6.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 3.0, 1e-9);

    solver.constraints()[0].distance = -2.0;
    solver.constraints()[0].anchor_b = {2.0, 3.0};
    ASSERT_FALSE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 2.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_Coincident_MovesTheNearestEndAndAPolylineVertex) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t poly = db.add_polyline({{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}});
    ASSERT_TRUE(line > 0 && poly > 0);

    Constraint end;
    end.kind = ConstraintKind::Coincident;
    end.entity_a = line;
    end.anchor_a = {10.0, 0.2};
    end.target_point = Point2D{10.0, 5.0};
    ASSERT_TRUE(db.add_constraint(end));

    Constraint vertex;
    vertex.kind = ConstraintKind::Coincident;
    vertex.entity_a = poly;
    vertex.anchor_a = {5.0, 4.5};
    vertex.target_point = Point2D{9.0, 9.0};
    ASSERT_TRUE(db.add_constraint(vertex));
    ASSERT_TRUE(db.solve_constraints());

    const CadEntity* moved = db.get_entity(line);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_NEAR(moved->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(moved->end_pt().y, 5.0, 1e-9);
    const CadEntity* bent = db.get_entity(poly);
    ASSERT_TRUE(bent != nullptr);
    ASSERT_NEAR(bent->points()[2].x, 9.0, 1e-9);
    ASSERT_NEAR(bent->points()[2].y, 9.0, 1e-9);
    ASSERT_NEAR(bent->points()[0].x, 0.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_Coincident_TextCircleAndInsertMeetTheNamedPoint) {
    CadDatabase db;
    const uint64_t text = db.add_text({1.0, 1.0}, "A", 1.0);
    const uint64_t arc = db.add_arc({0.0, 0.0}, 2.0, 0.0, PI * 0.5);
    const uint64_t circle = db.add_circle({8.0, 6.0}, 1.0);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t placed = db.add_insert("MARK", {2.0, 2.0});
    ASSERT_TRUE(text > 0 && arc > 0 && circle > 0 && placed > 0);

    Constraint to_circle;
    to_circle.kind = ConstraintKind::Coincident;
    to_circle.entity_a = arc;
    to_circle.entity_b = circle;
    ASSERT_TRUE(db.add_constraint(to_circle));

    Constraint note;
    note.kind = ConstraintKind::Coincident;
    note.entity_a = text;
    note.target_point = Point2D{4.0, 4.0};
    ASSERT_TRUE(db.add_constraint(note));

    Constraint stamp;
    stamp.kind = ConstraintKind::Coincident;
    stamp.entity_a = placed;
    stamp.target_point = Point2D{7.0, 1.0};
    ASSERT_TRUE(db.add_constraint(stamp));
    ASSERT_TRUE(db.solve_constraints());

    ASSERT_NEAR(db.get_entity(arc)->center_pt().x, 8.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->center_pt().y, 6.0, 1e-9);
    ASSERT_NEAR(db.get_entity(text)->insert_pt().x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().x, 7.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().y, 1.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_HorizontalAndVertical_MoveACircleAndALineTogether) {
    CadDatabase db;
    const uint64_t circle = db.add_circle({4.0, 5.0}, 1.0);
    const uint64_t line = db.add_line({0.0, 0.0}, {0.0, 3.0});
    const uint64_t other = db.add_line({1.0, 0.0}, {6.0, 0.0});
    ASSERT_TRUE(circle > 0 && line > 0 && other > 0);

    Constraint across;
    across.kind = ConstraintKind::Vertical;
    across.entity_a = circle;
    across.entity_b = line;
    ASSERT_TRUE(db.add_constraint(across));

    Constraint level;
    level.kind = ConstraintKind::Horizontal;
    level.entity_a = circle;
    level.entity_b = other;
    ASSERT_TRUE(db.add_constraint(level));
    ASSERT_TRUE(db.solve_constraints());

    const CadEntity* raised = db.get_entity(line);
    ASSERT_TRUE(raised != nullptr);
    ASSERT_NEAR(raised->start_pt().x, 4.0, 1e-9);
    ASSERT_NEAR(raised->end_pt().x, 4.0, 1e-9);
    ASSERT_NEAR(raised->end_pt().y, 3.0, 1e-9);
    const CadEntity* flat = db.get_entity(other);
    ASSERT_TRUE(flat != nullptr);
    ASSERT_NEAR(flat->start_pt().y, 5.0, 1e-9);
    ASSERT_NEAR(flat->end_pt().y, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 4.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_ParallelAndPerpendicular_KeepTheSecondLength) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 1.0}, {0.0, 6.0});
    const uint64_t c = db.add_line({0.0, 2.0}, {3.0, 2.0});
    ASSERT_TRUE(a > 0 && b > 0 && c > 0);

    Constraint para;
    para.kind = ConstraintKind::Parallel;
    para.entity_a = a;
    para.entity_b = b;
    ASSERT_TRUE(db.add_constraint(para));

    Constraint perp;
    perp.kind = ConstraintKind::Perpendicular;
    perp.entity_a = a;
    perp.entity_b = c;
    ASSERT_TRUE(db.add_constraint(perp));
    ASSERT_TRUE(db.solve_constraints());

    const CadEntity* turned = db.get_entity(b);
    ASSERT_TRUE(turned != nullptr);
    ASSERT_NEAR(turned->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(turned->start_pt().y, 1.0, 1e-9);
    ASSERT_NEAR(turned->end_pt().x, 5.0, 1e-9);
    ASSERT_NEAR(turned->end_pt().y, 1.0, 1e-9);
    const CadEntity* upright = db.get_entity(c);
    ASSERT_TRUE(upright != nullptr);
    ASSERT_NEAR(upright->end_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(upright->end_pt().y, 5.0, 1e-9);
    const Point2D dir_a = db.get_entity(a)->end_pt() - db.get_entity(a)->start_pt();
    const Point2D dir_c = upright->end_pt() - upright->start_pt();
    ASSERT_NEAR(dir_a.dot(dir_c), 0.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_FixedDistance_SetsALineLengthAndACircleGap) {
    CadDatabase db;
    const uint64_t line = db.add_line({1.0, 2.0}, {1.0, 5.0});
    const uint64_t a = db.add_circle({0.0, 0.0}, 1.0);
    const uint64_t b = db.add_circle({3.0, 0.0}, 1.0);
    ASSERT_TRUE(line > 0 && a > 0 && b > 0);

    Constraint length;
    length.kind = ConstraintKind::FixedDistance;
    length.entity_a = line;
    length.distance = 8.0;
    ASSERT_TRUE(db.add_constraint(length));

    Constraint gap;
    gap.kind = ConstraintKind::FixedDistance;
    gap.entity_a = a;
    gap.entity_b = b;
    gap.distance = 10.0;
    ASSERT_TRUE(db.add_constraint(gap));
    ASSERT_TRUE(db.solve_constraints());

    const CadEntity* grown = db.get_entity(line);
    ASSERT_TRUE(grown != nullptr);
    ASSERT_NEAR(grown->start_pt().x, 1.0, 1e-9);
    ASSERT_NEAR(grown->end_pt().x, 1.0, 1e-9);
    ASSERT_NEAR(grown->end_pt().y, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(b)->center_pt().x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(b)->center_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(a)->center_pt().x, 0.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_FixedDistance_AtGeometricEpsKeepsLength) {
    ConstraintSolver solver;
    Constraint c;
    c.kind = ConstraintKind::FixedDistance;
    c.distance = 5.0;
    c.anchor_a = {0.0, 0.0};
    c.anchor_b = {policy::GEOMETRIC_EPS, 0.0};
    ASSERT_TRUE(solver.add(c));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_a.x, 0.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 5.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 0.0, 1e-9);

    solver.clear();
    c.anchor_b = {std::nextafter(policy::GEOMETRIC_EPS, 1.0), 0.0};
    ASSERT_TRUE(solver.add(c));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 5.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_FixedDistance_CircleGapAtGeometricEps) {
    CadDatabase db;
    const uint64_t a = db.add_circle({0.0, 0.0}, 1.0);
    const uint64_t b = db.add_circle({policy::GEOMETRIC_EPS, 0.0}, 1.0);
    ASSERT_TRUE(a > 0 && b > 0);

    Constraint gap;
    gap.kind = ConstraintKind::FixedDistance;
    gap.entity_a = a;
    gap.entity_b = b;
    gap.distance = 5.0;
    ASSERT_TRUE(db.add_constraint(gap));
    ASSERT_TRUE(db.solve_constraints());

    ASSERT_NEAR(db.get_entity(a)->center_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(a)->center_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(b)->center_pt().x, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(b)->center_pt().y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_SolveRefusesAMissingEntityAndALockedLayer) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {4.0, 3.0});
    const uint64_t other = db.add_line({1.0, 1.0}, {2.0, 4.0});
    ASSERT_TRUE(line > 0 && other > 0);

    Constraint gone;
    gone.kind = ConstraintKind::Horizontal;
    gone.entity_a = line;
    ASSERT_TRUE(db.add_constraint(gone));
    ASSERT_TRUE(db.remove_entity(line));
    ASSERT_TRUE(db.constraints().empty());
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_NEAR(db.get_entity(other)->end_pt().x, 2.0, 1e-9);

    ConstraintSolver missing;
    Constraint stale;
    stale.kind = ConstraintKind::Horizontal;
    stale.entity_a = 999;
    ASSERT_TRUE(missing.add(stale));
    ASSERT_FALSE(missing.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);

    CadDatabase locked;
    const uint64_t slanted = locked.add_line({0.0, 5.0}, {10.0, 8.0});
    Constraint flat;
    flat.kind = ConstraintKind::Horizontal;
    flat.entity_a = slanted;
    ASSERT_TRUE(locked.add_constraint(flat));
    ASSERT_TRUE(locked.set_layer_locked("0", true));
    ASSERT_FALSE(locked.solve_constraints());
    ASSERT_EQ(locked.last_error(), KernelError::LayerLocked);
    ASSERT_NEAR(locked.get_entity(slanted)->end_pt().y, 8.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_SolveOnPointsLeavesAnAlreadyLevelPairUntouched) {
    CadDatabase db;
    ConstraintSolver solver;
    Constraint level;
    level.kind = ConstraintKind::Horizontal;
    level.anchor_a = {1.0, 2.0};
    level.anchor_b = {4.0, 2.0};
    ASSERT_TRUE(solver.add(level));
    ASSERT_TRUE(solver.solve(db));
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 2.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 4.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_Coincident_LineEndMeetsATextPoint) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t text = db.add_text({3.0, 4.0}, "A", 1.0);
    ASSERT_TRUE(line > 0 && text > 0);
    Constraint meet;
    meet.kind = ConstraintKind::Coincident;
    meet.entity_a = line;
    meet.anchor_a = {10.0, 0.2};
    meet.entity_b = text;
    ASSERT_TRUE(db.add_constraint(meet));
    ASSERT_TRUE(db.solve_constraints());
    const CadEntity* moved = db.get_entity(line);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_NEAR(moved->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(moved->start_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(moved->end_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(moved->end_pt().y, 4.0, 1e-9);
    ASSERT_NEAR(moved->end_pt().distance_to(moved->start_pt()), 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(text)->insert_pt().x, 3.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_LevelCirclesShareTheNamedCenterCoordinate) {
    CadDatabase db;
    const uint64_t left = db.add_circle({4.0, 5.0}, 1.0);
    const uint64_t right = db.add_circle({8.0, 1.0}, 2.0);
    ASSERT_TRUE(left > 0 && right > 0);
    Constraint level;
    level.kind = ConstraintKind::Horizontal;
    level.entity_a = left;
    level.entity_b = right;
    ASSERT_TRUE(db.add_constraint(level));
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_NEAR(db.get_entity(right)->center_pt().x, 8.0, 1e-9);
    ASSERT_NEAR(db.get_entity(right)->center_pt().y, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(right)->radius(), 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(left)->center_pt().y, 5.0, 1e-9);

    CadDatabase upright;
    const uint64_t a = upright.add_circle({4.0, 5.0}, 1.0);
    const uint64_t b = upright.add_circle({8.0, 1.0}, 2.0);
    Constraint down;
    down.kind = ConstraintKind::Vertical;
    down.entity_a = a;
    down.entity_b = b;
    ASSERT_TRUE(upright.add_constraint(down));
    ASSERT_TRUE(upright.solve_constraints());
    ASSERT_NEAR(upright.get_entity(b)->center_pt().x, 4.0, 1e-9);
    ASSERT_NEAR(upright.get_entity(b)->center_pt().y, 1.0, 1e-9);
    ASSERT_NEAR(upright.get_entity(b)->radius(), 2.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_ADisabledLevelLeavesTheLineSlanted) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 2.0});
    ASSERT_TRUE(line > 0);
    Constraint level;
    level.kind = ConstraintKind::Horizontal;
    level.entity_a = line;
    level.enabled = false;
    ASSERT_TRUE(db.add_constraint(level));
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_APointAnchorCopiesTheNamedTarget) {
    CadDatabase db;
    ConstraintSolver solver;
    Constraint placed;
    placed.kind = ConstraintKind::Coincident;
    placed.anchor_a = {1.0, 2.0};
    placed.target_point = Point2D{8.0, 9.0};
    ASSERT_TRUE(solver.add(placed));
    ASSERT_TRUE(solver.solve(db));
    ASSERT_NEAR(solver.constraints()[0].anchor_a.x, 8.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_a.y, 9.0, 1e-9);

    ConstraintSolver paired;
    Constraint same;
    same.kind = ConstraintKind::Coincident;
    same.anchor_a = {3.0, 4.0};
    same.anchor_b = {0.0, 0.0};
    ASSERT_TRUE(paired.add(same));
    ASSERT_TRUE(paired.solve(db));
    ASSERT_NEAR(paired.constraints()[0].anchor_b.x, 3.0, 1e-9);
    ASSERT_NEAR(paired.constraints()[0].anchor_b.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_PointAnchorsTakeTheDirectionAndTheLength) {
    CadDatabase db;
    ConstraintSolver parallel;
    Constraint along;
    along.kind = ConstraintKind::Parallel;
    along.anchor_a = {10.0, 0.0};
    along.anchor_b = {0.0, 6.0};
    ASSERT_TRUE(parallel.add(along));
    ASSERT_TRUE(parallel.solve(db));
    ASSERT_NEAR(parallel.constraints()[0].anchor_b.x, 6.0, 1e-9);
    ASSERT_NEAR(parallel.constraints()[0].anchor_b.y, 0.0, 1e-9);

    ConstraintSolver opposite;
    Constraint back;
    back.kind = ConstraintKind::Parallel;
    back.anchor_a = {10.0, 0.0};
    back.anchor_b = {-4.0, 0.0};
    ASSERT_TRUE(opposite.add(back));
    ASSERT_TRUE(opposite.solve(db));
    ASSERT_NEAR(opposite.constraints()[0].anchor_b.x, -4.0, 1e-9);
    ASSERT_NEAR(opposite.constraints()[0].anchor_b.y, 0.0, 1e-9);

    ConstraintSolver upright;
    Constraint turned;
    turned.kind = ConstraintKind::Perpendicular;
    turned.anchor_a = {10.0, 0.0};
    turned.anchor_b = {5.0, 0.0};
    ASSERT_TRUE(upright.add(turned));
    ASSERT_TRUE(upright.solve(db));
    ASSERT_NEAR(upright.constraints()[0].anchor_b.x, 0.0, 1e-9);
    ASSERT_NEAR(upright.constraints()[0].anchor_b.y, 5.0, 1e-9);

    ConstraintSolver down;
    Constraint south;
    south.kind = ConstraintKind::Perpendicular;
    south.anchor_a = {10.0, 0.0};
    south.anchor_b = {0.0, -4.0};
    ASSERT_TRUE(down.add(south));
    ASSERT_TRUE(down.solve(db));
    ASSERT_NEAR(down.constraints()[0].anchor_b.x, 0.0, 1e-9);
    ASSERT_NEAR(down.constraints()[0].anchor_b.y, -4.0, 1e-9);

    ConstraintSolver spaced;
    Constraint gap;
    gap.kind = ConstraintKind::FixedDistance;
    gap.anchor_a = {1.0, 2.0};
    gap.anchor_b = {1.0, 5.0};
    gap.distance = 10.0;
    ASSERT_TRUE(spaced.add(gap));
    ASSERT_TRUE(spaced.solve(db));
    ASSERT_NEAR(spaced.constraints()[0].anchor_b.x, 1.0, 1e-9);
    ASSERT_NEAR(spaced.constraints()[0].anchor_b.y, 12.0, 1e-9);

    ConstraintSolver apart;
    Constraint east;
    east.kind = ConstraintKind::FixedDistance;
    east.anchor_a = {1.0, 2.0};
    east.anchor_b = {1.0, 2.0};
    east.distance = 4.0;
    ASSERT_TRUE(apart.add(east));
    ASSERT_TRUE(apart.solve(db));
    ASSERT_NEAR(apart.constraints()[0].anchor_b.x, 5.0, 1e-9);
    ASSERT_NEAR(apart.constraints()[0].anchor_b.y, 2.0, 1e-9);

    ConstraintSolver refused;
    Constraint none;
    none.kind = ConstraintKind::Parallel;
    none.anchor_a = {0.0, 0.0};
    none.anchor_b = {3.0, 0.0};
    ASSERT_TRUE(refused.add(none));
    ASSERT_FALSE(refused.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    ASSERT_NEAR(refused.constraints()[0].anchor_b.x, 3.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_ANegativeLengthAndABlankDirectionStayPut) {
    CadDatabase db;
    ConstraintSolver spaced;
    Constraint gap;
    gap.kind = ConstraintKind::FixedDistance;
    gap.anchor_a = {1.0, 2.0};
    gap.anchor_b = {1.0, 5.0};
    gap.distance = 10.0;
    ASSERT_TRUE(spaced.add(gap));
    spaced.constraints()[0].distance = -1.0;
    ASSERT_FALSE(spaced.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    ASSERT_NEAR(spaced.constraints()[0].anchor_b.x, 1.0, 1e-9);
    ASSERT_NEAR(spaced.constraints()[0].anchor_b.y, 5.0, 1e-9);

    ConstraintSolver blank;
    Constraint turned;
    turned.kind = ConstraintKind::Perpendicular;
    turned.anchor_a = {0.0, 0.0};
    turned.anchor_b = {3.0, 0.0};
    ASSERT_TRUE(blank.add(turned));
    ASSERT_FALSE(blank.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    ASSERT_NEAR(blank.constraints()[0].anchor_b.x, 3.0, 1e-9);
    ASSERT_NEAR(blank.constraints()[0].anchor_b.y, 0.0, 1e-9);

    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t circle = db.add_circle({2.0, 2.0}, 1.0);
    ASSERT_TRUE(line > 0 && circle > 0);

    ConstraintSolver missing;
    Constraint lost;
    lost.kind = ConstraintKind::Perpendicular;
    lost.entity_a = 999;
    lost.entity_b = line;
    ASSERT_TRUE(missing.add(lost));
    ASSERT_FALSE(missing.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ConstraintSolver mixed;
    Constraint round;
    round.kind = ConstraintKind::Perpendicular;
    round.entity_a = circle;
    round.entity_b = line;
    ASSERT_TRUE(mixed.add(round));
    ASSERT_FALSE(mixed.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 1.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);
    return true;
}

TEST_CASE(Constraint_AMissingSecondPointLeavesTheFirst) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t circle = db.add_circle({2.0, 3.0}, 1.0);
    ASSERT_TRUE(line > 0 && circle > 0);

    ConstraintSolver turned;
    Constraint perp;
    perp.kind = ConstraintKind::Perpendicular;
    perp.entity_a = line;
    perp.entity_b = 999;
    ASSERT_TRUE(turned.add(perp));
    ASSERT_FALSE(turned.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ConstraintSolver apart;
    Constraint gap;
    gap.kind = ConstraintKind::FixedDistance;
    gap.entity_a = 999;
    gap.distance = 5.0;
    ASSERT_TRUE(apart.add(gap));
    ASSERT_FALSE(apart.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ConstraintSolver centers;
    Constraint span;
    span.kind = ConstraintKind::FixedDistance;
    span.entity_a = circle;
    span.entity_b = 999;
    span.distance = 5.0;
    ASSERT_TRUE(centers.add(span));
    ASSERT_FALSE(centers.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 1.0, 1e-9);
    return true;
}

// A free point (7, 1) shares x with (2, 5) and keeps its own y.
TEST_CASE(Constraint_AFreeVerticalPointKeepsItsHeight) {
    ConstraintSolver solver;
    Constraint c;
    c.kind = ConstraintKind::Vertical;
    c.anchor_a = {2.0, 5.0};
    c.anchor_b = {7.0, 1.0};
    ASSERT_TRUE(solver.add(c));
    ASSERT_TRUE(solver.solve());
    const Constraint& solved = solver.constraints()[0];
    ASSERT_NEAR(solved.anchor_a.x, 2.0, 1e-12);
    ASSERT_NEAR(solved.anchor_a.y, 5.0, 1e-12);
    ASSERT_NEAR(solved.anchor_b.x, 2.0, 1e-12);
    ASSERT_NEAR(solved.anchor_b.y, 1.0, 1e-12);

    CadDatabase db;
    ConstraintSolver stored;
    ASSERT_TRUE(stored.add(c));
    ASSERT_TRUE(stored.solve(db));
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_NEAR(stored.constraints()[0].anchor_b.x, 2.0, 1e-12);
    ASSERT_NEAR(stored.constraints()[0].anchor_b.y, 1.0, 1e-12);
    return true;
}

// A point has no length, so it takes length 1 along the named direction.
// The right normal of +X is +Y. A zero direction is refused and stays put.
TEST_CASE(Constraint_APointTakesTheNamedDirection) {
    ConstraintSolver parallel;
    Constraint along;
    along.kind = ConstraintKind::Parallel;
    along.anchor_a = {3.0, 0.0};
    along.anchor_b = {0.0, 0.0};
    ASSERT_TRUE(parallel.add(along));
    ASSERT_TRUE(parallel.solve());
    ASSERT_NEAR(parallel.constraints()[0].anchor_b.x, 1.0, 1e-12);
    ASSERT_NEAR(parallel.constraints()[0].anchor_b.y, 0.0, 1e-12);

    ConstraintSolver upright;
    Constraint turned;
    turned.kind = ConstraintKind::Perpendicular;
    turned.anchor_a = {4.0, 0.0};
    turned.anchor_b = {0.0, 0.0};
    ASSERT_TRUE(upright.add(turned));
    ASSERT_TRUE(upright.solve());
    ASSERT_NEAR(upright.constraints()[0].anchor_b.x, 0.0, 1e-12);
    ASSERT_NEAR(upright.constraints()[0].anchor_b.y, 1.0, 1e-12);

    ConstraintSolver down;
    Constraint south;
    south.kind = ConstraintKind::Perpendicular;
    south.anchor_a = {4.0, 0.0};
    south.anchor_b = {0.0, -1.0};
    ASSERT_TRUE(down.add(south));
    ASSERT_TRUE(down.solve());
    ASSERT_NEAR(down.constraints()[0].anchor_b.x, 0.0, 1e-12);
    ASSERT_NEAR(down.constraints()[0].anchor_b.y, -1.0, 1e-12);

    ConstraintSolver refused;
    Constraint none;
    none.kind = ConstraintKind::Perpendicular;
    none.anchor_a = {0.0, 0.0};
    none.anchor_b = {3.0, 4.0};
    ASSERT_TRUE(refused.add(none));
    ASSERT_FALSE(refused.solve());
    ASSERT_NEAR(refused.constraints()[0].anchor_a.x, 0.0, 1e-12);
    ASSERT_NEAR(refused.constraints()[0].anchor_b.x, 3.0, 1e-12);
    ASSERT_NEAR(refused.constraints()[0].anchor_b.y, 4.0, 1e-12);
    return true;
}

// The circle is not a line, so the missing partner is looked up and the
// circle stays at (4, 5) with radius 1.
TEST_CASE(Constraint_AVerticalCircleWithNoPartnerStays) {
    CadDatabase db;
    const uint64_t circle = db.add_circle({4.0, 5.0}, 1.0);
    ASSERT_TRUE(circle > 0);
    ConstraintSolver solver;
    Constraint c;
    c.kind = ConstraintKind::Vertical;
    c.entity_a = circle;
    c.entity_b = 999;
    ASSERT_TRUE(solver.add(c));
    ASSERT_FALSE(solver.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 4.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().y, 5.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 1.0, 0.0);
    return true;
}

// The circle is not a line, so the missing partner is looked up. A parallel
// rule whose first line is missing does not move the line that is there.
TEST_CASE(Constraint_AMissingPartnerLeavesTheCircleAndTheLine) {
    CadDatabase level;
    const uint64_t circle = level.add_circle({4.0, 5.0}, 1.0);
    ASSERT_TRUE(circle > 0);
    ConstraintSolver horizontal;
    Constraint across;
    across.kind = ConstraintKind::Horizontal;
    across.entity_a = circle;
    across.entity_b = 999;
    ASSERT_TRUE(horizontal.add(across));
    ASSERT_FALSE(horizontal.solve(level));
    ASSERT_EQ(level.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(level.get_entity(circle)->center_pt().x, 4.0, 0.0);
    ASSERT_NEAR(level.get_entity(circle)->center_pt().y, 5.0, 0.0);
    ASSERT_NEAR(level.get_entity(circle)->radius(), 1.0, 0.0);

    CadDatabase along;
    const uint64_t line = along.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(line > 0);
    ConstraintSolver parallel;
    Constraint same;
    same.kind = ConstraintKind::Parallel;
    same.entity_a = 999;
    same.entity_b = line;
    ASSERT_TRUE(parallel.add(same));
    ASSERT_FALSE(parallel.solve(along));
    ASSERT_EQ(along.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(along.get_entity(line)->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(along.get_entity(line)->end_pt().y, 0.0, 0.0);
    return true;
}

// A coincident rule that names a missing line changes nothing. When the
// first line is real and the second is missing, the first line stays.
TEST_CASE(Constraint_AMissingCoincidentPartnerStays) {
    CadDatabase empty;
    ConstraintSolver none;
    Constraint lost;
    lost.kind = ConstraintKind::Coincident;
    lost.entity_a = 999;
    ASSERT_TRUE(none.add(lost));
    ASSERT_FALSE(none.solve(empty));
    ASSERT_EQ(empty.last_error(), KernelError::UnknownEntity);
    ASSERT_EQ(empty.size(), std::size_t{0});

    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(line > 0);
    ConstraintSolver solver;
    Constraint pair;
    pair.kind = ConstraintKind::Coincident;
    pair.entity_a = line;
    pair.entity_b = 999;
    ASSERT_TRUE(solver.add(pair));
    ASSERT_FALSE(solver.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 0.0, 0.0);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 0.0);
    return true;
}

// A vertical rule that names no line leaves the slanted line alone.
// A parallel rule whose second line is missing leaves the first one.
// A circle cannot be parallel to a line, so both stay.
TEST_CASE(Constraint_AMissingVerticalAndACircleStay) {
    CadDatabase slanted;
    const uint64_t slope = slanted.add_line({0.0, 0.0}, {10.0, 2.0});
    ASSERT_TRUE(slope > 0);
    ConstraintSolver upright;
    Constraint down;
    down.kind = ConstraintKind::Vertical;
    down.entity_a = 999;
    ASSERT_TRUE(upright.add(down));
    ASSERT_FALSE(upright.solve(slanted));
    ASSERT_EQ(slanted.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(slanted.get_entity(slope)->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(slanted.get_entity(slope)->end_pt().y, 2.0, 0.0);

    CadDatabase first;
    const uint64_t kept = first.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(kept > 0);
    ConstraintSolver parallel;
    Constraint same;
    same.kind = ConstraintKind::Parallel;
    same.entity_a = kept;
    same.entity_b = 999;
    ASSERT_TRUE(parallel.add(same));
    ASSERT_FALSE(parallel.solve(first));
    ASSERT_EQ(first.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(first.get_entity(kept)->end_pt().y, 0.0, 0.0);

    CadDatabase mixed;
    const uint64_t circle = mixed.add_circle({4.0, 5.0}, 1.0);
    const uint64_t bar = mixed.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(circle > 0 && bar > 0);
    ConstraintSolver turned;
    Constraint perp;
    perp.kind = ConstraintKind::Perpendicular;
    perp.entity_a = circle;
    perp.entity_b = bar;
    ASSERT_TRUE(turned.add(perp));
    ASSERT_FALSE(turned.solve(mixed));
    ASSERT_EQ(mixed.last_error(), KernelError::InvalidConstraint);
    ASSERT_NEAR(mixed.get_entity(circle)->center_pt().x, 4.0, 0.0);
    ASSERT_NEAR(mixed.get_entity(circle)->radius(), 1.0, 0.0);
    ASSERT_NEAR(mixed.get_entity(bar)->end_pt().x, 10.0, 0.0);
    return true;
}

// A circle and a line cannot be parallel. The circle at (4, 5) with
// radius 1 and the line from (0, 0) to (10, 0) both stay.
TEST_CASE(Constraint_ACircleCannotBeParallelToALine) {
    CadDatabase db;
    const uint64_t circle = db.add_circle({4.0, 5.0}, 1.0);
    const uint64_t bar = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(circle > 0 && bar > 0);
    ConstraintSolver turned;
    Constraint same;
    same.kind = ConstraintKind::Parallel;
    same.entity_a = circle;
    same.entity_b = bar;
    ASSERT_TRUE(turned.add(same));
    ASSERT_FALSE(turned.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 4.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().y, 5.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 1.0, 0.0);
    ASSERT_NEAR(db.get_entity(bar)->start_pt().x, 0.0, 0.0);
    ASSERT_NEAR(db.get_entity(bar)->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(db.get_entity(bar)->end_pt().y, 0.0, 0.0);
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    return true;
}

// A fixed length of twice the coordinate limit on the line from (0, 0)
// to (4, 0) would place the end at (2e8, 0). The stored line stays
// (0, 0)-(4, 0) and nothing is written.
TEST_CASE(Constraint_ALengthPastTheCoordinateLimitStays) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {4.0, 0.0});
    ASSERT_TRUE(line > 0);
    ConstraintSolver solver;
    Constraint length;
    length.kind = ConstraintKind::FixedDistance;
    length.entity_a = line;
    length.distance = policy::MAX_COORDINATE * 2.0;
    ASSERT_TRUE(solver.add(length));
    ASSERT_FALSE(solver.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 0.0, 0.0);
    ASSERT_NEAR(db.get_entity(line)->start_pt().y, 0.0, 0.0);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 4.0, 0.0);
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 0.0);
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    return true;
}

// A second anchor that is not a number is refused. Nothing is stored.
TEST_CASE(Constraint_ANonFiniteSecondAnchorIsRefused) {
    ConstraintSolver solver;
    Constraint lost;
    lost.kind = ConstraintKind::Coincident;
    lost.anchor_a = {0.0, 0.0};
    lost.anchor_b = {std::numeric_limits<double>::quiet_NaN(), 0.0};
    ASSERT_FALSE(solver.add(lost));
    ASSERT_EQ(solver.size(), std::size_t{0});
    return true;
}

TEST_CASE(Constraint_ParallelExactEpsAnchorRejected) {
    // An anchor direction of exact length GEOMETRIC_EPS (length_sq == MIN_LEN_SQ)
    // is degenerate under the closed (<=) rule and must be rejected rather than
    // passing through to Point2D::normalized() (which returns {0, 0}).
    ConstraintSolver solver;
    Constraint par;
    par.kind = ConstraintKind::Parallel;
    par.anchor_a = {policy::GEOMETRIC_EPS, 0.0};
    par.anchor_b = {3.0, 4.0};
    ASSERT_TRUE(solver.add(par));
    ASSERT_FALSE(solver.solve());

    CadDatabase db;
    ASSERT_FALSE(solver.solve(db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    return true;
}
