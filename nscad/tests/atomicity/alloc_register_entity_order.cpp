// NSCAD 2D CAD Kernel - register_entity prepare-then-commit: allocation order
//
// Allocation failure is fatal (database.hpp, "Allocation Failure
// Policy"), and this binary is built without exceptions, so a failing
// allocation cannot be injected and survived here. What prepare-then-commit
// guarantees can still be checked directly: every allocation of an insert
// happens while the document is still unchanged. Then a failure at any of
// them leaves no used id, no index entry without its entity and no insert
// missing from the journal.
//
// The probe (tests/alloc_probe.h) is test-only. This file replaces the throwing forms of the
// global operator new and operator delete (malloc/free), so it is built into
// its own binary, kernel_alloc_probe_tests (CMakeLists.txt): inside
// kernel_tests the replacement would hide ASan new/delete mismatch reports
// for the whole suite. MemorySanitizer's runtime defines those operators
// itself, so this file does not, and the --wrap functions below are the
// probe. While armed, each allocation compares the observable
// state of one database (the serialized document, which carries next_id, the
// entity count, the open transaction's delta count and the index entry of the
// id the insert will get) with the state before the call. An allocation seen
// after a visible write counts as late. Before next_id_ moved before
// id_index_.emplace allocated, and at the capacity boundary the index entry
// existed before entities_ grew, so every insert had late allocations.
#include "test_framework.h"
#include "kernel.h"
#include "alloc_probe.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <string>
#include <vector>

using namespace nscad::kernel;
using namespace nscad_alloc_probe;

namespace {

// The id the next add without an explicit id gets: every add in these tests
// is sequential, so it is the largest id plus one.
uint64_t expected_next_id(const CadDatabase& db) {
    uint64_t max_id = 0;
    for (const CadEntity& e : db.entities()) {
        if (e.id > max_id) max_id = e.id;
    }
    return max_id + 1;
}

// Every id in [1, last] either is absent or points at its own entity, and
// the index holds exactly the stored entities.
bool index_consistent(const CadDatabase& db, uint64_t last) {
    std::size_t indexed = 0;
    for (uint64_t id = 1; id <= last; ++id) {
        const CadEntity* p = db.get_entity(id);
        if (p == nullptr) continue;
        const auto& es = db.entities();
        if (p < es.data() || p >= es.data() + es.size() || p->id != id) return false;
        ++indexed;
    }
    return indexed == db.size();
}

// Adds lines until the next add has to grow the entity storage.
void fill_to_capacity(CadDatabase& db) {
    double y = 0.0;
    do {
        (void)db.add_line({0.0, y}, {1.0, y});
        y += 1.0;
    } while (db.entities().size() != db.entities().capacity());
}

} // namespace

// PIE resolves operator new/delete through the PLT, so Valgrind's preload
// replaces them and the probe neither counts nor pairs malloc/free.
// When the linker supports --wrap, the executable's references bind to these
// functions. They call probe_alloc and free, not the operators: LLD (wasm-ld
// included) also wraps a reference inside this file, so a call to
// ::operator new from __wrap__Znwm is __wrap__Znwm again. GNU ld does the
// same once the operators are not defined in this file, which is the MSan
// case below. A linker that rejects --wrap leaves the replacements as the
// ordinary operators.
//
// MemorySanitizer's cxx runtime defines the six operators. Defining them
// here as well does not link. The runtime then owns operator new, and every
// call this binary makes is still redirected to the wrappers.
#if defined(__has_feature)
#  if __has_feature(memory_sanitizer)
#    define NSCAD_PROBE_RUNTIME_OWNS_NEW 1
#  endif
#endif

extern "C" {
void* __wrap__Znwm(std::size_t n) { return nscad_alloc_probe::probe_alloc(n); }
void* __wrap__Znam(std::size_t n) { return nscad_alloc_probe::probe_alloc(n); }
void __wrap__ZdlPv(void* p) { std::free(p); }
void __wrap__ZdaPv(void* p) { std::free(p); }
void __wrap__ZdlPvm(void* p, std::size_t) { std::free(p); }
void __wrap__ZdaPvm(void* p, std::size_t) { std::free(p); }
}

