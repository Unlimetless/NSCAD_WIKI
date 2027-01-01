// PHASE C - Correctness regression tests (audit T4, T5, T6, T7, T8, T11,
// T12, T13). These pin numerical and contract-correctness bugs that were
// empirically demonstrated against the pre-fix library.
#include "test_framework.h"
#include "test_helpers.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include <cmath>
#include <limits>

using namespace nscad::kernel;
using nscad_test_helpers::make_line_block;

TEST_CASE(Transform_NonUniformArcParamsCorrect) {
    // Audit T7: scale (0.5, 2) SWAPS the axis order; the exploded elliptical
    // arc used to trace the wrong quarter. True image of the arc start (1,0)
    // is (10.5, 10) and of the end (0,1) is (10, 12).
    CadDatabase db;
    CadBlock blk;
    blk.name = "A2";
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 1.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = Geometry::deg_to_rad(90.0);
    blk.entities.push_back(arc);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t id = db.add_insert("A2", {10.0, 10.0}, {0.5, 2.0}, 0.0);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    const CadEntity& e = parts[0];
    ASSERT_TRUE(e.type() == EntityType::Ellipse);

    const Point2D minor{-e.major_axis().y * e.axis_ratio(), e.major_axis().x * e.axis_ratio()};
    const Point2D ps = e.center_pt() + e.major_axis() * std::cos(e.start_angle()) + minor * std::sin(e.start_angle());
    const Point2D pe = e.center_pt() + e.major_axis() * std::cos(e.end_angle()) + minor * std::sin(e.end_angle());
    ASSERT_TRUE(ps.nearly_equals(Point2D{10.5, 10.0}));
    ASSERT_TRUE(pe.nearly_equals(Point2D{10.0, 12.0}));
    return true;
}

TEST_CASE(Transform_NonUniformEllipseParamsCorrect) {
    // Ellipse->Ellipse under an axis-swapping scale: the param-0 point (4,0)
    // maps to (2,0) -> world (12,10); the param-pi/2 point (0,2) maps to
    // (0,4) -> world (10,14).
    CadDatabase db;
    CadBlock blk;
    blk.name = "E2";
    CadEntity ell;
    ell.become(EntityType::Ellipse);
    ell.center_pt() = {0.0, 0.0};
    ell.major_axis() = {4.0, 0.0};
    ell.axis_ratio() = 0.5;
    ell.start_angle() = 0.0;
    ell.end_angle() = Geometry::deg_to_rad(90.0);
    blk.entities.push_back(ell);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t id = db.add_insert("E2", {10.0, 10.0}, {0.5, 2.0}, 0.0);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    const CadEntity& e = parts[0];
    ASSERT_TRUE(e.type() == EntityType::Ellipse);

    const Point2D minor{-e.major_axis().y * e.axis_ratio(), e.major_axis().x * e.axis_ratio()};
    const Point2D ps = e.center_pt() + e.major_axis() * std::cos(e.start_angle()) + minor * std::sin(e.start_angle());
    const Point2D pe = e.center_pt() + e.major_axis() * std::cos(e.end_angle()) + minor * std::sin(e.end_angle());
    ASSERT_TRUE(ps.nearly_equals(Point2D{12.0, 10.0}));
    ASSERT_TRUE(pe.nearly_equals(Point2D{10.0, 14.0}));
    return true;
}

TEST_CASE(Transform_DimensionValuesRecomputed) {
    // Audit T8: a scaled block used to explode with the stale measured value
    // and text. Auto text is now regenerated from the transform.
    CadDatabase db;
    DimStyle style;
    const uint64_t did = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 1.0, style);
    ASSERT_TRUE(did != 0);
    const auto* src = db.get_entity(did);
    ASSERT_TRUE(src->text_is_auto());                   // [0.3.2] auto-text contract

    CadBlock blk;
    blk.name = "DSYM";
    blk.entities.push_back(*src);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t id = db.add_insert("DSYM", {0.0, 0.0}, {3.0, 1.0}, 0.0);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_NEAR(parts[0].measured_value(), 30.0, 1e-9); // 10 m * 3
    ASSERT_EQ(parts[0].text_override(), "30.00");     // regenerated
    ASSERT_TRUE(parts[0].text_is_auto());

    // A USER-owned text (text_is_auto = false) is preserved verbatim.
    CadBlock blk2;
    blk2.name = "DFIX";
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_p1() = {0.0, 0.0};
    dim.dim_p2() = {10.0, 0.0};
    dim.text_pt() = {5.0, 1.0};
    dim.measured_value() = 10.0;
    dim.text_override() = "CUSTOM OVERRIDE";
    dim.text_is_auto() = false;
    blk2.entities.push_back(dim);
    ASSERT_TRUE(db.add_block(std::move(blk2)));
    const uint64_t id2 = db.add_insert("DFIX", {0.0, 0.0}, {2.0, 1.0}, 0.0);
    const auto parts2 = db.explode_insert(*db.get_entity(id2));
    ASSERT_EQ(parts2[0].text_override(), "CUSTOM OVERRIDE");  // user text kept
    ASSERT_NEAR(parts2[0].measured_value(), 20.0, 1e-9);   // measurement recomputed
    return true;
}

