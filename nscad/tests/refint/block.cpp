// NSCAD 2D CAD Kernel - the layers of block content
//
// Explode maps block content to model entities, and a model entity
// needs an existing layer. So add_block() refuses content on a missing
// layer (UnknownLayer), a load refuses it (CorruptBlock), and undo or redo
// that would drop a layer block content uses is LayerInUse. A locked layer
// is accepted: the lock guards writes, and a definition writes no entity.
// Invariant B: the block graph is a DAG whose every edge ends at
// an existing block (UnknownBlock, BlockCycle, BlockInUse).
// Invariant A: every attribute value names a definition of the
// block of its insert.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

CadBlock plate_block(const std::string& layer) {
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {4.0, 0.0};
    line.layer = layer;
    CadBlock blk;
    blk.name = "PLATE";
    blk.entities.push_back(line);
    return blk;
}

CadBlock nest(const std::string& name, const std::string& inner) {
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = inner;
    CadBlock blk;
    blk.name = name;
    blk.entities.push_back(ins);
    return blk;
}

std::string state(const CadDatabase& db) {
    return db.serialize() + "|" + std::to_string(db.transaction_delta_count()) + "|" +
           std::to_string(db.undo_depth()) + "|" + std::to_string(db.can_redo());
}

} // namespace

// Content on a missing layer is refused, in and out of a transaction; on a
// locked layer it is accepted and its explode output can be added.
TEST_CASE(BlockContent_OnMissingLayer_Refused) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = state(db);
        ASSERT_FALSE(db.add_block(plate_block("NO_SUCH_LAYER")));
        ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);
        ASSERT_TRUE(state(db) == before);
    }
    CadDatabase db;
    CadLayer frame;
    frame.name = "FRAME";
    ASSERT_TRUE(db.add_layer(frame));
    ASSERT_TRUE(db.set_layer_locked("FRAME", true));
    ASSERT_TRUE(db.add_block(plate_block("frame")));
    ASSERT_TRUE(db.set_layer_locked("FRAME", false));
    const std::uint64_t ins = db.add_insert("PLATE");
    ASSERT_TRUE(ins != 0);
    for (CadEntity e : db.explode_insert(*db.get_entity(ins))) {
        e.id = 0;
        ASSERT_TRUE(db.add_entity(e) != 0);
    }
    return true;
}

// A file whose block content names a layer it does not define.
TEST_CASE(BlockContent_OnMissingLayer_RefusedOnLoad) {
    CadDatabase src;
    CadLayer frame;
    frame.name = "FRAME";
    ASSERT_TRUE(src.add_layer(frame));
    ASSERT_TRUE(src.add_block(plate_block("FRAME")));
    const std::string json = src.serialize();
    CadDatabase ok;
    ASSERT_TRUE(deserialize_database(ok, json).ok);
    const std::string dq(1, '"');
    std::string bad = json;
    const std::size_t p = bad.rfind(dq + "FRAME" + dq);
    ASSERT_TRUE(p != std::string::npos && p != bad.find(dq + "FRAME" + dq));
    bad.replace(p, 7, dq + "GONE" + dq);
    CadDatabase db;
    const std::string before = db.serialize();
    const PersistenceResult r = deserialize_database(db, bad);
    ASSERT_FALSE(r.ok);
    ASSERT_TRUE(r.error == PersistenceError::CorruptBlock);
    ASSERT_TRUE(db.serialize() == before);
    return true;
}

// U1: a transaction adds FRAME; outside any transaction a block uses it.
// Undoing FRAME would leave the content on a missing layer.
TEST_CASE(Undo_RemovingALayerBlockContentUses_LayerInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadLayer frame;
    frame.name = "FRAME";
    ASSERT_TRUE(db.add_layer(frame));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.add_block(plate_block("FRAME")));
    const std::string before = state(db);
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::LayerInUse);
    ASSERT_TRUE(state(db) == before);
    return true;
}

// A nested name must be defined first; a self insert and a redefinition
// closing a cycle through one or two blocks are refused, in and out of a
// transaction.
TEST_CASE(Block_MissingOrCyclicNesting_Refused) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = state(db);
        ASSERT_FALSE(db.add_block(nest("A", "PLATE")));
        ASSERT_EQ(db.last_error(), KernelError::UnknownBlock);
        ASSERT_FALSE(db.add_block(nest("ISLAND", "island")));
        ASSERT_EQ(db.last_error(), KernelError::BlockCycle);
        ASSERT_TRUE(state(db) == before);
        ASSERT_TRUE(db.add_block(plate_block("0")));
        ASSERT_TRUE(db.add_block(nest("A", "plate")));
        ASSERT_TRUE(db.add_block(nest("B", "A")));
        const std::string mid = state(db);
        ASSERT_FALSE(db.add_block(nest("PLATE", "a")));
        ASSERT_EQ(db.last_error(), KernelError::BlockCycle);
        ASSERT_FALSE(db.add_block(nest("plate", "B")));
        ASSERT_EQ(db.last_error(), KernelError::BlockCycle);
        ASSERT_TRUE(state(db) == mid);
    }
    return true;
}

// A block another block nests stays; once no block nests it, it can go.
TEST_CASE(Block_RemoveNestedBlock_BlockInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(plate_block("0")));
    ASSERT_TRUE(db.add_block(nest("A", "PLATE")));
    const std::string before = state(db);
    ASSERT_FALSE(db.remove_block("plate"));
    ASSERT_EQ(db.last_error(), KernelError::BlockInUse);
    ASSERT_TRUE(state(db) == before);
    ASSERT_TRUE(db.remove_block("A"));
    ASSERT_TRUE(db.remove_block("PLATE"));
    return true;
}

TEST_CASE(BlockCycle_ErrorCodeValueIsStable) {
    ASSERT_EQ(static_cast<int>(KernelError::BlockCycle), 48);
    ASSERT_TRUE(std::string(to_string(KernelError::BlockCycle)) != "Unknown");
    return true;
}

// An id PLATE does not define is refused in a model insert (add and
// update) and in a nested one.
TEST_CASE(AttributeValue_NamesADefinition) {
    CadDatabase db;
    CadBlock tagged = plate_block("0");
    ASSERT_EQ(tagged.add_attribute_def({"NO", "Number", "", 0}), 1u);
    ASSERT_TRUE(db.add_block(tagged));
    CadBlock outer = nest("FRAME", "PLATE");
    outer.entities[0].attribute_values().push_back(AttributeValue{});
    outer.entities[0].attribute_values()[0].tag_def_id = 99;
    ASSERT_EQ(db.add_entity(outer.entities[0]), 0u);
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    ASSERT_FALSE(db.add_block(outer));
    ASSERT_EQ(db.last_error(), KernelError::InvalidAttributeDefId);
    outer.entities[0].attribute_values()[0].tag_def_id = 1;
    const std::uint64_t id = db.add_entity(outer.entities[0]);
    ASSERT_TRUE(id != 0 && db.add_block(outer));
    CadEntity bad = *db.get_entity(id);
    bad.attribute_values()[0].tag_def_id = 99;
    ASSERT_FALSE(db.update_entity(bad));
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    // A redefinition without NO drops these empty values.
    ASSERT_TRUE(db.add_block(plate_block("0")));
    ASSERT_TRUE(db.get_entity(id)->attribute_values().empty());
    ASSERT_TRUE(db.get_block("FRAME")->entities[0].attribute_values().empty());
    return true;
}