#if !defined(NSCAD_PROBE_RUNTIME_OWNS_NEW)
void* operator new(std::size_t n) { return nscad_alloc_probe::probe_alloc(n); }
void* operator new[](std::size_t n) { return nscad_alloc_probe::probe_alloc(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
#endif

TEST_CASE(AllocOrder_Insert_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    ASSERT_TRUE(db.add_line({0.0, 0.0}, {1.0, 0.0}) != 0);
    const uint64_t id = expected_next_id(db);
    uint64_t got = 0;
    std::size_t allocations = 0;
    std::size_t late = 0;
    {
        ProbeScope probe(db, id);
        got = db.add_line({0.0, 1.0}, {1.0, 1.0});
        allocations = g_probe.allocations;
        late = g_probe.late;
    }
    ASSERT_EQ(got, id);
    ASSERT_TRUE(allocations > 0);   // the probe saw the index allocation
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_TRUE(index_consistent(db, id));
    return true;
}

TEST_CASE(AllocOrder_Insert_AtCapacity_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    fill_to_capacity(db);
    const std::size_t cap = db.entities().capacity();
    const uint64_t id = expected_next_id(db);
    uint64_t got = 0;
    std::size_t late = 0;
    {
        ProbeScope probe(db, id);
        got = db.add_line({5.0, 0.0}, {6.0, 0.0});
        late = g_probe.late;
    }
    ASSERT_EQ(got, id);
    ASSERT_TRUE(db.entities().capacity() > cap);
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_TRUE(index_consistent(db, id));
    return true;
}

TEST_CASE(AllocOrder_Insert_InTransaction_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    fill_to_capacity(db);
    const std::size_t before = db.size();
    ASSERT_TRUE(db.begin_transaction());
    // Two inserts: the first grows the entity storage and the journal, the
    // second runs with an open journal that already holds one delta.
    for (int i = 0; i < 2; ++i) {
        const uint64_t id = expected_next_id(db);
        uint64_t got = 0;
        std::size_t late = 0;
        {
            ProbeScope probe(db, id);
            got = db.add_circle({0.0, static_cast<double>(i)}, 1.0);
            late = g_probe.late;
        }
        ASSERT_EQ(got, id);
        ASSERT_EQ(late, std::size_t{0});
        ASSERT_EQ(db.transaction_delta_count(), static_cast<std::size_t>(i + 1));
    }
    // Both inserts are journalled, so rollback removes them.
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.size(), before);
    ASSERT_TRUE(index_consistent(db, expected_next_id(db) + 2));
    return true;
}

TEST_CASE(AllocOrder_Insert_ExplicitId_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    ASSERT_TRUE(db.add_line({0.0, 0.0}, {1.0, 0.0}) != 0);
    CadEntity e;
    e.become(EntityType::Line);
    e.start_pt() = {0.0, 1.0};
    e.end_pt() = {1.0, 1.0};
    e.id = 40;
    uint64_t got = 0;
    std::size_t late = 0;
    {
        ProbeScope probe(db, 40);
        got = db.add_entity(e);
        late = g_probe.late;
    }
    ASSERT_EQ(got, uint64_t{40});
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_EQ(db.add_line({0.0, 2.0}, {1.0, 2.0}), uint64_t{41});
    ASSERT_TRUE(index_consistent(db, 41));
    return true;
}

// Journal before mutate: the same probe (no watched id) over every
// primitive that writes the document or the journal, outside and inside a
// transaction. Before update_entity, move_entity, remove_entity
// add_layer, load_standard_layers, add_block, add_text_style and
// add_dim_style allocated after their first visible write.

namespace {

const std::string LONG = "_NAME_LONG_ENOUGH_FOR_THE_HEAP";

// Two lines (ids 1 and 2), a layer "A" and a block; in a transaction if `txn`.
void make_doc(CadDatabase& db, bool txn) {
    (void)db.add_line({0.0, 0.0}, {10.0, 0.0});
    (void)db.add_line({0.0, 5.0}, {10.0, 5.0});
    (void)db.add_layer(CadLayer{"A"});
    CadBlock blk;
    blk.name = "OLD" + LONG;
    (void)db.add_block(blk);
    if (txn) (void)db.begin_transaction();
}

// Runs `edit`, which must succeed, with the probe armed; no allocation may
// follow the first visible write.
template <typename Edit>
bool prepared(CadDatabase& db, Edit edit) {
    bool ok = false;
    std::size_t late = 0;
    {
        ProbeScope probe(db, 0);
        ok = edit(db);
        late = g_probe.late;
    }
    ASSERT_TRUE(ok);
    ASSERT_EQ(late, std::size_t{0});
    return true;
}

// Runs `edit` on a fresh document, outside and inside a transaction.
template <typename Edit>
bool prepared_both(Edit edit) {
    for (const bool txn : {false, true}) {
        CadDatabase db;
        make_doc(db, txn);
        ASSERT_TRUE(prepared(db, edit));
    }
    return true;
}

CadEntity edited_line(const CadDatabase& db) {
    CadEntity e = *db.get_entity(1);
    e.end_pt() = {20.0, 0.0};
    e.line_type = "TEXT" + LONG;
    return e;
}

} // namespace

TEST_CASE(AllocOrder_EntityEdits_AllocateBeforeFirstWrite) {
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.move_entity(1, {1.0, 0.0}); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.update_entity(edited_line(d)); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.remove_entity(1); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.move_to_front(1); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.move_above(1, 2); }));
    return true;
}

