// NSCAD Kernel - Characterization tests for persistence & hostile inputs
// Captures and documents the existing baseline behaviors from audit harnesses
// (h_a1, h_c2, h_c4, h_doc). Contract tests will tighten these later.

#include "test_framework.h"
#include "kernel.h"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include <string>
#include <cmath>
#include <climits>
#include <cstdint>
#include <bit>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>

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

// ============================================================================
// No silent loss on write.
//
// A NaN or an infinity has no JSON representation. The writer used to emit
// "0.0" for such values, which silently changed the drawing. Saving now
// fails with NonFiniteValue and the previous content of the file is kept.
//
// The test used to plant a NaN coordinate through the
// public get_entity_mut(), which is kernel-internal now; update_entity()
// refuses it. A non-finite layer line weight reached the writer through
// add_layer() until, which refuses it (InvalidLayerProperty); an
// entity line weight (an open validation gap) now drives the write path.
// ============================================================================
TEST_CASE(Hostile_SerializeNonFiniteFails) {
    CadDatabase db;
    const uint64_t id = db.add_line({1.0, 2.0}, {3.0, 4.0});
    ASSERT_TRUE(id != 0u);
    CadEntity edit = *db.get_entity(id);
    edit.start_pt().x = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(db.update_entity(edit));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(id)->start_pt().x, 1.0, 0.0);
    ASSERT_FALSE(serialize_database(db).empty());

    // A non-finite layer value is refused on entry now; it
    // used to be stored, and the save failed only later.
    CadLayer bad_layer{"NAN_LW"};
    bad_layer.line_weight = std::numeric_limits<double>::quiet_NaN();
    const std::size_t layers_before = db.layers().size();
    ASSERT_FALSE(db.add_layer(bad_layer));
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
    ASSERT_EQ(db.layers().size(), layers_before);
    ASSERT_FALSE(serialize_database(db).empty());

    // The save path is still driven with the one non-finite value that can
    // be stored: an entity line weight.
    CadEntity weighted = *db.get_entity(id);
    weighted.line_weight = std::numeric_limits<double>::quiet_NaN();
    if (!db.update_entity(weighted)) {
        return true;   // The gap is closed: nothing non-finite can be stored.
    }

    // The document is refused instead of being written with a false zero.
    ASSERT_TRUE(serialize_database(db).empty());

    const std::string path = "fix66_keep.nscad";
    {
        std::ofstream pre(path, std::ios::out | std::ios::trunc);
        ASSERT_TRUE(pre.is_open());
        pre << "OLD";
    }

    auto r = save_database(db, path);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::NonFiniteValue));

    // The old file content is untouched.
    std::ifstream in(path, std::ios::in | std::ios::binary);
    ASSERT_TRUE(in.is_open());
    std::ostringstream ss;
    ss << in.rdbuf();
    in.close();
    ASSERT_EQ(ss.str(), std::string("OLD"));

    std::remove(path.c_str());
    return true;
}

// A tiny value is not clipped to zero on write: it survives the round trip
// bit for bit.
TEST_CASE(Hostile_TinyValueRoundTrips) {
    CadDatabase a;
    a.add_line({1e-300, 0.0}, {1.0, 1.0});
    const std::string json = serialize_database(a);
    ASSERT_FALSE(json.empty());

    CadDatabase b;
    auto r = deserialize_database(b, json);
    ASSERT_TRUE(r.ok);
    ASSERT_EQ(b.entities().size(), 1u);
    ASSERT_TRUE(std::bit_cast<std::uint64_t>(b.entities()[0].start_pt().x) ==
                std::bit_cast<std::uint64_t>(1e-300));
    return true;
}

