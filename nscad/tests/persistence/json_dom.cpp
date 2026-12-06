// NSCAD Kernel tests - internal JSON DOM behavior gate.
// Pins the observable parser/DOM contract across the object-member
// representation change (std::pair -> parallel key/value vectors, B-1):
// lookup, find()/get()/has() semantics, value accessors,
// nesting, string escapes, and rejection of malformed input.
// Duplicate object keys are rejected at parse time, so
// lookup never has to resolve an ambiguous member.
// Representation-internal details (obj_val element field names) are
// intentionally NOT pinned here so the test compiles before and after the
// representation change and stays green for a behavior-preserving refactor.
#include "test_framework.h"
#include "internal/json_dom.hpp"

#include <clocale>
#include <cmath>
#include <bit>
#include <cstdint>
#include <string>

using nscad::kernel::detail::JsonParser;
using nscad::kernel::detail::JsonValue;
using nscad::kernel::detail::escape_json_string;
using nscad::kernel::detail::write_double;

namespace {

bool parse_ok(const char* text, JsonValue& out) {
    JsonParser parser(text);
    return parser.parse(out);
}

// Bit-exact double comparison (the project forbids -Wfloat-equal).
bool same_bits(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

}  // namespace

TEST_CASE(JsonDom_ScalarAndContainerTypes) {
    JsonValue v;
    ASSERT_TRUE(parse_ok("null", v));
    ASSERT_TRUE(v.is_null());
    ASSERT_TRUE(parse_ok("true", v));
    ASSERT_TRUE(v.is_bool() && v.as_bool());
    ASSERT_TRUE(parse_ok("false", v));
    ASSERT_TRUE(v.is_bool() && !v.as_bool());
    ASSERT_TRUE(parse_ok("42", v));
    ASSERT_TRUE(v.is_number());
    ASSERT_NEAR(v.as_double(), 42.0, 1e-12);
    ASSERT_TRUE(parse_ok("-2.5e-3", v));
    ASSERT_NEAR(v.as_double(), -0.0025, 1e-12);
    ASSERT_TRUE(parse_ok("\"hello\"", v));
    ASSERT_TRUE(v.is_string() && v.as_string() == "hello");
    ASSERT_TRUE(parse_ok("[]", v));
    ASSERT_TRUE(v.is_array() && v.arr_value().empty());
    ASSERT_TRUE(parse_ok("{}", v));
    ASSERT_TRUE(v.is_object());
    return true;
}

TEST_CASE(JsonDom_DuplicateKeysRejected) {
    // Duplicate object keys are ambiguous: different
    // readers resolved them to different values. Such a document is
    // rejected instead of silently resolved.
    JsonValue v;
    ASSERT_FALSE(parse_ok("{\"dup\": 1, \"dup\": 2}", v));
    ASSERT_FALSE(parse_ok("{\"a\": {\"x\": 10}, \"a\": {\"x\": 20}}", v));
    ASSERT_FALSE(parse_ok("{\"o\": {\"k\": 1, \"k\": 1}}", v));
    // The same key name in different objects is fine.
    ASSERT_TRUE(parse_ok("{\"a\": 1, \"b\": 2}", v));
    ASSERT_TRUE(parse_ok("{\"a\": {\"k\": 1}, \"b\": {\"k\": 2}}", v));
    return true;
}

TEST_CASE(JsonDom_NonFiniteNumberRejected) {
    // A number literal that overflows to infinity is a
    // malformed document. Underflow to zero stays valid.
    JsonValue v;
    ASSERT_FALSE(parse_ok("1e400", v));
    ASSERT_FALSE(parse_ok("-1e400", v));
    ASSERT_FALSE(parse_ok("[1e400]", v));
    ASSERT_TRUE(parse_ok("1e-400", v));
    ASSERT_NEAR(v.as_double(), 0.0, 1e-12);
    ASSERT_TRUE(parse_ok("1.7976931348623157e308", v));
    return true;
}

TEST_CASE(JsonDom_FindGetHasSemantics) {
    JsonValue v;
    ASSERT_TRUE(parse_ok(
        "{\"alpha\": 1, \"beta\": [1, 2], \"gamma\": {\"inner\": \"yes\"}}", v));
    ASSERT_TRUE(v.has("alpha") && v.has("beta") && v.has("gamma"));
    ASSERT_TRUE(!v.has("delta"));
    ASSERT_TRUE(v.find("missing") == nullptr);
    // get() on a missing key returns a shared null value (never a crash).
    ASSERT_TRUE(v.get("missing").is_null());
    ASSERT_NEAR(v.get("alpha").as_double(), 1.0, 1e-12);
    ASSERT_TRUE(v.get("beta").is_array() && v.get("beta").arr_value().size() == 2);
    ASSERT_TRUE(v.get("gamma").get("inner").as_string() == "yes");
    // Accessors on a mismatched type return the documented default.
    ASSERT_NEAR(v.get("alpha").as_double(9.0), 1.0, 1e-12);
    ASSERT_NEAR(v.get("beta").as_double(9.0), 9.0, 1e-12);
    return true;
}

TEST_CASE(JsonDom_StringEscapesAndUnicode) {
    JsonValue v;
    ASSERT_TRUE(parse_ok("\"a\\nb\\t\\\"\\\\c\"", v));
    ASSERT_TRUE(v.as_string() == "a\nb\t\"\\c");
    ASSERT_TRUE(parse_ok("\"\\u0041\\u00e9\"", v));  // 'A' + U+00E9 (2 UTF-8 bytes)
    const std::string& s = v.as_string();
    ASSERT_TRUE(s.size() == 3 && s[0] == 'A'
                && static_cast<unsigned char>(s[1]) == 0xC3
                && static_cast<unsigned char>(s[2]) == 0xA9);
    // Lone surrogates are a strict parse error (no substitution).
    ASSERT_TRUE(!parse_ok("\"\\ud800\"", v));
    return true;
}

TEST_CASE(JsonDom_MalformedInputRejected) {
    JsonValue v;
    ASSERT_TRUE(!parse_ok("{", v));
    ASSERT_TRUE(!parse_ok("{\"a\"}", v));    // missing colon
    ASSERT_TRUE(!parse_ok("{\"a\":}", v));   // missing value
    ASSERT_TRUE(!parse_ok("[1,]", v));       // trailing comma
    ASSERT_TRUE(!parse_ok("{\"a\":1,}", v)); // trailing comma
    ASSERT_TRUE(!parse_ok("nul", v));
    ASSERT_TRUE(!parse_ok("\"unterminated", v));
    ASSERT_TRUE(!parse_ok("1 2", v));        // trailing garbage
    ASSERT_TRUE(!parse_ok("", v));
    return true;
}

TEST_CASE(JsonDom_DeepNestingWithinSchemaRange) {
    // The on-disk schema nests only a handful of levels; moderate nesting
    // must resolve unchanged through the DOM.
    JsonValue v;
    ASSERT_TRUE(parse_ok("{\"a\":[{\"b\":[{\"c\":[1,2,3]}]}]}", v));
    ASSERT_NEAR(v.get("a").arr_value()[0].get("b").arr_value()[0]
                    .get("c").arr_value()[2].as_double(),
                3.0, 1e-12);
    return true;
}

TEST_CASE(JsonDom_DepthLimit_AcceptsMaxDepth) {
    // Nesting exactly at the policy limit is accepted.
    const std::size_t max_depth = nscad::kernel::policy::MAX_JSON_DEPTH;
    std::string doc(max_depth, '[');
    doc.append(max_depth, ']');
    JsonValue v;
    ASSERT_TRUE(parse_ok(doc.c_str(), v));
    return true;
}

TEST_CASE(JsonDom_DepthLimit_RejectsOneOver) {
    // One level over the limit is rejected instead of recursing deeper.
    const std::size_t max_depth = nscad::kernel::policy::MAX_JSON_DEPTH;
    {
        std::string doc(max_depth + 1, '[');
        doc.append(max_depth + 1, ']');
        JsonValue v;
        ASSERT_TRUE(!parse_ok(doc.c_str(), v));
    }
    {
        // Same limit for nested objects: {"a":{"a":{ ... }}}
        std::string doc;
        for (std::size_t i = 0; i < max_depth + 1; ++i) doc.append("{\"a\":");
        doc.append("1");
        for (std::size_t i = 0; i < max_depth + 1; ++i) doc.append("}");
        JsonValue v;
        ASSERT_TRUE(!parse_ok(doc.c_str(), v));
    }
    return true;
}

TEST_CASE(JsonDom_DepthLimit_HugeInputNoCrash) {
    // A hostile input of 100000 opening brackets must be rejected without
    // overflowing the stack.
    const std::string doc(100000, '[');
    JsonValue v;
    ASSERT_TRUE(!parse_ok(doc.c_str(), v));
    return true;
}

namespace {

// Builds "[0,0,...,0]" with `count` numbers. The array itself is one JSON
// value, so the document holds `count + 1` values in total.
std::string make_number_array(std::size_t count) {
    std::string doc;
    doc.reserve(count * 2 + 2);
    doc.push_back('[');
    for (std::size_t i = 0; i < count; ++i) {
        if (i != 0) doc.push_back(',');
        doc.push_back('0');
    }
    doc.push_back(']');
    return doc;
}

}  // namespace

TEST_CASE(JsonDom_ValueLimit_AcceptsAtLimit) {
    // A document with exactly `limit` values is accepted:
    // the array container plus `limit` - 1 numbers. The limit is injected
    // into the parser so the test stays cheap (a small limit instead of
    // policy::MAX_JSON_VALUES).
    constexpr std::size_t kLimit = 1000;
    const std::string doc = make_number_array(kLimit - 1);
    JsonParser p(doc, kLimit);
    JsonValue v;
    ASSERT_TRUE(p.parse(v));
    ASSERT_TRUE(v.is_array());
    ASSERT_EQ(v.arr_value().size(), kLimit - 1);
    return true;
}

TEST_CASE(JsonDom_ValueLimit_RejectsOneOver) {
    // One value over the injected limit is rejected instead of allocating
    // the DOM.
    constexpr std::size_t kLimit = 1000;
    const std::string doc = make_number_array(kLimit);
    JsonParser p(doc, kLimit);
    JsonValue v;
    ASSERT_TRUE(!p.parse(v));
    return true;
}

TEST_CASE(JsonDom_ValueLimit_DefaultIsPolicy) {
    // The default parser limit is the policy limit.
    JsonParser p("0");
    ASSERT_EQ(p.max_values(), nscad::kernel::policy::MAX_JSON_VALUES);
    return true;
}

TEST_CASE(JsonDom_WriterControlEscapesAndDoubles) {
    // Regression: control characters are hand-encoded as \u00XX
    // and write_double validates the to_chars result before appending.
    std::string s;
    escape_json_string(s, std::string_view("a\x01" "b\x1f" "c\n", 6));
    ASSERT_EQ(s, std::string("\"a\\u0001b\\u001fc\\n\""));
    std::string d;
    write_double(d, 1.5);
    ASSERT_EQ(d, std::string("1.5"));
    d.clear();
    write_double(d, 2.0);
    ASSERT_EQ(d, std::string("2.0"));
    d.clear();
    write_double(d, -1e300);
    ASSERT_EQ(d, std::string("-1e+300"));
    return true;
}

TEST_CASE(JsonDom_RoundTripExact) {
    // A number survives write -> parse bit for bit.
    // write_double emits the shortest round-trip form and the parser reads it
    // back with from_chars, so the 8 bytes of the double are identical.
    const double values[] = {
        0.30000000000099997,
        123456.789012345,
        0.1,
        1.0 / 3.0,
        -2.5e-300,
        1.7976931348623157e308,
        4.9e-324,
    };
    for (const double value : values) {
        // write_double no longer clips tiny values to "0.0":
        // every listed value (including the subnormal ones -2.5e-300 and
        // 4.9e-324) must round-trip bit for bit.
        std::string text;
        write_double(text, value);
        JsonValue v;
        ASSERT_TRUE(parse_ok(text.c_str(), v));
        ASSERT_TRUE(v.is_number());
        ASSERT_TRUE(same_bits(v.as_double(), value));
    }
    return true;
}

TEST_CASE(JsonDom_WriteNonFiniteIsCounted) {
    // A non-finite value has no JSON representation. The
    // writer counts every occurrence, so the serializer can refuse the
    // document instead of silently writing a zero.
    nscad::kernel::detail::nonfinite_write_count() = 0;
    std::string text;
    write_double(text, std::nan(""));
    write_double(text, HUGE_VAL);
    ASSERT_EQ(nscad::kernel::detail::nonfinite_write_count(), 2u);
    nscad::kernel::detail::nonfinite_write_count() = 0;
    return true;
}

TEST_CASE(JsonDom_OutOfRangeLiterals) {
    // Underflow vs overflow is decided by the decimal
    // magnitude of the literal, not by the shape of the text: "0.5e400" is
    // overflow and must be rejected, while "1e-400" is underflow and becomes
    // a signed zero.
    JsonValue v;
    ASSERT_FALSE(parse_ok("1e400", v));
    ASSERT_FALSE(parse_ok("0.5e400", v));
    ASSERT_FALSE(parse_ok("-0.5e400", v));
    ASSERT_FALSE(parse_ok("123e99999", v));

    ASSERT_TRUE(parse_ok("1e-400", v));
    ASSERT_NEAR(v.as_double(), 0.0, 1e-12);
    ASSERT_TRUE(!std::signbit(v.as_double()));
    ASSERT_TRUE(parse_ok("0.0000001e-400", v));
    ASSERT_NEAR(v.as_double(), 0.0, 1e-12);
    ASSERT_TRUE(!std::signbit(v.as_double()));
    ASSERT_TRUE(parse_ok("-1e-400", v));
    ASSERT_NEAR(v.as_double(), 0.0, 1e-12);
    ASSERT_TRUE(std::signbit(v.as_double()));
    return true;
}

TEST_CASE(JsonDom_LocaleIndependent) {
    // Number formatting and parsing must not depend on the
    // C numeric locale: a comma decimal separator would corrupt the document.
    const char* const current = std::setlocale(LC_NUMERIC, nullptr);
    const std::string saved = (current != nullptr) ? std::string(current) : std::string();

    const char* german = std::setlocale(LC_NUMERIC, "de_DE.UTF-8");
    const char* turkish = std::setlocale(LC_NUMERIC, "tr_TR.UTF-8");
    if (german == nullptr && turkish == nullptr) {
        // No comma-decimal locale installed: nothing to check.
        (void)std::setlocale(LC_NUMERIC, saved.c_str());
        return true;
    }

    std::string text;
    write_double(text, 1.5);
    ASSERT_EQ(text, std::string("1.5"));
    JsonValue v;
    ASSERT_TRUE(parse_ok("1.5", v));
    ASSERT_TRUE(same_bits(v.as_double(), 1.5));

    (void)std::setlocale(LC_NUMERIC, saved.c_str());
    return true;
}

// A JSON number is a double. Every integer in [-2^53, 2^53] is exact.
// 2^53+1 rounds to 2^53, 2^62+1 rounds to 2^62, and INT64_MAX rounds to
// 2^63. The integer readers must refuse those spellings instead of
// returning the rounded value. 2^53 itself and every smaller integer key
// (color, flags, a uint8) stay readable.
TEST_CASE(JsonDom_IntegerReaders_RefuseInexact) {
    constexpr std::int64_t kExact = std::int64_t{1} << 53;
    JsonValue v;
    std::int64_t i = 0;
    std::uint64_t u = 0;
    std::uint32_t u32 = 0;
    std::uint8_t u8 = 0;

    ASSERT_TRUE(parse_ok("9007199254740991", v));
    ASSERT_TRUE(v.get_int64(i));
    ASSERT_EQ(i, kExact - 1);
    ASSERT_TRUE(parse_ok("9007199254740992", v));
    ASSERT_TRUE(v.get_int64(i));
    ASSERT_EQ(i, kExact);
    ASSERT_TRUE(v.get_uint64(u));
    ASSERT_EQ(u, static_cast<std::uint64_t>(kExact));
    ASSERT_TRUE(parse_ok("-9007199254740992", v));
    ASSERT_TRUE(v.get_int64(i));
    ASSERT_EQ(i, -kExact);
    ASSERT_FALSE(v.get_uint64(u));

    ASSERT_TRUE(parse_ok("9007199254740993", v));
    ASSERT_FALSE(v.get_int64(i));
    ASSERT_FALSE(v.get_uint64(u));
    ASSERT_TRUE(parse_ok("4611686018427387905", v));
    ASSERT_FALSE(v.get_int64(i));
    ASSERT_FALSE(v.get_uint64(u));
    ASSERT_TRUE(parse_ok("9223372036854775807", v));
    ASSERT_FALSE(v.get_int64(i));
    ASSERT_FALSE(v.get_uint64(u));
    // 2^54 is an exact double, and it is still outside [-2^53, 2^53].
    ASSERT_TRUE(parse_ok("18014398509481984", v));
    ASSERT_FALSE(v.get_int64(i));
    ASSERT_FALSE(v.get_uint64(u));

    ASSERT_TRUE(parse_ok("4294967295", v));
    ASSERT_TRUE(v.get_uint32(u32));
    ASSERT_EQ(u32, 4294967295u);
    ASSERT_TRUE(parse_ok("255", v));
    ASSERT_TRUE(v.get_uint8(u8));
    ASSERT_EQ(static_cast<int>(u8), 255);
    ASSERT_TRUE(parse_ok("7", v));
    ASSERT_TRUE(v.get_uint32(u32));
    ASSERT_EQ(u32, 7u);
    ASSERT_TRUE(parse_ok("1.0", v));
    ASSERT_TRUE(v.get_int64(i));
    ASSERT_EQ(i, std::int64_t{1});
    ASSERT_TRUE(parse_ok("1e2", v));
    ASSERT_TRUE(v.get_uint64(u));
    ASSERT_EQ(u, 100u);
    ASSERT_TRUE(parse_ok("1.5", v));
    ASSERT_FALSE(v.get_int64(i));
    ASSERT_TRUE(parse_ok("-1", v));
    ASSERT_FALSE(v.get_uint64(u));
    return true;
}

// "1." followed by thousands of zeros is the integer 1. The spelling check
// used to rescan the mantissa once per digit, so the work grew with the
// square of the length. The bound is a character count, not a clock.
TEST_CASE(JsonDom_LongSpelling_IsLinear) {
    using nscad::kernel::detail::spelling_match_steps;
    using nscad::kernel::detail::spelling_matches_safe_int;
    constexpr int kZeros = 4096;
    const std::string zeros(static_cast<std::size_t>(kZeros), '0');
    const std::string ones = std::string("1.") + zeros;
    spelling_match_steps() = 0;
    ASSERT_TRUE(spelling_matches_safe_int(ones, 1.0));
    const std::size_t matched = spelling_match_steps();
    ASSERT_TRUE(matched >= ones.size());
    ASSERT_TRUE(matched <= ones.size() * 8);

    const std::string stray = std::string("1.") + std::string(static_cast<std::size_t>(kZeros - 1), '0') + "1";
    spelling_match_steps() = 0;
    ASSERT_FALSE(spelling_matches_safe_int(stray, 1.0));
    const std::size_t rejected = spelling_match_steps();
    ASSERT_TRUE(rejected >= stray.size());
    ASSERT_TRUE(rejected <= stray.size() * 8);

    const std::string scaled = std::string("1") + zeros + "e-" + std::to_string(kZeros);
    spelling_match_steps() = 0;
    ASSERT_TRUE(spelling_matches_safe_int(scaled, 1.0));
    const std::size_t shifted = spelling_match_steps();
    ASSERT_TRUE(shifted >= scaled.size());
    ASSERT_TRUE(shifted <= scaled.size() * 8);
    return true;
}

