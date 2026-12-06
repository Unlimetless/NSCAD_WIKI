// NSCAD 2D CAD Kernel - entity id precision and id space exhaustion
//
// JSON numbers are read as doubles, so ids above 2^53
// changed silently on load and a save made at the old cap (UINT64_MAX - 1)
// could not be reloaded. Contract: MAX_ENTITY_ID = 2^53 - 1; every id and id
// reference in a document is an integer <= MAX_ENTITY_ID; next_id lies in
// [max entity id + 1, MAX_ENTITY_ID + 1]; a rejected document leaves the open
// document unchanged and sets last_error() to PersistenceFailed.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/policy.hpp"
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

constexpr std::uint64_t ID_CAP = (std::uint64_t{1} << 53) - 1;
const std::string BIG = "9007199254740993";  // 2^53 + 1, read as 2^53

std::string q(const std::string& s) { return "\"" + s + "\""; }

// Replaces the first occurrence; a missing anchor yields "" (never loads).
std::string repl(std::string s, const std::string& from, const std::string& to) {
    const std::size_t p = s.find(from);
    if (p == std::string::npos) return std::string();
    return s.replace(p, from.size(), to);
}

CadEntity line(std::uint64_t id, double y) {
    CadEntity e;
    e.become(EntityType::Line);
    e.id = id;
    e.start_pt() = {0.0, y};
    e.end_pt() = {1.0, y};
    return e;
}

// Full failure contract: rejected, open document unchanged, last_error set.
bool rejected(const std::string& doc) {
    if (doc.empty()) return false;
    CadDatabase db;
    db.add_line({0.0, 0.0}, {5.0, 5.0});
    const std::string before = db.serialize();
    const PersistenceResult r = deserialize_database(db, doc);
    return !r.ok && !r.message.empty() && db.last_error() == KernelError::PersistenceFailed &&
           db.serialize() == before;
}

std::string two_lines() {
    CadDatabase src;
    src.add_line({0.0, 0.0}, {1.0, 0.0});
    src.add_line({0.0, 1.0}, {1.0, 1.0});
    return src.serialize();
}

} // namespace

TEST_CASE(EntityId_AddAtCapThenIdSpaceExhausted) {
    ASSERT_EQ(policy::MAX_ENTITY_ID, ID_CAP);
    ASSERT_EQ(static_cast<int>(KernelError::PersistenceFailed), 38);
    CadDatabase db;
    ASSERT_EQ(db.add_entity(line(ID_CAP, 0.0)), ID_CAP);
    ASSERT_EQ(db.add_line({0.0, 1.0}, {1.0, 1.0}), 0u);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityId);
    ASSERT_EQ(db.add_entity(line(ID_CAP + 1, 2.0)), 0u);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityId);
    ASSERT_EQ(db.add_entity(line(7, 3.0)), 7u);
    ASSERT_EQ(db.size(), 2u);
    return true;
}

TEST_CASE(EntityId_SaveLoadAtCapRoundTrip) {
    CadDatabase db;
    ASSERT_EQ(db.add_line({0.0, 0.0}, {1.0, 0.0}), 1u);
    ASSERT_EQ(db.add_entity(line(ID_CAP, 1.0)), ID_CAP);
    const std::string js = db.serialize();
    ASSERT_TRUE(js.find(q("next_id") + ": 9007199254740992,") != std::string::npos);
    CadDatabase db2;
    ASSERT_TRUE(deserialize_database(db2, js).ok);
    ASSERT_EQ(db2.size(), 2u);
    ASSERT_EQ(db2.entities()[0].id, 1u);
    ASSERT_EQ(db2.entities()[1].id, ID_CAP);
    ASSERT_TRUE(db2.serialize() == js);
    ASSERT_EQ(db2.add_line({0.0, 2.0}, {1.0, 2.0}), 0u);
    ASSERT_TRUE(db2.last_error() == KernelError::InvalidEntityId);
    // Removing the cap entity does not recycle ids.
    ASSERT_TRUE(db2.remove_entity(ID_CAP));
    CadDatabase db3;
    ASSERT_TRUE(db3.deserialize(db2.serialize()));
    ASSERT_EQ(db3.add_line({0.0, 3.0}, {1.0, 3.0}), 0u);
    ASSERT_TRUE(db3.last_error() == KernelError::InvalidEntityId);
    return true;
}

TEST_CASE(EntityId_LoadRejectsBadEntityIds) {
    const std::string js = repl(two_lines(), q("next_id") + ": 3,", q("next_id") + ": 9007199254740992,");
    for (const char* lit : {"9007199254740992", "9007199254740993", "1e19", "18446744073709549568",
                            "1.5", "-1"}) {
        ASSERT_TRUE(rejected(repl(js, q("id") + ": 1,", q("id") + ": " + lit + ",")));
    }
    // 2^53 and 2^53 + 1 used to collapse into a "Duplicate entity ID".
    std::string doc = repl(js, q("id") + ": 1,", q("id") + ": 9007199254740992,");
    doc = repl(doc, q("id") + ": 2,", q("id") + ": " + BIG + ",");
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, doc);
    ASSERT_FALSE(r.ok);
    ASSERT_TRUE(r.message == "Entity ID out of range");
    return true;
}

