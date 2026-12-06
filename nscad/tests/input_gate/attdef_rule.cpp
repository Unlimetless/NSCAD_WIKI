// NSCAD 2D CAD Kernel - attribute definition (ATTDEF) rule
//
// A block's attribute definitions were stored as given. A marker
// block MARK could carry a definition with an empty tag (lost on reload),
// two tags NO and no (find_attribute_def matches either), a tag with a
// space such as MARK NO (AutoCAD refuses spaces and exclamation marks in a
// tag), a tag longer than the 255-byte symbol name limit, a flag bit other
// than ATTRIB_CONST, ATTRIB_VERIFY and ATTRIB_PRESET, a NaN height (the
// document could no longer be saved) or an alignment the enum does not
// define. add_block and add_attribute_def now
// refuse such a definition with InvalidAttributeDef and change nothing. A
// tag keeps its letter case, and a height of 0 still means "not given".
//
// The loader skipped a definition with an empty tag or bad flags, set a
// negative height to 0 and clamped an unknown alignment to Left or
// Baseline. It now reads the values as stored and refuses such a file with
// CorruptBlock, using the same rule.
//
// Running example: marker block MARK on layer OUTLN.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr KernelError kBadDef = KernelError::InvalidAttributeDef;
constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
constexpr double Inf = std::numeric_limits<double>::infinity();

AttributeDef def(const std::string& tag, uint64_t id) {
    AttributeDef d{tag, "Mark no", "D-01", 0};
    d.id = id;
    d.text_height = 0.25;
    return d;
}

// MARK with a valid marker number definition NO (id 1) and one more.
CadBlock mark_with(const AttributeDef& extra) {
    CadBlock blk;
    blk.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {0.9, 0.0};
    blk.entities.push_back(leaf);
    blk.attribute_defs.push_back(def("NO", 1));
    blk.attribute_defs.push_back(extra);
    return blk;
}

// Definitions (id 2) that each break one rule.
std::vector<AttributeDef> bad_defs() {
    std::vector<AttributeDef> out;
    for (const char* tag : {"", "MARK NO", "NO!", " ", "!"}) {
        out.push_back(def(tag, 2));
    }
    out.push_back(def(std::string{"MARK"} + char{7}, 2));
    out.push_back(def(std::string{"MARK"} + char{0x7F}, 2));
    out.push_back(def(std::string(256, 'K'), 2));    // over 255 bytes
    for (const uint32_t f : {uint32_t{8}, uint32_t{1} << 31, ATTRIB_CONST | uint32_t{16}}) {
        AttributeDef d = def("EN", 2);
        d.flags = f;                                 // unknown flag bit
        out.push_back(d);
    }
    out.push_back(def("no", 2));     // NO ignoring case
    out.push_back(def("No", 2));
    for (const double h : {NaN, Inf, -Inf, -1.0, -0.001}) {
        AttributeDef d = def("EN", 2);
        d.text_height = h;
        out.push_back(d);
    }
    AttributeDef h3 = def("EN", 2);
    h3.text_halign = static_cast<TextHAlign>(3);
    out.push_back(h3);
    AttributeDef v4 = def("EN", 2);
    v4.text_valign = static_cast<TextVAlign>(4);
    out.push_back(v4);
    AttributeDef p0 = def("EN", 2);
    p0.prompt = std::string{"Mark"} + char{0} + "no";
    out.push_back(p0);
    AttributeDef d0 = def("EN", 2);
    d0.default_value = std::string(1, char{0});
    out.push_back(d0);
    return out;
}

