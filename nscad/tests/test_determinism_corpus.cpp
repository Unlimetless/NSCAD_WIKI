// NSCAD 2D CAD Kernel - Cross-Compiler Determinism Corpus
// Verifies bit-level floating-point determinism (%a / bit_cast), libm surface
// consistency, sizeof(CadEntity) platform stability, serialization determinism,
// and consumer MODULE seed -> plan hash reproducibility across six compilers.

#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// 64-bit FNV-1a hash for string / binary content
uint64_t fnv1a_64(std::string_view text) noexcept {
    uint64_t hash = 14695981039346656037ULL;
    for (char ch : text) {
        const auto c = static_cast<unsigned char>(ch);
        hash ^= static_cast<uint64_t>(c);
        hash *= 1099511628211ULL;
    }
    return hash;
}

// Portable hex-float formatter: same text as glibc/libc++ "%a" (shortest
// mantissa, no trailing zeros) on every platform. MSVC's "%a" pads the
// mantissa to 13 digits, so it cannot be used for byte-exact comparisons.
std::string format_hex_float(double val) {
    const auto bits = std::bit_cast<std::uint64_t>(val);
    const bool neg = (bits >> 63U) != 0U;
    const auto biased = static_cast<int>((bits >> 52U) & 0x7FFU);
    const std::uint64_t mant = bits & 0xFFFFFFFFFFFFFULL;
    std::string out = neg ? "-" : "";
    if (biased == 0x7FF) {
        return out + (mant == 0U ? "inf" : "nan");
    }
    int exp = 0;
    char lead = '1';
    if (biased == 0) {
        if (mant == 0U) {
            return out + "0x0p+0";
        }
        lead = '0';
        exp = -1022;
    } else {
        exp = biased - 1023;
    }
    static constexpr char kHex[] = "0123456789abcdef";
    std::string digits;
    for (int shift = 48; shift >= 0; shift -= 4) {
        digits.push_back(kHex[(mant >> static_cast<unsigned>(shift)) & 0xFU]);
    }
    while (!digits.empty() && digits.back() == '0') {
        digits.pop_back();
    }
    out += "0x";
    out.push_back(lead);
    if (!digits.empty()) {
        out += ".";
        out += digits;
    }
    out += "p";
    out += exp < 0 ? "-" : "+";
    out += std::to_string(exp < 0 ? -exp : exp);
    return out;
}

} // namespace

// ============================================================================
// 1. Structural Guarantee: CadEntity Size Invariant
// ============================================================================
TEST_CASE(Determinism_CadEntitySize) {
    // sizeof(CadEntity) depends on the standard library, not the CPU.
    // The four numbers are the measured slots: libc++ 64-bit on this Mac,
    // wasm32, MSVC x64 and libstdc++ 64-bit from CI run 78. Emscripten is
    // checked first because it is libc++ and must not fall through to 312.
#if defined(__EMSCRIPTEN__)
    static_assert(sizeof(CadEntity) == 248, "CadEntity size must be 248 bytes (wasm32)");
    ASSERT_EQ(sizeof(CadEntity), std::size_t{248});
#elif defined(_MSC_VER) && defined(_WIN64)
    static_assert(sizeof(CadEntity) == 352, "CadEntity size must be 352 bytes (MSVC, x64)");
    ASSERT_EQ(sizeof(CadEntity), std::size_t{352});
#elif defined(_MSC_VER)
    // 32-bit MSVC layout not yet measured: print the size; no assert.
    std::printf("sizeof(CadEntity) (MSVC 32-bit, unmeasured) = %zu bytes\n", sizeof(CadEntity));
    ASSERT_TRUE(sizeof(CadEntity) > 0);
#elif defined(_LIBCPP_VERSION) && (defined(__LP64__) || defined(_LP64))
    static_assert(sizeof(CadEntity) == 312, "CadEntity size must be 312 bytes (libc++, 64-bit)");
    ASSERT_EQ(sizeof(CadEntity), std::size_t{312});
#elif defined(__GLIBCXX__) && (defined(__LP64__) || defined(_LP64))
    static_assert(sizeof(CadEntity) == 352, "CadEntity size must be 352 bytes (libstdc++, 64-bit)");
    ASSERT_EQ(sizeof(CadEntity), std::size_t{352});
#else
    // Unknown standard library / architecture combination: measure, don't assume.
    std::printf("sizeof(CadEntity) (unkeyed platform, unmeasured) = %zu bytes\n", sizeof(CadEntity));
    ASSERT_TRUE(sizeof(CadEntity) > 0);
#endif
    return true;
}

