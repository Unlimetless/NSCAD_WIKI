// the edit API must not corrupt the database and must
// report correct error codes.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdint>
#include <limits>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
} // namespace

TEST_CASE(MoveEntityOutOfRange) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    const double past = std::nextafter(1e8, std::numeric_limits<double>::infinity());
    ASSERT_FALSE(db.move_entity(id, Point2D{past, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(ent->start_pt().y, 0.0, 1e-9);
    return true;
}

TEST_CASE(MoveEntityNaN) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_FALSE(db.move_entity(id, Point2D{NaN, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(MoveEntityUnknown) {
    CadDatabase db;
    ASSERT_FALSE(db.move_entity(9999, Point2D{1.0, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::UnknownEntity);
    return true;
}

TEST_CASE(MoveEntityOk) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.move_entity(id, Point2D{5.0, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::None);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 5.0, 1e-9);
    ASSERT_NEAR(ent->start_pt().y, 0.0, 1e-9);
    return true;
}

TEST_CASE(OffsetLineOutOfRange) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.offset_entity(id, std::nextafter(1e8, std::numeric_limits<double>::infinity())).empty());
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);
    return true;
}

TEST_CASE(OffsetCircleOutOfRange) {
    CadDatabase db;
    const uint64_t id = db.add_circle(Point2D{0.0, 0.0}, 1.0);
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.offset_entity(id, std::nextafter(1e8, std::numeric_limits<double>::infinity())).empty());
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);
    ASSERT_TRUE(!db.offset_entity(id, 1.0).empty());
    return true;
}

TEST_CASE(AddCircleHugeRadius) {
    CadDatabase db;
    ASSERT_EQ(db.add_circle(Point2D{0.0, 0.0}, 2e8, "0"), std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);
    return true;
}

TEST_CASE(TransformSingular) {
    CadDatabase db;
    const uint64_t id = db.add_line(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    ASSERT_TRUE(id != 0);
    SelectionSet sel;
    ASSERT_TRUE(sel.add(id));
    db.set_selection(sel);
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(0.0, 0.0)), std::size_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::SingularTransform);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(ent->end_pt().x, 1.0, 1e-9);
    return true;
}

TEST_CASE(FilletCodes) {
    CadDatabase db;
    const uint64_t a = db.add_line(Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    const uint64_t b = db.add_line(Point2D{0.0, 0.0}, Point2D{0.0, 10.0});
    ASSERT_TRUE(a != 0);
    ASSERT_TRUE(b != 0);
    ASSERT_EQ(db.fillet_lines(a, a, 1.0), std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityId);
    ASSERT_EQ(db.fillet_lines(a, b, -1.0), std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidRadius);
    return true;
}

TEST_CASE(ChamferSameId) {
    CadDatabase db;
    const uint64_t a = db.add_line(Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    ASSERT_TRUE(a != 0);
    ASSERT_EQ(db.chamfer_lines(a, a, 1.0, 1.0), std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityId);
    return true;
}