bool add_block_refused(const CadBlock& blk, KernelError expected) {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const std::size_t depth = db.undo_depth();
    ASSERT_FALSE(db.add_block(blk));
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_FALSE(db.has_block("MARK"));
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

std::string quoted(const std::string& s) {
    return std::string(1, '"') + s + '"';
}

// A saved plan with block MARK: definitions NO (id 1) and EN (id 2).
std::string saved_mark_plan() {
    CadDatabase db;
    CadBlock blk = mark_with(def("EN", 2));
    (void)db.add_block(blk);
    return serialize_database(db);
}

// Replaces the value of a field of the definition whose tag is tag.
std::string with_def_field(const std::string& json, const std::string& tag,
                           const std::string& field, const std::string& value) {
    std::string out = json;
    std::size_t rec = out.find(quoted("attributeDefs"));
    if (rec == std::string::npos) return out;
    rec = out.find(quoted("tag") + ": " + quoted(tag), rec);
    if (rec == std::string::npos) return out;
    // The id key comes before the tag key in a record.
    const std::size_t begin = out.rfind('{', rec);
    const std::string key = quoted(field) + ": ";
    const std::size_t at = out.find(key, begin);
    if (at == std::string::npos) return out;
    const std::size_t start = at + key.size();
    std::size_t end = start;
    while (end < out.size() && out[end] != ',' && out[end] >= ' ') ++end;
    out.replace(start, end - start, value);
    return out;
}

bool load_refused(const std::string& json, PersistenceError expected) {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, expected);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

} // namespace

TEST_CASE(AddBlock_BadAttributeDefRefused) {
    for (const AttributeDef& bad : bad_defs()) {
        ASSERT_TRUE(add_block_refused(mark_with(bad), kBadDef));
    }
    return true;
}

TEST_CASE(AddBlock_IdRuleStillFirst) {
    // A repeated id is still InvalidAttributeDefId, even with a bad tag.
    ASSERT_TRUE(add_block_refused(mark_with(def("MARK NO", 1)),
                                  KernelError::InvalidAttributeDefId));
    return true;
}

TEST_CASE(AddAttributeDef_BadDefRefused) {
    for (const AttributeDef& bad : bad_defs()) {
        CadBlock blk;
        blk.name = "MARK";
        ASSERT_EQ(blk.add_attribute_def(def("NO", 0)), uint64_t{1});
        KernelError err = KernelError::None;
        ASSERT_EQ(blk.add_attribute_def(bad, err), uint64_t{0});
        ASSERT_EQ(err, kBadDef);
        ASSERT_EQ(blk.attribute_def_count(), std::size_t{1});
        // No id was used: the next valid definition gets id 2.
        ASSERT_EQ(blk.add_attribute_def(def("EN", 0), err), uint64_t{2});
        ASSERT_EQ(err, KernelError::None);
    }
    return true;
}

TEST_CASE(ValidAttributeDefsStillAccepted) {
    CadDatabase db;
    CadBlock blk = mark_with(def("Mark_No", 2));    // case is kept
    AttributeDef zero = def("THICKNESS", 3);
    zero.text_height = 0.0;                         // not given
    blk.attribute_defs.push_back(zero);
    AttributeDef top = def("OPEN-NO#1", 4);
    top.text_halign = TextHAlign::Right;
    top.text_valign = TextVAlign::Top;
    top.prompt = "Mark no to type!";                // the prompt may hold both
    blk.attribute_defs.push_back(top);
    // A UTF-8 tag (TAG with a dotted capital I, bytes C4 B0) is accepted.
    const std::string utf8_tag = std::string{"TAG"} + static_cast<char>(0xC4) +
                                 static_cast<char>(0xB0) + "_NO";
    blk.attribute_defs.push_back(def(utf8_tag, 5));
    AttributeDef longest = def(std::string(255, 'K'), 6);    // the limit
    longest.flags = ATTRIB_CONST | ATTRIB_VERIFY | ATTRIB_PRESET;
    blk.attribute_defs.push_back(longest);
    ASSERT_TRUE(db.add_block(blk));
    CadDatabase back;
    ASSERT_TRUE(deserialize_database(back, serialize_database(db)).ok);
    const CadBlock* mark = back.get_block("MARK");
    ASSERT_TRUE(mark != nullptr);
    ASSERT_EQ(mark->attribute_def_count(), std::size_t{6});
    ASSERT_EQ(mark->get_attribute_def(6)->flags, ATTRIB_CONST | ATTRIB_VERIFY | ATTRIB_PRESET);
    ASSERT_TRUE(mark->get_attribute_def(2).has_value());
    ASSERT_EQ(mark->get_attribute_def(2)->tag, std::string{"Mark_No"});
    return true;
}

