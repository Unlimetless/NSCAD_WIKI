// NSCAD 2D CAD Kernel - redefining a block keeps its attribute values
//
// The tag is unique in a block ignoring case and is
// what the user sees; the definition id is a block-local handle that a
// redefinition issues anew. So add_block() of an existing name gives each
// value of every insert of the block, model or nested, the id of the new
// definition of its tag, in the same journaled step. A value whose tag is
// gone is dropped when empty and refused when not (AttributeDefInUse); a
// refused redefinition changes nothing.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

// MARK = [line] with definitions first (id 1) and second (id 2).
CadBlock mark(const std::string& first, const std::string& second) {
    CadBlock blk;
    blk.name = "MARK";
    blk.entities.push_back(CadEntity{});
    blk.entities[0].become(EntityType::Line);
    blk.entities[0].end_pt() = {0.9, 0.0};
    for (const std::string& tag : {first, second}) {
        AttributeDef d;
        d.tag = tag;
        d.text_height = tag == "BANNER" ? 2.5 : 0.25;
        if (!tag.empty()) (void)blk.add_attribute_def(d);
    }
    return blk;
}

// An insert of MARK with the value no for id 1 and an empty one for id 2.
CadEntity insert(const std::string& no) {
    CadEntity e;
    e.become(EntityType::Insert);
    e.block_name() = "MARK";
    e.attribute_values().resize(2);
    e.attribute_values()[0].tag_def_id = 1;
    e.attribute_values()[0].value = no;
    e.attribute_values()[1].tag_def_id = 2;
    return e;
}

std::string state(const CadDatabase& db) {
    return db.serialize() + "|" + std::to_string(db.transaction_delta_count()) + "|" +
           std::to_string(db.undo_depth()) + "|" + std::to_string(db.can_redo());
}

// MARK with NO (id 1, h 0.25) and BANNER (id 2, h 2.5); a model insert
// and one nested in PACK hold K-101 for NO. Returns the model insert id.
std::uint64_t plan(CadDatabase& db) {
    CadBlock group_block;
    group_block.name = "PACK";
    group_block.entities.push_back(insert("K-101"));
    if (!db.add_block(mark("NO", "BANNER")) || !db.add_block(group_block)) return 0;
    return db.add_entity(insert("K-101"));
}

// K-101 renders once from the values of ins, at height h.
bool renders(const CadDatabase& db, const CadEntity& ins, double h) {
    int n = 0;
    for (const CadEntity& t : attribute_ops::explode_attributes_to_text(ins.attribute_values(), *db.get_block("MARK"))) {
        if (t.text_value() == "K-101" && std::abs(t.text_height() - h) < 1e-12) ++n;
    }
    return n == 1;
}

} // namespace

// A redefinition gives BANNER id 1 and NO (now no) id 2. The model and
// nested values follow their tag, so K-101 stays a NO value at height 0.25
// (it was drawn at 2.5 and read as BANNER). Undo restores the old ids.
TEST_CASE(BlockRedefine_RemapsValuesByTag) {
    CadDatabase db;
    const std::uint64_t id = plan(db);
    ASSERT_TRUE(id != 0);
    const std::string old_doc = db.serialize();
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(mark("BANNER", "no")));
    ASSERT_TRUE(db.commit_transaction());
    for (const CadEntity* ins : {db.get_entity(id), &db.get_block("PACK")->entities[0]}) {
        ASSERT_EQ(ins->attribute_values()[0].tag_def_id, 2u);
        ASSERT_EQ(ins->attribute_values()[1].tag_def_id, 1u);
        ASSERT_TRUE(renders(db, *ins, 0.25));
    }
    const std::string new_doc = db.serialize();
    ASSERT_TRUE(db.undo() && db.serialize() == old_doc);
    ASSERT_TRUE(db.redo() && db.serialize() == new_doc);
    return true;
}

// Without NO, K-101 would be lost: refused, in and out of a transaction,
// with nothing changed. Once both values are empty they are dropped.
TEST_CASE(BlockRedefine_DroppingAFilledTag_AttributeDefInUse) {
    CadDatabase db;
    const std::uint64_t id = plan(db);
    ASSERT_TRUE(id != 0);
    for (const bool txn : {false, true}) {
        ASSERT_TRUE(!txn || db.begin_transaction());
        const std::string before = state(db);
        ASSERT_FALSE(db.add_block(mark("BANNER", "")));
        ASSERT_EQ(db.last_error(), KernelError::AttributeDefInUse);
        ASSERT_TRUE(state(db) == before);
        ASSERT_TRUE(!txn || db.commit_transaction());
    }
    CadEntity empty = *db.get_entity(id);
    empty.attribute_values()[0].value.clear();
    ASSERT_TRUE(db.update_entity(empty));
    ASSERT_FALSE(db.add_block(mark("BANNER", "")));
    ASSERT_EQ(db.last_error(), KernelError::AttributeDefInUse);
    CadBlock group_block = *db.get_block("PACK");
    group_block.entities[0].attribute_values()[0].value.clear();
    ASSERT_TRUE(db.add_block(group_block) && db.add_block(mark("BANNER", "")));
    for (const CadEntity* ins : {db.get_entity(id), &db.get_block("PACK")->entities[0]}) {
        ASSERT_EQ(ins->attribute_values().size(), 1u);
        ASSERT_EQ(ins->attribute_values()[0].tag_def_id, 1u);
    }
    return true;
}

TEST_CASE(AttributeDefInUse_ErrorCodeValueIsStable) {
    ASSERT_EQ(static_cast<int>(KernelError::AttributeDefInUse), 49);
    ASSERT_TRUE(std::string(to_string(KernelError::AttributeDefInUse)) != "Unknown");
    return true;
}