TEST_CASE(Correctness_LocalBoundsCacheInvalidatedByRedefine) {
    CadDatabase db;
    // IN first: a forward reference is UnknownBlock.
    CadBlock in;
    in.name = "IN";
    CadEntity l;
    l.become(EntityType::Line);
    l.start_pt() = {0.0, 0.0};
    l.end_pt() = {10.0, 0.0};
    in.entities.push_back(l);
    ASSERT_TRUE(db.add_block(std::move(in)));

    CadBlock out;
    out.name = "OUT";
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = "IN";
    ins.insert_pt() = {0.0, 0.0};
    ins.scale() = {1.0, 1.0};
    out.entities.push_back(ins);
    ASSERT_TRUE(db.add_block(std::move(out)));

    const Bounds2D b1 = db.block_bounds("OUT");
    ASSERT_NEAR(b1.max_pt.x, 10.0, 1e-9);

    // Redefine IN 100x larger: OUT's cached bounds must invalidate (T4).
    CadBlock in2;
    in2.name = "IN";
    CadEntity l2;
    l2.become(EntityType::Line);
    l2.start_pt() = {0.0, 0.0};
    l2.end_pt() = {1000.0, 0.0};
    in2.entities.push_back(l2);
    ASSERT_TRUE(db.add_block(std::move(in2)));

    const Bounds2D b2 = db.block_bounds("OUT");
    ASSERT_NEAR(b2.max_pt.x, 1000.0, 1e-9);      // used to stay 10.0 (STALE)
    return true;
}

// local_bounds() caches the document-free box (nested INSERT = insert
// point). block_bounds() resolves one nested level and must not write
// that cache.
TEST_CASE(Correctness_LocalBoundsAndBlockBoundsDoNotShareCache) {
    CadDatabase db;
    CadBlock in;
    in.name = "IN";
    CadEntity l;
    l.become(EntityType::Line);
    l.start_pt() = {0.0, 0.0};
    l.end_pt() = {10.0, 0.0};
    in.entities.push_back(l);
    ASSERT_TRUE(db.add_block(std::move(in)));

    CadBlock out;
    out.name = "OUT";
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = "IN";
    ins.insert_pt() = {0.0, 0.0};
    ins.scale() = {1.0, 1.0};
    out.entities.push_back(ins);
    ASSERT_TRUE(db.add_block(std::move(out)));

    const CadBlock* placed = db.get_block("OUT");
    ASSERT_TRUE(placed != nullptr);
    ASSERT_TRUE(placed->bounds_dirty_);

    const Bounds2D local = placed->local_bounds();
    ASSERT_NEAR(local.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(local.max_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(local.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(local.max_pt.y, 0.0, 1e-9);
    ASSERT_FALSE(placed->bounds_dirty_);

    const Bounds2D resolved = db.block_bounds("OUT");
    ASSERT_NEAR(resolved.max_pt.x, 10.0, 1e-9);
    ASSERT_FALSE(placed->bounds_dirty_);
    ASSERT_NEAR(placed->cached_bounds_.max_pt.x, 0.0, 1e-9);

    const Bounds2D local_again = placed->local_bounds();
    ASSERT_NEAR(local_again.max_pt.x, 0.0, 1e-9);

    placed->bounds_dirty_ = true;
    ASSERT_TRUE(placed->bounds_dirty_);
    const Bounds2D resolved_first = db.block_bounds("OUT");
    ASSERT_NEAR(resolved_first.max_pt.x, 10.0, 1e-9);
    ASSERT_TRUE(placed->bounds_dirty_);
    const Bounds2D local_after = placed->local_bounds();
    ASSERT_NEAR(local_after.max_pt.x, 0.0, 1e-9);
    ASSERT_FALSE(placed->bounds_dirty_);
    return true;
}

TEST_CASE(Correctness_ByBlockResolvesToLayerOutsideBlocks) {
    CadDatabase db;
    CadLayer anno;
    anno.name = "B-ANNO";
    anno.color_rgb = 0x00FF00;
    anno.line_weight = 0.35;
    anno.line_type = "DASHED";
    db.add_layer(anno);

    CadEntity e;
    e.become(EntityType::Line);
    e.layer = "B-ANNO";
    e.color_rgb = COLOR_BYBLOCK;                  // audit T5: leaked raw 0xFFFFFFFE
    e.line_weight = LINEWEIGHT_BYBLOCK;
    e.line_type = "BYBLOCK";
    e.start_pt() = {0.0, 0.0};
    e.end_pt() = {1.0, 0.0};
    const uint64_t id = db.add_entity(std::move(e));
    ASSERT_TRUE(id != 0);

    const auto* ent = db.get_entity(id);
    ASSERT_EQ(db.resolve_color(*ent), 0x00FF00u);
    ASSERT_NEAR(db.resolve_line_weight(*ent), 0.35, 1e-9);
    ASSERT_EQ(db.resolve_line_type(*ent), "DASHED");
    return true;
}

TEST_CASE(Correctness_OffsetRejectsNonFiniteInput) {
    Polygon2D rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};

    const double nan_d[4] = {2.0, 2.0, std::nan(""), 2.0};
    ASSERT_TRUE(offset_edges(rect, nan_d).empty());   // audit T6: silent (nan,nan)

    const double inf_d[4] = {2.0, 2.0, std::numeric_limits<double>::infinity(), 2.0};
    ASSERT_TRUE(offset_edges(rect, inf_d).empty());

    ASSERT_TRUE(offset(rect, 2.0, 0.0).empty());      // non-positive miter limit
    ASSERT_TRUE(offset(rect, 2.0, -1.0).empty());
    return true;
}

TEST_CASE(Correctness_ExplodedIdsAlwaysZero) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "IDB";
    CadEntity line;
    line.become(EntityType::Line);
    line.id = 42;                                 // audit T11: leaked through explode
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0, 0.0};
    blk.entities.push_back(line);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t id = db.add_insert("IDB", {0.0, 0.0});
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].id, 0UL);                  // contract now ENFORCED
    return true;
}

