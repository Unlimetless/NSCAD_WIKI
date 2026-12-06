// NSCAD 2D CAD Kernel - reference integrity of a loaded document
//
// A loaded hatch passes the boundary rule of an API add: every
// boundary id names a live closed polyline with at least 3 vertices and no
// id repeats. It is checked after all entities are read, so the file order
// of a hatch and its boundaries does not matter. A breach is CorruptEntity
// and the open document stays unchanged.
// So do loops that are not f of the boundaries.
// And a pattern name with no table entry.
// Blocks pass invariant B once all are read: a nested name that
// is not defined or a cycle is CorruptBlock.
// An attribute value names a definition of its block.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

// The JSON key s in double quotes.
std::string q(const std::string& s) {
    const std::string dq(1, '"');
    return dq + s + dq;
}

// Replaces the first occurrence; a missing anchor yields "" (never loads).
std::string repl(std::string s, const std::string& from, const std::string& to) {
    const std::size_t p = s.find(from);
    if (p == std::string::npos) return std::string();
    return s.replace(p, from.size(), to);
}

bool corrupt(const std::string& json) {
    CadDatabase db;
    const std::uint64_t keep = db.add_line({0.0, 0.0}, {1.0, 1.0});
    const std::string before = db.serialize();
    const PersistenceResult r = deserialize_database(db, json);
    return keep != 0 && !r.ok && r.error == PersistenceError::CorruptEntity && db.serialize() == before;
}

} // namespace

TEST_CASE(Format_HatchBoundaryRule_OnLoad) {
    CadDatabase src;
    const std::uint64_t outline = src.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}}, true);
    const std::uint64_t line = src.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t hatch = src.add_hatch_associative(HatchKernel{}, {outline});
    ASSERT_TRUE(outline == 1u && line == 2u && hatch == 3u);
    // The hatch drawn first: its boundary comes later in the file.
    ASSERT_TRUE(src.move_to_back(hatch));
    const std::string json = src.serialize();
    ASSERT_TRUE(json.find(q("Hatch")) < json.find(q("Polyline")));
    const std::string ids = q("boundary_ids") + ": [1]";
    ASSERT_TRUE(json.find(ids) != std::string::npos);
    CadDatabase ok;
    ASSERT_TRUE(deserialize_database(ok, json).ok);
    ASSERT_TRUE(ok.get_entity(hatch)->hatch().is_associative());

    ASSERT_TRUE(corrupt(repl(json, ids, q("boundary_ids") + ": [99]")));
    ASSERT_TRUE(corrupt(repl(json, ids, q("boundary_ids") + ": [2]")));
    ASSERT_TRUE(corrupt(repl(json, ids, q("boundary_ids") + ": [3]")));
    ASSERT_TRUE(corrupt(repl(json, ids, q("boundary_ids") + ": [1, 1]")));
    return true;
}

// The hatch loop of the file swapped for the loop of an outline moved by 1.
TEST_CASE(Format_LoopsNotOfBoundaries_OnLoad) {
    std::string json[2];
    for (const double dx : {0.0, 1.0}) {
        CadDatabase src;
        const std::uint64_t outline = src.add_polyline({{dx, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {dx, 8.0}}, true);
        ASSERT_TRUE(src.add_hatch_associative(HatchKernel{}, {outline}) != 0);
        json[dx > 0.0 ? 1 : 0] = src.serialize();
    }
    std::string outer[2];
    for (int k = 0; k < 2; ++k) {
        const std::size_t a = json[k].find(q("outer"));
        ASSERT_TRUE(a != std::string::npos);
        outer[k] = json[k].substr(a, json[k].find(']', a) - a);
    }
    ASSERT_TRUE(outer[0] != outer[1]);
    CadDatabase ok;
    ASSERT_TRUE(deserialize_database(ok, json[0]).ok);
    ASSERT_TRUE(corrupt(repl(json[0], outer[0], outer[1])));
    return true;
}

// The same file with the pattern renamed is CorruptEntity.
TEST_CASE(Format_UnknownPattern_OnLoad) {
    CadDatabase src;
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D{{{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}}}, {}});
    ASSERT_TRUE(src.add_hatch(hk) != 0);
    const std::string json = src.serialize();
    CadDatabase ok;
    ASSERT_TRUE(deserialize_database(ok, json).ok);
    ASSERT_TRUE(corrupt(repl(json, q("ANSI31"), q("NO_SUCH_PATTERN"))));
    return true;
}

