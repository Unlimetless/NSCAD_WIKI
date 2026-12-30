// NSCAD 2D CAD Kernel - Worst-case recursion depth stack tests
//
// The deepest recursions of the kernel are bounded:
//   * the block resolve walks (explode_insert, visit_insert, INSERT bounds)
//     by policy::MAX_EXPLODE_DEPTH / policy::MAX_RESOLVE_DEPTH = 64 nesting levels,
//   * the JSON parser by policy::MAX_JSON_DEPTH = 128 nesting levels.
// The resolve walk used to keep two full CadEntity objects in every
// recursive frame; a wasm -O0 build overflowed the Emscripten default
// 64 KB stack from about 36 nested blocks on.
//
// These cases drive every bounded recursion to its limit. They run in the
// normal kernel_tests binary on every platform and, under Emscripten, also
// in the separate kernel_stack_tests binary, which is linked with the
// default 64 KB stack and stack overflow checks (no 1 MB override), so a
// frame size regression aborts the wasm job.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/persistence.hpp"
#include "nscad/precision.hpp"
#include "nscad/limits.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// Number of blocks in the deepest chain that is resolved without a cut:
// the top-level INSERT resolves block D64 at depth 0, and D0 is reached at
// depth 64 = policy::MAX_EXPLODE_DEPTH = policy::MAX_RESOLVE_DEPTH.
constexpr int kDeepestChain = 65;

// Blocks D0..D(n-1). Block Di holds a line (0,0)-(1,0) and, for i > 0, an
// INSERT of D(i-1) placed at (0,1). Level k of the chain therefore draws a
// line at y = k. Returns the id of a top-level INSERT of D(n-1), or 0.
uint64_t build_chain(CadDatabase& db, int nblocks) {
    for (int i = 0; i < nblocks; ++i) {
        CadBlock blk;
        blk.name = "D" + std::to_string(i);
        CadEntity line;
        line.become(EntityType::Line);
        line.id = 1;
        line.start_pt() = {0.0, 0.0};
        line.end_pt() = {1.0, 0.0};
        blk.entities.push_back(line);
        if (i > 0) {
            CadEntity ins;
            ins.become(EntityType::Insert);
            ins.id = 2;
            ins.block_name() = "D" + std::to_string(i - 1);
            ins.insert_pt() = {0.0, 1.0};
            ins.scale() = {1.0, 1.0};
            blk.entities.push_back(ins);
        }
        if (!db.add_block(std::move(blk))) {
            return 0;
        }
    }
    return db.add_insert("D" + std::to_string(nblocks - 1), {0.0, 0.0});
}

// A minimal valid document with a field "zz" nested `total` levels deep in
// total (the root object is level 1), built from arrays or from objects.
std::string nested_document(std::size_t total, bool objects) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {1.0, 1.0});
    std::string doc = serialize_database(db);
    std::string nest;
    for (std::size_t i = 1; i < total; ++i) nest += objects ? "{\"a\":" : "[";
    nest += "1";
    for (std::size_t i = 1; i < total; ++i) nest += objects ? "}" : "]";
    const std::size_t brace = doc.find('{');
    if (brace == std::string::npos) {
        return std::string();
    }
    doc.insert(brace + 1, "\"zz\":" + nest + ",");
    return doc;
}

} // namespace

