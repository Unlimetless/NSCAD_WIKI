// NSCAD Kernel - UB characterization tests
// These cases deliberately trigger undefined behavior or memory errors and
// pin the observed baseline (which varies by compiler/sanitizer). They are
// excluded from the default kernel_tests / ctest run and live in the
// opt-in kernel_ub_characterization target (NSCAD_BUILD_UB_CHARACTERIZATION).
// UB characterization; intended to become a contract test.

#include "test_framework.h"
#include "kernel.h"
#include <string>
#include <vector>

using namespace nscad::kernel;
using namespace nscad::test;

static std::string Q(const std::string& inner) {
    return std::string(1, '"') + inner + std::string(1, '"');
}

static std::string replace_str(std::string s, const std::string& from, const std::string& to) {
    size_t p = s.find(from);
    if (p != std::string::npos) {
        s.replace(p, from.size(), to);
    }
    return s;
}

// Api_Char_D2_MTextWrapExtremeWidth removed: the extreme
// 1e300 width is now handled without UB by the per-paragraph fit check and
// lazy checked_floor_to_size conversion in MText::wrap, tested in
// tests/test_mtext.cpp (MText_WrapInvalidOrOverflowWidthFailsClosed) and
// tests/test_r420_size_conversion.cpp
// (MTextWrapWidthAbove2Pow32IsUnboundedOnEveryPlatform).

// Since the JSON number -> integer conversion is
// range-checked: an out-of-range, negative, fractional or non-finite number
// in an integer field is a corrupt record and the document is REJECTED
// (ok == false) instead of being silently clamped, truncated or wrapped.
// This test pins that current behavior: the loader must not crash, and the
// in-range boundary values must still load.
TEST_CASE(Hostile_C2_BoundaryNumbersInJson) {
    CadDatabase base;
    base.add_line({0.0, 0.0}, {1.0, 1.0});
    std::string j = base.serialize();

    std::string ni = Q("next_id") + ": 2";

    // next_id = 1e300 (beyond uint64)
    {
        std::string m = replace_str(j, ni, Q("next_id") + ": 1e300");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
    }
    // next_id = -5 (negative)
    {
        std::string m = replace_str(j, ni, Q("next_id") + ": -5");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
    }
    // next_id = 1e400: overflows to inf, rejected by the JSON reader
    {
        std::string m = replace_str(j, ni, Q("next_id") + ": 1e400");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::InvalidJson));
    }
    // entity id = 1e40 (beyond uint64)
    {
        std::string m = replace_str(j, Q("id") + ": 1", Q("id") + ": 1e40");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
        ASSERT_EQ(d.size(), 0u);
    }
    // layer color_rgb = -1e30 (negative, not representable as uint32)
    {
        std::string m = replace_str(j, Q("color_rgb") + ": 16777215", Q("color_rgb") + ": -1e30");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptLayer));
    }
    // dim style precision = 1e20 (not representable as uint8)
    {
        std::string m = replace_str(j, Q("precision") + ": 2", Q("precision") + ": 1e20");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptStyle));
    }
    // The in-range boundary values must still load: the range check rejects
    // only what does not fit into the destination type.
    {
        // entity id = 2^32, next_id = 2^32 + 1 (both fit; next_id
        // must exceed every entity id, so next_id == id is now rejected)
        std::string m = replace_str(j, ni, Q("next_id") + ": 4294967297");
        m = replace_str(m, Q("id") + ": 1", Q("id") + ": 4294967296");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_TRUE(r.ok);
        ASSERT_EQ(d.size(), 1u);
        ASSERT_TRUE(d.get_entity(4294967296u) != nullptr);
    }
    {
        // layer color_rgb = UINT32_MAX fits in uint32, but a layer
        // color above 0xFFFFFF breaks the layer rule, so the file is refused.
        std::string m = replace_str(j, Q("color_rgb") + ": 16777215",
                                     Q("color_rgb") + ": 4294967295");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptLayer));
    }
    {
        // dim style precision = 255 is a uint8 but above the field
        // rule (at most 6), so the style is refused.
        std::string m = replace_str(j, Q("precision") + ": 2", Q("precision") + ": 255");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptStyle));
    }
    {
        // dim style precision = 6, the in-range boundary, loads.
        std::string m = replace_str(j, Q("precision") + ": 2", Q("precision") + ": 6");
        CadDatabase d;
        auto r = deserialize_database(d, m);
        ASSERT_TRUE(r.ok);
        ASSERT_EQ(d.size(), 1u);
    }
    return true;
}
