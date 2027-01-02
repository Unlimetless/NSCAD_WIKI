// NSCAD 2D CAD Kernel - Public Header API Smoke Tests (G9)
// Exercises the main public headers functionally (standalone self-contained
// compilation of every header in KERNEL_HEADERS is enforced by CMake's
// kernel_header_checks target).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include "nscad/policy.hpp"
#include "nscad/math.hpp"
#include "nscad/error.hpp"
#include "nscad/geometry.hpp"
#include "nscad/transform2d.hpp"
#include "nscad/spatial_index.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/region.hpp"
#include "nscad/triangulate.hpp"
#include "nscad/simplify.hpp"
#include "nscad/attribute.hpp"
#include "nscad/entities.hpp"
#include "nscad/styles.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/leader.hpp"
#include "nscad/mtext.hpp"
#include "nscad/selection.hpp"
#include "nscad/transaction.hpp"
#include "nscad/undo_stack.hpp"
#include "nscad/constraint.hpp"
#include "nscad/persistence.hpp"
#include "nscad/database.hpp"
#include <bit>
#include <cstdint>

using namespace nscad::kernel;

// 1. Umbrella header - back-compat for existing #include <kernel.h> code.
TEST_CASE(Header_KernelH_Alone) {
    Point2D p{1.0, 2.0};
    ASSERT_TRUE(p.nearly_equals(Point2D{1.0, 2.0}));
    CadEntity e;
    e.become(EntityType::Line);
    ASSERT_TRUE(e.type() == EntityType::Line);
    CadDatabase db;
    ASSERT_EQ(db.size(), std::size_t{0});
    return true;
}

// 2a. error.hpp - KernelError + to_string.
TEST_CASE(Header_ErrorHpp_Alone) {
    ASSERT_EQ(static_cast<std::uint8_t>(KernelError::None), 0);
    ASSERT_EQ(static_cast<std::uint8_t>(KernelError::InsertShear), 54);
    ASSERT_EQ(static_cast<std::uint8_t>(KernelError::WorkBudgetExceeded), 55);
    ASSERT_TRUE(std::string{to_string(KernelError::None)} == "None");
    return true;
}

// 2. geometry.hpp - point/box/analytic/polygon + kernel constants.
TEST_CASE(Header_GeometryHpp_Alone) {
    // The version macros come from the generated header;
    // check their internal consistency instead of pinning a literal that
    // would break on every version bump (the bump becomes the deliberate
    // change, caught by this test's shape rather than its constant).
    ASSERT_TRUE(std::string{NSCAD_KERNEL_VERSION} ==
                std::to_string(NSCAD_KERNEL_VERSION_MAJOR) + "." +
                std::to_string(NSCAD_KERNEL_VERSION_MINOR) + "." +
                std::to_string(NSCAD_KERNEL_VERSION_PATCH));
    ASSERT_NEAR(PI, std::acos(-1.0), 1e-15);
    ASSERT_NEAR(TWO_PI, 2.0 * PI, 1e-15);
    ASSERT_EQ(policy::MAX_EXPLODE_DEPTH, std::size_t{64});
    ASSERT_EQ(policy::MAX_RESOLVE_DEPTH, std::size_t{64});
    ASSERT_EQ(policy::DEFAULT_RESOLVE_BUDGET, std::size_t{1'000'000});
    return true;
}

// 3. entities.hpp - EntityType, CadLayer, CadEntity, CadBlock.
TEST_CASE(Header_EntitiesHpp_Alone) {
    ASSERT_EQ(COLOR_BYLAYER, 0xFFFFFFFFu);
    ASSERT_EQ(COLOR_BYBLOCK, 0xFFFFFFFEu);
    CadLayer layer;
    layer.name = "0";
    layer.color_rgb = 0xFFFFFF;
    ASSERT_EQ(layer.color_rgb, 0xFFFFFFu);
    return true;
}

// 4. dimensions.hpp - DimStyle, DimensionGeometry, Dimension.
TEST_CASE(Header_DimensionsHpp_Alone) {
    ASSERT_EQ(MAX_DIM_PRECISION, std::uint8_t{6});
    ASSERT_TRUE(INV_SQRT_2 > 0.7);
    ASSERT_TRUE(DIM_CHAIN_MERGE_DIST > 0.0);
    DimStyle style;
    style.precision = 2;
    style.unit_suffix = " m";
    ASSERT_EQ(Dimension::format_length(2.0, 2, " m"), "2.00 m");
    return true;
}

