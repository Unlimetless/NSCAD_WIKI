// Tests for src/edit/EditFillet.cpp.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

TEST_CASE(Edit_FilletPerpendicularLines) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 0.0}, {0.0, 10.0});
    const uint64_t arc = db.fillet_lines(a, b, 1.0);
    ASSERT_TRUE(arc != 0);
    const CadEntity* fillet = db.get_entity(arc);
    ASSERT_TRUE(fillet != nullptr);
    ASSERT_TRUE(fillet->type() == EntityType::Arc);
    ASSERT_NEAR(fillet->radius(), 1.0, 1e-6);
    ASSERT_NEAR(fillet->center_pt().x, 1.0, 1e-6);
    ASSERT_NEAR(fillet->center_pt().y, 1.0, 1e-6);
    const double sweep = fillet->end_angle() - fillet->start_angle();
    ASSERT_NEAR(sweep, PI * 0.5, 1e-6);

    const CadEntity* la = db.get_entity(a);
    const CadEntity* lb = db.get_entity(b);
    ASSERT_TRUE(la != nullptr && lb != nullptr);
    const bool a_parked = la->start_pt().nearly_equals({1.0, 0.0}, 1e-6) ||
                          la->end_pt().nearly_equals({1.0, 0.0}, 1e-6);
    const bool b_parked = lb->start_pt().nearly_equals({0.0, 1.0}, 1e-6) ||
                          lb->end_pt().nearly_equals({0.0, 1.0}, 1e-6);
    ASSERT_TRUE(a_parked);
    ASSERT_TRUE(b_parked);
    return true;
}

TEST_CASE(Edit_ChamferJoinsTwoLines) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 0.0}, {0.0, 10.0});
    const uint64_t bridge = db.chamfer_lines(a, b, 2.0, 2.0);
    ASSERT_TRUE(bridge != 0);
    const CadEntity* line = db.get_entity(bridge);
    ASSERT_TRUE(line != nullptr);
    ASSERT_TRUE(line->type() == EntityType::Line);
    ASSERT_TRUE(line->start_pt().nearly_equals({2.0, 0.0}, 1e-6) ||
                line->start_pt().nearly_equals({0.0, 2.0}, 1e-6));
    ASSERT_NEAR(line->start_pt().distance_to(line->end_pt()), std::sqrt(8.0), 1e-6);
    return true;
}

TEST_CASE(Edit_FilletAndChamferRefuseAMissingLine) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t circle = db.add_circle({0.0, 0.0}, 4.0);
    ASSERT_TRUE(line > 0 && circle > 0);
    ASSERT_EQ(db.fillet_lines(line, 99, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ASSERT_EQ(db.chamfer_lines(line, circle, 1.0, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityType);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ASSERT_EQ(db.chamfer_lines(line, line, 1.0, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityId);
    ASSERT_EQ(db.chamfer_lines(line, circle, std::numeric_limits<double>::quiet_NaN(), 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ASSERT_EQ(db.chamfer_lines(line, 99, 1.0, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);
    return true;
}

// A circle is not a line, so it cannot take a round corner with the
// line (0, 0)-(10, 0). The circle at (4, 5) with radius 1 stays.
TEST_CASE(Edit_ACircleCannotTakeARoundCorner) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t circle = db.add_circle({4.0, 5.0}, 1.0);
    ASSERT_TRUE(line > 0 && circle > 0);
    ASSERT_EQ(db.fillet_lines(line, circle, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityType);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 4.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().y, 5.0, 0.0);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 1.0, 0.0);
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    return true;
}
