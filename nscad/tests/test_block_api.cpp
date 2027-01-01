// PHASE F - Block tests split by responsibility.
// This file: BLOCK-TABLE API (validation policy, case-insensitive lookup,
// exploded-id contract). Owns one responsibility: verifying the
// CadDatabase block-table API surface - name validation, error reporting,
// and the id=0 contract for exploded entities.
#include "test_framework.h"
#include "test_helpers.h"
#include <string>

using namespace nscad::kernel;
using nscad_test_helpers::make_line_block;

TEST_CASE(Block_ValidationPolicy) {
    CadDatabase db;

    // add_insert with unknown block -> 0 + UnknownBlock
    ASSERT_EQ(db.add_insert("NOPE", {0.0, 0.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::UnknownBlock);

    // Invalid block names -> false + InvalidBlockName
    CadBlock empty_name;
    empty_name.name.clear();
    ASSERT_FALSE(db.add_block(std::move(empty_name)));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidBlockName);

    CadBlock bad_chars;
    bad_chars.name = "A<B";
    ASSERT_FALSE(db.add_block(std::move(bad_chars)));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidBlockName);

    CadBlock too_long;
    too_long.name = std::string(256, 'X');
    ASSERT_FALSE(db.add_block(std::move(too_long)));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidBlockName);

    // Case-insensitive table (AutoCAD convention)
    ASSERT_TRUE(db.add_block(make_line_block("Open_90")));
    ASSERT_TRUE(db.get_block("OPEN_90") != nullptr);
    ASSERT_TRUE(db.get_block("open_90") != nullptr);
    ASSERT_TRUE(db.has_block("OPEN_90"));

    // Invalid scale components on add_insert
    ASSERT_EQ(db.add_insert("Open_90", {0.0, 0.0}, {0.0, 1.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);

    // Valid insertion
    ASSERT_TRUE(db.add_insert("open_90", {7.0, 7.0}) != 0);   // case-insensitive
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_TRUE(db.last_error() == KernelError::None);
    return true;
}

TEST_CASE(Block_ExplodeIdsZeroAndAssignable) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("E")));

    const uint64_t id = db.add_insert("E", {1.0, 1.0});
    const auto parts = db.explode_insert(*db.get_entity(id));

    // Exploded entities carry id = 0 (RFC v3.0 Section2.6)
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].id, 0UL);

    // Callers assign ids through add_entity (validated + registered)
    const uint64_t new_id = db.add_entity(parts[0]);
    ASSERT_TRUE(new_id != 0);
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_TRUE(db.get_entity(new_id) != nullptr);
    return true;
}

TEST_CASE(Block_ExplodeInsertAll) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("SubLine")));

    // Composite block containing an INSERT of SubLine + a direct line
    CadBlock comp;
    comp.name = "Composite";
    comp.base_point = {0.0, 0.0};
    CadEntity ins_sub;
    ins_sub.become(EntityType::Insert);
    ins_sub.block_name() = "SubLine";
    ins_sub.insert_pt() = {5.0, 5.0};
    comp.entities.push_back(ins_sub);

    CadEntity line2;
    line2.become(EntityType::Line);
    line2.start_pt() = {0.0, 0.0};
    line2.end_pt() = {0.0, 10.0};
    comp.entities.push_back(line2);
    ASSERT_TRUE(db.add_block(std::move(comp)));

    uint64_t id = db.add_insert("Composite", {10.0, 20.0});
    ASSERT_TRUE(id != 0);

    const auto* ins_ent = db.get_entity(id);
    ASSERT_TRUE(ins_ent != nullptr);

    // Call explode_insert_all
    auto all_leaves = db.explode_insert_all(*ins_ent);
    ASSERT_EQ(all_leaves.size(), std::size_t{2});

    // All leaves have id = 0 and are Line entities
    for (const auto& leaf : all_leaves) {
        ASSERT_EQ(leaf.id, uint64_t{0});
        ASSERT_EQ(leaf.type(), EntityType::Line);
    }

    return true;
}

TEST_CASE(BlockNameLess_AsciiLocaleSafety) {
    BlockNameLess cmp;

    // 1. Strict weak ordering: irreflexivity
    ASSERT_FALSE(cmp("OPEN", "OPEN"));
    ASSERT_FALSE(cmp("open", "open"));
    ASSERT_FALSE(cmp("OPEN", "open"));
    ASSERT_FALSE(cmp("open", "OPEN"));

    // 2. Strict English ASCII 'i' vs 'I' invariance (Turkish locale immune)
    ASSERT_FALSE(cmp("insert", "INSERT"));
    ASSERT_FALSE(cmp("INSERT", "insert"));
    ASSERT_FALSE(cmp("dim_linear", "DIM_LINEAR"));
    ASSERT_FALSE(cmp("DIM_LINEAR", "dim_linear"));

    // 3. Lexicographical ordering regardless of case
    ASSERT_TRUE(cmp("alpha", "BETA"));
    ASSERT_TRUE(cmp("ALPHA", "beta"));
    ASSERT_TRUE(cmp("a", "B"));
    ASSERT_FALSE(cmp("B", "a"));

    // 4. Extended ASCII / high-byte safety (never sign-extends negatively or crashes)
    std::string high_byte_a = "\xC3\x87"; // UTF-8 byte sequence
    std::string high_byte_b = "\xC3\x96";
    // Must provide deterministic comparison without undefined behavior
    bool res1 = cmp(high_byte_a, high_byte_b);
    bool res2 = cmp(high_byte_b, high_byte_a);
    ASSERT_TRUE(res1 != res2); // One must be strictly less than the other

    return true;
}

