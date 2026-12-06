// NSCAD 2D CAD Kernel - entity common fields and enums
//
// entity_error() checked the geometry of an entity but not the
// fields every type carries. A line on OUTLN with color 0xFF000000 was
// stored and passed to renderers as is, a line weight of -7 resolved
// silently as BYLAYER, and an infinite line weight was stored and made the
// document unsavable. Such a color or line weight is now refused with
// InvalidEntityProperty (43) by every path that runs entity_error(), and a
// saved file that carries one is refused with CorruptEntity, or CorruptBlock
// for a block entity. Entities with the default fields stay valid.
//
// An entity type is the payload alternative, so a value outside Line..MText
// is not stored: the entity stays what it was. A file that names an unknown
// type is still refused on load. A dimension type, ordinate axis, text
// alignment or hatch rule the enum does not define, or an unknown hatch flag
// bit, is refused with InvalidEntityProperty, and the loader refuses the
// same values with CorruptEntity instead of mapping an unknown alignment or
// axis to a default.
//
// Running example: lines on layer OUTLN, marker block MARK.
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

void add_outln(CadDatabase& db) {
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
}

CadEntity segment() {
    CadEntity e;
    e.become(EntityType::Line);
    e.layer = "OUTLN";
    e.start_pt() = {0.0, 0.0};
    e.end_pt() = {5.0, 0.0};
    return e;
}

// Copies of a line that each break the color or the line weight rule.
std::vector<CadEntity> bad_segments() {
    std::vector<CadEntity> out;
    const uint32_t colors[] = {0xFF000000u, 0x01000000u, 0xFFFFFFFDu};
    for (const uint32_t c : colors) {
        CadEntity e = segment();
        e.color_rgb = c;
        out.push_back(e);
    }
    const double weights[] = {-7.0, -3.0, -0.5, 2.12, 1e300,
                              std::numeric_limits<double>::infinity(),
                              -std::numeric_limits<double>::infinity(),
                              std::numeric_limits<double>::quiet_NaN()};
    for (const double w : weights) {
        CadEntity e = segment();
        e.line_weight = w;
        out.push_back(e);
    }
    return out;
}

// Adds the entity inside a transaction. The refusal must leave the table and the
// journal empty, and the document must stay savable.
bool add_refused(const CadEntity& bad, KernelError expected) {
    CadDatabase db;
    add_outln(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.add_entity(bad), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_FALSE(db.serialize().empty());
    return true;
}

std::string quoted(const std::string& text) {
    const char q = '"';
    return q + text + q;
}

// The JSON text with the value of a field in the first entity record of
// the given type replaced (the new value is JSON text). The value ends at
// the next comma or at the line end.
std::string with_entity_field(const std::string& json, const std::string& type,
                              const std::string& field, const std::string& value) {
    std::string out = json;
    const std::size_t rec = out.find(quoted("type") + ": " + quoted(type));
    if (rec == std::string::npos) return out;
    const std::string key = quoted(field) + ": ";
    const std::size_t at = out.find(key, rec);
    if (at == std::string::npos) return out;
    const std::size_t start = at + key.size();
    std::size_t end = start;
    while (end < out.size() && out[end] != ',' && out[end] >= ' ') ++end;
    out.replace(start, end - start, value);
    return out;
}

// Loads the JSON text into a database that already holds a drawing; the open
// drawing must be unchanged when the load is refused.
bool load_refused(const std::string& json, PersistenceError expected) {
    CadDatabase db;
    add_outln(db);
    (void)db.add_entity(segment());
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, expected);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

// A saved plan with one line on OUTLN.
std::string saved_segment_plan() {
    CadDatabase db;
    add_outln(db);
    (void)db.add_entity(segment());
    return serialize_database(db);
}

// A saved plan with block MARK (one line) and no top-level entity.
std::string saved_block_plan() {
    CadDatabase db;
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf = segment();
    leaf.layer = "0";
    mark.entities.push_back(leaf);
    (void)db.add_block(mark);
    return serialize_database(db);
}

CadEntity note() {
    CadEntity t;
    t.become(EntityType::Text);
    t.layer = "OUTLN";
    t.insert_pt() = {1.0, 1.0};
    t.text_value() = "D1";
    t.text_height() = 0.25;
    return t;
}

CadEntity ordinate_dim() {
    CadEntity d;
    d.become(EntityType::Dimension);
    d.layer = "OUTLN";
    d.origin1() = {0.0, 0.0};
    d.origin2() = {5.0, 0.0};
    d.dim_p1() = {0.0, 2.0};
    d.dim_p2() = {5.0, 2.0};
    d.dim_type() = DimensionType::Ordinate;
    return d;
}

CadEntity area_hatch() {
    CadEntity h;
    h.become(EntityType::Hatch);
    h.layer = "OUTLN";
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}, {0.0, 5.0}};
    h.hatch().boundary_loops.push_back(loop);
    return h;
}