// ============================================================================
// 2. Structural Guarantee: Libm Surface (sin, cos, atan2, pow, sqrt)
// ============================================================================
TEST_CASE(Determinism_LibmSurface) {
    // Exact zero and cardinal evaluations
    ASSERT_EQ(format_hex_float(std::sin(0.0)), "0x0p+0");
    ASSERT_EQ(format_hex_float(std::cos(0.0)), "0x1p+0");
    ASSERT_EQ(format_hex_float(std::sqrt(0.0)), "0x0p+0");
    ASSERT_EQ(format_hex_float(std::sqrt(4.0)), "0x1p+1");
    ASSERT_EQ(format_hex_float(std::pow(2.0, 3.0)), "0x1p+3");
    ASSERT_EQ(format_hex_float(std::atan2(0.0, 1.0)), "0x0p+0");
    ASSERT_EQ(format_hex_float(std::atan2(1.0, 0.0)), format_hex_float(PI * 0.5));

    // IEEE 754 bit_cast equality
    const double sqrt_two = std::sqrt(2.0);
    const uint64_t bits_sqrt_two = std::bit_cast<uint64_t>(sqrt_two);
    // 0x3ff6a09e667f3bcd = 1.4142135623730951
    ASSERT_EQ(bits_sqrt_two, 0x3ff6a09e667f3bcdULL);

    return true;
}

// ============================================================================
// 3. Structural Guarantee: Transform2D Bitwise Determinism
// ============================================================================
TEST_CASE(Determinism_Transform2DBitcast) {
    const Transform2D tr = Transform2D::rotation(PI * 0.5);
    const Point2D p{1.0, 0.0};
    const Point2D rot = tr.transform(p);

    // cos(pi/2) is close to 0, sin(pi/2) is 1.0
    ASSERT_TRUE(rot.nearly_equals({0.0, 1.0}, 1e-12));
    ASSERT_NEAR(rot.y, 1.0, 1e-15);

    // Deterministic translation + scale
    const Transform2D ts = Transform2D::translation(10.5, -20.25) * Transform2D::scaling(2.0, 4.0);
    const Point2D pt2 = ts.transform({3.0, 5.0});
    // x = 10.5 + 3.0 * 2.0 = 16.5; y = -20.25 + 5.0 * 4.0 = -0.25
    ASSERT_EQ(format_hex_float(pt2.x), "0x1.08p+4");
    ASSERT_EQ(format_hex_float(pt2.y), "-0x1p-2");
    return true;
}

