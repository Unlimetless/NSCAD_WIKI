// NSCAD 2D CAD Kernel - ATTDEF id counter and id table
//
// CadBlock::add_attribute_def did `def.id =
// next_attr_def_id_++` with no check on a public counter: at UINT64_MAX it
// issued UINT64_MAX, then the reserved id 0, then 1 again. A counter behind
// the ids already in attribute_defs (pushed directly or loaded) issued an id
// that was taken. add_block and load accepted id 0 and repeated ids, and a
// definition whose id was not an integer was dropped on load.
// Contract: ATTDEF ids lie in [1, MAX_ENTITY_ID] and are unique per block.
// add_attribute_def issues next_attribute_def_id(), which is above every id
// the block issued and every id it holds, and returns 0 with
// InvalidAttributeDefId once the id space is exhausted (no wrap). add_block
// refuses a bad id table with InvalidAttributeDefId; load refuses it with
// CorruptBlock and leaves the open document unchanged.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/policy.hpp"
#include <cstdint>
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {

constexpr std::uint64_t ID_CAP = (std::uint64_t{1} << 53) - 1;

std::string q(const std::string& s) { return "\"" + s + "\""; }

// Replaces the first occurrence; a missing anchor yields "" (never loads).
std::string repl(std::string s, const std::string& from, const std::string& to) {
    const std::size_t p = s.find(from);
    if (p == std::string::npos) return std::string();
    return s.replace(p, from.size(), to);
}

AttributeDef def_with(const std::string& tag, std::uint64_t id) {
    AttributeDef d;
    d.tag = tag;
    d.id = id;
    return d;
}

// The "id" line of one saved ATTDEF record (the next key is "tag").
std::string id_line(const std::string& id) {
    return q("id") + ": " + id + ",\n          " + q("tag");
}

// A saved document with block "B" holding the given ATTDEFs.
std::string doc_with_defs(std::uint64_t first, std::uint64_t second) {
    CadDatabase src;
    CadBlock blk;
    blk.name = "B";
    blk.attribute_defs.push_back(def_with("A", first));
    blk.attribute_defs.push_back(def_with("B", second));
    if (!src.add_block(blk)) return std::string();
    return src.serialize();
}

// Full failure contract: CorruptBlock, open document unchanged, last_error set.
bool rejected(const std::string& doc) {
    if (doc.empty()) return false;
    CadDatabase db;
    db.add_line({0.0, 0.0}, {5.0, 5.0});
    const std::string before = db.serialize();
    const PersistenceResult r = deserialize_database(db, doc);
    return !r.ok && r.error == PersistenceError::CorruptBlock && !r.message.empty() &&
           db.last_error() == KernelError::PersistenceFailed && db.serialize() == before;
}

} // namespace

TEST_CASE(AttributeDefId_ErrorCodeValueAndTextPrefixAreStable) {
    ASSERT_EQ(static_cast<int>(KernelError::InvalidAttributeDefId), 39);
    const std::string msg = to_string(KernelError::InvalidAttributeDefId);
    ASSERT_TRUE(msg.rfind("InvalidAttributeDefId", 0) == 0);
    ASSERT_TRUE(msg != to_string(KernelError::InvalidEntityId));
    return true;
}

TEST_CASE(AttributeDefId_IdsStartAtOneAndAreNeverReused) {
    CadBlock blk;
    ASSERT_EQ(blk.next_attribute_def_id(), 1u);
    KernelError err = KernelError::UnknownBlock;
    ASSERT_EQ(blk.add_attribute_def(def_with("A", 99), err), 1u);  // incoming id ignored
    ASSERT_TRUE(err == KernelError::None);
    ASSERT_EQ(blk.add_attribute_def(def_with("B", 0)), 2u);
    ASSERT_EQ(blk.add_attribute_def(def_with("C", 0)), 3u);
    ASSERT_TRUE(blk.remove_attribute_def(3));
    ASSERT_EQ(blk.next_attribute_def_id(), 4u);
    ASSERT_EQ(blk.add_attribute_def(def_with("D", 0)), 4u);
    CadBlock copy = blk;   // the counter travels with the value
    ASSERT_TRUE(copy.remove_attribute_def(4));
    ASSERT_EQ(copy.add_attribute_def(def_with("E", 0)), 5u);
    return true;
}