TEST_CASE(Hostile_A1_CorruptJsonKeepsDrawing) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    db.add_line({0.0, 0.0}, {0.0, 10.0});
    ASSERT_EQ(db.size(), 2u);

    const std::string before = serialize_database(db);

    CadDatabase src;
    src.add_line({0.0, 0.0}, {1.0, 1.0});
    src.add_line({5.0, 5.0}, {6.0, 6.0});
    std::string bad = src.serialize();
    // Inject duplicate ID: replace "id": 2 with "id": 1
    bad = replace_str(bad, Q("id") + ": 2", Q("id") + ": 1");

    auto res = deserialize_database(db, bad);
    // Contract: load fails with CorruptEntity
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    // Contract: the failed load is atomic, the open drawing is untouched
    ASSERT_EQ(db.size(), 2u);
    ASSERT_TRUE(serialize_database(db) == before);
    return true;
}

// Hostile_C2_BoundaryNumbersInJson moved verbatim to
// tests/test_ub_characterization.cpp (opt-in kernel_ub_characterization
// target): its boundary numbers (next_id 1e300/-5/1e400, id 1e40,
// color_rgb -1e30, precision 1e20) all flow through the out-of-range
// static_casts in json_dom.hpp as_uint64/as_int64 (UBSan findings at
// json_dom.hpp:61/:64); the pinned baseline varies by compiler.
// The UB-free hostile cases below (A1, C4, Doc_C5, Doc_C1, Doc_A7) stay in
// the normal kernel_tests package. UB characterization is intended to
// become a contract test.

TEST_CASE(Hostile_C4_LargePaddedDocument) {
    CadDatabase big;
    for (int i = 0; i < 2000; ++i) {
        big.add_line({static_cast<double>(i % 100), static_cast<double>(i / 100)},
                     {static_cast<double>(i % 100 + 1), static_cast<double>(i / 100)});
    }
    std::string j = big.serialize();

    std::string pad(200000, 'A');
    std::string fmt = Q("format") + ": " + Q("nscad") + ", ";
    std::string hostile = j;
    hostile = replace_str(hostile, fmt, fmt + Q("pad") + ": " + Q(pad) + ", ");

    CadDatabase dst;
    auto r = deserialize_database(dst, hostile);
    // Baseline: accepted without length cap
    ASSERT_TRUE(r.ok);
    ASSERT_EQ(dst.size(), 2000u);
    return true;
}

TEST_CASE(Hostile_Doc_C5_IdZeroRejected) {
    CadDatabase p;
    p.add_line({1.0, 2.0}, {3.0, 4.0});
    std::string sp = p.serialize();

    std::string id1 = Q("id") + ": 1";
    std::string id0 = Q("id") + ": 0";
    std::string z = replace_str(sp, id1, id0);

    CadDatabase zdb;
    auto zr = deserialize_database(zdb, z);
    // Contract: entity id 0 is reserved, so the load fails instead of
    // silently dropping the record.
    ASSERT_FALSE(zr.ok);
    ASSERT_EQ(static_cast<int>(zr.error), static_cast<int>(PersistenceError::CorruptEntity));
    return true;
}

TEST_CASE(Hostile_Doc_C5_DuplicateKeyRejected) {
    CadDatabase p;
    p.add_line({1.0, 2.0}, {3.0, 4.0});
    std::string sp = p.serialize();

    std::string fmt = Q("format") + ": " + Q("nscad");
    std::string dup = fmt + ", " + Q("format") + ": " + Q("duplicate");
    std::string dk = replace_str(sp, fmt, dup);

    CadDatabase dkdb;
    auto dkr = deserialize_database(dkdb, dk);
    // Contract: duplicate object keys are ambiguous and rejected.
    ASSERT_FALSE(dkr.ok);
    ASSERT_EQ(static_cast<int>(dkr.error), static_cast<int>(PersistenceError::InvalidJson));
    return true;
}

TEST_CASE(Hostile_Doc_C1_FloatSerializationPreservation) {
    CadDatabase p;
    p.add_line({0.30000000000099997, 123456.789012345}, {1.0, 1.0});
    std::string s1 = p.serialize();

    CadDatabase q;
    auto r = deserialize_database(q, s1);
    ASSERT_TRUE(r.ok);
    const CadEntity* e = q.get_entity(1);
    ASSERT_TRUE(e != nullptr);
    // Float precision roundtrip characteristics
    ASSERT_TRUE(std::abs(e->start_pt().x - 0.3) < 1e-9);
    ASSERT_TRUE(std::abs(e->start_pt().y - 123456.789) < 1e-3);

    std::string s2 = q.serialize();
    ASSERT_EQ(s1, s2);
    return true;
}