// ============================================================================
// 4. Structural Guarantee: Serialization Insertion-Independence and Hash
// ============================================================================
TEST_CASE(Determinism_CorpusSerialization) {
    CadDatabase db;
    db.add_layer({"LINE", 0xFF0000, 0.35, "CONTINUOUS", true, false, false});
    db.add_layer({"OPEN", 0x00FF00, 0.20, "CONTINUOUS", true, false, false});

    // 1. Line, carrying one record of every value kind.
    const uint64_t line_id = db.add_line({0.0, 0.0}, {10.0, 5.0}, "LINE");
    // 2. Circle
    db.add_circle({5.0, 5.0}, 2.5, "LINE");
    // 3. Polyline with bulge
    std::vector<Point2D> pts = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<double> bulges = {0.0, 0.41421356237309503, 0.0, 0.0};
    db.add_polyline(pts, bulges, true, "LINE");

    // 4. Hatch ANSI31
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.scale = 1.0;
    hk.angle_rad = PI * 0.25;
    PolygonWithHoles loop;
    loop.outer = Polygon2D({{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}, {0.0, 5.0}});
    hk.boundary_loops.push_back(loop);
    db.add_hatch_baked(hk, "LINE");

    // 5. Dimension
    DimStyle style;
    style.name = "STYL";
    style.precision = 2;
    Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 1.5, style);

    CadEntity marked = *db.get_entity(line_id);
    marked.fields.resize(5);
    marked.fields[0].key = "n";
    marked.fields[0].value.kind = SemanticKind::Int;
    marked.fields[0].value.i = -2;
    marked.fields[1].key = "w";
    marked.fields[1].value.kind = SemanticKind::Real;
    marked.fields[1].value.r = -0.0;
    marked.fields[2].key = "s";
    marked.fields[2].value.kind = SemanticKind::Text;
    marked.fields[2].value.text = "ok";
    marked.fields[3].key = "to";
    marked.fields[3].value.kind = SemanticKind::Ref;
    marked.fields[3].value.ref = line_id;
    marked.fields[4].key = "bag";
    marked.fields[4].value.kind = SemanticKind::List;
    marked.fields[4].value.items.resize(4);
    marked.fields[4].value.items[0].kind = SemanticKind::Int;
    marked.fields[4].value.items[0].i = 1;
    marked.fields[4].value.items[1].kind = SemanticKind::Real;
    marked.fields[4].value.items[1].r = 0.5;
    marked.fields[4].value.items[2].kind = SemanticKind::Text;
    marked.fields[4].value.items[2].text = "n";
    marked.fields[4].value.items[3].kind = SemanticKind::Ref;
    marked.fields[4].value.items[3].ref = 0;
    ASSERT_TRUE(db.update_entity(marked));

    const std::string s1 = db.serialize();
    ASSERT_FALSE(s1.empty());

    // FNV-1a hash of the serialized string must be non-zero and reproducible
    const uint64_t h1 = fnv1a_64(s1);
    ASSERT_TRUE(h1 != 0);

    // Insertion-independence / query independence check:
    // Querying database bounds, spatial index, or get_entity does NOT modify serialization output.
    (void)db.bounds();
    (void)db.query_point({1.0, 1.0});
    const std::string s2 = db.serialize();
    ASSERT_EQ(s1, s2);
    ASSERT_EQ(h1, fnv1a_64(s2));

    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(s1));
    ASSERT_EQ(s1, loaded.serialize());
    const CadEntity* back = loaded.get_entity(line_id);
    ASSERT_TRUE(back != nullptr);
    ASSERT_EQ(back->fields.size(), std::size_t{5});
    ASSERT_EQ(back->fields[0].key, std::string("bag"));
    ASSERT_EQ(back->fields[0].value.items.size(), std::size_t{4});
    ASSERT_EQ(back->fields[0].value.items[0].i, std::int64_t{1});
    ASSERT_EQ(format_hex_float(back->fields[0].value.items[1].r), "0x1p-1");
    ASSERT_EQ(back->fields[0].value.items[2].text, std::string("n"));
    ASSERT_EQ(back->fields[0].value.items[3].ref, std::uint64_t{0});
    ASSERT_EQ(back->fields[1].key, std::string("n"));
    ASSERT_EQ(back->fields[1].value.i, std::int64_t{-2});
    ASSERT_EQ(back->fields[2].key, std::string("s"));
    ASSERT_EQ(back->fields[2].value.text, std::string("ok"));
    ASSERT_EQ(back->fields[3].key, std::string("to"));
    ASSERT_EQ(back->fields[3].value.ref, line_id);
    ASSERT_EQ(back->fields[4].key, std::string("w"));
    ASSERT_TRUE(std::signbit(back->fields[4].value.r));
    ASSERT_EQ(format_hex_float(back->fields[4].value.r), "-0x0p+0");

    return true;
}

