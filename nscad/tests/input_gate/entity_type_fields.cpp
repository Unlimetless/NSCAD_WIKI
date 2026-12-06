// NSCAD 2D CAD Kernel - per-type numeric fields
//
// The Dimension case of entity_error() checked the points of a
// dimension but not the numbers beside them. A OUTLN length dimension with
// a NaN rotation or measured value, or an ordinate dimension with a NaN
// datum, was stored and made the document unsavable, and a text height of
// -5 was stored and drawn with the style height. Such a dimension is now
// refused (InvalidCoordinates, CoordinateOutOfRange, InvalidEntityProperty
// or InvalidTextHeight) by every path that runs entity_error(), and a saved
// file that carries one is refused with CorruptEntity, or CorruptBlock for
// a block entity. A text height of 0 still means the style height.
//
// A MARK insert with an attribute value at a NaN text point was stored and
// made the document unsavable, and values with definition id 0 or two
// values for one definition were stored too. A Text or MText with an empty
// string was stored although it drew nothing. Such an insert is now refused
// with InvalidCoordinates, CoordinateOutOfRange, InvalidEntityId or
// InvalidEntityProperty, an empty text with InvalidEntityProperty, and the
// loader refuses the same values. Whether a definition id names a
// definition of the block is not checked (an orphan value stays valid).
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

constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
constexpr double Inf = std::numeric_limits<double>::infinity();

void add_outln(CadDatabase& db) {
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
}

// A 5 m line length dimension on OUTLN, with the measured value stored.
CadEntity length_dim() {
    CadEntity d;
    d.become(EntityType::Dimension);
    d.layer = "OUTLN";
    d.origin1() = {0.0, 0.0};
    d.origin2() = {5.0, 0.0};
    d.dim_p1() = {0.0, 2.0};
    d.dim_p2() = {5.0, 2.0};
    d.measured_value() = 5.0;
    return d;
}

CadEntity ordinate_dim() {
    CadEntity d = length_dim();
    d.dim_type() = DimensionType::Ordinate;
    d.ordinate_datum() = {0.0, 0.0};
    return d;
}

struct BadDim {
    CadEntity entity;
    KernelError error;
};

// Dimensions that each break one numeric rule, with the error they get.
std::vector<BadDim> bad_dims() {
    std::vector<BadDim> out;
    for (const double r : {NaN, Inf, -Inf}) {
        CadEntity d = length_dim();
        d.rotation_rad() = r;
        out.push_back({d, KernelError::InvalidCoordinates});
    }
    for (const double m : {NaN, Inf}) {
        CadEntity d = length_dim();
        d.measured_value() = m;
        out.push_back({d, KernelError::InvalidEntityProperty});
    }
    for (const double h : {-5.0, -0.001, NaN, Inf}) {
        CadEntity d = length_dim();
        d.text_height() = h;
        out.push_back({d, KernelError::InvalidTextHeight});
    }
    CadEntity d = ordinate_dim();
    d.ordinate_datum() = {NaN, 0.0};
    out.push_back({d, KernelError::InvalidCoordinates});
    d = ordinate_dim();
    d.ordinate_datum() = {0.0, 2e8};
    out.push_back({d, KernelError::CoordinateOutOfRange});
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
// the next comma or at the line end, so for a point only the x part and
// its opening bracket are replaced.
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
    (void)db.add_entity(length_dim());
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, expected);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

// A saved plan with an ordinate dimension on OUTLN.
std::string saved_dim_plan() {
    CadDatabase db;
    add_outln(db);
    (void)db.add_entity(ordinate_dim());
    return serialize_database(db);
}

// A saved plan with block MARK (one dimension) and no top-level entity.
std::string saved_block_dim_plan() {
    CadDatabase db;
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf = ordinate_dim();
    leaf.layer = "0";
    mark.entities.push_back(leaf);
    (void)db.add_block(mark);
    return serialize_database(db);
}

