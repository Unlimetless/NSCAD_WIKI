// allocation-free polygon validation, a reported hatch
// scale error, a non-noexcept move_entity and a clean ordinate dimension.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();

HatchKernel make_hatch(double scale) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = scale;
    hk.angle_rad = 0.0;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);
    return hk;
}
} // namespace

// A valid square with a duplicated vertex and a closing duplicate is still a
// valid polygon: duplicates are not new vertices.
TEST_CASE(PolygonDuplicateVertices_Valid) {
    const Polygon2D sq{{0.0, 0.0}, {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0},
                        {0.0, 10.0}, {0.0, 0.0}};
    ASSERT_TRUE(sq.validate() == KernelError::None);
    ASSERT_NEAR(sq.area(), 100.0, 1e-9);
    ASSERT_TRUE(sq.contains_point(Point2D{5.0, 5.0}));
    return true;
}

// A triangle with a repeated vertex has only two distinct points.
TEST_CASE(PolygonTwoDistinctPoints_Degenerate) {
    const Polygon2D bad{{0.0, 0.0}, {10.0, 0.0}, {10.0, 0.0}};
    ASSERT_TRUE(bad.validate() == KernelError::DegeneratePolygon);
    return true;
}

// Three collinear points have zero area.
TEST_CASE(PolygonCollinear_Degenerate) {
    const Polygon2D bad{{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}};
    ASSERT_TRUE(bad.validate() == KernelError::DegeneratePolygon);
    return true;
}

// An invalid hatch scale is reported, never silently replaced by 1.0.
TEST_CASE(HatchInvalidScale_InvalidHatchScale) {
    const double bad_scales[] = {0.0, -1.0, NaN, Inf};
    for (const double s : bad_scales) {
        const auto res = compute_hatch_fill(make_hatch(s));
        ASSERT_TRUE(res.segments.empty());
        ASSERT_TRUE(res.error == KernelError::InvalidHatchScale);
    }
    return true;
}

// A valid scale still produces the fill.
TEST_CASE(HatchValidScale_Works) {
    const auto res = compute_hatch_fill(make_hatch(0.5));
    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_TRUE(!res.segments.empty());
    return true;
}

// move_entity is not noexcept any more, but its behaviour is unchanged.
TEST_CASE(MoveEntity_FiniteDelta_Ok) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.move_entity(id, Point2D{5.0, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::None);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 5.0, 1e-9);
    return true;
}

TEST_CASE(MoveEntity_NaNDelta_InvalidCoordinates) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_FALSE(db.move_entity(id, Point2D{NaN, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);
    return true;
}

// The new error code has its own text.
TEST_CASE(InvalidHatchScaleToString) {
    const std::string text = to_string(KernelError::InvalidHatchScale);
    ASSERT_TRUE(text != "Unknown");
    ASSERT_TRUE(text.find("InvalidHatchScale") != std::string::npos);
    return true;
}