TEST_CASE(AllocOrder_LayerEdits_AllocateBeforeFirstWrite) {
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.add_layer(CadLayer{"NEW" + LONG}); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) {
        CadLayer up{"a"};
        up.line_type = "TYPE" + LONG;
        return d.add_layer(up);
    }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) {
        const std::vector<CadLayer> std_layers{CadLayer{"S1" + LONG}, CadLayer{"S2" + LONG}, CadLayer{"A"}};
        return d.load_standard_layers(std_layers) == 2;
    }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.set_layer_locked("A", true); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.set_layer_transparency("A", 0.5); }));
    return true;
}

namespace {

CadBlock one_line_block(const std::string& name) {
    CadBlock b;
    b.name = name;
    CadEntity s;
    s.become(EntityType::Line);
    s.end_pt() = {1.0, 0.0};
    b.entities.push_back(s);
    return b;
}

} // namespace

TEST_CASE(AllocOrder_BlockEdits_AllocateBeforeFirstWrite) {
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.add_block(one_line_block("NEW" + LONG)); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.add_block(one_line_block("OLD" + LONG)); }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) { return d.remove_block("OLD" + LONG); }));
    return true;
}

TEST_CASE(AllocOrder_StyleEdits_AllocateBeforeFirstWrite) {
    ASSERT_TRUE(prepared_both([](CadDatabase& d) {
        CadLinetype lt;
        lt.name = "LT" + LONG;
        lt.pattern = {1.0, -0.5};
        lt.pattern_length = 1.5;
        return d.add_linetype(lt);
    }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) {
        CadTextStyle ts;
        ts.name = "TS" + LONG;
        return d.add_text_style(ts);
    }));
    ASSERT_TRUE(prepared_both([](CadDatabase& d) {
        DimStyle ds;
        ds.name = "DS" + LONG;
        return d.add_dim_style(ds);
    }));
    return true;
}

// The journal grows while one transaction runs (past 8 and 16 entries):
// every growth step happens before the move it journals, and rollback
// restores the document exactly.
TEST_CASE(AllocOrder_JournalGrowth_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    make_doc(db, false);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.begin_transaction());
    for (int i = 0; i < 20; ++i) {
        const uint64_t id = (i % 2 == 0) ? 1 : 2;
        ASSERT_TRUE(prepared(db, [id](CadDatabase& d) { return d.move_entity(id, {0.1, 0.0}); }));
    }
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{20});
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.serialize(), before);
    return true;
}
