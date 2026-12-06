// NSCAD 2D CAD Kernel - Hatch & Pattern Fill Unit Tests (FAZ 6)
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

// 1. Solid hatch with outer boundary and interior hole
TEST_CASE(Hatch_Solid_Donut_WithHole) {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    pwh.holes.push_back(Polygon2D({{3.0, 3.0}, {7.0, 3.0}, {7.0, 7.0}, {3.0, 7.0}}));
    hk.boundary_loops.push_back(pwh);

    ASSERT_TRUE(hk.is_solid());
    ASSERT_FALSE(hk.is_associative());

    const auto res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.is_solid);
    ASSERT_TRUE(res.segments.empty());
    ASSERT_FALSE(res.extent.is_empty());
    ASSERT_NEAR(res.extent.min_pt.x, 0.0, 1e-6);
    ASSERT_NEAR(res.extent.min_pt.y, 0.0, 1e-6);
    ASSERT_NEAR(res.extent.max_pt.x, 10.0, 1e-6);
    ASSERT_NEAR(res.extent.max_pt.y, 10.0, 1e-6);

    return true;
}

// 2. Pure AABB bounds regression without needing DB entity lookup
TEST_CASE(Hatch_Solid_Regression_PureAABB) {
    CadEntity ent;
    ent.become(EntityType::Hatch);
    ent.hatch().pattern_id = "SOLID";
    ent.hatch().flags = HATCH_SOLID;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{5.0, 5.0}, {15.0, 5.0}, {15.0, 25.0}, {5.0, 25.0}});
    ent.hatch().boundary_loops.push_back(pwh);

    const Bounds2D b = ent.bounds(nullptr);
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 5.0, 1e-6);
    ASSERT_NEAR(b.min_pt.y, 5.0, 1e-6);
    ASSERT_NEAR(b.max_pt.x, 15.0, 1e-6);
    ASSERT_NEAR(b.max_pt.y, 25.0, 1e-6);
    ASSERT_NEAR(b.width(), 10.0, 1e-6);
    ASSERT_NEAR(b.height(), 20.0, 1e-6);

    return true;
}

// 3. ANSI31 45-degree pattern fill lines generation
TEST_CASE(Hatch_Pattern_ANSI31_45Deg) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    hk.angle_rad = 0.0;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    ASSERT_FALSE(hk.is_solid());

    const auto res = compute_hatch_fill(hk);
    ASSERT_FALSE(res.is_solid);
    ASSERT_TRUE(!res.segments.empty());

    for (const auto& seg : res.segments) {
        const double dx = seg.p2.x - seg.p1.x;
        const double dy = seg.p2.y - seg.p1.y;
        ASSERT_NEAR(dy, dx, 1e-4);

        ASSERT_TRUE(seg.p1.x >= -1e-6 && seg.p1.x <= 10.0 + 1e-6);
        ASSERT_TRUE(seg.p1.y >= -1e-6 && seg.p1.y <= 10.0 + 1e-6);
        ASSERT_TRUE(seg.p2.x >= -1e-6 && seg.p2.x <= 10.0 + 1e-6);
        ASSERT_TRUE(seg.p2.y >= -1e-6 && seg.p2.y <= 10.0 + 1e-6);
    }

    return true;
}

// 4. Concave L-shaped boundary clipping
TEST_CASE(Hatch_Pattern_ClipAgainst_LShape) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 0.5;
    hk.angle_rad = 0.0;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {5.0, 5.0}, {5.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);
    ASSERT_TRUE(!res.segments.empty());

    for (const auto& seg : res.segments) {
        const Point2D mid{(seg.p1.x + seg.p2.x) * 0.5, (seg.p1.y + seg.p2.y) * 0.5};
        // Segment midpoints must never fall into the missing corner (5 < x <= 10 and 5 < y <= 10)
        ASSERT_FALSE(mid.x > 5.001 && mid.y > 5.001);
    }

    return true;
}

