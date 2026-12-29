// NSCAD 2D CAD Kernel - register_entity prepare-then-commit: ids
//
// register_entity() is the single insert path of every add_*.
// It now computes the id in a local and moves next_id_ only after every
// allocation the insert needs has succeeded. These tests pin the id rules
// that must hold with or without that change: a refused add of any kind
// uses no id, an explicit id moves next_id forward only, and the storage
// growth stays geometric (amortized O(1) inserts).
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <set>
#include <vector>

using namespace nscad::kernel;

namespace {

CadEntity line_entity(double y) {
    CadEntity e;
    e.become(EntityType::Line);
    e.start_pt() = {0.0, y};
    e.end_pt() = {1.0, y};
    return e;
}

// True when the add returned 0 and reported `expected`.
bool refused(const CadDatabase& db, uint64_t id, KernelError expected) {
    return id == 0 && db.last_error() == expected;
}

// Runs one refused add of every kind and checks each error code. Needs an
// existing entity and a locked layer named LOCKED.
bool refusals_use_no_id(CadDatabase& db) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CadEntity dup = line_entity(5.0);
    dup.id = db.entities().front().id;   // already used
    CadEntity too_big = line_entity(6.0);
    too_big.id = policy::MAX_ENTITY_ID + 1;
    return refused(db, db.add_line({nan, 0.0}, {1.0, 1.0}), KernelError::InvalidCoordinates) &&
           refused(db, db.add_line({0.0, 0.0}, {2.0 * policy::MAX_COORDINATE, 0.0}),
                   KernelError::CoordinateOutOfRange) &&
           refused(db, db.add_line({1.0, 1.0}, {1.0, 1.0}), KernelError::DegenerateLine) &&
           refused(db, db.add_line({0.0, 0.0}, {1.0, 1.0}, "NO_SUCH_LAYER"), KernelError::UnknownLayer) &&
           refused(db, db.add_line({0.0, 0.0}, {1.0, 1.0}, "LOCKED"), KernelError::LayerLocked) &&
           refused(db, db.add_circle({0.0, 0.0}, -1.0), KernelError::InvalidRadius) &&
           refused(db, db.add_arc({0.0, 0.0}, 1.0, 0.5, 0.5), KernelError::DegenerateArc) &&
           refused(db, db.add_polyline(std::vector<Point2D>{{0.0, 0.0}}), KernelError::DegeneratePolyline) &&
           refused(db, db.add_text({0.0, 0.0}, "T", 0.0), KernelError::InvalidTextHeight) &&
           refused(db, db.add_insert("NO_SUCH_BLOCK"), KernelError::UnknownBlock) &&
           refused(db, db.add_entity(dup), KernelError::DuplicateEntityId) &&
           refused(db, db.add_entity(too_big), KernelError::InvalidEntityId);
}

} // namespace

TEST_CASE(IdsContiguousAcrossRefusals) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"LOCKED"}));
    ASSERT_TRUE(db.set_layer_locked("LOCKED", true));
    const uint64_t first = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_EQ(first, uint64_t{1});
    const std::size_t size = db.size();
    ASSERT_TRUE(refusals_use_no_id(db));
    ASSERT_EQ(db.size(), size);
    // The entity limit refusal as well.
    db.set_entity_limit(db.size());
    ASSERT_EQ(db.add_line({0.0, 2.0}, {1.0, 2.0}), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    db.set_entity_limit(policy::MAX_ENTITIES);
    // No refusal used an id: the next add gets the next id.
    ASSERT_EQ(db.add_line({0.0, 3.0}, {1.0, 3.0}), first + 1);
    ASSERT_EQ(db.add_circle({0.0, 0.0}, 1.0), first + 2);
    return true;
}

TEST_CASE(RefusalsInTransactionLeaveNoDeltaAndNoId) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"LOCKED"}));
    ASSERT_TRUE(db.set_layer_locked("LOCKED", true));
    ASSERT_EQ(db.add_line({0.0, 0.0}, {1.0, 0.0}), uint64_t{1});
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(refusals_use_no_id(db));
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_EQ(db.add_line({0.0, 1.0}, {1.0, 1.0}), uint64_t{2});
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{1});
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.size(), std::size_t{1});
    // By design an id used by a rolled-back insert stays used.
    ASSERT_EQ(db.add_line({0.0, 2.0}, {1.0, 2.0}), uint64_t{3});
    return true;
}

TEST_CASE(ExplicitIdMovesNextIdForwardOnly) {
    CadDatabase db;
    ASSERT_EQ(db.add_line({0.0, 0.0}, {1.0, 0.0}), uint64_t{1});
    CadEntity high = line_entity(1.0);
    high.id = 100;
    ASSERT_EQ(db.add_entity(high), uint64_t{100});
    ASSERT_EQ(db.add_line({0.0, 2.0}, {1.0, 2.0}), uint64_t{101});
    CadEntity low = line_entity(3.0);
    low.id = 50;
    ASSERT_EQ(db.add_entity(low), uint64_t{50});
    ASSERT_EQ(db.add_line({0.0, 4.0}, {1.0, 4.0}), uint64_t{102});
    ASSERT_TRUE(db.get_entity(50) != nullptr);
    ASSERT_EQ(db.get_entity(50)->id, uint64_t{50});
    return true;
}

TEST_CASE(InsertGrowthStaysGeometric) {
    // register_entity() reserves space for one more entity itself; growing
    // by one element per insert would make a run of inserts quadratic.
    CadDatabase db;
    std::set<std::size_t> capacities;
    for (int i = 0; i < 4000; ++i) {
        ASSERT_TRUE(db.add_line({0.0, static_cast<double>(i)}, {1.0, static_cast<double>(i)}) != 0);
        capacities.insert(db.entities().capacity());
    }
    ASSERT_TRUE(capacities.size() <= std::size_t{16});
    ASSERT_TRUE(db.begin_transaction());
    for (int i = 0; i < 1000; ++i) {
        ASSERT_TRUE(db.add_circle({0.0, static_cast<double>(i)}, 1.0) != 0);
        capacities.insert(db.entities().capacity());
    }
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{1000});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(capacities.size() <= std::size_t{18});
    return true;
}
