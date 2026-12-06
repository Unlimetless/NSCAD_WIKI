// NSCAD 2D CAD Kernel - whether a fillet or chamfer reaches along its
// lines. A line reaches a tangent or chamfer point that lies at
// most 1e-6 (the same-point distance) past its far end; that point is the
// line end, so the line would collapse and the edit is DegenerateLine.
// Before, a point more than 1e-8 past the end was refused as out of reach.
// A point 2e-6 past the end is out of reach (OutOfReach).
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>

using namespace nscad::kernel;

TEST_CASE(Fillet_ReachShortByLessThanDistIsLineEnd) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t b = db.add_line({0.0, 0.0}, {0.0, 3.0});
    const std::string before = db.serialize();
    ASSERT_EQ(db.fillet_lines(a, b, 1.0 + 3e-7), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    ASSERT_EQ(db.fillet_lines(a, b, 1.0 + 2e-6), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::OutOfReach);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_TRUE(db.fillet_lines(a, b, 0.5) != 0);
    return true;
}

TEST_CASE(Chamfer_ReachShortByLessThanDistIsLineEnd) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t b = db.add_line({0.0, 0.0}, {0.0, 3.0});
    const std::string before = db.serialize();
    ASSERT_EQ(db.chamfer_lines(a, b, 1.0 + 3e-7, 0.5), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    ASSERT_EQ(db.chamfer_lines(a, b, 1.0 + 2e-6, 0.5), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::OutOfReach);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_TRUE(db.chamfer_lines(a, b, 0.5, 0.5) != 0);
    return true;
}

// Two parallel lines have no corner: NoIntersection, for fillet
// and chamfer alike (one corner rule, corner_frame in src/edit/Edit.cpp).
TEST_CASE(Fillet_ParallelLinesAreNoIntersection) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 0.2}, {10.0, 0.2});
    const std::string before = db.serialize();
    ASSERT_EQ(db.fillet_lines(a, b, 0.1), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.chamfer_lines(a, b, 0.1, 0.1), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// Lines crossing at the midpoint of one of them leave that line
// no side to keep: NoIntersection. Moving the crossing off the midpoint
// gives a corner again.
TEST_CASE(Fillet_CornerAtMidpointIsNoIntersection) {
    CadDatabase db;
    const uint64_t a = db.add_line({-5.0, 3.0}, {5.0, 3.0});
    const uint64_t b = db.add_line({0.0, -2.0}, {0.0, 9.0});
    const std::string before = db.serialize();
    ASSERT_EQ(db.fillet_lines(a, b, 1.0), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.chamfer_lines(a, b, 1.0, 1.0), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    const uint64_t c = db.add_line({-4.0, 3.0}, {6.0, 3.0});
    ASSERT_TRUE(db.fillet_lines(c, b, 1.0) != 0);
    return true;
}

TEST_CASE(OutOfReach_Code) {
    ASSERT_EQ(static_cast<int>(KernelError::OutOfReach), 52);
    ASSERT_TRUE(std::string(to_string(KernelError::OutOfReach)) != "Unknown");
    return true;
}