// 5. Database integration for associative and baked hatches
TEST_CASE(Hatch_AssociativeAndBaked_DbIntegration) {
    CadDatabase db;
    const uint64_t pl_id = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, true);
    ASSERT_TRUE(pl_id > 0);

    HatchKernel hk;
    hk.pattern_id = "GRID";
    hk.scale = 1.0;
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    // 5a. Baked hatch (non-associative)
    const uint64_t baked_id = db.add_hatch_baked(hk);
    ASSERT_TRUE(baked_id > 0);
    const auto* baked_ent = db.get_entity(baked_id);
    ASSERT_TRUE(baked_ent != nullptr);
    ASSERT_FALSE(baked_ent->hatch().is_associative());
    ASSERT_TRUE(baked_ent->hatch().boundary_ids.empty());
    ASSERT_EQ(baked_ent->hatch().boundary_loops.size(), std::size_t{1});

    // 5b. Associative hatch
    const uint64_t assoc_id = db.add_hatch_associative(hk, {pl_id});
    ASSERT_TRUE(assoc_id > 0);
    const auto* assoc_ent = db.get_entity(assoc_id);
    ASSERT_TRUE(assoc_ent != nullptr);
    ASSERT_TRUE(assoc_ent->hatch().is_associative());
    ASSERT_EQ(assoc_ent->hatch().boundary_ids.size(), std::size_t{1});
    ASSERT_EQ(assoc_ent->hatch().boundary_ids[0], pl_id);
    ASSERT_EQ(assoc_ent->hatch().boundary_loops.size(), std::size_t{1});

    return true;
}

// 6. Block insert affine transform preserves baked boundary loops
TEST_CASE(Hatch_BlockInsert_TransformSafety) {
    CadDatabase db;

    CadBlock blk;
    blk.name = "HATCH_BLK";
    CadEntity hent;
    hent.become(EntityType::Hatch);
    hent.hatch().pattern_id = "ANSI31";
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hent.hatch().boundary_loops.push_back(pwh);
    blk.entities.push_back(hent);

    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("HATCH_BLK", {20.0, 30.0}, {2.0, 2.0});
    ASSERT_TRUE(ins_id > 0);

    const auto* ins_ent = db.get_entity(ins_id);
    ASSERT_TRUE(ins_ent != nullptr);

    const Bounds2D b = ins_ent->bounds(&db);
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 20.0, 1e-4);
    ASSERT_NEAR(b.min_pt.y, 30.0, 1e-4);
    ASSERT_NEAR(b.max_pt.x, 40.0, 1e-4);
    ASSERT_NEAR(b.max_pt.y, 50.0, 1e-4);

    return true;
}

// 7. Associative hatch expands database bounds via entity table lookup (C1)
TEST_CASE(Hatch_Associative_ExpandsDatabaseBounds) {
    CadDatabase db;
    CadEntity pl;
    pl.become(EntityType::Polyline);
    pl.points() = {{10.0, 10.0}, {50.0, 10.0}, {50.0, 30.0}, {10.0, 30.0}};
    pl.is_closed() = true;
    const uint64_t pl_id = db.add_entity(pl);
    ASSERT_TRUE(pl_id > 0);

    CadEntity hent;
    hent.become(EntityType::Hatch);
    hent.hatch().pattern_id = "SOLID";
    hent.hatch().flags = HATCH_SOLID | HATCH_ASSOCIATIVE;
    hent.hatch().boundary_ids.push_back(pl_id);
    const uint64_t h_id = db.add_entity(hent);
    ASSERT_TRUE(h_id > 0);

    const Bounds2D b = db.bounds();
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 10.0, 1e-4);
    ASSERT_NEAR(b.min_pt.y, 10.0, 1e-4);
    ASSERT_NEAR(b.max_pt.x, 50.0, 1e-4);
    ASSERT_NEAR(b.max_pt.y, 30.0, 1e-4);

    return true;
}

// A missing pattern name is an empty picture. It must not become ANSI31.
TEST_CASE(Hatch_UnknownPattern_IsEmpty) {
    HatchKernel hk;
    hk.pattern_id = "NOT_A_PATTERN";
    hk.flags = HATCH_NONE;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);
    ASSERT_FALSE(res.is_solid);
    ASSERT_TRUE(res.segments.empty());
    return true;
}