TEST_CASE(Hostile_Doc_A7_StrayEmptyBlockName) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "OPEN";
    blk.base_point = {0.0, 0.0};
    CadEntity sub;
    sub.become(EntityType::Line);
    sub.layer = "0";
    sub.start_pt() = {0.0, 0.0};
    sub.end_pt() = {1.0, 1.0};
    blk.entities.push_back(sub);
    db.add_block(std::move(blk));

    // add_block must NOT leave a stray empty-name block
    // (the moved-from name was previously read as a table key).
    size_t empty_names = 0;
    for (const auto& kv : db.blocks()) {
        if (kv.first.empty()) ++empty_names;
    }
    ASSERT_EQ(empty_names, 0u);
    ASSERT_TRUE(db.has_block("OPEN"));
    return true;
}

// ============================================================================
// Range-checked JSON number -> integer conversions.
//
// A JSON number is a double; converting it to an integer is undefined
// behavior for NaN, infinity, fractional and out-of-range values. The
// persistence layer now rejects such records instead of clamping,
// truncating or wrapping them. The cases below pin that behavior: an
// out-of-range integer field must be rejected with an error result and
// must never crash the loader, while valid values must still load.
// ============================================================================

// Builds a minimal, valid .nscad document whose integer fields are given as
// RAW JSON number literals, so hostile values (1e300, -1, 1.5, 256) can be
// injected exactly as a hostile file would carry them.
static std::string fix25_document(const std::string& next_id_num,
                                   const std::string& layer_color_num,
                                   const std::string& dim_precision_num,
                                   const std::string& entity_id_num,
                                   const std::string& entity_color_num) {
    std::string out;
    out.append("{\n");
    out.append("  \"format\": \"nscad\",\n");
    out.append("  \"version\": \"0.6.0\",\n");
    out.append("  \"next_id\": ").append(next_id_num).append(",\n");
    out.append("  \"layers\": [\n");
    out.append("    {\n");
    out.append("      \"name\": \"0\",\n");
    out.append("      \"color_rgb\": ").append(layer_color_num).append(",\n");
    out.append("      \"line_weight\": 0.25,\n");
    out.append("      \"line_type\": \"CONTINUOUS\",\n");
    out.append("      \"visible\": true\n");
    out.append("    }\n");
    out.append("  ],\n");
    out.append("  \"dim_styles\": [\n");
    out.append("    {\n");
    out.append("      \"name\": \"STANDARD\",\n");
    out.append("      \"precision\": ").append(dim_precision_num).append(",\n");
    out.append("      \"layer\": \"0\"\n");
    out.append("    }\n");
    out.append("  ],\n");
    out.append("  \"entities\": [\n");
    out.append("    {\n");
    out.append("      \"id\": ").append(entity_id_num).append(",\n");
    out.append("      \"type\": \"Line\",\n");
    out.append("      \"layer\": \"0\",\n");
    out.append("      \"color_rgb\": ").append(entity_color_num).append(",\n");
    out.append("      \"line_weight\": 0.25,\n");
    out.append("      \"line_type\": \"BYLAYER\",\n");
    out.append("      \"start_pt\": [0.0, 0.0],\n");
    out.append("      \"end_pt\": [10.0, 0.0]\n");
    out.append("    }\n");
    out.append("  ]\n");
    out.append("}\n");
    return out;
}

// Entity id 1e300 / -1e300 / 1e20 / -1 / 1.5: not representable as uint64,
// so the entity record is corrupt and the document must be rejected (no
// wrap-around id).
TEST_CASE(Hostile_Fix25_EntityIdOutOfRange) {
    const char* hostile_ids[] = {"1e300", "-1e300", "1e20", "-1", "1.5"};
    for (const char* id_num : hostile_ids) {
        CadDatabase db;
        std::string doc = fix25_document("2", "16777215", "2", id_num, "16777215");
        auto r = deserialize_database(db, doc);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
        ASSERT_EQ(db.size(), 0u);
    }
    return true;
}