// 5. database.hpp - CadDatabase full declaration.
TEST_CASE(Header_DatabaseHpp_Alone) {
    CadDatabase db;
    ASSERT_TRUE(db.empty());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_TRUE(db.get_layer("0") != nullptr);
    return true;
}

// 6. precision.hpp, checked_cast.hpp, limits.hpp, and policy.hpp umbrella
TEST_CASE(Header_PrecisionHpp_Alone) {
    ASSERT_NEAR(policy::GEOMETRIC_EPS, 1e-6, 1e-12);
    ASSERT_TRUE(policy::MAX_COORDINATE > 1e6);
    ASSERT_TRUE(policy::is_zero(0.0));
    ASSERT_TRUE(policy::nearly_equal(1.0, 1.0));
    return true;
}

TEST_CASE(Header_CheckedCastHpp_Alone) {
    std::size_t out = 0;
    ASSERT_TRUE(policy::MAX_SIZE_FROM_DOUBLE <= policy::MAX_SAFE_INTEGRAL);
    ASSERT_TRUE(policy::checked_floor_to_size(3.5, out));
    ASSERT_EQ(out, std::size_t{3});
    return true;
}

TEST_CASE(Header_LimitsHpp_Alone) {
    ASSERT_TRUE(policy::MAX_JSON_DEPTH > 0);
    ASSERT_TRUE(policy::MAX_UNDO_BYTES > 0);
    return true;
}

TEST_CASE(Header_PolicyHpp_Alone) {
    ASSERT_TRUE(policy::GEOMETRIC_EPS > 0.0);
    ASSERT_TRUE(policy::MAX_COORDINATE > 1e6);
    ASSERT_TRUE(policy::MAX_SAFE_INTEGRAL > 0.0);
    ASSERT_TRUE(policy::MAX_JSON_DEPTH > 0);
    return true;
}

// 7. transform2d.hpp - 2D affine transformation
TEST_CASE(Header_Transform2DHpp_Alone) {
    Transform2D t = Transform2D::translation(10.0, 20.0);
    Point2D p = t.transform({1.0, 2.0});
    ASSERT_NEAR(p.x, 11.0, 1e-6);
    ASSERT_NEAR(p.y, 22.0, 1e-6);
    return true;
}

// 8. spatial_index.hpp - R-Tree spatial indexing
TEST_CASE(Header_SpatialIndexHpp_Alone) {
    ASSERT_TRUE(SpatialIndex::AREA_EPS > 0.0);
    SpatialIndex idx;
    idx.insert(1, Bounds2D({0.0, 0.0}, {10.0, 10.0}));
    auto hits = idx.query_window(Bounds2D({-1.0, -1.0}, {11.0, 11.0}));
    ASSERT_EQ(hits.size(), std::size_t{1});
    ASSERT_EQ(hits[0], 1ULL);
    return true;
}

// 9. snap_engine.hpp - Object snap queries
TEST_CASE(Header_SnapEngineHpp_Alone) {
    SnapEngine snap;
    snap.set_active_modes(SNAP_ENDPOINT);
    ASSERT_TRUE((snap.active_modes() & SNAP_ENDPOINT) != 0);
    return true;
}

// 10. polygon_boolean.hpp - Boolean operations
TEST_CASE(Header_PolygonBooleanHpp_Alone) {
    Polygon2D p1({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    Polygon2D p2({{5.0, 0.0}, {15.0, 0.0}, {15.0, 10.0}, {5.0, 10.0}});
    auto res = polygon_boolean(p1.vertices, p2.vertices, PolygonBoolOp::Union);
    ASSERT_TRUE(res.shapes.size() >= 1);
    Region ra;
    ra.outer = p1;
    Region rb;
    rb.outer = p2;
    const RegionBoolResult rr = region_boolean(ra, rb, PolygonBoolOp::Union);
    ASSERT_TRUE(rr.shapes.size() >= 1);
    ASSERT_EQ(rr.error, KernelError::None);
    return true;
}

// 11. region.hpp - Formal Region with holes
TEST_CASE(Header_RegionHpp_Alone) {
    BulgeRing ring;
    ring.vertices = {{0.0, 0.0}, {1.0, 0.0}};
    ring.bulges = {1.0, 1.0};
    CurveRegion curves;
    curves.outer = ring;
    ASSERT_EQ(curves.outer.vertices.size(), 2u);
    Region r;
    r.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    ASSERT_TRUE(r.hole_count() == 0);
    ASSERT_TRUE(is_point_inside(r, {5.0, 5.0}));
    return true;
}

// 12. triangulate.hpp - Point-set Delaunay
TEST_CASE(Header_TriangulateHpp_Alone) {
    const Point2D pts[] = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}};
    const Triangulation tri = delaunay(pts);
    ASSERT_EQ(tri.error, KernelError::None);
    ASSERT_EQ(tri.triangles.size(), 1u);
    return true;
}