TEST_CASE(EntityId_LoadValidatesNextId) {
    const std::string js = two_lines();
    const std::string anchor = q("next_id") + ": 3,";
    for (const char* lit : {"9007199254740994", "1e19", "18446744073709549568", "2", "0", "3.5", "-3"}) {
        ASSERT_TRUE(rejected(repl(js, anchor, q("next_id") + ": " + lit + ",")));
    }
    CadDatabase a;
    ASSERT_TRUE(a.deserialize(repl(js, anchor, q("next_id") + ": 100,")));
    ASSERT_EQ(a.add_line({0.0, 2.0}, {1.0, 2.0}), 100u);
    CadDatabase b;  // missing next_id -> max id + 1
    ASSERT_TRUE(b.deserialize(repl(js, anchor, "")));
    ASSERT_EQ(b.add_line({0.0, 2.0}, {1.0, 2.0}), 3u);
    // Without an entities array next_id is honoured and checked the same way.
    const std::string bare = "{\"format\": \"nscad\", \"version\": \"0.7.0\", \"next_id\": 50}";
    CadDatabase c;
    ASSERT_TRUE(c.deserialize(bare));
    ASSERT_EQ(c.add_line({0.0, 2.0}, {1.0, 2.0}), 50u);
    ASSERT_TRUE(rejected(repl(bare, "50", "1e19")));
    ASSERT_TRUE(rejected(repl(bare, "50", "0")));
    return true;
}

TEST_CASE(EntityId_ReferencesAboveCapRefused) {
    CadDatabase src;
    // Hatch boundaries are closed polylines.
    const std::uint64_t a = src.add_polyline({{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}}, true);
    const std::uint64_t b = src.add_polyline({{2.0, 0.0}, {3.0, 0.0}, {3.0, 1.0}}, true);
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    ASSERT_TRUE(src.add_hatch_associative(hk, {a, b}) != 0u);
    ASSERT_EQ(src.add_hatch_associative(hk, {a, ID_CAP + 1}), 0u);
    ASSERT_TRUE(src.last_error() == KernelError::InvalidEntityId);
    CadBlock blk;
    blk.name = "B";
    blk.entities.push_back(line(ID_CAP + 1, 0.0));
    ASSERT_FALSE(src.add_block(blk));
    ASSERT_TRUE(src.last_error() == KernelError::InvalidEntityId);
    blk.entities[0].id = 0;
    AttributeDef def;
    def.tag = "T";
    ASSERT_EQ(blk.add_attribute_def(def), 1u);
    ASSERT_TRUE(src.add_block(blk));
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = "B";
    AttributeValue av;
    av.tag_def_id = ID_CAP + 1;
    ins.attribute_values().push_back(av);
    ASSERT_EQ(src.add_entity(ins), 0u);
    ASSERT_TRUE(src.last_error() == KernelError::InvalidEntityId);
    ins.attribute_values()[0].tag_def_id = 1;
    ASSERT_TRUE(src.add_entity(ins) != 0u);
    const std::string js = src.serialize();
    CadDatabase ok;
    // A boundary id at the cap loads when it names a closed
    // polyline, so b takes the id ID_CAP and next_id the saved value 2^53;
    // the same id naming no entity is refused.
    std::string at_cap = repl(js, "[1, 2]", "[1, 9007199254740991]");
    at_cap = repl(at_cap, q("id") + ": 2,", q("id") + ": 9007199254740991,");
    at_cap = repl(at_cap, q("next_id") + ": 5,", q("next_id") + ": 9007199254740992,");
    ASSERT_TRUE(ok.deserialize(at_cap));
    ASSERT_TRUE(ok.get_entity(ID_CAP) != nullptr);
    ASSERT_TRUE(rejected(repl(js, "[1, 2]", "[1, 9007199254740991]")));
    ASSERT_TRUE(rejected(repl(js, "[1, 2]", "[1, " + BIG + "]")));
    ASSERT_TRUE(rejected(repl(js, "[1, 2]", "[1, 2.5]")));
    ASSERT_TRUE(rejected(repl(js, q("id") + ": 1,\n          " + q("tag"), q("id") + ": " + BIG + ",\n          " + q("tag"))));
    ASSERT_TRUE(rejected(repl(js, q("tagDefId") + ": 1,", q("tagDefId") + ": " + BIG + ",")));
    ASSERT_TRUE(rejected(repl(js, q("id") + ": 0,", q("id") + ": " + BIG + ",")));
    return true;
}

TEST_CASE(Load_FailureSetsLastError) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {5.0, 5.0});
    ASSERT_FALSE(db.deserialize("{"));
    ASSERT_TRUE(db.last_error() == KernelError::PersistenceFailed);
    ASSERT_TRUE(db.deserialize(db.serialize()));
    ASSERT_TRUE(db.last_error() == KernelError::None);
    ASSERT_FALSE(db.load("r415_this_file_does_not_exist.nscad"));
    ASSERT_TRUE(db.last_error() == KernelError::PersistenceFailed);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.deserialize("{}"));
    ASSERT_TRUE(db.last_error() == KernelError::TransactionActive);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.size(), 1u);
    return true;
}