// A deeply nested JSON document must be rejected by the
// reader (depth limit) instead of overflowing the stack, and the failed load
// must leave the open document untouched.
TEST_CASE(Hostile_DeepJsonRejected) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_EQ(db.size(), 1u);

    const std::string hostile(100000, '[');
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    // The reader stops at the nesting depth limit
    // (policy::MAX_JSON_DEPTH) before it can see the rest of the input, so the
    // only fact it knows is that the limit was exceeded: DocumentTooLarge.
    // Claiming InvalidJson would assert something the reader never saw.
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::DocumentTooLarge));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// Entity color_rgb -1 / 1e300: not representable as uint32, so the entity
// record is corrupt.
TEST_CASE(Hostile_Fix25_EntityColorOutOfRange) {
    const char* hostile_colors[] = {"-1", "-1e300", "1e300", "1e20", "1.5"};
    for (const char* color_num : hostile_colors) {
        CadDatabase db;
        std::string doc = fix25_document("2", "16777215", "2", "1", color_num);
        auto r = deserialize_database(db, doc);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
        ASSERT_EQ(db.size(), 0u);
    }
    return true;
}

// Layer color_rgb 1e300 / -1 / 1e20: not representable as uint32, so the
// layer record is corrupt.
TEST_CASE(Hostile_Fix25_LayerColorOutOfRange) {
    const char* hostile_colors[] = {"1e300", "-1e300", "1e20", "-1", "1.5"};
    for (const char* color_num : hostile_colors) {
        CadDatabase db;
        std::string doc = fix25_document("2", color_num, "2", "1", "16777215");
        auto r = deserialize_database(db, doc);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptLayer));
    }
    return true;
}

// Dim style precision 256 / 1e20: not representable as uint8, so the dim
// style record is corrupt (CorruptStyle).
TEST_CASE(Hostile_Fix25_DimStylePrecisionOutOfRange) {
    const char* hostile_precision[] = {"256", "1e300", "-1e300", "1e20", "-1", "1.5"};
    for (const char* precision_num : hostile_precision) {
        CadDatabase db;
        std::string doc = fix25_document("2", "16777215", precision_num, "1", "16777215");
        auto r = deserialize_database(db, doc);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptStyle));
    }
    return true;
}

// next_id 1.5 / -1 / 1e300: not representable as uint64, so the document is
// corrupt.
TEST_CASE(Hostile_Fix25_NextIdOutOfRange) {
    const char* hostile_next_ids[] = {"1.5", "-1", "1e300", "-1e300", "1e20"};
    for (const char* next_id_num : hostile_next_ids) {
        CadDatabase db;
        std::string doc = fix25_document(next_id_num, "16777215", "2", "1", "16777215");
        auto r = deserialize_database(db, doc);
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::CorruptEntity));
    }
    return true;
}

// The valid values must still load exactly as before: the range check must
// not reject a well-formed document.
TEST_CASE(Hostile_Fix25_ValidIntegerValuesStillLoad) {
    CadDatabase db;
    std::string doc = fix25_document("2", "16777215", "2", "1", "16777215");
    auto r = deserialize_database(db, doc);
    ASSERT_TRUE(r.ok);
    ASSERT_EQ(db.size(), 1u);

    const CadEntity* e = db.get_entity(1);
    ASSERT_TRUE(e != nullptr);
    ASSERT_EQ(e->color_rgb, 16777215u);

    ASSERT_EQ(db.layers().size(), 1u);
    ASSERT_EQ(db.layers()[0].color_rgb, 16777215u);

    ASSERT_EQ(db.dim_styles().size(), 1u);
    ASSERT_EQ(db.dim_styles()[0].precision, 2u);
    return true;
}

// ============================================================================
// Checked file size / document size limit.
// ============================================================================