// Block MARK with the marker number and space definitions (ids 1 and 2).
CadBlock mark_block() {
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.9, 0.0};
    mark.entities.push_back(leaf);
    (void)mark.add_attribute_def({"NO", "Open number", "1", 0});
    (void)mark.add_attribute_def({"AREA", "Area", "", 0});
    return mark;
}

AttributeValue attribute(uint64_t def_id, const std::string& value, Point2D at) {
    AttributeValue av;
    av.tag_def_id = def_id;
    av.value = value;
    av.text_point = at;
    return av;
}

// A MARK insert on OUTLN with values for both definitions.
CadEntity marker() {
    CadEntity i;
    i.become(EntityType::Insert);
    i.layer = "OUTLN";
    i.block_name() = "MARK";
    i.insert_pt() = {2.0, 0.0};
    i.attribute_values().push_back(attribute(1, "D1", {0.4, 0.3}));
    i.attribute_values().push_back(attribute(2, "WC", {0.4, -0.3}));
    return i;
}

CadEntity label(EntityType type, const std::string& text) {
    CadEntity t;
    t.become(type);
    t.layer = "OUTLN";
    t.insert_pt() = {1.0, 1.0};
    t.text_value() = text;
    t.text_height() = 0.25;
    return t;
}

// Inserts and texts that each break one rule, with the error they get.
std::vector<BadDim> bad_inserts_and_texts() {
    std::vector<BadDim> out;
    CadEntity i = marker();
    i.attribute_values()[1].text_point = {NaN, 0.0};
    out.push_back({i, KernelError::InvalidCoordinates});
    i = marker();
    i.attribute_values()[0].text_point = {0.0, 2e8};
    out.push_back({i, KernelError::CoordinateOutOfRange});
    i = marker();
    i.attribute_values()[1].tag_def_id = 0;
    out.push_back({i, KernelError::InvalidEntityId});
    i = marker();
    i.attribute_values()[1].tag_def_id = 1;
    out.push_back({i, KernelError::InvalidEntityProperty});
    // A long list (checked on a sorted copy) whose last id repeats an early one.
    i = marker();
    for (uint64_t k = 3; k <= 40; ++k) {
        i.attribute_values().push_back(attribute(k, "", {0.0, 0.0}));
    }
    i.attribute_values().push_back(attribute(7, "", {0.0, 0.0}));
    out.push_back({i, KernelError::InvalidEntityProperty});
    out.push_back({label(EntityType::Text, ""), KernelError::InvalidEntityProperty});
    out.push_back({label(EntityType::MText, ""), KernelError::InvalidEntityProperty});
    return out;
}

void add_mark(CadDatabase& db) {
    add_outln(db);
    (void)db.add_block(mark_block());
}

