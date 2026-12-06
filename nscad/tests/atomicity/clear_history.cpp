// NSCAD 2D CAD Kernel - clear() resets history_dropped().
// The flag reports that the last step could not join the history; clear()
// drops that history, so the report has nothing left to describe. Before,
// it stayed true after clear() until the next commit, undo or redo.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>

using namespace nscad::kernel;

TEST_CASE(Clear_ResetsHistoryDropped) {
    CadDatabase db;
    db.set_undo_byte_budget(64);
    ASSERT_TRUE(db.begin_transaction());
    for (int i = 0; i < 20; ++i) {
        ASSERT_TRUE(db.add_line({0.0, 0.0}, {1.0 + i, 1.0}) != 0);
    }
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.history_dropped());
    ASSERT_TRUE(db.clear());
    ASSERT_FALSE(db.history_dropped());
    ASSERT_FALSE(db.can_undo());
    ASSERT_FALSE(db.can_redo());
    return true;
}