// 1) explode_insert with the maximum depth resolves all 65 levels.
TEST_CASE(StackDepth_ChainExplodeMax) {
    CadDatabase db;
    const uint64_t id = build_chain(db, kDeepestChain);
    ASSERT_TRUE(id != 0);
    bool truncated = true;
    const auto parts = db.explode_insert(*db.get_entity(id), policy::MAX_EXPLODE_DEPTH, &truncated);
    ASSERT_FALSE(truncated);
    ASSERT_EQ(parts.size(), static_cast<std::size_t>(kDeepestChain));
    ASSERT_NEAR(parts.front().start_pt().y, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(parts.back().start_pt().y, 64.0, policy::GEOMETRIC_EPS);
    return true;
}

// 2) visit_insert resolves the same 65 levels.
TEST_CASE(StackDepth_ChainVisit) {
    CadDatabase db;
    const uint64_t id = build_chain(db, kDeepestChain);
    ASSERT_TRUE(id != 0);
    std::size_t count = 0;
    bool truncated = true;
    db.visit_insert(*db.get_entity(id), [&count](const CadEntity&) { ++count; }, 0, &truncated);
    ASSERT_FALSE(truncated);
    ASSERT_EQ(count, static_cast<std::size_t>(kDeepestChain));
    return true;
}

// 3) A longer chain is cut at the depth cap: the stack stays bounded and the
//    cut is reported.
TEST_CASE(StackDepth_ChainCutIsBounded) {
    CadDatabase db;
    const uint64_t id = build_chain(db, 200);
    ASSERT_TRUE(id != 0);
    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(id), policy::MAX_EXPLODE_DEPTH, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_EQ(parts.size(), static_cast<std::size_t>(kDeepestChain));
    std::size_t count = 0;
    truncated = false;
    db.visit_insert(*db.get_entity(id), [&count](const CadEntity&) { ++count; }, 0, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_EQ(count, static_cast<std::size_t>(kDeepestChain));
    return true;
}

// 4) Entity bounds and database bounds walk all 65 levels.
TEST_CASE(StackDepth_ChainBounds) {
    CadDatabase db;
    const uint64_t id = build_chain(db, kDeepestChain);
    ASSERT_TRUE(id != 0);
    const Bounds2D eb = db.get_entity(id)->bounds(&db);
    ASSERT_FALSE(eb.is_empty());
    ASSERT_NEAR(eb.max_pt.y, 64.0, policy::GEOMETRIC_EPS);
    const Bounds2D dbb = db.bounds();
    ASSERT_FALSE(dbb.is_empty());
    ASSERT_NEAR(dbb.max_pt.y, 64.0, policy::GEOMETRIC_EPS);
    ASSERT_FALSE(db.bounds_truncated());
    return true;
}

// 5) Save + load of the deepest chain, then the deep walks on the loaded
//    document.
TEST_CASE(StackDepth_ChainSaveLoad) {
    CadDatabase db;
    ASSERT_TRUE(build_chain(db, kDeepestChain) != 0);
    const std::string json = serialize_database(db);
    ASSERT_FALSE(json.empty());
    CadDatabase loaded;
    const auto res = deserialize_database(loaded, json);
    ASSERT_TRUE(res.ok);
    const Bounds2D b = loaded.bounds();
    ASSERT_NEAR(b.max_pt.y, 64.0, policy::GEOMETRIC_EPS);
    ASSERT_FALSE(loaded.bounds_truncated());
    std::size_t inserts = 0;
    for (const auto& ent : loaded.entities()) {
        if (ent.type() != EntityType::Insert) continue;
        ++inserts;
        bool truncated = true;
        const auto parts = loaded.explode_insert(ent, policy::MAX_EXPLODE_DEPTH, &truncated);
        ASSERT_FALSE(truncated);
        ASSERT_EQ(parts.size(), static_cast<std::size_t>(kDeepestChain));
    }
    ASSERT_EQ(inserts, std::size_t{1});
    return true;
}

// 6) JSON nested to the depth limit is parsed (arrays and objects).
// The nesting sits under the key "zz", which no writer emits, so
// the load now stops at that key instead of loading. The message proves
// the parser accepted the depth: the load reached the key check, which runs
// after parsing (test 7 shows one level more fails in the parser).
TEST_CASE(StackDepth_JsonDepthLimitParsed) {
    for (const bool objects : {false, true}) {
        const std::string doc = nested_document(policy::MAX_JSON_DEPTH, objects);
        ASSERT_FALSE(doc.empty());
        CadDatabase db;
        const auto res = deserialize_database(db, doc);
        ASSERT_FALSE(res.ok);
        ASSERT_TRUE(res.error == PersistenceError::InvalidJson);
        ASSERT_EQ(res.message, std::string("Document has an unknown key 'zz'"));
    }
    return true;
}

// 7) One level deeper is refused as a limit problem, not parsed.
TEST_CASE(StackDepth_JsonOverDepthRejected) {
    for (const bool objects : {false, true}) {
        const std::string doc = nested_document(policy::MAX_JSON_DEPTH + 1, objects);
        ASSERT_FALSE(doc.empty());
        CadDatabase db;
        const auto res = deserialize_database(db, doc);
        ASSERT_FALSE(res.ok);
        ASSERT_TRUE(res.error == PersistenceError::DocumentTooLarge);
    }
    return true;
}
