// NSCAD 2D CAD Kernel - where trim cuts. A hit is inside the
// trimmed segment when it is more than 1e-6 (the same-point distance) from
// both ends, measured along the segment; the cutter clip and the merging
// of hits use the same length rule. The parameter tolerance 1e-6 used
// before was 1 cm on a 10 km line and 10 nm on a 1 cm line.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

uint64_t cutter_at(CadDatabase& db, double x) {
    return db.add_line({x, -1.0}, {x, 1.0});
}

} // namespace

// 10 km line, cutter 5 mm before its end: a cut.
TEST_CASE(Trim_CutterNearEndOfLongLineIsInside) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {1e4, 0.0});
    const uint64_t cut = cutter_at(db, 1e4 - 0.005);
    ASSERT_TRUE(db.trim_entity(segment, {cut}, {1e4 - 0.001, 0.0}));
    ASSERT_NEAR(db.get_entity(segment)->end_pt().x, 1e4 - 0.005, 1e-9);
    ASSERT_NEAR(db.get_entity(segment)->start_pt().x, 0.0, 0.0);
    return true;
}

// 1 cm line, cutter 0.5 um before its end: that is the end, no cut.
TEST_CASE(Trim_HitWithinDistOfEndIsNotInside) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {0.01, 0.0});
    const uint64_t cut = cutter_at(db, 0.01 - 5e-7);
    const std::string before = db.serialize();
    ASSERT_FALSE(db.trim_entity(line, {cut}, {0.01 - 1e-7, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// A 10 km cutter ending 5 mm short of the line does not reach it.
TEST_CASE(Trim_CutterEndingShortOfLineByMoreThanDistMisses) {
    CadDatabase db;
    const uint64_t line = db.add_line({1e4, -1.0}, {1e4, 1.0});
    const uint64_t cut = db.add_line({0.0, 0.0}, {1e4 - 0.005, 0.0});
    const std::string before = db.serialize();
    ASSERT_FALSE(db.trim_entity(line, {cut}, {1e4, 0.5}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    // Ending 0.5 um short, the cutter reaches it.
    const uint64_t near_cut = db.add_line({0.0, 0.0}, {1e4 - 5e-7, 0.0});
    ASSERT_TRUE(db.trim_entity(line, {near_cut}, {1e4, 0.5}));
    ASSERT_NEAR(db.get_entity(line)->end_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->start_pt().y, -1.0, 0.0);
    return true;
}

// Two cutters 50 um apart on a 10 km line are two cuts.
TEST_CASE(Trim_DistinctCuttersOnLongLineKeptApart) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {1e4, 0.0});
    const uint64_t c1 = cutter_at(db, 6000.0);
    const uint64_t c2 = cutter_at(db, 6000.00005);
    ASSERT_TRUE(db.trim_entity(segment, {c1, c2}, {6000.00004, 0.0}));
    ASSERT_NEAR(db.get_entity(segment)->start_pt().x, 6000.00005, 1e-9);
    ASSERT_NEAR(db.get_entity(segment)->end_pt().x, 1e4, 0.0);
    return true;
}

// A 10 m line, a cutter 10 m beyond its end and a parallel line: no cut.
// That is NoIntersection, not InvalidCoordinates (every input
// is finite).
TEST_CASE(Trim_NoCutterCrossingIsNoIntersection) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t cut = cutter_at(db, 20.0);
    const uint64_t par = db.add_line({0.0, 5.0}, {10.0, 5.0});
    const std::string before = db.serialize();
    ASSERT_FALSE(db.trim_entity(segment, {cut, par}, {5.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

TEST_CASE(NoIntersection_Code) {
    ASSERT_EQ(static_cast<int>(KernelError::NoIntersection), 51);
    ASSERT_TRUE(std::string(to_string(KernelError::NoIntersection)) != "Unknown");
    return true;
}
