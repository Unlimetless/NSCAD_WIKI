// NSCAD 2D CAD Kernel - Save/Load Document Limit Tests
//
// The saver and the loader must agree on what an acceptable
// document is: every document save_database writes has to be accepted by
// load_database. The shared check lives in detail::check_document_limits
// and is exercised here through the test seam.
//
// Three error channels are told apart:
//   - a well formed but too large document (value count or nesting depth)
//     is DocumentTooLarge,
//   - a malformed document stays InvalidJson,
//   - a document over the byte size limit is DocumentTooLarge as well.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include "nscad/policy.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

using namespace nscad::kernel;

namespace {

// Fills a database with three lines on the default layer "0".
void fill_three_lines(CadDatabase& db) {
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    db.add_line({10.0, 0.0}, {10.0, 10.0});
    db.add_line({10.0, 10.0}, {0.0, 0.0});
}

} // namespace

// 1. A document nested one level over the policy depth limit is refused as
//    DocumentTooLarge, not as malformed JSON.
TEST_CASE(DocumentLimits_DepthOverflowIsTooLarge) {
    std::string doc(policy::MAX_JSON_DEPTH + 1, '[');
    doc.append(policy::MAX_JSON_DEPTH + 1, ']');

    CadDatabase db;
    const auto res = deserialize_database(db, doc);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::DocumentTooLarge);
    return true;
}

// 2. A real syntax error stays InvalidJson.
TEST_CASE(DocumentLimits_SyntaxErrorStaysInvalidJson) {
    CadDatabase db;
    const auto res = deserialize_database(db, "{\"format\": ");
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::InvalidJson);
    return true;
}

// 3. The shared limit check agrees with itself at the boundary: the smallest
//    accepted value cap is the exact value count of the document, one less
//    is refused, and one byte less than the document size is refused too.
TEST_CASE(DocumentLimits_ValueAndByteCapsExactAtBoundary) {
    CadDatabase db;
    fill_three_lines(db);
    const std::string json = serialize_database(db);
    ASSERT_FALSE(json.empty());

    std::size_t smallest = 0;
    bool found = false;
    for (std::size_t n = 1; n <= 100000; ++n) {
        if (detail::check_document_limits(json, policy::MAX_DOCUMENT_BYTES, n) ==
            PersistenceError::None) {
            smallest = n;
            found = true;
            break;
        }
    }
    ASSERT_TRUE(found);
    ASSERT_TRUE(smallest > 1);

    // One value less is one value too many.
    ASSERT_TRUE(detail::check_document_limits(json, policy::MAX_DOCUMENT_BYTES,
                                               smallest - 1) ==
                PersistenceError::DocumentTooLarge);

    // One byte less than the document is over the size limit.
    ASSERT_TRUE(detail::check_document_limits(json, json.size() - 1, smallest) ==
                PersistenceError::DocumentTooLarge);
    return true;
}

// 4. A saved document is accepted by the loader: the round trip keeps every
//    entity.
TEST_CASE(DocumentLimits_SavedDocumentLoads) {
    CadDatabase db;
    fill_three_lines(db);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "nscad_r413_save_load_limits.nscad";
    const std::string filepath = path.string();

    const auto save_res = save_database(db, filepath);
    ASSERT_TRUE(save_res.ok);

    CadDatabase loaded;
    const auto load_res = load_database(loaded, filepath);
    ASSERT_TRUE(load_res.ok);
    ASSERT_EQ(loaded.size(), db.size());

    std::error_code ec;
    std::filesystem::remove(path, ec);
    return true;
}
