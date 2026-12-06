// NSCAD 2D CAD Kernel - save() reports a failure through last_error()
// Before, it set no code: after a failed save the host read
// the code of an earlier call. A failure is now PersistenceFailed (the
// free save_database() still carries the reason); a successful save is a
// read and leaves last_error() unchanged, like every other read.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

using namespace nscad::kernel;

namespace {

// Leaves DegenerateLine in last_error(), the code of an earlier call.
void stale_error(CadDatabase& db) {
    (void)db.add_line({0.0, 0.0}, {0.0, 0.0});
}

} // namespace

TEST_CASE(Save_MissingDirectoryIsPersistenceFailed) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});
    const std::filesystem::path missing = std::filesystem::temp_directory_path() / "nscad_save_no_such_dir";
    std::error_code ec;
    std::filesystem::remove_all(missing, ec);
    stale_error(db);
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    ASSERT_FALSE(db.save((missing / "x.nscad").string()));
    ASSERT_EQ(db.last_error(), KernelError::PersistenceFailed);
    ASSERT_TRUE(!std::filesystem::exists(missing));
    return true;
}

TEST_CASE(Save_SuccessLeavesLastErrorUnchanged) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "nscad_save_ok.nscad";
    std::error_code ec;
    std::filesystem::remove(path, ec);
    stale_error(db);
    ASSERT_TRUE(db.save(path.string()));
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    CadDatabase back;
    ASSERT_TRUE(back.load(path.string()));
    ASSERT_EQ(back.serialize(), db.serialize());
    std::filesystem::remove(path, ec);
    return true;
}

// The text of the code names save and serialize too, not only a
// rejected load.
TEST_CASE(Save_PersistenceFailedTextNamesSave) {
    const std::string text = to_string(KernelError::PersistenceFailed);
    ASSERT_TRUE(text.find("save") != std::string::npos);
    ASSERT_TRUE(text.find("serialize") != std::string::npos);
    ASSERT_TRUE(text.find("rejected the document") == std::string::npos);
    return true;
}