TEST_CASE(AttributeDefId_CounterSkipsIdsAlreadyPresent) {
    CadBlock blk;
    blk.name = "B";
    blk.attribute_defs.push_back(def_with("P", 1));
    ASSERT_EQ(blk.next_attribute_def_id(), 2u);
    ASSERT_EQ(blk.add_attribute_def(def_with("Q", 0)), 2u);
    blk.attribute_defs.push_back(def_with("R", 10));
    ASSERT_EQ(blk.add_attribute_def(def_with("S", 0)), 11u);
    ASSERT_EQ(blk.get_attribute_def(1)->tag, std::string{"P"});
    ASSERT_EQ(blk.get_attribute_def(2)->tag, std::string{"Q"});
    CadDatabase db;
    ASSERT_TRUE(db.add_block(blk));
    return true;
}

TEST_CASE(AttributeDefId_ExhaustedCounterRefusesWithoutWrap) {
    CadBlock blk;
    blk.name = "B";
    blk.attribute_defs.push_back(def_with("P", ID_CAP - 1));
    KernelError err = KernelError::UnknownBlock;
    ASSERT_EQ(blk.add_attribute_def(def_with("LAST", 0), err), ID_CAP);
    ASSERT_TRUE(err == KernelError::None);
    ASSERT_EQ(blk.next_attribute_def_id(), ID_CAP + 1);
    for (int i = 0; i < 3; ++i) {
        ASSERT_EQ(blk.add_attribute_def(def_with("X", 0), err), 0u);
        ASSERT_TRUE(err == KernelError::InvalidAttributeDefId);
        ASSERT_EQ(blk.attribute_def_count(), 2u);
        ASSERT_EQ(blk.next_attribute_def_id(), ID_CAP + 1);
    }
    ASSERT_FALSE(blk.get_attribute_def(0).has_value());   // no wrap to 0
    ASSERT_FALSE(blk.get_attribute_def(1).has_value());   // nor on to 1
    // Removing the last definition does not free its id.
    ASSERT_TRUE(blk.remove_attribute_def(ID_CAP));
    ASSERT_EQ(blk.add_attribute_def(def_with("Y", 0)), 0u);
    // A block whose ids reach the cap is still valid and survives save/load.
    CadDatabase db;
    ASSERT_TRUE(db.add_block(blk));
    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(db.serialize()));
    ASSERT_EQ(db2.get_block("B")->attribute_def_count(), 1u);
    ASSERT_EQ(db2.get_block("B")->next_attribute_def_id(), ID_CAP + 1);
    ASSERT_EQ(db2.serialize(), db.serialize());
    return true;
}

TEST_CASE(AttributeDefId_IdAboveCapDoesNotOverflow) {
    const std::uint64_t big[] = {ID_CAP + 1, std::numeric_limits<std::uint64_t>::max() - 1,
                                 std::numeric_limits<std::uint64_t>::max()};
    for (const std::uint64_t id : big) {
        CadBlock blk;
        blk.name = "B";
        blk.attribute_defs.push_back(def_with("H", id));
        ASSERT_EQ(blk.next_attribute_def_id(), ID_CAP + 1);
        KernelError err = KernelError::None;
        ASSERT_EQ(blk.add_attribute_def(def_with("X", 0), err), 0u);
        ASSERT_TRUE(err == KernelError::InvalidAttributeDefId);
        ASSERT_EQ(blk.attribute_def_count(), 1u);
        CadDatabase db;
        ASSERT_FALSE(db.add_block(blk));
        ASSERT_TRUE(db.last_error() == KernelError::InvalidAttributeDefId);
        ASSERT_FALSE(db.has_block("B"));
    }
    return true;
}

TEST_CASE(AttributeDefId_AddBlockRejectsZeroAndRepeatedIds) {
    CadDatabase db;
    CadBlock good;
    good.name = "B";
    ASSERT_EQ(good.add_attribute_def(def_with("A", 0)), 1u);
    ASSERT_TRUE(db.add_block(good));
    const std::string before = db.serialize();
    CadBlock zero = good;
    zero.attribute_defs.push_back(def_with("Z", 0));
    ASSERT_FALSE(db.add_block(zero));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidAttributeDefId);
    CadBlock dup = good;
    dup.attribute_defs.push_back(def_with("D", 1));
    ASSERT_FALSE(db.add_block(dup));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidAttributeDefId);
    dup.name = "C";
    ASSERT_FALSE(db.add_block(dup));
    ASSERT_FALSE(db.has_block("C"));
    ASSERT_EQ(db.get_block("B")->attribute_def_count(), 1u);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

TEST_CASE(AttributeDefId_LoadRejectsBadIds) {
    const std::string js = doc_with_defs(1, 2);
    CadDatabase ok;
    ASSERT_TRUE(ok.deserialize(js));
    ASSERT_TRUE(rejected(repl(js, id_line("2"), id_line("1"))));      // repeated
    ASSERT_TRUE(rejected(repl(js, id_line("1"), id_line("0"))));      // reserved
    ASSERT_TRUE(rejected(repl(js, id_line("2"), id_line("2.5"))));    // not an integer
    ASSERT_TRUE(rejected(repl(js, id_line("2"), id_line("-1"))));
    ASSERT_TRUE(rejected(repl(js, id_line("2"), id_line(q("2")))));
    ASSERT_TRUE(rejected(repl(js, id_line("2"), id_line("9007199254740992"))));  // cap + 1
    ASSERT_TRUE(rejected(repl(js, id_line("2"), q("tag"))));          // missing id = 0
    return true;
}