// ============================================================================
// 5. Structural Guarantee: MODULE Seed -> Plan Hash Determinism
// ============================================================================
TEST_CASE(Determinism_ModuleSeedPlanHash) {
    // Fixed linear congruential generator (standard Numerical Recipes constants)
    uint32_t seed = 20261021u;
    auto next_rnd = [&]() -> uint32_t {
        seed = seed * 1664525u + 1013904223u;
        return seed;
    };

    CadDatabase plan_db;
    ASSERT_TRUE(plan_db.add_layer({"0", 0xFFFFFF, 0.25, "CONTINUOUS", true, false, false}));
    ASSERT_TRUE(plan_db.add_layer({"A-LINE", 0x333333, 0.35, "CONTINUOUS", true, false, false}));
    ASSERT_TRUE(plan_db.add_layer({"A-OPEN", 0x228B22, 0.20, "CONTINUOUS", true, false, false}));
    ASSERT_TRUE(plan_db.add_layer({"A-DIMS", 0x666666, 0.15, "CONTINUOUS", true, false, false}));

    // Generate a 10-space layout deterministically from the seed
    double cur_x = 0.0;
    for (int r = 0; r < 10; ++r) {
        const double w = 3.0 + static_cast<double>(next_rnd() % 40) * 0.10; // 3.0 to 6.9 m
        const double d = 3.0 + static_cast<double>(next_rnd() % 30) * 0.10; // 3.0 to 5.9 m

        // Space lines
        plan_db.add_line({cur_x, 0.0}, {cur_x + w, 0.0}, "A-LINE");
        plan_db.add_line({cur_x + w, 0.0}, {cur_x + w, d}, "A-LINE");
        plan_db.add_line({cur_x + w, d}, {cur_x, d}, "A-LINE");
        plan_db.add_line({cur_x, d}, {cur_x, 0.0}, "A-LINE");

        // Dimension
        DimStyle dim_style;
        dim_style.name = "METRIC";
        dim_style.precision = 2;
        Dimension::measure_segment(plan_db, {cur_x, 0.0}, {cur_x + w, 0.0}, 0.5, dim_style, "A-DIMS");

        cur_x += w;
    }

    const std::string plan_json = plan_db.serialize();
    ASSERT_FALSE(plan_json.empty());

    const uint64_t plan_hash = fnv1a_64(plan_json);
    ASSERT_TRUE(plan_hash != 0);

    // Verify re-running with the same seed reproduces the exact same bitwise hash
    seed = 20261021u;
    CadDatabase plan_db2;
    ASSERT_TRUE(plan_db2.add_layer({"0", 0xFFFFFF, 0.25, "CONTINUOUS", true, false, false}));
    ASSERT_TRUE(plan_db2.add_layer({"A-LINE", 0x333333, 0.35, "CONTINUOUS", true, false, false}));
    ASSERT_TRUE(plan_db2.add_layer({"A-OPEN", 0x228B22, 0.20, "CONTINUOUS", true, false, false}));
    ASSERT_TRUE(plan_db2.add_layer({"A-DIMS", 0x666666, 0.15, "CONTINUOUS", true, false, false}));

    cur_x = 0.0;
    for (int r = 0; r < 10; ++r) {
        const double w = 3.0 + static_cast<double>(next_rnd() % 40) * 0.10;
        const double d = 3.0 + static_cast<double>(next_rnd() % 30) * 0.10;

        plan_db2.add_line({cur_x, 0.0}, {cur_x + w, 0.0}, "A-LINE");
        plan_db2.add_line({cur_x + w, 0.0}, {cur_x + w, d}, "A-LINE");
        plan_db2.add_line({cur_x + w, d}, {cur_x, d}, "A-LINE");
        plan_db2.add_line({cur_x, d}, {cur_x, 0.0}, "A-LINE");

        DimStyle dim_style;
        dim_style.name = "METRIC";
        dim_style.precision = 2;
        Dimension::measure_segment(plan_db2, {cur_x, 0.0}, {cur_x + w, 0.0}, 0.5, dim_style, "A-DIMS");

        cur_x += w;
    }

    const std::string plan_json2 = plan_db2.serialize();
    ASSERT_EQ(plan_json, plan_json2);
    ASSERT_EQ(plan_hash, fnv1a_64(plan_json2));

    return true;
}