bool add_refused_with_mark(const CadEntity& bad, KernelError expected) {
    CadDatabase db;
    add_mark(db);
    const std::string before = serialize_database(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.add_entity(bad), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

// A saved plan with block MARK, a marker insert and a text on OUTLN.
std::string saved_marker_plan() {
    CadDatabase db;
    add_mark(db);
    (void)db.add_entity(marker());
    (void)db.add_entity(label(EntityType::Text, "D1"));
    (void)db.add_entity(label(EntityType::MText, "WC"));
    return serialize_database(db);
}

// A saved plan with block PLAN holding a text and a nested marker insert.
std::string saved_nested_plan() {
    CadDatabase db;
    add_mark(db);
    CadBlock plan;
    plan.name = "PLAN";
    CadEntity t = label(EntityType::Text, "D1");
    t.layer = "0";
    plan.entities.push_back(t);
    CadEntity i = marker();
    i.layer = "0";
    plan.entities.push_back(i);
    (void)db.add_block(plan);
    return serialize_database(db);
}

} // namespace

TEST_CASE(AddEntity_BadDimensionNumberRefused) {
    for (const BadDim& bad : bad_dims()) {
        ASSERT_TRUE(add_refused(bad.entity, bad.error));
    }
    return true;
}

TEST_CASE(UpdateEntity_BadDimensionNumberKeepsEntity) {
    CadDatabase db;
    add_outln(db);
    const uint64_t id = db.add_entity(ordinate_dim());
    ASSERT_TRUE(id != 0);
    const std::string before = serialize_database(db);
    for (BadDim bad : bad_dims()) {
        bad.entity.id = id;
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_FALSE(db.update_entity(bad.entity));
        ASSERT_EQ(db.last_error(), bad.error);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_EQ(serialize_database(db), before);
    }
    return true;
}

TEST_CASE(AddBlock_BadDimensionNumberRefused) {
    for (const BadDim& bad : bad_dims()) {
        CadDatabase db;
        CadBlock mark;
        mark.name = "MARK";
        CadEntity leaf = bad.entity;
        leaf.layer = "0";
        mark.entities.push_back(leaf);
        ASSERT_FALSE(db.add_block(mark));
        ASSERT_EQ(db.last_error(), bad.error);
        ASSERT_TRUE(db.get_block("MARK") == nullptr);
    }
    return true;
}

TEST_CASE(DimensionDefaultsAcceptedAndRoundTrip) {
    CadDatabase db;
    add_outln(db);
    // The defaults: text height 0 (the style height), rotation 0, measured 0.
    CadEntity d = length_dim();
    d.measured_value() = 0.0;
    ASSERT_TRUE(db.add_entity(d) != 0);
    d = ordinate_dim();
    d.text_height() = 2.5;
    d.rotation_rad() = -1.5;
    d.ordinate_datum() = {-1e7, 1e7};
    ASSERT_TRUE(db.add_entity(d) != 0);
    ASSERT_TRUE(db.add_dimension({0.0, 0.0}, {5.0, 0.0}, {2.5, 1.0}) != 0);
    const std::string json = serialize_database(db);
    ASSERT_FALSE(json.empty());
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_EQ(serialize_database(loaded), json);
    return true;
}

TEST_CASE(Load_BadDimensionNumberRefused) {
    const std::string plan = saved_dim_plan();
    struct Case { const char* field; const char* value; };
    const Case cases[] = {
        {"text_height", "-5.0"},
        {"text_height", "-0.001"},
        {"ordinate_datum", "[2e8"},
        {"ordinate_datum", "[-2e8"},
    };
    for (const Case& c : cases) {
        ASSERT_TRUE(load_refused(with_entity_field(plan, "Dimension", c.field, c.value),
                                 PersistenceError::CorruptEntity));
    }
    // JSON has no NaN, and the parser already refuses a number that
    // overflows to infinity, so a rotation or measured value cannot load
    // as a non-finite value.
    for (const char* field : {"rotation_rad", "measured_value"}) {
        ASSERT_TRUE(load_refused(with_entity_field(plan, "Dimension", field, "1e400"),
                                 PersistenceError::InvalidJson));
    }
    return true;
}

TEST_CASE(Load_BadBlockDimensionRefused) {
    const std::string plan = saved_block_dim_plan();
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Dimension", "text_height", "-5.0"),
                             PersistenceError::CorruptBlock));
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Dimension", "ordinate_datum", "[2e8"),
                             PersistenceError::CorruptBlock));
    return true;
}