// A text, a dimension and a hatch whose enum fields each name no value.
std::vector<CadEntity> bad_enums() {
    std::vector<CadEntity> out;
    CadEntity t = note();
    t.text_halign() = static_cast<TextHAlign>(9);
    out.push_back(t);
    t = note();
    t.text_valign() = static_cast<TextVAlign>(4);
    out.push_back(t);
    t.become(EntityType::MText);
    t.layer = "OUTLN";
    t.insert_pt() = {1.0, 1.0};
    t.text_value() = "D1";
    t.text_height() = 0.25;
    t.text_halign() = static_cast<TextHAlign>(3);
    out.push_back(t);
    CadEntity d = ordinate_dim();
    d.dim_type() = static_cast<DimensionType>(99);
    out.push_back(d);
    d = ordinate_dim();
    d.dim_type() = DimensionType::Aligned;
    d.ordinate_axis() = static_cast<OrdinateAxis>(5);
    out.push_back(d);
    CadEntity h = area_hatch();
    h.hatch().rule = static_cast<HatchRule>(9);
    out.push_back(h);
    const HatchFlags flags[] = {255u, 8u, 0x80000000u};
    for (const HatchFlags f : flags) {
        h = area_hatch();
        h.hatch().flags = f;
        out.push_back(h);
    }
    return out;
}

// A saved plan with a text, an ordinate dimension and a hatch on OUTLN.
std::string saved_enum_plan() {
    CadDatabase db;
    add_outln(db);
    (void)db.add_entity(note());
    (void)db.add_entity(ordinate_dim());
    (void)db.add_entity(area_hatch());
    return serialize_database(db);
}

} // namespace

TEST_CASE(AddEntity_BadColorOrLineWeightRefused) {
    for (const CadEntity& bad : bad_segments()) {
        ASSERT_TRUE(add_refused(bad, KernelError::InvalidEntityProperty));
    }
    CadDatabase db;
    add_outln(db);
    ASSERT_EQ(db.add_line({0.0, 0.0}, {5.0, 0.0}, "OUTLN", 0xFF000000u), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    ASSERT_EQ(db.size(), std::size_t{0});
    return true;
}

TEST_CASE(UpdateEntity_BadFieldKeepsEntity) {
    CadDatabase db;
    add_outln(db);
    const uint64_t id = db.add_entity(segment());
    ASSERT_TRUE(id != 0);
    for (CadEntity bad : bad_segments()) {
        bad.id = id;
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_FALSE(db.update_entity(bad));
        ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_EQ(db.get_entity(id)->color_rgb, COLOR_BYLAYER);
        ASSERT_NEAR(db.get_entity(id)->line_weight, LINEWEIGHT_BYLAYER, 0.0);
    }
    ASSERT_FALSE(db.serialize().empty());
    return true;
}

TEST_CASE(AddBlock_BadEntityFieldRefused) {
    for (const CadEntity& bad : bad_segments()) {
        CadDatabase db;
        CadBlock mark;
        mark.name = "MARK";
        CadEntity leaf = bad;
        leaf.layer = "0";
        mark.entities.push_back(leaf);
        ASSERT_FALSE(db.add_block(mark));
        ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
        ASSERT_TRUE(db.get_block("MARK") == nullptr);
    }
    return true;
}

TEST_CASE(EdgeFieldValuesAcceptedAndRoundTrip) {
    CadDatabase db;
    add_outln(db);
    const uint32_t colors[] = {0x000000u, 0xFFFFFFu, COLOR_BYLAYER, COLOR_BYBLOCK};
    for (const uint32_t c : colors) {
        CadEntity e = segment();
        e.color_rgb = c;
        ASSERT_TRUE(db.add_entity(e) != 0);
    }
    const double weights[] = {0.0, 2.11, LINEWEIGHT_BYLAYER, LINEWEIGHT_BYBLOCK};
    for (const double w : weights) {
        CadEntity e = segment();
        e.line_weight = w;
        ASSERT_TRUE(db.add_entity(e) != 0);
    }
    const std::string json = serialize_database(db);
    ASSERT_FALSE(json.empty());
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_EQ(serialize_database(loaded), json);
    return true;
}

TEST_CASE(Load_BadEntityFieldRefused) {
    const std::string plan = saved_segment_plan();
    const std::string colors[] = {"4278190080", "16777216", "4294967293"};
    for (const std::string& value : colors) {
        ASSERT_TRUE(load_refused(with_entity_field(plan, "Line", "color_rgb", value),
                                 PersistenceError::CorruptEntity));
    }
    const std::string weights[] = {"-7.0", "-3.0", "2.12", "1e300"};
    for (const std::string& value : weights) {
        ASSERT_TRUE(load_refused(with_entity_field(plan, "Line", "line_weight", value),
                                 PersistenceError::CorruptEntity));
    }
    return true;
}

TEST_CASE(Load_BadBlockEntityFieldRefused) {
    const std::string plan = saved_block_plan();
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Line", "color_rgb", "4278190080"),
                             PersistenceError::CorruptBlock));
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Line", "line_weight", "-7.0"),
                             PersistenceError::CorruptBlock));
    return true;
}

