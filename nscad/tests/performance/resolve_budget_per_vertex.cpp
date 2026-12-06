// NSCAD 2D CAD Kernel - resolve budget per vertex tests
//
// the INSERT resolve budget (explode, visit, bounds)
// charged ONE unit per sub-entity, so a polyline or hatch with thousands of
// vertices cost the same as a line: a block holding one 5000-vertex
// polyline inserted many times copied millions of vertices while the
// budget saw only a few thousand units. Each resolved sub-entity is now
// charged its vertex count (polyline points, leader tips, hatch loop
// vertices), at least one unit.
//
// The explode walker also returned silently when the depth cap was
// reached, so missing geometry was reported as complete
// (truncated == false). A depth cut now sets the overflow flag, the same
// rule the bounds walker already follows.
#include "test_framework.h"
#include "kernel.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::vector<Point2D> ring(std::size_t n, double r) {
    std::vector<Point2D> pts;
    pts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double a = 6.283185307179586 * static_cast<double>(i) / static_cast<double>(n);
        pts.push_back(Point2D{r * std::cos(a), r * std::sin(a)});
    }
    return pts;
}

CadBlock polyline_block(const std::string& name, std::size_t n) {
    CadBlock b;
    b.name = name;
    CadEntity pl;
    pl.become(EntityType::Polyline);
    pl.id = 1;
    pl.points() = ring(n, 10.0);
    pl.is_closed() = true;
    b.entities.push_back(pl);
    return b;
}

} // namespace

// 1) A 1000-vertex polyline costs 1000 units: with a budget of 500 the
//    explode is truncated and reports ResolveBudgetExceeded. (Old code:
//    the polyline cost one unit and the explode was not truncated.)
TEST_CASE(ExplodeBudget_PolylineChargesPerVertex) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(polyline_block("PL", 1000)));
    const uint64_t id = db.add_insert("PL", {0.0, 0.0});
    ASSERT_TRUE(id != 0);
    db.set_resolve_budget(500);
    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(parts.empty());
    ASSERT_TRUE(db.last_error() == KernelError::ResolveBudgetExceeded);
    return true;
}

// 2) With enough budget the same polyline explodes completely.
TEST_CASE(ExplodeBudget_PolylineFitsInBudget) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(polyline_block("PL", 1000)));
    const uint64_t id = db.add_insert("PL", {0.0, 0.0});
    ASSERT_TRUE(id != 0);
    db.set_resolve_budget(2000);
    bool truncated = true;
    const auto parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_FALSE(truncated);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].points().size(), std::size_t{1000});
    ASSERT_TRUE(db.last_error() == KernelError::None);
    return true;
}

// 3) The bounds walker charges the same per-vertex cost.
TEST_CASE(ExplodeBudget_BoundsChargesPerVertex) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(polyline_block("PL", 1000)));
    ASSERT_TRUE(db.add_insert("PL", {0.0, 0.0}) != 0);
    db.set_resolve_budget(500);
    const Bounds2D box = db.bounds();
    ASSERT_TRUE(!box.is_empty());
    ASSERT_TRUE(db.bounds_truncated());
    return true;
}

// 4) Hatch boundary loop vertices are charged (outer loop and holes).
TEST_CASE(ExplodeBudget_HatchChargesLoopVertices) {
    CadDatabase db;
    CadBlock b;
    b.name = "H";
    CadEntity h;
    h.become(EntityType::Hatch);
    h.id = 1;
    PolygonWithHoles loop;
    loop.outer = Polygon2D(ring(400, 10.0));
    loop.holes.push_back(Polygon2D(ring(300, 2.0)));
    h.hatch().boundary_loops.push_back(loop);
    b.entities.push_back(h);
    ASSERT_TRUE(db.add_block(std::move(b)));
    const uint64_t id = db.add_insert("H", {0.0, 0.0});
    ASSERT_TRUE(id != 0);

    db.set_resolve_budget(650);   // 400 + 300 = 700 vertices > 650
    bool truncated = false;
    auto parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(parts.empty());

    db.set_resolve_budget(800);   // 1 (insert) + 700 fits
    truncated = true;
    parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_FALSE(truncated);
    ASSERT_EQ(parts.size(), std::size_t{1});
    return true;
}

// 5) A nested chain deeper than the requested max_depth is reported as
//    truncated. (Old code: the deeper levels were dropped silently and
//    truncated stayed false.)
TEST_CASE(ExplodeBudget_DepthCutIsReported) {
    CadDatabase db;
    for (int i = 0; i < 20; ++i) {
        CadBlock b;
        b.name = "D" + std::to_string(i);
        CadEntity line;
        line.become(EntityType::Line);
        line.id = 1;
        line.start_pt() = {0.0, 0.0};
        line.end_pt() = {1.0, 0.0};
        b.entities.push_back(line);
        if (i > 0) {
            CadEntity ins;
            ins.become(EntityType::Insert);
            ins.id = 2;
            ins.block_name() = "D" + std::to_string(i - 1);
            ins.insert_pt() = {0.0, 1.0};
            ins.scale() = {1.0, 1.0};
            b.entities.push_back(ins);
        }
        ASSERT_TRUE(db.add_block(std::move(b)));
    }
    const uint64_t id = db.add_insert("D19", {0.0, 0.0});
    ASSERT_TRUE(id != 0);

    bool truncated = false;
    const auto cut = db.explode_insert(*db.get_entity(id), 5, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_EQ(cut.size(), std::size_t{6});   // levels 0..5

    truncated = true;
    const auto full = db.explode_insert(*db.get_entity(id), 64, &truncated);
    ASSERT_FALSE(truncated);
    ASSERT_EQ(full.size(), std::size_t{20});
    return true;
}
