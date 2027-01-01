// NSCAD 2D CAD Kernel - Associative Hatch Cycle Tests
// An associative hatch tracks its boundary entities by id. Nothing stopped a
// hatch from listing itself (or another hatch) as a boundary, and
// CadEntity::bounds() resolved those ids by recursing into
// bent->bounds(db). A self reference or a cycle A -> B -> A therefore
// recursed until the stack overflowed. Hatches are now skipped when they
// are used as a boundary, so bounds() always terminates.
// The self reference and the cycle tests are removed: they made
// a hatch name a free id, which add_hatch_associative now refuses
// (tests/refint/hatch.cpp).
// A boundary is now a closed polyline, so the line boundary test
// is replaced by a closed polyline one; a line is refused.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

// A hatch kernel without baked loops: only the tracked boundary ids are
// used, so the bounds path under test is the id resolution.
HatchKernel make_associative_kernel() {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.scale = 1.0;
    hk.boundary_loops.clear();
    return hk;
}

// True when the box matches the expected axis aligned rectangle.
bool box_is(const Bounds2D& box, double min_x, double min_y, double max_x, double max_y) {
    if (box.is_empty()) return false;
    if (std::abs(box.min_pt.x - min_x) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.min_pt.y - min_y) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.max_pt.x - max_x) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.max_pt.y - max_y) > policy::GEOMETRIC_EPS) return false;
    return true;
}

} // namespace

// 3. The hatch bounds are the box of its closed polyline boundary.
TEST_CASE(HatchBounds_PolylineBoundary_Counts) {
    CadDatabase db;
    const uint64_t line_id = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}}, true, "0");
    ASSERT_EQ(line_id, uint64_t{1});

    const uint64_t hatch_id = db.add_hatch_associative(make_associative_kernel(), {line_id}, "0");
    ASSERT_EQ(hatch_id, uint64_t{2});

    const CadEntity* hatch = db.get_entity(hatch_id);
    ASSERT_TRUE(hatch != nullptr);
    ASSERT_EQ(hatch->hatch().boundary_ids.size(), std::size_t{1});
    ASSERT_EQ(hatch->hatch().boundary_ids[0], line_id);

    const Bounds2D db_box = db.bounds();
    ASSERT_TRUE(!db_box.is_empty());
    ASSERT_TRUE(box_is(db_box, 0.0, 0.0, 10.0, 5.0));

    const Bounds2D hatch_box = db.entity_bounds(*hatch);
    ASSERT_TRUE(!hatch_box.is_empty());
    ASSERT_TRUE(box_is(hatch_box, 0.0, 0.0, 10.0, 5.0));
    return true;
}