TEST_CASE(AddEntity_UnknownTypeRefused) {
    CadDatabase db;
    add_outln(db);
    const unsigned types[] = {11u, 77u, 255u};
    for (const unsigned t : types) {
        CadEntity e = segment();
        e.become(static_cast<EntityType>(t));
        ASSERT_TRUE(e.type() == EntityType::Line);
        ASSERT_TRUE(e.end_pt().nearly_equals(Point2D{5.0, 0.0}));
        const uint64_t id = db.add_entity(e);
        ASSERT_TRUE(id != 0u);
        ASSERT_TRUE(db.get_entity(id)->type() == EntityType::Line);
    }
    return true;
}

TEST_CASE(AddEntity_UnknownEnumValueRefused) {
    for (const CadEntity& bad : bad_enums()) {
        ASSERT_TRUE(add_refused(bad, KernelError::InvalidEntityProperty));
    }
    return true;
}

TEST_CASE(LastEnumValuesAcceptedAndRoundTrip) {
    CadDatabase db;
    add_outln(db);
    CadEntity t = note();
    t.text_halign() = TextHAlign::Right;
    t.text_valign() = TextVAlign::Top;
    ASSERT_TRUE(db.add_entity(t) != 0);
    CadEntity d = ordinate_dim();
    d.ordinate_axis() = OrdinateAxis::Y;
    ASSERT_TRUE(db.add_entity(d) != 0);
    CadEntity h = area_hatch();
    h.hatch().rule = HatchRule::NonZeroWinding;
    h.hatch().flags = HATCH_SOLID | HATCH_ASSOCIATIVE | HATCH_DOUBLE;
    ASSERT_TRUE(db.add_entity(h) != 0);
    const std::string json = serialize_database(db);
    ASSERT_FALSE(json.empty());
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_EQ(serialize_database(loaded), json);
    return true;
}

TEST_CASE(Load_UnknownTypeOrEnumRefused) {
    const std::string plan = saved_segment_plan();
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Line", "type", quoted("77")),
                             PersistenceError::CorruptEntity));
    const std::string enums = saved_enum_plan();
    struct Case { const char* type; const char* field; const char* value; };
    const Case cases[] = {
        {"Text", "halign", "9"},
        {"Text", "valign", "7"},
        {"Dimension", "dim_type", "200"},
        {"Dimension", "ordinate_axis", "7"},
        {"Hatch", "rule", "9"},
        {"Hatch", "flags", "255"},
    };
    for (const Case& c : cases) {
        ASSERT_TRUE(load_refused(with_entity_field(enums, c.type, c.field, c.value),
                                 PersistenceError::CorruptEntity));
    }
    return true;
}