// add_block must not read the moved-from block name.
TEST_CASE(Block_AddBlock_NoEmptyNameEntry) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("OPEN")));
    for (const auto& entry : db.blocks()) {
        ASSERT_FALSE(entry.first.empty());
        ASSERT_FALSE(entry.second.name.empty());
    }
    ASSERT_EQ(db.blocks().size(), std::size_t{1});
    ASSERT_TRUE(db.has_block("OPEN"));
    const CadBlock* marker = db.get_block("OPEN");
    ASSERT_TRUE(marker != nullptr);
    ASSERT_EQ(marker->name, std::string("OPEN"));
    return true;
}


// The bounds cache contract must survive the fix.
TEST_CASE(Block_AddBlock_BoundsDirtyPreserved) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("OPEN")));
    const CadBlock* marker = db.get_block("OPEN");
    ASSERT_TRUE(marker != nullptr);
    ASSERT_TRUE(marker->bounds_dirty_);
    const Bounds2D b = marker->local_bounds();
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-12);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-12);
    ASSERT_FALSE(marker->bounds_dirty_);
    const Bounds2D b2 = marker->local_bounds();
    ASSERT_NEAR(b2.min_pt.x, b.min_pt.x, 1e-12);
    ASSERT_NEAR(b2.max_pt.x, b.max_pt.x, 1e-12);
    ASSERT_NEAR(b2.max_pt.y, b.max_pt.y, 1e-12);
    return true;
}

// serialize -> load -> serialize must be idempotent.
TEST_CASE(Block_AddBlock_SerializeRoundTripIdempotent) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("OPEN")));
    const std::string first = serialize_database(db);
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, first).ok);
    for (const auto& entry : loaded.blocks()) {
        ASSERT_FALSE(entry.first.empty());
        ASSERT_FALSE(entry.second.name.empty());
    }
    const std::string second = serialize_database(loaded);
    ASSERT_EQ(second, first);
    return true;
}

// 4. Stored canonical block name preservation
TEST_CASE(Block_Insert_CanonicalStoredNamePreserved) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("Open_Panel_90")));

    // add_insert with lowercase spelling
    const uint64_t ins_id = db.add_insert("open_panel_90", {10.0, 20.0});
    ASSERT_TRUE(ins_id > 0);

    const auto* ins = db.get_entity(ins_id);
    ASSERT_TRUE(ins != nullptr);
    ASSERT_EQ(ins->block_name(), std::string("Open_Panel_90"));

    return true;
}

TEST_CASE(Block_AnInsertKeepsTheBlock) {
    CadDatabase db;
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t placed = db.add_insert("MARK", {2.0, 3.0});
    ASSERT_TRUE(placed > 0);
    ASSERT_FALSE(db.remove_block("MARK"));
    ASSERT_EQ(db.last_error(), KernelError::BlockInUse);
    ASSERT_TRUE(db.has_block("MARK"));
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().y, 3.0, 1e-9);
    return true;
}

// The block named by the insert is not in the table. Exploding it
// yields nothing, and the box is the insertion point (2, 3).
TEST_CASE(Block_AMissingNameLeavesTheInsertPoint) {
    CadDatabase db;
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = "GONE";
    ins.insert_pt() = {2.0, 3.0};
    ins.scale() = {1.0, 1.0};
    ASSERT_TRUE(db.explode_insert(ins).empty());
    const Bounds2D box = db.entity_bounds(ins);
    ASSERT_NEAR(box.min_pt.x, 2.0, 0.0);
    ASSERT_NEAR(box.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(box.min_pt.y, 3.0, 0.0);
    ASSERT_NEAR(box.max_pt.y, 3.0, 0.0);
    return true;
}

// Unknown entity id and unknown block name return an empty box and leave
// a previously set last_error() unchanged.
TEST_CASE(Block_UnknownBoundsQueriesLeaveLastError) {
    CadDatabase db;
    ASSERT_EQ(db.add_insert("NOPE", {0.0, 0.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::UnknownBlock);

    const Bounds2D missing_id = db.entity_bounds(999);
    ASSERT_TRUE(missing_id.is_empty());
    ASSERT_TRUE(db.last_error() == KernelError::UnknownBlock);

    const Bounds2D missing_block = db.block_bounds("NO_SUCH_BLOCK");
    ASSERT_TRUE(missing_block.is_empty());
    ASSERT_TRUE(db.last_error() == KernelError::UnknownBlock);
    return true;
}