// 13. simplify.hpp - Douglas-Peucker simplification
TEST_CASE(Header_SimplifyHpp_Alone) {
    std::vector<Point2D> pts = {{0.0, 0.0}, {5.0, 0.0001}, {10.0, 0.0}};
    auto simp = simplify_dp(pts, 0.1);
    ASSERT_EQ(simp.points.size(), std::size_t{2});
    return true;
}

// 13. attribute.hpp - Block attributes
TEST_CASE(Header_AttributeHpp_Alone) {
    AttributeDef def{"PART_NO", "Part number", "A-01", 0};
    ASSERT_EQ(def.tag, std::string("PART_NO"));
    AttributeValue val;
    val.tag_def_id = 1;
    val.value = "101";
    ASSERT_EQ(val.value, std::string("101"));
    return true;
}

// 14. styles.hpp - Symbol tables
TEST_CASE(Header_StylesHpp_Alone) {
    CadLinetype lt;
    lt.name = "DASHED";
    lt.pattern = {5.0, -2.0};
    ASSERT_EQ(lt.pattern.size(), std::size_t{2});
    return true;
}

// 15. grip.hpp - Entity grip points
TEST_CASE(Header_GripHpp_Alone) {
    GripPoint gp{Point2D{5.0, 5.0}, GripRole::Center, 0, 0};
    ASSERT_TRUE(gp.position.nearly_equals(Point2D{5.0, 5.0}));
    ASSERT_TRUE(gp.role == GripRole::Center);
    return true;
}

TEST_CASE(Header_LeaderHpp_Alone) {
    ASSERT_NEAR(Leader::DEFAULT_ARROW_SIZE, 0.20, 1e-12);
    ASSERT_NEAR(Leader::DEFAULT_TEXT_HEIGHT, 0.60, 1e-12);
    return true;
}

TEST_CASE(Header_MTextHpp_Alone) {
    ASSERT_NEAR(MText::DEFAULT_TEXT_HEIGHT, 0.60, 1e-12);
    ASSERT_NEAR(MText::TEXT_WIDTH_FACTOR, 0.6, 1e-12);
    const auto lines = MText::wrap("ONE\nTWO", 0.0, 1.0);
    ASSERT_EQ(lines.size(), std::size_t{2});
    return true;
}

// 16. hatch.hpp - Hatch kernel
TEST_CASE(Header_HatchHpp_Alone) {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;
    ASSERT_TRUE(hk.is_solid());
    return true;
}

// 17. selection.hpp - SelectionSet
TEST_CASE(Header_SelectionHpp_Alone) {
    SelectionSet sel;
    sel.add(42);
    ASSERT_TRUE(sel.contains(42));
    ASSERT_EQ(sel.size(), std::size_t{1});
    return true;
}

// 18. transaction.hpp - Transaction & InverseDelta
TEST_CASE(Header_TransactionHpp_Alone) {
    InverseDelta d;
    d.op = DeltaOp::Remove;
    d.entity_id = 100;
    ASSERT_TRUE(d.op == DeltaOp::Remove);
    ASSERT_EQ(d.entity_id, 100ULL);
    return true;
}

// 19. undo_stack.hpp - Multi-step Undo
TEST_CASE(Header_UndoStackHpp_Alone) {
    UndoStack stack;
    ASSERT_EQ(stack.depth(), std::size_t{0});
    ASSERT_FALSE(stack.can_undo());
    return true;
}

// 20. constraint.hpp - Geometric constraints
TEST_CASE(Header_ConstraintHpp_Alone) {
    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    c.entity_a = 1;
    ASSERT_TRUE(c.kind == ConstraintKind::Horizontal);
    return true;
}

// 21. persistence.hpp - Persistence schemas
TEST_CASE(Header_PersistenceHpp_Alone) {
    ASSERT_TRUE(std::string{NSCAD_FORMAT_VERSION} == "0.11.0");
    ASSERT_TRUE(std::string{NSCAD_FORMAT_VERSION_PREVIOUS} == "0.10.0");
    return true;
}

// 22. math.hpp - Deterministic trigonometric functions
TEST_CASE(Header_MathHpp_Alone) {
    ASSERT_EQ(std::bit_cast<std::uint64_t>(math::sin(0.0)), UINT64_C(0x0000000000000000));
    ASSERT_EQ(std::bit_cast<std::uint64_t>(math::cos(0.0)), UINT64_C(0x3ff0000000000000));
    return true;
}