// Extreme hatch inputs must never reach an unchecked
// float -> integer conversion. The scanline index of a pattern line is
// (y - base_y) / spacing; with huge coordinates (or a huge pattern scale)
// that quotient leaves the int64 range, and converting it was undefined
// behaviour. The kernel must instead drop the affected pattern line.
TEST_CASE(Hatch_ExtremeCoordinatesAndScaleAreSafe) {
    const double inf = std::numeric_limits<double>::infinity();

    // Case A: 1e24-scaled coordinates -> the scanline index overflows int64.
    {
        HatchKernel hk;
        hk.pattern_id = "ANSI31";
        hk.flags = HATCH_NONE;
        hk.scale = 1.0;
        hk.angle_rad = 0.0;

        PolygonWithHoles pwh;
        pwh.outer = Polygon2D({{0.0, 0.0}, {1e24, 0.0}, {1e24, 1e24}, {0.0, 1e24}});
        hk.boundary_loops.push_back(pwh);

        const auto res = compute_hatch_fill(hk);
        ASSERT_FALSE(res.is_solid);
        ASSERT_TRUE(res.segments.empty());
    }

    // Case B: infinite coordinates -> the scanline index is not finite.
    {
        HatchKernel hk;
        hk.pattern_id = "ANSI31";
        hk.flags = HATCH_NONE;
        hk.scale = 1.0;
        hk.angle_rad = 0.0;

        PolygonWithHoles pwh;
        pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {inf, 10.0}, {0.0, 10.0}});
        hk.boundary_loops.push_back(pwh);

        const auto res = compute_hatch_fill(hk);
        ASSERT_FALSE(res.is_solid);
        ASSERT_TRUE(res.segments.empty());
    }

    // Case C: 1e24 pattern scale -> huge spacing, tiny scanline index.
    {
        HatchKernel hk;
        hk.pattern_id = "ANSI31";
        hk.flags = HATCH_NONE;
        hk.scale = 1e24;
        hk.angle_rad = 0.0;

        PolygonWithHoles pwh;
        pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
        hk.boundary_loops.push_back(pwh);

        const auto res = compute_hatch_fill(hk);
        ASSERT_FALSE(res.is_solid);
        // At most one scanline can fall into a 10 x 10 box.
        ASSERT_TRUE(res.segments.size() <= 2);
    }

    // Case D: normal geometry is unaffected by the guarded conversion.
    {
        HatchKernel hk;
        hk.pattern_id = "ANSI31";
        hk.flags = HATCH_NONE;
        hk.scale = 1.0;
        hk.angle_rad = 0.0;

        PolygonWithHoles pwh;
        pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
        hk.boundary_loops.push_back(pwh);

        const auto res = compute_hatch_fill(hk);
        ASSERT_FALSE(res.is_solid);
        ASSERT_TRUE(!res.segments.empty());
    }

    return true;
}

// The pattern line scanline cap must never be silent.
// A 10 x 10 region with a 2e-4 pattern scale needs about 15750 scanlines
// for one pattern line, but the engine clips each pattern line at the
// scanline cap. The clipped geometry is unchanged (still capped), but the
// result must now report that the clipping happened.
TEST_CASE(Hatch_ScanlineCap_IsReportedNotSilent) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 2e-4;
    hk.angle_rad = 0.0;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);

    // The cap was hit: the caller is told about it.
    ASSERT_TRUE(res.truncated);
    ASSERT_TRUE(res.clipped_pattern_lines >= 1);
    ASSERT_EQ(res.dropped_pattern_lines, std::size_t{0});

    // The clipped geometry itself is unchanged (denial-of-service guard).
    ASSERT_EQ(res.segments.size(), std::size_t{10000});

    return true;
}

// A pattern line whose scanline index cannot be
// represented must be reported as dropped instead of vanishing silently.
TEST_CASE(Hatch_UnrepresentableScanlineIndex_IsReportedAsDropped) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    hk.angle_rad = 0.0;

    // 1e24 coordinates are outside policy::MAX_COORDINATE, so the
    // boundary is now rejected up front with CoordinateOutOfRange and no
    // pattern line is ever indexed. The dropped-line counter stays as a
    // defensive channel.
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {1e24, 0.0}, {1e24, 1e24}, {0.0, 1e24}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::CoordinateOutOfRange);
    ASSERT_TRUE(res.segments.empty());

    return true;
}

// An ordinary hatch is never truncated and never drops a
// pattern line.
TEST_CASE(Hatch_NormalFill_IsNotTruncated) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    hk.angle_rad = 0.0;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);

    ASSERT_TRUE(!res.segments.empty());
    ASSERT_FALSE(res.truncated);
    ASSERT_EQ(res.clipped_pattern_lines, std::size_t{0});
    ASSERT_EQ(res.dropped_pattern_lines, std::size_t{0});

    return true;
}
