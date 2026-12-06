// NSCAD 2D CAD Kernel - dimension entity field rules
//
// A Dimension entity caches the precision and unit suffix of its style, so
// the same rule holds there: a precision above 6 or a suffix with a C0
// control character or DEL is InvalidEntityProperty on add and update, a
// text height above MAX_COORDINATE is InvalidTextHeight (0 still means the
// style height), and each is CorruptEntity on load (through entity_error).
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstddef>
#include <string>

using namespace nscad::kernel;

namespace {

std::string quoted(const std::string& s) {
    return std::string(1, '"') + s + std::string(1, '"');
}

// Replaces the value of the first key at or after from, up to the next
// comma or line end. Returns the input unchanged if the key is absent.
std::string set_field(std::string json, const std::string& key, const std::string& value,
                      std::size_t from = 0) {
    const std::string k = quoted(key) + ": ";
    const std::size_t p = json.find(k, from);
    if (p == std::string::npos) {
        return json;
    }
    const std::size_t v = p + k.size();
    const char ends[] = {',', static_cast<char>(10), 0};  // comma or LF
    const std::size_t e = json.find_first_of(ends, v);
    json.replace(v, e - v, value);
    return json;
}

// A JSON escape for a control character, built without a backslash in
// the source: "u00" plus two hex digits after a reverse solidus (92).
std::string json_escape(const std::string& hex2) {
    return std::string(1, static_cast<char>(92)) + "u00" + hex2;
}

// The JSON of a database holding one dimension (and its named style).
std::string doc_with_dimension() {
    CadDatabase db;
    DimStyle s;
    s.name = "P7";
    return Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0, s) != 0u ? db.serialize()
                                                                                 : std::string();
}

} // namespace

TEST_CASE(Entity_CachedFields_Refused) {
    CadDatabase db;
    const auto id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0);
    ASSERT_TRUE(id != 0u);
    CadEntity bad = *db.get_entity(id);
    bad.dim_precision() = 7;
    ASSERT_FALSE(db.update_entity(bad));
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    bad.id = 0;
    ASSERT_EQ(db.add_entity(bad), 0u);
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    bad.dim_precision() = 6;
    bad.dim_unit_suffix() = std::string("m") + std::string(1, static_cast<char>(0x0A));
    ASSERT_EQ(db.add_entity(bad), 0u);
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    bad.dim_unit_suffix() = " m";
    ASSERT_TRUE(db.add_entity(bad) != 0u);
    return true;
}

TEST_CASE(Entity_TextHeight_AboveEnvelope_Refused) {
    CadDatabase db;
    const auto id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0);
    ASSERT_TRUE(id != 0u);
    CadEntity e = *db.get_entity(id);
    for (double ok : {0.0, policy::MAX_COORDINATE}) {
        e.text_height() = ok;
        ASSERT_TRUE(db.update_entity(e));
    }
    for (double bad : {std::nextafter(policy::MAX_COORDINATE, 1e300), 1e300}) {
        e.text_height() = bad;
        ASSERT_FALSE(db.update_entity(e));
        ASSERT_EQ(db.last_error(), KernelError::InvalidTextHeight);
        CadEntity copy = e;
        copy.id = 0;
        ASSERT_EQ(db.add_entity(copy), 0u);
        ASSERT_EQ(db.last_error(), KernelError::InvalidTextHeight);
    }
    return true;
}

TEST_CASE(Load_EntityFields_CorruptEntity) {
    const std::string j = doc_with_dimension();
    ASSERT_FALSE(j.empty());
    const std::size_t ents = j.find(quoted("entities"));
    ASSERT_TRUE(ents != std::string::npos);
    const std::string bad[] = {set_field(j, "precision", "7", ents),
                               set_field(j, "unit_suffix", quoted("m" + json_escape("00")), ents),
                               set_field(j, "text_height", "1e300", ents)};
    for (const std::string& m : bad) {
        ASSERT_FALSE(m == j);
        CadDatabase d;
        const auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
    }
    CadDatabase d;
    ASSERT_TRUE(deserialize_database(d, set_field(j, "precision", "6", ents)).ok);
    return true;
}
