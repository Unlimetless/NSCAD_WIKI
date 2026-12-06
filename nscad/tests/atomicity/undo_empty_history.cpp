// NSCAD 2D CAD Kernel - undo() and redo() with nothing to replay
// Both return false with HistoryEmpty and change nothing.
// Before, the false came with None, which the error contract reserves for
// success. undo() and redo() share replay(), so the rule is in one place.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>

using namespace nscad::kernel;

TEST_CASE(Undo_NothingToUndoIsHistoryEmpty) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 0.0});
    const std::string before = db.serialize();
    ASSERT_FALSE(db.can_undo());
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::HistoryEmpty);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

TEST_CASE(Redo_NothingToRedoIsHistoryEmpty) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_line({0.0, 0.0}, {1.0, 0.0}) != 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.can_undo());
    ASSERT_FALSE(db.can_redo());
    ASSERT_FALSE(db.redo());
    ASSERT_EQ(db.last_error(), KernelError::HistoryEmpty);
    ASSERT_TRUE(db.can_undo());
    // After the one undo, redo works and undo has nothing left.
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::HistoryEmpty);
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

TEST_CASE(HistoryEmpty_Code) {
    ASSERT_EQ(static_cast<int>(KernelError::HistoryEmpty), 50);
    ASSERT_TRUE(std::string(to_string(KernelError::HistoryEmpty)) != "Unknown");
    return true;
}