TEST_CASE(AddEntity_BadAttributeValueOrEmptyTextRefused) {
    for (const BadDim& bad : bad_inserts_and_texts()) {
        ASSERT_TRUE(add_refused_with_mark(bad.entity, bad.error));
    }
    CadDatabase db;
    add_outln(db);
    ASSERT_EQ(db.add_text({1.0, 1.0}, "", 0.25), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    ASSERT_EQ(db.add_mtext({1.0, 1.0}, "", 0.25, 4.0), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    ASSERT_EQ(db.size(), std::size_t{0});
    return true;
}

TEST_CASE(UpdateEntity_BadAttributeValueOrEmptyTextKeepsEntity) {
    CadDatabase db;
    add_mark(db);
    const uint64_t ins = db.add_entity(marker());
    const uint64_t text = db.add_entity(label(EntityType::Text, "D1"));
    const uint64_t mtext = db.add_entity(label(EntityType::MText, "WC"));
    ASSERT_TRUE(ins != 0 && text != 0 && mtext != 0);
    const std::string before = serialize_database(db);
    for (BadDim bad : bad_inserts_and_texts()) {
        bad.entity.id = bad.entity.type() == EntityType::Insert ? ins
                      : bad.entity.type() == EntityType::Text ? text : mtext;
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_FALSE(db.update_entity(bad.entity));
        ASSERT_EQ(db.last_error(), bad.error);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_EQ(serialize_database(db), before);
    }
    return true;
}

TEST_CASE(AddBlock_BadAttributeValueOrEmptyTextRefused) {
    for (const BadDim& bad : bad_inserts_and_texts()) {
        CadDatabase db;
        CadBlock plan;
        plan.name = "PLAN";
        CadEntity leaf = bad.entity;
        leaf.layer = "0";
        plan.entities.push_back(leaf);
        ASSERT_FALSE(db.add_block(plan));
        ASSERT_EQ(db.last_error(), bad.error);
        ASSERT_TRUE(db.get_block("PLAN") == nullptr);
    }
    return true;
}

TEST_CASE(AttributeValuesAndTextAcceptedAndRoundTrip) {
    CadDatabase db;
    add_mark(db);
    ASSERT_TRUE(db.add_entity(marker()) != 0);
    // No values, a far text point and a long list of distinct ids.
    // An id the block does not define (999) is refused.
    CadEntity i = marker();
    i.attribute_values().clear();
    ASSERT_TRUE(db.add_entity(i) != 0);
    i.attribute_values().push_back(attribute(1, "X", {1e7, -1e7}));
    ASSERT_TRUE(db.add_entity(i) != 0);
    i.attribute_values()[0].tag_def_id = 999;
    ASSERT_EQ(db.add_entity(i), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    CadBlock list = mark_block();
    list.name = "LISTE";
    for (uint64_t k = 3; k <= 40; ++k) {
        ASSERT_EQ(list.add_attribute_def({"T" + std::to_string(k), "", "", 0}), k);
    }
    ASSERT_TRUE(db.add_block(list));
    i = marker();
    i.block_name() = "LISTE";
    for (uint64_t k = 40; k >= 3; --k) {
        i.attribute_values().push_back(attribute(k, "", {0.0, 0.0}));
    }
    ASSERT_TRUE(db.add_entity(i) != 0);
    ASSERT_TRUE(db.add_entity(label(EntityType::Text, " ")) != 0);
    ASSERT_TRUE(db.add_text({0.0, 0.0}, "D1", 0.25) != 0);
    ASSERT_TRUE(db.add_mtext({0.0, 0.0}, "WC", 0.25, 4.0) != 0);
    const std::string json = serialize_database(db);
    ASSERT_FALSE(json.empty());
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_EQ(serialize_database(loaded), json);
    return true;
}

TEST_CASE(Load_BadAttributeValueOrEmptyTextRefused) {
    const std::string plan = saved_marker_plan();
    struct Case { const char* type; const char* field; std::string value; };
    const Case cases[] = {
        {"Insert", "tagDefId", "0"},
        {"Insert", "tagDefId", "2"},
        {"Insert", "textPoint", "[2e8"},
        {"Text", "text", quoted("")},
        {"MText", "text", quoted("")},
    };
    for (const Case& c : cases) {
        ASSERT_TRUE(load_refused(with_entity_field(plan, c.type, c.field, c.value),
                                 PersistenceError::CorruptEntity));
    }
    return true;
}

TEST_CASE(Load_BadBlockAttributeValueOrEmptyTextRefused) {
    const std::string plan = saved_nested_plan();
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Text", "text", quoted("")),
                             PersistenceError::CorruptBlock));
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Insert", "tagDefId", "0"),
                             PersistenceError::CorruptBlock));
    ASSERT_TRUE(load_refused(with_entity_field(plan, "Insert", "textPoint", "[2e8"),
                             PersistenceError::CorruptBlock));
    return true;
}