// policy::checked_stream_size() must reject a negative size (tellg failure),
// a size above the limit, and a size that is not representable in size_t.
TEST_CASE(Hostile_CheckedStreamSize) {
    const std::uint64_t max_bytes = policy::MAX_DOCUMENT_BYTES;
    std::size_t out = 12345;

    // Negative size (tellg failure): rejected, `out` untouched.
    ASSERT_FALSE(policy::checked_stream_size(-1, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(12345));

    // Zero: accepted, out becomes 0.
    ASSERT_TRUE(policy::checked_stream_size(0, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(0));

    // A small size: accepted.
    out = 12345;
    ASSERT_TRUE(policy::checked_stream_size(100, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(100));

    // Exactly at the limit: accepted.
    out = 12345;
    ASSERT_TRUE(policy::checked_stream_size(static_cast<long long>(max_bytes), max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(max_bytes));

    // One byte above the limit: rejected.
    out = 12345;
    ASSERT_FALSE(policy::checked_stream_size(static_cast<long long>(max_bytes) + 1, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(12345));

    // 2^32: rejected under the 256 MiB limit (also wraps on a 32-bit size_t).
    out = 12345;
    ASSERT_FALSE(policy::checked_stream_size(4294967296LL, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(12345));

    // 2^32 + 1: rejected.
    out = 12345;
    ASSERT_FALSE(policy::checked_stream_size(4294967297LL, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(12345));

    // LLONG_MAX: rejected (above the limit).
    out = 12345;
    ASSERT_FALSE(policy::checked_stream_size(LLONG_MAX, max_bytes, out));
    ASSERT_EQ(out, static_cast<std::size_t>(12345));

    // With an unlimited maximum, only the size_t representability matters:
    // 2^32 fits in a 64-bit size_t but not in a 32-bit one.
    out = 12345;
    if (sizeof(std::size_t) == 8) {
        ASSERT_TRUE(policy::checked_stream_size(4294967296LL, UINT64_MAX, out));
        ASSERT_EQ(out, static_cast<std::size_t>(4294967296ULL));
    } else {
        ASSERT_FALSE(policy::checked_stream_size(4294967296LL, UINT64_MAX, out));
        ASSERT_EQ(out, static_cast<std::size_t>(12345));
    }
    return true;
}

// The negative-size guard must reject on its own. With max_bytes =
// UINT64_MAX the limit check cannot reject, and on a 64-bit size_t the
// size_t check cannot either, so only `size < 0` keeps a negative size from
// wrapping (-1 to 2^64 - 1, LLONG_MIN to 2^63) and being accepted.
TEST_CASE(Hostile_CheckedStreamSizeNegativeGuard) {
    for (const long long size : {-1LL, LLONG_MIN + 1, LLONG_MIN}) {
        for (const std::uint64_t max_bytes : {policy::MAX_DOCUMENT_BYTES, std::uint64_t{UINT64_MAX}}) {
            std::size_t out = 12345;
            ASSERT_FALSE(policy::checked_stream_size(size, max_bytes, out));
            ASSERT_EQ(out, static_cast<std::size_t>(12345));
        }
    }
    return true;
}

// A document larger than policy::MAX_DOCUMENT_BYTES must be rejected before
// parsing, and the open document must stay unchanged.
TEST_CASE(Hostile_DeserializeTooLarge) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_EQ(db.size(), 1u);

    const std::string hostile(static_cast<std::size_t>(policy::MAX_DOCUMENT_BYTES) + 1, ' ');
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::DocumentTooLarge));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// ============================================================================
// Loaded entities pass the same validation as API adds.
//
// A document that was tampered with (or produced by a buggy writer) must be
// rejected by the loader, not accepted into the drawing: out-of-range
// coordinates, a reference to an undefined layer, degenerate geometry and an
// out-of-range entity id are all corrupt entity records. The failed load must
// also stay atomic: the open document keeps its content.
// ============================================================================

// Builds the source document used by the hostile load cases: one line from
// (1,2) to (3,4) on the default layer "0".
static std::string fix63_source_document() {
    CadDatabase src;
    src.add_line({1.0, 2.0}, {3.0, 4.0});
    return src.serialize();
}

// Builds the target document used by the hostile load cases: it already holds
// one line, so a rejected load must leave exactly that one line behind.
static CadDatabase fix63_target_document() {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    return db;
}

// A coordinate beyond the coordinate envelope is a corrupt entity record.
TEST_CASE(Hostile_LoadCoordinateOutOfRange) {
    const std::string j = fix63_source_document();
    // The serialized start point of the only entity is "[1.0, 2.0]"; the
    // surrounding key makes the replacement unambiguous.
    const std::string from = Q("start_pt") + ": [1.0, 2.0]";
    const std::string hostile = replace_str(j, from, Q("start_pt") + ": [1e20, 2.0]");

    CadDatabase db = fix63_target_document();
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// An entity on a layer that the document does not define is a corrupt entity
// record. The layer table entry is written as "name": "0"; the entity field
// is the one carrying the "layer" key, so the replacement is anchored on it.
TEST_CASE(Hostile_LoadUndefinedLayer) {
    const std::string j = fix63_source_document();
    // The entity block is written as "type": "Line",\n<indent>"layer": "0",
    // so the replacement is anchored on the type key and cannot hit the
    // layer table entry ("name": "0") or a dim style layer field.
    const std::string from = Q("type") + ": " + Q("Line") + ",\n      " + Q("layer") + ": " + Q("0");
    const std::string hostile = replace_str(j, from, Q("type") + ": " + Q("Line") + ",\n      " + Q("layer") + ": " + Q("NOPE"));

    CadDatabase db = fix63_target_document();
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// A line whose end point equals its start point is degenerate geometry.
TEST_CASE(Hostile_LoadDegenerateLine) {
    const std::string j = fix63_source_document();
    const std::string from = Q("end_pt") + ": [3.0, 4.0]";
    const std::string hostile = replace_str(j, from, Q("end_pt") + ": [1.0, 2.0]");

    CadDatabase db = fix63_target_document();
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// An entity id of UINT64_MAX (2^64-1) is outside the uint64 range the reader
// accepts (it is read as 2^64), so the record is corrupt and rejected.
TEST_CASE(Hostile_LoadIdTooLarge) {
    const std::string j = fix63_source_document();
    const std::string from = Q("id") + ": 1";
    const std::string hostile = replace_str(j, from, Q("id") + ": 18446744073709551615");

    CadDatabase db = fix63_target_document();
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// An id above policy::MAX_ENTITY_ID (2^53 - 1) is
// rejected: above 2^53 a double cannot hold every integer, so the id may
// already have been rounded. (This test used to pin that 2^64 - 2048 loads
// and the id counter continues from it; tests/test_r415_id_exhaustion.cpp
// covers the cap itself.)
TEST_CASE(Hostile_LoadIdAboveCap_Rejected) {
    const std::string j = fix63_source_document();
    const std::string from = Q("id") + ": 1";
    const std::string hostile = replace_str(j, from, Q("id") + ": 18446744073709549568");

    CadDatabase db = fix63_target_document();
    auto res = deserialize_database(db, hostile);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    ASSERT_EQ(db.size(), 1u);
    ASSERT_TRUE(db.last_error() == KernelError::PersistenceFailed);
    return true;
}

// Regression guard: a missing file still reports FileNotFound.
TEST_CASE(Hostile_LoadMissingFile_StillFileNotFound) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_EQ(db.size(), 1u);

    auto res = load_database(db, "this_file_does_not_exist_12345.nscad");
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::FileNotFound));
    ASSERT_EQ(db.size(), 1u);
    return true;
}

// ============================================================================
// Binary mode and atomic save.
//
// The document is written in binary mode (identical bytes on every platform,
// no CRLF) into a temporary file which is then renamed over the target. A
// failed save must leave the previous file intact and must not leave a
// temporary file behind.
// ============================================================================

// The bytes on disk are exactly the serialized document, and no carriage
// return is ever written (a text-mode stream would translate "\n" to "\r\n"
// on Windows).
TEST_CASE(Hostile_SaveIsBinaryExact) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});

    const std::filesystem::path dir = std::filesystem::temp_directory_path();
    const std::filesystem::path path = dir / "nscad_fix69_binary.nscad";
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(std::filesystem::path(path.string() + ".tmp"), ec);

    auto res = save_database(db, path.string());
    ASSERT_TRUE(res.ok);

    std::ifstream in(path, std::ios::in | std::ios::binary);
    ASSERT_TRUE(in.is_open());
    std::ostringstream ss;
    ss << in.rdbuf();
    in.close();
    const std::string content = ss.str();
    ASSERT_EQ(content, serialize_database(db));
    ASSERT_TRUE(content.find('\r') == std::string::npos);
    ASSERT_TRUE(!std::filesystem::exists(std::filesystem::path(path.string() + ".tmp")));

    std::filesystem::remove(path, ec);
    return true;
}

// A missing parent directory makes the save fail with FileWriteError, no
// target file is created and no temporary file is left behind.
TEST_CASE(Hostile_SaveMissingDirFails) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});

    const std::filesystem::path dir = std::filesystem::temp_directory_path();
    const std::filesystem::path missing = dir / "nscad_fix69_no_such_dir";
    std::error_code ec;
    std::filesystem::remove_all(missing, ec);
    ASSERT_TRUE(!std::filesystem::exists(missing));

    const std::filesystem::path path = missing / "x.nscad";
    auto res = save_database(db, path.string());
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::FileWriteError));
    ASSERT_TRUE(!std::filesystem::exists(path));
    ASSERT_TRUE(!std::filesystem::exists(std::filesystem::path(path.string() + ".tmp")));

    std::filesystem::remove_all(missing, ec);
    return true;
}

