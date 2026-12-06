// NSCAD 2D CAD Kernel - undo and redo keep hatch boundary references
//
// Replay is the exact inverse of a journaled step, so it cannot
// dissociate a hatch that the step does not name. A step whose replay
// would remove or reopen a boundary that a live hatch still names is
// refused with EntityInUse, and one that would restore a hatch whose
// boundary is gone with UnknownEntity. The document and both histories
// stay unchanged.
// Invariant B on the replayed state: removing a block a block or
// an insert left alone still names is BlockInUse; restoring one that names
// a missing block is UnknownBlock, and one that closes a cycle BlockCycle.
// And Invariant A: a value it leaves alone keeps its definition.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};

// The document (next id included), the open journal and both histories.
std::string state(const CadDatabase& db) {
    return db.serialize() + "|" + std::to_string(db.transaction_delta_count()) + "|" +
           std::to_string(db.undo_depth()) + "|" + std::to_string(db.can_redo());
}

CadBlock block(const std::string& name, const std::string& inner) {
    CadEntity e;
    if (inner.empty()) {
        e.become(EntityType::Line);
        e.end_pt() = {4.0, 0.0};
    } else {
        e.become(EntityType::Insert);
        e.block_name() = inner;
    }
    CadBlock blk;
    blk.name = name;
    blk.entities.push_back(e);
    return blk;
}

} // namespace

// A transaction adds the outline; outside any transaction a hatch that
// names it is added. Undoing the outline would leave the hatch naming a
// dead id.
TEST_CASE(Undo_RemovingAUsedBoundary_EntityInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::uint64_t outline = db.add_polyline(square, true);
    ASSERT_TRUE(db.commit_transaction());
    const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    ASSERT_TRUE(hatch != 0);
    const std::string before = state(db);
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::EntityInUse);
    ASSERT_TRUE(state(db) == before);
    // Once the hatch is gone the outline can be undone.
    ASSERT_TRUE(db.remove_entity(hatch));
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), 0u);
    return true;
}

// A transaction closes an open polyline; a hatch that names it is added
// outside any transaction. Undo would reopen the boundary of the hatch.
TEST_CASE(Undo_ReopeningAUsedBoundary_EntityInUse) {
    CadDatabase db;
    const std::uint64_t outline = db.add_polyline(square, false);
    ASSERT_TRUE(db.begin_transaction());
    CadEntity closed = *db.get_entity(outline);
    closed.is_closed() = true;
    ASSERT_TRUE(db.update_entity(closed));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.add_hatch_associative(HatchKernel{}, {outline}) != 0);
    const std::string before = state(db);
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::EntityInUse);
    ASSERT_TRUE(state(db) == before);
    return true;
}

// A transaction removes the hatch; outside any transaction its outline is
// removed. Undo would bring back a hatch that names a dead id.
TEST_CASE(Undo_RestoringAHatchWithoutItsBoundary_UnknownEntity) {
    CadDatabase db;
    const std::uint64_t outline = db.add_polyline(square, true);
    const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(hatch));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.remove_entity(outline));
    const std::string before = state(db);
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_TRUE(state(db) == before);
    return true;
}

TEST_CASE(EntityInUse_ErrorCodeValueIsStable) {
    ASSERT_EQ(static_cast<int>(KernelError::EntityInUse), 47);
    ASSERT_TRUE(std::string(to_string(KernelError::EntityInUse)) != "Unknown");
    return true;
}

// U3 and U4: a transaction adds PLATE; outside any transaction a block
// nests it or the model inserts it. Undo would leave that name dangling.
TEST_CASE(Undo_RemovingAUsedBlock_BlockInUse) {
    for (const bool nested : {true, false}) {
        CadDatabase db;
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.add_block(block("PLATE", "")));
        ASSERT_TRUE(db.commit_transaction());
        const std::uint64_t ins = nested ? 0 : db.add_insert("plate");
        ASSERT_TRUE(nested ? db.add_block(block("FRAME", "plate")) : ins != 0);
        const std::string before = state(db);
        ASSERT_FALSE(db.undo());
        ASSERT_EQ(db.last_error(), KernelError::BlockInUse);
        ASSERT_TRUE(state(db) == before);
        ASSERT_TRUE(nested ? db.remove_block("FRAME") : db.remove_entity(ins));
        ASSERT_TRUE(db.undo());
        ASSERT_TRUE(db.get_block("PLATE") == nullptr);
    }
    return true;
}

// A transaction takes the PLATE reference out of FRAME, or removes an
// insert of PLATE; outside any transaction PLATE is removed. Undo would
// restore a reference to a missing block.
TEST_CASE(Undo_RestoringAReferenceToAMissingBlock_UnknownBlock) {
    for (const bool nested : {true, false}) {
        CadDatabase db;
        ASSERT_TRUE(db.add_block(block("PLATE", "")));
        ASSERT_TRUE(db.add_block(block("FRAME", "PLATE")));
        const std::uint64_t ins = db.add_insert("PLATE");
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(nested ? db.add_block(block("FRAME", "")) : db.remove_entity(ins));
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(nested ? db.remove_entity(ins) : db.add_block(block("FRAME", "")));
        ASSERT_TRUE(db.remove_block("PLATE"));
        const std::string before = state(db);
        ASSERT_FALSE(db.undo());
        ASSERT_EQ(db.last_error(), KernelError::UnknownBlock);
        ASSERT_TRUE(state(db) == before);
    }
    return true;
}

// A transaction makes A nest P and is undone; outside any transaction P
// is made to nest A. Redo would close the cycle A -> P -> A.
TEST_CASE(Redo_ClosingABlockCycle_BlockCycle) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(block("P", "")));
    ASSERT_TRUE(db.add_block(block("A", "")));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(block("A", "P")));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.add_block(block("P", "A")));
    const std::string before = state(db);
    ASSERT_FALSE(db.redo());
    ASSERT_EQ(db.last_error(), KernelError::BlockCycle);
    ASSERT_TRUE(state(db) == before);
    return true;
}

// A transaction gives P the definition NO; outside any transaction an
// insert gives NO a value. Undo would leave that value without a definition.
TEST_CASE(Undo_DroppingADefinitionInUse_InvalidAttributeDefId) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(block("P", "")));
    CadBlock tagged = block("P", "");
    ASSERT_EQ(tagged.add_attribute_def({"NO", "", "", 0}), 1u);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(tagged));
    ASSERT_TRUE(db.commit_transaction());
    CadEntity ins = block("X", "P").entities[0];
    ins.attribute_values().push_back(AttributeValue{});
    ins.attribute_values()[0].tag_def_id = 1;
    ASSERT_TRUE(db.add_entity(ins) != 0);
    const std::string before = state(db);
    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::InvalidAttributeDefId);
    ASSERT_TRUE(state(db) == before);
    return true;
}
