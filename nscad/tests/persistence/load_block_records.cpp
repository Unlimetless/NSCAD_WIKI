// NSCAD 2D CAD Kernel - Block Load Validation Tests
// Loading a document must apply the same rules as add_block: an invalid
// block name, an invalid base point, an unparsable sub-entity or a
// sub-entity that fails validation rejects the whole document with
// PersistenceError::CorruptBlock. Before this change such blocks were
// silently dropped (empty name) or loaded unchecked (sub-entities).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <string>

using namespace nscad::kernel;

namespace {

// Builds a .nscad document with exactly one block. The block name, its
// base point and the JSON text of its entity array are injected verbatim,
// so a corrupt variant can be produced without touching the rest of the
// document.
std::string make_document(const std::string& block_name_json,
                          const std::string& base_point_json,
                          const std::string& entities_json) {
    std::string out;
    out.append("{\n");
    out.append("  \"format\": \"nscad\",\n");
    out.append("  \"version\": \"").append(NSCAD_FORMAT_VERSION).append("\",\n");
    out.append("  \"next_id\": 1,\n");
    out.append("  \"layers\": [\n");
    out.append("    {\n");
    out.append("      \"name\": \"0\",\n");
    out.append("      \"color_rgb\": 16777215,\n");
    out.append("      \"line_weight\": 0.25,\n");
    out.append("      \"line_type\": \"CONTINUOUS\",\n");
    out.append("      \"visible\": true,\n");
    out.append("      \"locked\": false,\n");
    out.append("      \"frozen\": false,\n");
    out.append("      \"plottable\": true,\n");
    out.append("      \"transparency\": 0\n");
    out.append("    }\n");
    out.append("  ],\n");
    out.append("  \"linetypes\": [],\n");
    out.append("  \"text_styles\": [],\n");
    out.append("  \"dim_styles\": [],\n");
    out.append("  \"blocks\": [\n");
    out.append("    {\n");
    out.append("      \"name\": ").append(block_name_json).append(",\n");
    out.append("      \"description\": \"\",\n");
    out.append("      \"base_point\": ").append(base_point_json).append(",\n");
    out.append("      \"entities\": ").append(entities_json).append(",\n");
    out.append("      \"next_attribute_def_id\": 1,\n");
    out.append("      \"fields\": []\n");
    out.append("    }\n");
    out.append("  ],\n");
    out.append("  \"entities\": []\n");
    out.append("}\n");
    return out;
}

// One valid Line sub-entity.
const char* kLineEntity =
    "[\n"
    "        {\n"
    "          \"id\": 0,\n"
    "          \"type\": \"Line\",\n"
    "          \"layer\": \"0\",\n"
    "          \"color_rgb\": 4294967295,\n"
    "          \"line_weight\": -1.0,\n"
    "          \"line_type\": \"BYLAYER\",\n"
    "          \"start_pt\": [0.0, 0.0],\n"
    "          \"end_pt\": [10.0, 0.0],\n"
    "          \"fields\": []\n"
    "        }\n"
    "      ]";

// A sub-entity with a type the reader does not know.
const char* kUnknownTypeEntity =
    "[\n"
    "        {\n"
    "          \"id\": 0,\n"
    "          \"type\": \"NoSuchEntity\",\n"
    "          \"layer\": \"0\",\n"
    "          \"color_rgb\": 4294967295,\n"
    "          \"line_weight\": -1.0,\n"
    "          \"line_type\": \"BYLAYER\",\n"
    "          \"fields\": []\n"
    "        }\n"
    "      ]";

// A Text sub-entity with a zero text height (invalid geometry).
const char* kZeroHeightTextEntity =
    "[\n"
    "        {\n"
    "          \"id\": 0,\n"
    "          \"type\": \"Text\",\n"
    "          \"layer\": \"0\",\n"
    "          \"color_rgb\": 4294967295,\n"
    "          \"line_weight\": -1.0,\n"
    "          \"line_type\": \"BYLAYER\",\n"
    "          \"insert\": [0.0, 0.0],\n"
    "          \"text\": \"A\",\n"
    "          \"height\": 0.0,\n"
    "          \"rotation\": 0.0,\n"
    "          \"halign\": 0,\n"
    "          \"valign\": 0,\n"
    "          \"fields\": []\n"
    "        }\n"
    "      ]";

// The document that the writer itself produces for a database holding one
// block "B" with one line.
std::string writer_document() {
    CadDatabase db;
    CadBlock blk;
    blk.name = "B";
    blk.base_point = {0.0, 0.0};
    CadEntity line;
    line.become(EntityType::Line);
    line.layer = "0";
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};
    blk.entities.push_back(line);
    db.add_block(std::move(blk));
    return serialize_database(db);
}

} // namespace


// 1. The unmodified document loads and the block keeps its single entity.
TEST_CASE(BlockLoad_Valid_Loads) {
    CadDatabase db;
    const std::string doc = writer_document();
    const auto res = deserialize_database(db, doc);
    ASSERT_TRUE(res.ok);

    const CadBlock* blk = db.get_block("B");
    ASSERT_TRUE(blk != nullptr);
    ASSERT_EQ(blk->entities.size(), std::size_t{1});
    ASSERT_TRUE(blk->entities.front().type() == EntityType::Line);

    // The hand written equivalent document loads as well.
    CadDatabase db2;
    const std::string hand = make_document("\"B\"", "[0.0, 0.0]", kLineEntity);
    const auto res2 = deserialize_database(db2, hand);
    ASSERT_TRUE(res2.ok);
    const CadBlock* blk2 = db2.get_block("B");
    ASSERT_TRUE(blk2 != nullptr);
    ASSERT_EQ(blk2->entities.size(), std::size_t{1});
    return true;
}

// 2. A block with an empty name is corrupt: the document is rejected
// instead of the block being dropped silently.
TEST_CASE(BlockLoad_EmptyName_Rejected) {
    CadDatabase db;
    const std::string doc = make_document("\"\"", "[0.0, 0.0]", kLineEntity);
    const auto res = deserialize_database(db, doc);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::CorruptBlock);
    ASSERT_FALSE(db.has_block(""));
    return true;
}

// 3. A sub-entity that cannot be parsed is corrupt: the whole document is
// rejected instead of the sub-entity being dropped silently.
TEST_CASE(BlockLoad_BadSubEntity_Rejected) {
    CadDatabase db;
    const std::string doc = make_document("\"B\"", "[0.0, 0.0]", kUnknownTypeEntity);
    const auto res = deserialize_database(db, doc);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::CorruptBlock);
    ASSERT_FALSE(db.has_block("B"));
    return true;
}

// 4. A parsed sub-entity that fails the shared per-type validation (zero
// text height) is corrupt and rejects the document.
TEST_CASE(BlockLoad_InvalidSubEntity_Rejected) {
    CadDatabase db;
    const std::string doc = make_document("\"B\"", "[0.0, 0.0]", kZeroHeightTextEntity);
    const auto res = deserialize_database(db, doc);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::CorruptBlock);
    ASSERT_FALSE(db.has_block("B"));
    return true;
}

// 5. A base point outside the coordinate envelope is corrupt and rejects
// the document.
TEST_CASE(BlockLoad_HugeBasePoint_Rejected) {
    CadDatabase db;
    const std::string doc = make_document("\"B\"", "[1e300, 0.0]", kLineEntity);
    const auto res = deserialize_database(db, doc);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::CorruptBlock);
    ASSERT_FALSE(db.has_block("B"));
    return true;
}