// If the rename over the target fails, the target is left untouched and the
// temporary file is removed. A directory is used as the target: the write of
// the temporary file succeeds, but renaming a file over a directory fails.
TEST_CASE(Hostile_SaveRenameFailureKeepsTarget) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});

    const std::filesystem::path dir = std::filesystem::temp_directory_path();
    const std::filesystem::path target = dir / "nscad_fix69_dir_target";
    std::error_code ec;
    std::filesystem::remove_all(target, ec);
    ASSERT_TRUE(std::filesystem::create_directories(target, ec));
    {
        std::ofstream keep(target / "keep.txt", std::ios::out | std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(keep.is_open());
        keep << "OLD";
    }

    auto res = save_database(db, target.string());
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::FileWriteError));
    ASSERT_TRUE(std::filesystem::is_directory(target));

    std::ifstream keep(target / "keep.txt", std::ios::in | std::ios::binary);
    ASSERT_TRUE(keep.is_open());
    std::ostringstream ss;
    ss << keep.rdbuf();
    keep.close();
    ASSERT_EQ(ss.str(), std::string("OLD"));

    ASSERT_TRUE(!std::filesystem::exists(std::filesystem::path(target.string() + ".tmp")));

    std::filesystem::remove_all(target, ec);
    return true;
}

// A stale temporary file from an earlier crashed run is overwritten and does
// not survive the save.
TEST_CASE(Hostile_SaveOverwritesStaleTmp) {
    CadDatabase db;
    (void)db.add_line({0.0, 0.0}, {1.0, 1.0});

    const std::filesystem::path dir = std::filesystem::temp_directory_path();
    const std::filesystem::path path = dir / "nscad_fix69_stale_tmp.nscad";
    const std::filesystem::path tmp = std::filesystem::path(path.string() + ".tmp");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(tmp, ec);
    {
        std::ofstream stale(tmp, std::ios::out | std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(stale.is_open());
        stale << "STALE";
    }
    {
        std::ofstream old(path, std::ios::out | std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(old.is_open());
        old << "OLD";
    }

    auto res = save_database(db, path.string());
    ASSERT_TRUE(res.ok);

    std::ifstream in(path, std::ios::in | std::ios::binary);
    ASSERT_TRUE(in.is_open());
    std::ostringstream ss;
    ss << in.rdbuf();
    in.close();
    ASSERT_EQ(ss.str(), serialize_database(db));
    ASSERT_TRUE(!std::filesystem::exists(tmp));

    std::filesystem::remove(path, ec);
    std::filesystem::remove(tmp, ec);
    return true;
}
