// NSCAD 2D CAD Kernel - serialize() is a read. A successful
// call leaves last_error() unchanged, so a snapshot taken between an edit
// and the check of its error does not hide that error. Its failure (an
// empty string for a value that cannot be written) is PersistenceFailed.
#include "test_framework.h"
#include "kernel.h"
#include <string>

using namespace nscad::kernel;

TEST_CASE(Serialize_SuccessLeavesLastErrorUnchanged) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});
    (void)db.add_line({0.0, 0.0}, {0.0, 0.0});
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    const std::string json = db.serialize();
    ASSERT_FALSE(json.empty());
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    CadDatabase back;
    ASSERT_TRUE(back.deserialize(json));
    ASSERT_EQ(back.last_error(), KernelError::None);
    return true;
}