// P = [line], A = [INSERT P], B = [INSERT A]. The file holds A before P,
// so the check must wait for every block; P renamed to an undefined name,
// or to B (A -> B -> A), is CorruptBlock.
TEST_CASE(Format_BlockGraph_OnLoad) {
    CadDatabase src;
    CadBlock p;
    p.name = "P";
    p.entities.push_back(CadEntity{});
    p.entities[0].become(EntityType::Line);
    p.entities[0].end_pt() = {4.0, 0.0};
    ASSERT_TRUE(src.add_block(p));
    for (const auto& [name, inner] : {std::pair<const char*, const char*>{"A", "P"}, {"B", "A"}}) {
        CadBlock blk;
        blk.name = name;
        blk.entities.push_back(CadEntity{});
        blk.entities[0].become(EntityType::Insert);
        blk.entities[0].block_name() = inner;
        ASSERT_TRUE(src.add_block(blk));
    }
    const std::string json = src.serialize();
    const std::string ref = q("block_name") + ": " + q("P");
    const std::size_t def_p = json.find(q("name") + ": " + q("P"));
    ASSERT_TRUE(def_p != std::string::npos && json.find(ref) < def_p);
    CadDatabase ok;
    ASSERT_TRUE(deserialize_database(ok, json).ok);
    for (const char* to : {"GONE", "B"}) {
        CadDatabase db;
        const std::string before = db.serialize();
        const PersistenceResult r = deserialize_database(db, repl(json, ref, q("block_name") + ": " + q(to)));
        ASSERT_FALSE(r.ok);
        ASSERT_TRUE(r.error == PersistenceError::CorruptBlock);
        ASSERT_TRUE(r.message.find(to[0] == 'B' ? "itself" : "undefined") != std::string::npos);
        ASSERT_TRUE(db.serialize() == before);
    }
    return true;
}

// A value that names no definition of its block: CorruptBlock in a nested
// insert (blocks are read first), CorruptEntity in a model one.
TEST_CASE(Format_AttributeValueWithoutDefinition_RefusedOnLoad) {
    CadDatabase src;
    CadBlock p;
    p.name = "P";
    p.entities.push_back(CadEntity{});
    p.entities[0].become(EntityType::Line);
    p.entities[0].end_pt() = {4.0, 0.0};
    ASSERT_EQ(p.add_attribute_def({"NO", "", "", 0}), 1u);
    ASSERT_TRUE(src.add_block(p));
    CadBlock a;
    a.name = "A";
    a.entities.push_back(CadEntity{});
    a.entities[0].become(EntityType::Insert);
    a.entities[0].block_name() = "P";
    a.entities[0].attribute_values().push_back(AttributeValue{});
    a.entities[0].attribute_values()[0].tag_def_id = 1;
    ASSERT_TRUE(src.add_block(a) && src.add_entity(a.entities[0]) != 0);
    std::string json = src.serialize();
    const std::string ref = q("tagDefId") + ": 1";
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, repl(json, ref, q("tagDefId") + ": 9"));
    ASSERT_TRUE(!r.ok && r.error == PersistenceError::CorruptBlock);
    const std::size_t model = json.rfind(ref);
    ASSERT_TRUE(model != std::string::npos && model > json.find(ref));
    ASSERT_TRUE(corrupt(json.replace(model, ref.size(), q("tagDefId") + ": 9")));
    return true;
}
