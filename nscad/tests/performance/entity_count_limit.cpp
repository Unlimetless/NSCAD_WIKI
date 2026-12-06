// NSCAD 2D CAD Kernel - entity count limit tests
//
// the entity table had no size limit, so an array copy
// or explode could grow it until the process ran out of memory. Adds beyond
// policy::MAX_ENTITIES are now refused with KernelError::EntityLimitExceeded.
// Transaction rollback is exempt; undo and redo only return to states that
// already fitted the limit.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/policy.hpp"

#include <cstdint>
#include <string_view>

using namespace nscad::kernel;

namespace {

uint64_t line_at(CadDatabase& db, double y) {
    return db.add_line({0.0, y}, {1.0, y});
}

} // namespace

// 1) The add that would exceed the limit is refused and reported; the
//    entities already in the document are untouched.
TEST_CASE(EntityLimit_AddBeyondLimitRefused) {
    CadDatabase db;
    db.set_entity_limit(3);
    const uint64_t a = line_at(db, 0.0);
    const uint64_t b = line_at(db, 1.0);
    const uint64_t c = line_at(db, 2.0);
    ASSERT_TRUE(a != 0 && b != 0 && c != 0);
    ASSERT_EQ(line_at(db, 3.0), uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::EntityLimitExceeded);
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_TRUE(db.get_entity(c) != nullptr);
    // Removing one frees a slot again.
    ASSERT_TRUE(db.remove_entity(b));
    ASSERT_TRUE(line_at(db, 4.0) != 0);
    return true;
}

// 2) A transaction that hits the limit part way can be rolled back to the
//    exact pre-transaction state.
TEST_CASE(EntityLimit_RollbackRestoresState) {
    CadDatabase db;
    db.set_entity_limit(3);
    const uint64_t a = line_at(db, 0.0);
    ASSERT_TRUE(a != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(a));
    const uint64_t b = line_at(db, 1.0);
    const uint64_t c = line_at(db, 2.0);
    const uint64_t d = line_at(db, 3.0);
    ASSERT_TRUE(b != 0 && c != 0 && d != 0);
    ASSERT_EQ(line_at(db, 4.0), uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::EntityLimitExceeded);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_TRUE(db.get_entity(b) == nullptr);
    ASSERT_TRUE(db.get_entity(d) == nullptr);
    return true;
}

// 3) Undo and redo at the limit work: they only return to states that
//    already fitted.
TEST_CASE(EntityLimit_UndoRedoAtLimit) {
    CadDatabase db;
    db.set_entity_limit(2);
    const uint64_t a = line_at(db, 0.0);
    const uint64_t b = line_at(db, 1.0);
    ASSERT_TRUE(a != 0 && b != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(a));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t c = line_at(db, 2.0);
    ASSERT_TRUE(c != 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());   // removes c
    ASSERT_TRUE(db.undo());   // restores a (back to 2 entities)
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_TRUE(db.redo());   // removes a
    ASSERT_TRUE(db.redo());   // restores c
    ASSERT_TRUE(db.get_entity(c) != nullptr);
    ASSERT_TRUE(db.get_entity(a) == nullptr);
    return true;
}

// 4) The new error code has a stable value and text.
TEST_CASE(EntityLimit_ErrorCodeTextAndLimitAreStable) {
    ASSERT_EQ(static_cast<int>(KernelError::EntityLimitExceeded), 37);
    ASSERT_TRUE(std::string_view(to_string(KernelError::EntityLimitExceeded)) ==
                std::string_view("EntityLimitExceeded (document entity count limit reached)"));
    ASSERT_EQ(policy::MAX_ENTITIES, std::size_t{1000000});
    return true;
}