TEST_CASE(AttributeDefId_LoadKeepsCounterAboveIdsPresent) {
    CadDatabase db;
    ASSERT_TRUE(db.deserialize(doc_with_defs(5, 3)));
    const CadBlock* b = db.get_block("B");
    ASSERT_TRUE(b != nullptr);
    ASSERT_EQ(b->next_attribute_def_id(), 6u);
    CadBlock copy = *b;
    ASSERT_EQ(copy.add_attribute_def(def_with("C", 0)), 6u);
    ASSERT_TRUE(db.add_block(copy));

    // A definition id at the cap loads; the block then has no id left.
    CadDatabase at_cap;
    ASSERT_TRUE(at_cap.deserialize(doc_with_defs(ID_CAP, 1)));
    ASSERT_EQ(at_cap.get_block("B")->next_attribute_def_id(), ID_CAP + 1);
    CadBlock full = *at_cap.get_block("B");
    KernelError err = KernelError::None;
    ASSERT_EQ(full.add_attribute_def(def_with("X", 0), err), 0u);
    ASSERT_TRUE(err == KernelError::InvalidAttributeDefId);
    ASSERT_EQ(full.attribute_def_count(), 2u);
    CadDatabase again;
    ASSERT_TRUE(again.deserialize(at_cap.serialize()));
    ASSERT_EQ(again.serialize(), at_cap.serialize());
    return true;
}

// Definitions 1, 2 and 3 are saved and loaded. Removing 3 after the
// load must not make the next add issue 3. Removing 3 before the save
// writes the high-water, so the loaded block's next id is still 4.
TEST_CASE(AttributeDefId_RemovedMaxStaysRetiredAfterLoad) {
    CadBlock blk;
    blk.name = "B";
    ASSERT_EQ(blk.add_attribute_def(def_with("A", 0)), 1u);
    ASSERT_EQ(blk.add_attribute_def(def_with("B", 0)), 2u);
    ASSERT_EQ(blk.add_attribute_def(def_with("C", 0)), 3u);
    CadDatabase db;
    ASSERT_TRUE(db.add_block(blk));
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(db.serialize()));
    CadBlock copy = *loaded.get_block("B");
    ASSERT_TRUE(copy.remove_attribute_def(3));
    ASSERT_EQ(copy.add_attribute_def(def_with("D", 0)), 4u);

    CadBlock trimmed;
    trimmed.name = "B";
    ASSERT_EQ(trimmed.add_attribute_def(def_with("A", 0)), 1u);
    ASSERT_EQ(trimmed.add_attribute_def(def_with("B", 0)), 2u);
    ASSERT_EQ(trimmed.add_attribute_def(def_with("C", 0)), 3u);
    ASSERT_TRUE(trimmed.remove_attribute_def(3));
    CadDatabase src;
    ASSERT_TRUE(src.add_block(trimmed));
    CadDatabase back;
    ASSERT_TRUE(back.deserialize(src.serialize()));
    CadBlock restored = *back.get_block("B");
    ASSERT_EQ(restored.next_attribute_def_id(), 4u);
    ASSERT_EQ(restored.add_attribute_def(def_with("D", 0)), 4u);
    ASSERT_EQ(back.serialize(), src.serialize());
    return true;
}

namespace {

// The value of "next_attribute_def_id" in a saved document, or "".
std::string hwm_value(const std::string& doc) {
    const std::string token = "\"next_attribute_def_id\": ";
    const std::size_t at = doc.find(token);
    if (at == std::string::npos) return std::string();
    const std::size_t begin = at + token.size();
    std::size_t end = begin;
    while (end < doc.size() && doc[end] != ',' && doc[end] != '\n') ++end;
    return doc.substr(begin, end - begin);
}

std::string with_hwm(std::string doc, const std::string& value) {
    const std::string token = "\"next_attribute_def_id\": ";
    const std::size_t at = doc.find(token);
    if (at == std::string::npos) return std::string();
    const std::size_t begin = at + token.size();
    std::size_t end = begin;
    while (end < doc.size() && doc[end] != ',' && doc[end] != '\n') ++end;
    return doc.replace(begin, end - begin, value);
}

// Drops the high-water key and the comma that introduces it.
std::string without_hwm(std::string doc) {
    const std::string token = "\"next_attribute_def_id\": ";
    const std::size_t at = doc.find(token);
    if (at == std::string::npos) return std::string();
    const std::size_t comma = doc.rfind(',', at);
    if (comma == std::string::npos) return std::string();
    std::size_t end = at + token.size();
    while (end < doc.size() && doc[end] != ',' && doc[end] != '\n') ++end;
    return doc.erase(comma, end - comma);
}

} // namespace