struct BadField {
    const char* tag;
    const char* field;
    std::string value;
};

TEST_CASE(Load_BadAttributeDefRefused) {
    const std::string plan = saved_mark_plan();
    const std::string bell = quoted(std::string{"MARK"} + char{92} + "u0007");
    const std::string nul = quoted(std::string{"Mark"} + char{92} + "u0000");
    const std::vector<BadField> cases = {
        {"NO", "tag", quoted("")},            // used to be dropped on load
        {"NO", "tag", "5"},                   // not a string
        {"NO", "tag", quoted("MARK NO")},
        {"NO", "tag", quoted("NO!")},
        {"NO", "tag", bell},
        {"EN", "tag", quoted("no")},          // NO ignoring case
        {"NO", "height", "-1.0"},             // used to load as 0
        {"NO", "height", "-0.001"},
        {"NO", "halign", "3"},                // used to load as Left
        {"NO", "halign", "-1"},
        {"NO", "halign", "1.5"},
        {"NO", "halign", "300"},
        {"NO", "valign", "4"},                // used to load as Baseline
        {"NO", "prompt", nul},
        {"EN", "default_value", nul},
        {"NO", "flags", "-1"},                // used to be dropped on load
        {"NO", "flags", "8"},                 // unknown flag bit
        {"EN", "flags", "4294967295"},
        {"NO", "tag", quoted(std::string(256, 'K'))},
    };
    for (const BadField& c : cases) {
        const std::string json = with_def_field(plan, c.tag, c.field, c.value);
        ASSERT_TRUE(json != plan);
        ASSERT_TRUE(load_refused(json, PersistenceError::CorruptBlock));
    }
    // JSON has no NaN and the parser refuses a number that overflows.
    ASSERT_TRUE(load_refused(with_def_field(plan, "NO", "height", "1e400"),
                             PersistenceError::InvalidJson));
    return true;
}

TEST_CASE(Load_NonObjectAttributeDefRefused) {
    std::string plan = saved_mark_plan();
    const std::string key = quoted("attributeDefs") + ": [";
    const std::size_t at = plan.find(key);
    ASSERT_TRUE(at != std::string::npos);
    plan.insert(at + key.size(), " 7,");
    ASSERT_TRUE(load_refused(plan, PersistenceError::CorruptBlock));
    return true;
}

TEST_CASE(Load_ValidAttributeDefsStillLoad) {
    const std::string plan = saved_mark_plan();
    for (const char* flags : {"0", "1", "7"}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, with_def_field(plan, "NO", "flags", flags)).ok);
    }
    CadDatabase longest;
    ASSERT_TRUE(deserialize_database(
        longest, with_def_field(plan, "NO", "tag", quoted(std::string(255, 'K')))).ok);
    for (const char* height : {"0", "0.0", "0.25"}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, with_def_field(plan, "NO", "height", height)).ok);
        const CadBlock* mark = db.get_block("MARK");
        ASSERT_TRUE(mark != nullptr);
        ASSERT_EQ(mark->attribute_def_count(), std::size_t{2});
    }
    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, with_def_field(plan, "NO", "tag", quoted("Mark_No"))).ok);
    ASSERT_TRUE(db.get_block("MARK") != nullptr);
    ASSERT_EQ(db.get_block("MARK")->get_attribute_def(1)->tag, std::string{"Mark_No"});
    return true;
}
