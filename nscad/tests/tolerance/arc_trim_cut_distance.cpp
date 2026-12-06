// NSCAD 2D CAD Kernel - where an arc trim cuts. A cut is inside
// the arc when it is more than 1e-6 (the same-point distance) from both
// ends measured along the arc: the angle tolerance is max(ANGLE_ABS, 1e-6
// / r). Before, the tolerance was 1e-6 of the sweep, 78 um on a quarter
// arc of radius 50 m and 1.6 nm on one of radius 1 mm.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

constexpr double kQuarter = 1.5707963267948966;

// A 100 m line from the centre (origin) at angle a.
uint64_t radial_cutter(CadDatabase& db, double a) {
    return db.add_line({0.0, 0.0}, {100.0 * std::cos(a), 100.0 * std::sin(a)});
}

} // namespace

// Radius 50 m, cutter 50 um (1e-6 rad) before the end: a cut.
TEST_CASE(TrimArc_HitNearEndOfLargeArcIsInside) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 50.0, 0.0, kQuarter);
    const double a = kQuarter - 1e-6;
    const uint64_t cut = radial_cutter(db, a);
    const double pick = kQuarter - 1e-7;
    ASSERT_TRUE(db.trim_entity(arc, {cut}, {50.0 * std::cos(pick), 50.0 * std::sin(pick)}));
    ASSERT_NEAR(db.get_entity(arc)->end_angle(), a, 1e-12);
    ASSERT_NEAR(db.get_entity(arc)->start_angle(), 0.0, 0.0);
    return true;
}

// Radius 1 mm, cutter 0.5 um (5e-4 rad) before the end: that is the end.
TEST_CASE(TrimArc_HitWithinDistOfEndOfSmallArcIsNotInside) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 0.001, 0.0, kQuarter);
    const uint64_t cut = radial_cutter(db, kQuarter - 5e-4);
    const std::string before = db.serialize();
    const double pick = kQuarter - 1e-4;
    ASSERT_FALSE(db.trim_entity(arc, {cut}, {0.001 * std::cos(pick), 0.001 * std::sin(pick)}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// A pick off the sweep stands for the nearer end, as a line pick
// past an end does. Half circle 0 to 180 deg cut at 90 deg: a pick 5 deg
// past the end removed the start half; a pick 5 deg past the start still
// removes the start half.
TEST_CASE(TrimArc_PickPastAnEndRemovesThatSide) {
    for (const bool past_end : {true, false}) {
        CadDatabase db;
        const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, 2.0 * kQuarter);
        const uint64_t cut = radial_cutter(db, kQuarter);
        const double pick = past_end ? 2.0 * kQuarter + 0.0873 : -0.0873;
        ASSERT_TRUE(db.trim_entity(arc, {cut}, {std::cos(pick), std::sin(pick)}));
        const CadEntity* e = db.get_entity(arc);
        ASSERT_NEAR(e->start_angle(), past_end ? 0.0 : kQuarter, 1e-12);
        ASSERT_NEAR(e->end_angle(), past_end ? kQuarter : 2.0 * kQuarter, 1e-12);
    }
    return true;
}
