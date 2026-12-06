// NSCAD 2D CAD Kernel - dimension style field rules
//
// DimStyle::validate checked only that the lengths were finite and >= 0,
// so a precision of 9 was stored and shown as 6, a unit suffix could hold
// LF or NUL, and a tick of 1e300 was accepted. Now a precision above 6, a
// C0 control character or DEL in the suffix, or a length above
// MAX_COORDINATE (text_height included) is InvalidDimStyle, in the API
// and on load (CorruptStyle, through add_dim_style). tick_size 0 stays
// valid and means no ticks.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {

constexpr double kInf = std::numeric_limits<double>::infinity();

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

// The JSON of a database holding one named default style.
std::string doc_with_style() {
    CadDatabase db;
    DimStyle s;
    s.name = "P7";
    return db.add_dim_style(s) ? db.serialize() : std::string();
}

// measure_segment with style s is refused inside a transaction and
// writes nothing.
bool measure_refused(const DimStyle& s) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::string doc = db.serialize();
    ASSERT_EQ(Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0, s), 0u);
    ASSERT_EQ(db.last_error(), KernelError::InvalidDimStyle);
    ASSERT_EQ(db.transaction_delta_count(), 0u);
    ASSERT_TRUE(db.serialize() == doc);
    return true;
}

} // namespace

TEST_CASE(Precision_AboveSix_Refused) {
    DimStyle s;
    s.precision = 6;
    ASSERT_TRUE(s.validate() == KernelError::None);
    ASSERT_EQ(Dimension::calculate({0.0, 0.0}, {20.0, 0.0}, 2.0, s).formatted_text, "20.000000");
    for (int p : {7, 9, 255}) {
        s.precision = static_cast<std::uint8_t>(p);
        ASSERT_TRUE(s.validate() == KernelError::InvalidDimStyle);
        ASSERT_TRUE(Dimension::calculate({0.0, 0.0}, {20.0, 0.0}, 2.0, s).error == KernelError::InvalidDimStyle);
        ASSERT_TRUE(measure_refused(s));
        CadDatabase db;
        s.name = "HIGH";
        ASSERT_FALSE(db.add_dim_style(s));
        ASSERT_EQ(db.last_error(), KernelError::InvalidDimStyle);
        ASSERT_FALSE(db.has_dim_style("HIGH"));
    }
    return true;
}

TEST_CASE(Suffix_ControlCharacters_Refused) {
    for (int c : {0x00, 0x01, 0x09, 0x0A, 0x0D, 0x1F, 0x7F}) {
        DimStyle s;
        s.unit_suffix = std::string(" m") + std::string(1, static_cast<char>(c));
        ASSERT_TRUE(s.validate() == KernelError::InvalidDimStyle);
        ASSERT_TRUE(measure_refused(s));
    }
    // Printable ASCII and UTF-8 (the degree sign C2 B0) stay valid.
    for (const std::string& ok : {std::string(" mm"), std::string(" ~"),
                                  std::string(1, static_cast<char>(0xC2)) + std::string(1, static_cast<char>(0xB0))}) {
        DimStyle s;
        s.unit_suffix = ok;
        ASSERT_TRUE(s.validate() == KernelError::None);
    }
    return true;
}

TEST_CASE(Lengths_AboveEnvelope_Refused) {
    double DimStyle::* const fields[] = {&DimStyle::text_height, &DimStyle::text_gap,
                                         &DimStyle::extension_offset, &DimStyle::extension_overshoot,
                                         &DimStyle::tick_size, &DimStyle::tier_spacing};
    for (double DimStyle::* f : fields) {
        DimStyle s;
        s.*f = policy::MAX_COORDINATE;
        ASSERT_TRUE(s.validate() == KernelError::None);
        for (double bad : {std::nextafter(policy::MAX_COORDINATE, kInf), 1e300, kInf}) {
            s.*f = bad;
            ASSERT_TRUE(s.validate() == KernelError::InvalidDimStyle);
        }
        s.*f = 1e300;
        ASSERT_TRUE(measure_refused(s));
    }
    return true;
}

// tick_size 0 is valid and means no ticks: explode emits two fewer lines.
TEST_CASE(TickZero_MeansNoTicks) {
    CadDatabase db;
    DimStyle with;
    DimStyle without;
    without.name = "NOTICK";
    without.tick_size = 0.0;
    ASSERT_TRUE(without.validate() == KernelError::None);
    const auto a = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0, with);
    const auto b = Dimension::measure_segment(db, {0.0, 5.0}, {10.0, 5.0}, 2.0, without);
    ASSERT_TRUE(a != 0u && b != 0u);
    const auto pa = Dimension::explode(*db.get_entity(a), with);
    const auto pb = Dimension::explode(*db.get_entity(b), without);
    ASSERT_EQ(pa.size(), pb.size() + 2u);
    return true;
}

TEST_CASE(Load_StyleFields_CorruptStyle) {
    const std::string j = doc_with_style();
    ASSERT_FALSE(j.empty());
    const std::string bad[] = {set_field(j, "precision", "7"),
                               set_field(j, "unit_suffix", quoted("m" + json_escape("0a"))),
                               set_field(j, "unit_suffix", quoted("m" + json_escape("7f"))),
                               set_field(j, "tick_size", "1e300"),
                               set_field(j, "tier_spacing", "100000000.000001"),
                               set_field(j, "text_height", "1e300")};
    for (const std::string& m : bad) {
        ASSERT_FALSE(m == j);
        CadDatabase d;
        const auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptStyle));
    }
    CadDatabase d;
    ASSERT_TRUE(deserialize_database(d, set_field(set_field(j, "precision", "6"), "tick_size", "10000000")).ok);
    return true;
}