TEST_CASE(Correctness_ExplodeRejectsNonInsertEntity) {
    CadDatabase db;
    const uint64_t lid = db.add_line({0.0, 0.0}, {1.0, 1.0});
    const auto parts = db.explode_insert(*db.get_entity(lid));
    ASSERT_TRUE(parts.empty());                   // audit T12: silent no-op before
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityType);
    return true;
}

TEST_CASE(Correctness_EllipseMajorAxisLengthFloor) {
    // F23-2: the ellipse major axis is a LENGTH. The validation used to
    // compare it against MIN_LEN_SQ (a squared length), so a 0.5 um axis
    // passed validation while Entity::bounds() (Entity.cpp) treated the very
    // same axis as zero (policy::is_zero on the length, GEOMETRIC_EPS floor).
    // Validation and bounds must agree on the 1 um floor.
    CadDatabase db;

    // 0.5 um major axis: below the 1 um floor -> DegenerateEllipse.
    const uint64_t tiny = db.add_ellipse({0.0, 0.0}, {0.5e-6, 0.0}, 0.5);
    ASSERT_EQ(tiny, 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateEllipse);

    // 2 um major axis: above the floor -> accepted.
    const uint64_t ok = db.add_ellipse({0.0, 0.0}, {2.0e-6, 0.0}, 0.5);
    ASSERT_TRUE(ok != 0UL);

    // Exactly 1 um: the length equals GEOMETRIC_EPS, and policy::is_zero is
    // "abs(a) <= eps", so the axis is treated as zero -> DegenerateEllipse.
    // This matches Entity::bounds(), which collapses the same axis to a
    // point at the center.
    const uint64_t exact = db.add_ellipse({0.0, 0.0}, {1.0e-6, 0.0}, 0.5);
    ASSERT_EQ(exact, 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateEllipse);

    // The bounds of the rejected 1 um axis collapse to the center point,
    // i.e. Entity::bounds() agrees that the axis is zero-length.
    CadEntity at_floor;
    at_floor.become(EntityType::Ellipse);
    at_floor.center_pt() = {3.0, 4.0};
    at_floor.major_axis() = {1.0e-6, 0.0};
    at_floor.axis_ratio() = 0.5;
    const Bounds2D b = at_floor.bounds();
    ASSERT_NEAR(b.min_pt.x, 3.0, 1e-12);
    ASSERT_NEAR(b.min_pt.y, 4.0, 1e-12);
    ASSERT_NEAR(b.max_pt.x, 3.0, 1e-12);
    ASSERT_NEAR(b.max_pt.y, 4.0, 1e-12);
    return true;
}

TEST_CASE(Correctness_NestedByBlockChainInheritance) {
    // Audit T13: BYBLOCK/Layer-0 chains must resolve OUTWARD (AutoCAD
    // semantics) - the nested insert adopts the outer insert's properties.
    CadDatabase db;
    db.add_layer(CadLayer{"A-SYM"});
    CadBlock in;
    in.name = "INNER";
    CadEntity line;
    line.become(EntityType::Line);
    line.layer = "0";
    line.color_rgb = COLOR_BYBLOCK;
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0, 0.0};
    in.entities.push_back(line);
    ASSERT_TRUE(db.add_block(std::move(in)));

    CadBlock out;
    out.name = "OUTER";
    CadEntity ref;
    ref.become(EntityType::Insert);
    ref.block_name() = "INNER";
    ref.insert_pt() = {0.0, 0.0};
    ref.scale() = {1.0, 1.0};
    ref.layer = "0";                              // chained: adopts the outer layer
    ref.color_rgb = COLOR_BYBLOCK;                // chained: adopts the outer color
    out.entities.push_back(ref);
    ASSERT_TRUE(db.add_block(std::move(out)));

    const uint64_t id = db.add_insert("OUTER", {5.0, 5.0}, {1.0, 1.0}, 0.0,
                                      "A-SYM", 0xFF0000);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].layer, "A-SYM");           // used to stay "0"
    ASSERT_EQ(parts[0].color_rgb, 0xFF0000u);     // used to stay 0xFFFFFFFE
    return true;
}
