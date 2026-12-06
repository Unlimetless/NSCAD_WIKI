// NSCAD 2D CAD Kernel - Cross-Platform Determinism Audit Regression Tests
// Pins offset_rings ordering when two rings touch at a single vertex, and
// pins bit-exact IEEE 754 double parsing through CadDatabase::deserialize().

#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::uint64_t double_bits(double v) noexcept {
    return std::bit_cast<std::uint64_t>(v);
}

} // namespace

// 3(a). OffsetRings: two inset rings touching at a single vertex (15, 1).
// Freeze ring count, vertex counts, and exact uint64 bits of ring[0] and ring[1]
// (plus the shared touch vertex ring[3]) in output order.
TEST_CASE(DeterminismAudit_OffsetRingsTouchingVertex) {
    const Polygon2D poly({
        {0.0, -2.0},
        {30.0, -2.0},
        {30.0, 18.0},
        {24.0, 18.0},
        {15.0, 6.0},
        {6.0, 18.0},
        {0.0, 18.0}
    });
    const std::vector<Polygon2D> rings = offset_rings(poly, 3.0);
    ASSERT_EQ(rings.size(), std::size_t{2});
    ASSERT_EQ(rings[0].size(), std::size_t{4});
    ASSERT_EQ(rings[1].size(), std::size_t{4});

    // Ring 0: ring[0], ring[1], and touch vertex ring[3]
    ASSERT_EQ(double_bits(rings[0][0].x), std::uint64_t{0x4011ffffffffffffULL});
    ASSERT_EQ(double_bits(rings[0][0].y), std::uint64_t{0x402e000000000000ULL});
    ASSERT_EQ(double_bits(rings[0][1].x), std::uint64_t{0x4008000000000000ULL});
    ASSERT_EQ(double_bits(rings[0][1].y), std::uint64_t{0x402e000000000000ULL});
    ASSERT_EQ(double_bits(rings[0][3].x), std::uint64_t{0x402e000000000000ULL});
    ASSERT_EQ(double_bits(rings[0][3].y), std::uint64_t{0x3ff0000000000000ULL});

    // Ring 1: ring[0], ring[1], and touch vertex ring[3]
    ASSERT_EQ(double_bits(rings[1][0].x), std::uint64_t{0x403b000000000000ULL});
    ASSERT_EQ(double_bits(rings[1][0].y), std::uint64_t{0x3ff0000000000000ULL});
    ASSERT_EQ(double_bits(rings[1][1].x), std::uint64_t{0x403b000000000000ULL});
    ASSERT_EQ(double_bits(rings[1][1].y), std::uint64_t{0x402e000000000000ULL});
    ASSERT_EQ(double_bits(rings[1][3].x), std::uint64_t{0x402e000000000000ULL});
    ASSERT_EQ(double_bits(rings[1][3].y), std::uint64_t{0x3ff0000000000000ULL});

    return true;
}

// 3(b). JSON number parsing pins via the public CadDatabase::deserialize() API.
TEST_CASE(DeterminismAudit_JsonNumberParsingPins) {
    CadDatabase base_db;
    const std::uint64_t id = base_db.add_line({1.0, 2.0}, {3.0, 4.0});
    ASSERT_TRUE(id > 0);

    CadEntity ent = *base_db.get_entity(id);
    SemanticValue sv;
    sv.kind = SemanticKind::Real;
    sv.r = 1.0;
    ent.fields.push_back(SemanticField{"v", sv});
    ASSERT_TRUE(base_db.update_entity(ent));

    const std::string base_json = base_db.serialize();
    const std::string pt_needle = "\"start_pt\": [1.0, 2.0]";
    const std::size_t pt_pos = base_json.find(pt_needle);
    ASSERT_TRUE(pt_pos != std::string::npos);

    const std::string real_needle = "\"real\": 1.0";
    const std::size_t real_pos = base_json.find(real_needle);
    ASSERT_TRUE(real_pos != std::string::npos);

    struct CoordPin {
        std::string literal;
        std::uint64_t expected_bits;
    };
    const std::vector<CoordPin> coord_pins{
        {"0.1", std::uint64_t{0x3fb999999999999aULL}},
        {"2.2250738585072014e-308", std::uint64_t{0x0010000000000000ULL}},
        {"4.9406564584124654e-324", std::uint64_t{0x0000000000000001ULL}},
        {"2.2250738585072011e-308", std::uint64_t{0x000fffffffffffffULL}},
        {"1.00000000000000011102230246251565404236316680908203125", std::uint64_t{0x3ff0000000000000ULL}},
        {"1.00000000000000011102230246251565404236316680908203126", std::uint64_t{0x3ff0000000000001ULL}},
        {"41234567.123456789", std::uint64_t{0x4183a98438fcd6eaULL}},
        {"41234567.12345678901", std::uint64_t{0x4183a98438fcd6eaULL}},
        {"1." + std::string(780, '0') + "1", std::uint64_t{0x3ff0000000000000ULL}},
    };

    for (const CoordPin& pin : coord_pins) {
        std::string json = base_json;
        json.replace(pt_pos, pt_needle.size(), "\"start_pt\": [" + pin.literal + ", 0.0]");
        CadDatabase loaded;
        ASSERT_TRUE(loaded.deserialize(json));
        const CadEntity* loaded_ent = loaded.get_entity(id);
        ASSERT_TRUE(loaded_ent != nullptr);
        ASSERT_EQ(double_bits(loaded_ent->start_pt().x), pin.expected_bits);
    }

    // Halfway values above policy::MAX_COORDINATE (1e8) are rejected on entity
    // coordinates by design (PersistenceFailed), and are pinned via
    // SemanticKind::Real through the same JSON number parser.
    const std::vector<CoordPin> halfway_pins{
        {"9007199254740993", std::uint64_t{0x4340000000000000ULL}},
        {"9007199254740995", std::uint64_t{0x4340000000000002ULL}},
    };

    for (const CoordPin& pin : halfway_pins) {
        std::string coord_json = base_json;
        coord_json.replace(pt_pos, pt_needle.size(), "\"start_pt\": [" + pin.literal + ", 0.0]");
        CadDatabase rejected;
        ASSERT_FALSE(rejected.deserialize(coord_json));
        ASSERT_EQ(rejected.last_error(), KernelError::PersistenceFailed);

        std::string field_json = base_json;
        field_json.replace(real_pos, real_needle.size(), "\"real\": " + pin.literal);
        CadDatabase loaded;
        ASSERT_TRUE(loaded.deserialize(field_json));
        const CadEntity* loaded_ent = loaded.get_entity(id);
        ASSERT_TRUE(loaded_ent != nullptr);
        ASSERT_EQ(loaded_ent->fields.size(), std::size_t{1});
        ASSERT_EQ(double_bits(loaded_ent->fields[0].value.r), pin.expected_bits);
    }

    return true;
}
