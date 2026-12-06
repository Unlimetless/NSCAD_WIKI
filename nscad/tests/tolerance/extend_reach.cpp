// NSCAD 2D CAD Kernel - how far extend reaches. A cutter is
// ahead of the picked end when it is more than 1e-6 (the same-point
// distance) beyond it, measured along the line, not 1e-6 of the length.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>

using namespace nscad::kernel;

// 10 km line, cutter 5 mm beyond its end: extended to it.
TEST_CASE(Extend_CutterAheadOfLongLineReached) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {1e4, 0.0});
    const uint64_t cut = db.add_line({1e4 + 0.005, -1.0}, {1e4 + 0.005, 1.0});
    ASSERT_TRUE(db.extend_entity(segment, {cut}, {9999.0, 0.0}));
    ASSERT_NEAR(db.get_entity(segment)->end_pt().x, 1e4 + 0.005, 1e-9);
    return true;
}

// 1 cm line, cutter 0.5 um beyond its end: already there, nothing to do.
TEST_CASE(Extend_CutterWithinDistIsNotAhead) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {0.01, 0.0});
    const uint64_t cut = db.add_line({0.01 + 5e-7, -1.0}, {0.01 + 5e-7, 1.0});
    const std::string before = db.serialize();
    ASSERT_FALSE(db.extend_entity(line, {cut}, {0.009, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// A parallel cutter and one behind the picked end: nothing ahead.
// NoIntersection, not InvalidCoordinates.
TEST_CASE(Extend_NothingAheadIsNoIntersection) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t par = db.add_line({0.0, 5.0}, {20.0, 5.0});
    const uint64_t behind = db.add_line({-3.0, -1.0}, {-3.0, 1.0});
    const std::string before = db.serialize();
    ASSERT_FALSE(db.extend_entity(segment, {par, behind}, {9.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}