// Format 0.10.0 stores the high-water. 0.9.0 derives it and refuses the key.
// A stored value below the definitions is CorruptBlock.
TEST_CASE(AttributeDefId_HighWaterRoundTrip) {
    const std::string current = doc_with_defs(5, 3);
    ASSERT_EQ(hwm_value(current), std::string("6"));
    CadDatabase round;
    ASSERT_TRUE(round.deserialize(current));
    ASSERT_EQ(round.serialize(), current);

    const std::string raised = with_hwm(current, "9");
    CadDatabase gap;
    ASSERT_TRUE(gap.deserialize(raised));
    ASSERT_EQ(gap.get_block("B")->next_attribute_def_id(), 9u);
    ASSERT_EQ(gap.serialize(), raised);
    CadDatabase gap_again;
    ASSERT_TRUE(gap_again.deserialize(gap.serialize()));
    ASSERT_EQ(gap_again.serialize(), gap.serialize());

    ASSERT_TRUE(rejected(without_hwm(current)));
    ASSERT_TRUE(rejected(with_hwm(current, "5")));
    ASSERT_TRUE(rejected(with_hwm(current, "2.5")));
    ASSERT_TRUE(rejected(with_hwm(current, "9007199254740993")));
    CadDatabase named;
    named.add_line({0.0, 0.0}, {1.0, 0.0});
    const PersistenceResult low = deserialize_database(named, with_hwm(current, "2"));
    ASSERT_FALSE(low.ok);
    ASSERT_TRUE(low.error == PersistenceError::CorruptBlock);
    ASSERT_TRUE(low.message.find("next_attribute_def_id") != std::string::npos);

    const char* old_09 =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"0.9.0\",\n"
        "  \"blocks\": [{\"name\": \"B\", \"attributeDefs\": ["
        "{\"id\": 5, \"tag\": \"A\"}, {\"id\": 3, \"tag\": \"B\"}], \"fields\": []}]\n"
        "}\n";
    CadDatabase old_db;
    ASSERT_TRUE(old_db.deserialize(old_09));
    ASSERT_EQ(old_db.get_block("B")->next_attribute_def_id(), 6u);
    ASSERT_EQ(old_db.get_block("B")->attribute_def_count(), 2u);
    const std::string upgraded = old_db.serialize();
    ASSERT_TRUE(upgraded.find(std::string("\"version\": \"") + NSCAD_FORMAT_VERSION + "\"") != std::string::npos);
    ASSERT_EQ(hwm_value(upgraded), std::string("6"));
    CadDatabase upgraded_again;
    ASSERT_TRUE(upgraded_again.deserialize(upgraded));
    ASSERT_EQ(upgraded_again.serialize(), upgraded);
    const std::string poisoned = repl(old_09, "\"fields\": []",
                                      "\"next_attribute_def_id\": 9, \"fields\": []");
    ASSERT_TRUE(rejected(poisoned));

    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadBlock blk;
    blk.name = "B";
    ASSERT_EQ(blk.add_attribute_def(def_with("A", 0)), 1u);
    ASSERT_EQ(blk.add_attribute_def(def_with("B", 0)), 2u);
    ASSERT_EQ(blk.add_attribute_def(def_with("C", 0)), 3u);
    ASSERT_TRUE(db.add_block(blk));
    ASSERT_TRUE(db.commit_transaction());
    CadBlock trimmed = *db.get_block("B");
    ASSERT_TRUE(trimmed.remove_attribute_def(3));
    ASSERT_EQ(trimmed.next_attribute_def_id(), 4u);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(trimmed));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.get_block("B")->attribute_def_count(), 3u);
    ASSERT_EQ(db.get_block("B")->next_attribute_def_id(), 4u);
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.get_block("B")->attribute_def_count(), 2u);
    ASSERT_EQ(db.get_block("B")->next_attribute_def_id(), 4u);
    CadDatabase redone;
    ASSERT_TRUE(redone.deserialize(db.serialize()));
    ASSERT_EQ(redone.serialize(), db.serialize());
    ASSERT_EQ(redone.get_block("B")->next_attribute_def_id(), 4u);
    CadBlock after = *redone.get_block("B");
    ASSERT_EQ(after.add_attribute_def(def_with("D", 0)), 4u);
    return true;
}
