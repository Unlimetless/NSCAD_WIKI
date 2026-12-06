// NSCAD 2D CAD Kernel - add_mtext / add_leader do not repair
//
// Only exactly +0.0 selects the default (MText height 0.60, width
// 0 = no wrap, Leader arrow 0.20, text height 0.60). -0.0, NaN, Inf and
// negative values are refused, never repaired.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr KernelError kHeight = KernelError::InvalidTextHeight;
constexpr KernelError kCoord = KernelError::InvalidCoordinates;
const std::vector<Point2D> kNote = {{0.0, 0.0}, {5.0, 5.0}};

// Inside a transaction the call fails with the error and leaves the
// drawing (one note on OUTLN) and the journal unchanged.
template <typename Add>
bool refused(Add add, KernelError expected) {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN"});
    ASSERT_TRUE(db.add_mtext({0.0, 0.0}, "NOT", 1.0, 10.0, 0.0, TextHAlign::Left, TextVAlign::Top, "OUTLN") != 0);
    const std::string before = serialize_database(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(add(db), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_EQ(serialize_database(db), before);
    ASSERT_TRUE(db.rollback_transaction());
    return true;
}

bool mtext_refused(double h, double w, KernelError expected) {
    return refused([&](CadDatabase& db) {
        return db.add_mtext({0.0, 0.0}, "NOT", h, w, 0.0, TextHAlign::Left, TextVAlign::Top, "OUTLN");
    }, expected);
}

bool leader_refused(double arrow, double h, KernelError expected) {
    return refused([&](CadDatabase& db) { return db.add_leader(kNote, "OK", arrow, h, "OUTLN"); }, expected) &&
           refused([&](CadDatabase& db) { return db.add_leader(kNote, {{0.0, 5.0}}, "OK", arrow, h); }, expected);
}

} // namespace

TEST_CASE(MTextBadValuesRefused) {
    ASSERT_TRUE(mtext_refused(kNaN, 10.0, kHeight));  // A1
    ASSERT_TRUE(mtext_refused(1.0, -1.0, kCoord));    // A2
    ASSERT_TRUE(mtext_refused(-2.0, kNaN, kCoord));   // A3
    ASSERT_TRUE(mtext_refused(-2.0, 10.0, kHeight));
    ASSERT_TRUE(mtext_refused(kInf, 0.0, kHeight));
    ASSERT_TRUE(mtext_refused(1.0, kInf, kCoord));
    ASSERT_TRUE(mtext_refused(-0.0, 10.0, kHeight));
    ASSERT_TRUE(mtext_refused(1.0, -0.0, kCoord));
    return true;
}

TEST_CASE(LeaderBadValuesRefused) {
    ASSERT_TRUE(leader_refused(kNaN, kInf, kCoord));  // A5
    ASSERT_TRUE(leader_refused(-1.0, -3.0, kCoord));  // A6
    ASSERT_TRUE(leader_refused(0.2, -3.0, kHeight));
    ASSERT_TRUE(leader_refused(0.2, kNaN, kHeight));
    ASSERT_TRUE(leader_refused(-0.0, 0.6, kCoord));
    ASSERT_TRUE(leader_refused(0.2, -0.0, kHeight));
    CadEntity le;
    le.become(EntityType::Leader);
    le.points() = kNote;
    le.arrow_size() = 0.2;
    le.text_height() = -1.0;
    ASSERT_TRUE(refused([&](CadDatabase& db) { return db.add_entity(le); }, kHeight));
    return true;
}

TEST_CASE(PositiveZeroSelectsDefaults) {
    CadDatabase db;
    const CadEntity* mt = db.get_entity(db.add_mtext({0.0, 0.0}, "HI", 0.0, 0.0));  // A4
    ASSERT_TRUE(mt != nullptr);
    ASSERT_NEAR(mt->text_height(), 0.60, 1e-12);
    ASSERT_NEAR(mt->mtext_width(), 0.0, 1e-12);
    const uint64_t plain = db.add_leader(kNote, "OK", 0.0, 0.0);
    for (const uint64_t id : {plain, db.add_leader(kNote, {{0.0, 5.0}}, "OK", 0.0, 0.0)}) {
        const CadEntity* le = db.get_entity(id);
        ASSERT_TRUE(le != nullptr);
        ASSERT_NEAR(le->arrow_size(), 0.20, 1e-12);
        ASSERT_NEAR(le->text_height(), 0.60, 1e-12);
    }
    return true;
}
