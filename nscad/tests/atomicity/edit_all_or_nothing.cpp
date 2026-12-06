// NSCAD 2D CAD Kernel - all-or-nothing edit operations and undo/redo
//
// An edit operation is applied completely or not at all. Every
// check runs before the first write, so a refused operation leaves the
// document exactly as it was, also inside a transaction the caller opened,
// and last_error() names the check that failed. Operations that open their
// own transaction keep that error across the internal rollback.
//
// Each failure test compares the full state before and after the call:
// entity count, the entities themselves (the serialized document without
// the id counter), the next id, the open transaction and its deltas, the
// undo history and the selection.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::string document_without_next_id(const CadDatabase& db) {
    std::string doc = db.serialize();
    const std::size_t at = doc.find("\"next_id\"");
    if (at != std::string::npos) {
        doc.erase(at, doc.find('\n', at) - at);
    }
    return doc;
}

std::uint64_t next_id_of(const CadDatabase& db) {
    const std::string doc = db.serialize();
    const std::string key = "\"next_id\": ";
    const std::size_t at = doc.find(key);
    if (at == std::string::npos) return 0;
    std::uint64_t value = 0;
    for (std::size_t i = at + key.size(); i < doc.size() && doc[i] >= '0' && doc[i] <= '9'; ++i) {
        value = value * 10 + static_cast<std::uint64_t>(doc[i] - '0');
    }
    return value;
}

struct DocState {
    std::size_t count = 0;
    std::string entities;
    std::uint64_t next_id = 0;
    bool in_txn = false;
    std::size_t deltas = 0;
    std::size_t undo_depth = 0;
    bool can_redo = false;
    std::vector<std::uint64_t> selection;
};

DocState capture(const CadDatabase& db) {
    DocState s;
    s.count = db.size();
    s.entities = document_without_next_id(db);
    s.next_id = next_id_of(db);
    s.in_txn = db.in_transaction();
    s.deltas = db.transaction_delta_count();
    s.undo_depth = db.undo_depth();
    s.can_redo = db.can_redo();
    s.selection = db.selection().ids();
    return s;
}

// Fails the calling test at the first field that differs.
bool unchanged(const DocState& before, const CadDatabase& db) {
    const DocState after = capture(db);
    ASSERT_EQ(after.count, before.count);
    ASSERT_TRUE(after.entities == before.entities);
    ASSERT_EQ(after.next_id, before.next_id);
    ASSERT_EQ(after.in_txn, before.in_txn);
    ASSERT_EQ(after.deltas, before.deltas);
    ASSERT_EQ(after.undo_depth, before.undo_depth);
    ASSERT_EQ(after.can_redo, before.can_redo);
    ASSERT_TRUE(after.selection == before.selection);
    return true;
}

bool add_locked_layer(CadDatabase& db) {
    CadLayer layer;
    layer.name = "LCK";
    return db.add_layer(layer);
}

enum class CornerOp { Fillet, Chamfer };
enum class Refusal { EntityLimit, LineALocked, LineBLocked };

std::uint64_t run_corner(CadDatabase& db, CornerOp op, std::uint64_t a, std::uint64_t b) {
    return op == CornerOp::Fillet ? db.fillet_lines(a, b, 1.0) : db.chamfer_lines(a, b, 1.0, 1.0);
}

// Two lines meeting at the origin. The refusal is set up before the
// optional user transaction opens.
bool corner_refused(CornerOp op, Refusal why, bool in_txn) {
    CadDatabase db;
    ASSERT_TRUE(add_locked_layer(db));
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0}, why == Refusal::LineALocked ? "LCK" : "0");
    const std::uint64_t b = db.add_line({0.0, 0.0}, {0.0, 10.0}, why == Refusal::LineBLocked ? "LCK" : "0");
    ASSERT_TRUE(a != 0 && b != 0);
    if (why == Refusal::EntityLimit) {
        db.set_entity_limit(db.size());
    } else {
        ASSERT_TRUE(db.set_layer_locked("LCK", true));
    }
    if (in_txn) ASSERT_TRUE(db.begin_transaction());

    const DocState before = capture(db);
    ASSERT_EQ(run_corner(db, op, a, b), 0u);
    const KernelError expected =
        why == Refusal::EntityLimit ? KernelError::EntityLimitExceeded : KernelError::LayerLocked;
    ASSERT_TRUE(unchanged(before, db));
    ASSERT_EQ(db.last_error(), expected);

    if (in_txn) {
        // The caller's transaction is still usable and commits nothing.
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_EQ(db.undo_depth(), before.undo_depth);
    }
    return true;
}

} // namespace

// ---------------------------------------------------------------------------
// fillet_lines / chamfer_lines
// ---------------------------------------------------------------------------

TEST_CASE(Fillet_EntityLimit_NoTxn_Unchanged) {
    return corner_refused(CornerOp::Fillet, Refusal::EntityLimit, false);
}

TEST_CASE(Fillet_EntityLimit_InUserTxn_Unchanged) {
    return corner_refused(CornerOp::Fillet, Refusal::EntityLimit, true);
}

TEST_CASE(Fillet_LineALocked_NoTxn_Unchanged) {
    return corner_refused(CornerOp::Fillet, Refusal::LineALocked, false);
}

TEST_CASE(Fillet_LineALocked_InUserTxn_Unchanged) {
    return corner_refused(CornerOp::Fillet, Refusal::LineALocked, true);
}

TEST_CASE(Fillet_LineBLocked_NoTxn_Unchanged) {
    return corner_refused(CornerOp::Fillet, Refusal::LineBLocked, false);
}

TEST_CASE(Fillet_LineBLocked_InUserTxn_Unchanged) {
    return corner_refused(CornerOp::Fillet, Refusal::LineBLocked, true);
}

TEST_CASE(Chamfer_EntityLimit_NoTxn_Unchanged) {
    return corner_refused(CornerOp::Chamfer, Refusal::EntityLimit, false);
}

TEST_CASE(Chamfer_EntityLimit_InUserTxn_Unchanged) {
    return corner_refused(CornerOp::Chamfer, Refusal::EntityLimit, true);
}

TEST_CASE(Chamfer_LineALocked_NoTxn_Unchanged) {
    return corner_refused(CornerOp::Chamfer, Refusal::LineALocked, false);
}

TEST_CASE(Chamfer_LineALocked_InUserTxn_Unchanged) {
    return corner_refused(CornerOp::Chamfer, Refusal::LineALocked, true);
}

TEST_CASE(Chamfer_LineBLocked_NoTxn_Unchanged) {
    return corner_refused(CornerOp::Chamfer, Refusal::LineBLocked, false);
}

TEST_CASE(Chamfer_LineBLocked_InUserTxn_Unchanged) {
    return corner_refused(CornerOp::Chamfer, Refusal::LineBLocked, true);
}

// The success paths still trim both lines and add one entity: one undo step
// outside a transaction, three deltas inside one, all undone by rollback.
TEST_CASE(FilletChamfer_Success_StillApplies) {
    for (const CornerOp op : {CornerOp::Fillet, CornerOp::Chamfer}) {
        for (const bool in_txn : {false, true}) {
            CadDatabase db;
            const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
            const std::uint64_t b = db.add_line({0.0, 0.0}, {0.0, 10.0});
            if (in_txn) ASSERT_TRUE(db.begin_transaction());
            const DocState before = capture(db);
            const std::uint64_t made = run_corner(db, op, a, b);
            ASSERT_TRUE(made != 0);
            ASSERT_EQ(db.last_error(), KernelError::None);
            ASSERT_EQ(db.size(), before.count + 1);
            ASSERT_TRUE(db.get_entity(a)->start_pt().x > 0.5);
            ASSERT_TRUE(db.get_entity(b)->start_pt().y > 0.5);
            if (in_txn) {
                ASSERT_EQ(db.transaction_delta_count(), before.deltas + 3);
                ASSERT_TRUE(db.rollback_transaction());
                ASSERT_EQ(db.size(), before.count);
                ASSERT_TRUE(document_without_next_id(db) == before.entities);
            } else {
                ASSERT_EQ(db.undo_depth(), before.undo_depth + 1);
                ASSERT_TRUE(db.undo());
                ASSERT_TRUE(document_without_next_id(db) == before.entities);
            }
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Single-entity edits that roll back their own transaction keep the error
// ---------------------------------------------------------------------------

TEST_CASE(Trim_LockedLayer_KeepsError) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        ASSERT_TRUE(add_locked_layer(db));
        const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0}, "LCK");
        const std::uint64_t cutter = db.add_line({5.0, -5.0}, {5.0, 5.0});
        ASSERT_TRUE(db.set_layer_locked("LCK", true));
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const DocState before = capture(db);
        ASSERT_FALSE(db.trim_entity(line, {cutter}, {8.0, 0.0}));
        ASSERT_TRUE(unchanged(before, db));
        ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    }
    return true;
}

TEST_CASE(Extend_LockedLayer_KeepsError) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        ASSERT_TRUE(add_locked_layer(db));
        const std::uint64_t line = db.add_line({0.0, 0.0}, {4.0, 0.0}, "LCK");
        const std::uint64_t boundary = db.add_line({8.0, -5.0}, {8.0, 5.0});
        ASSERT_TRUE(db.set_layer_locked("LCK", true));
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const DocState before = capture(db);
        ASSERT_FALSE(db.extend_entity(line, {boundary}, {3.5, 0.0}));
        ASSERT_TRUE(unchanged(before, db));
        ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    }
    return true;
}

TEST_CASE(Offset_LockedLayerOrLimit_KeepsError) {
    for (const bool by_limit : {false, true}) {
        for (const bool in_txn : {false, true}) {
            CadDatabase db;
            ASSERT_TRUE(add_locked_layer(db));
            const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0}, by_limit ? "0" : "LCK");
            if (by_limit) {
                db.set_entity_limit(db.size());
            } else {
                ASSERT_TRUE(db.set_layer_locked("LCK", true));
            }
            if (in_txn) ASSERT_TRUE(db.begin_transaction());
            const DocState before = capture(db);
            ASSERT_TRUE(db.offset_entity(line, 2.0).empty());
            ASSERT_TRUE(unchanged(before, db));
            const KernelError expected =
                by_limit ? KernelError::EntityLimitExceeded : KernelError::LayerLocked;
            ASSERT_EQ(db.last_error(), expected);
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// remove_selection
// ---------------------------------------------------------------------------

namespace {

void select_ids(CadDatabase& db, std::initializer_list<std::uint64_t> ids) {
    SelectionSet sel;
    for (const std::uint64_t id : ids) (void)sel.add(id);
    db.set_selection(sel);
}

bool remove_selection_refused_locked(bool in_txn) {
    CadDatabase db;
    ASSERT_TRUE(add_locked_layer(db));
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0}, "LCK");
    const std::uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});
    ASSERT_TRUE(db.set_layer_locked("LCK", true));
    select_ids(db, {a, b, c});
    if (in_txn) ASSERT_TRUE(db.begin_transaction());

    const DocState before = capture(db);
    ASSERT_EQ(db.remove_selection(), 0u);
    ASSERT_TRUE(unchanged(before, db));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_EQ(db.selection().size(), 3u);
    if (in_txn) ASSERT_TRUE(db.commit_transaction());
    return true;
}

} // namespace

TEST_CASE(RemoveSelection_LockedLayer_NoTxn_Unchanged) {
    return remove_selection_refused_locked(false);
}

TEST_CASE(RemoveSelection_LockedLayer_InUserTxn_Unchanged) {
    return remove_selection_refused_locked(true);
}

// Success removes everything, clears the selection only afterwards, and a
// rollback of the caller's transaction restores every entity.
TEST_CASE(RemoveSelection_Success_ClearsSelectionLast) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const std::uint64_t keep = db.add_line({0.0, 5.0}, {10.0, 5.0});
        const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
        const std::uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
        select_ids(db, {a, b});
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const DocState before = capture(db);
        ASSERT_EQ(db.remove_selection(), 2u);
        ASSERT_EQ(db.last_error(), KernelError::None);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.get_entity(keep) != nullptr);
        ASSERT_TRUE(db.selection().empty());
        ASSERT_EQ(next_id_of(db), before.next_id);
        if (in_txn) {
            ASSERT_TRUE(db.rollback_transaction());
            ASSERT_EQ(db.size(), before.count);
            ASSERT_TRUE(document_without_next_id(db) == before.entities);
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Bulk selection edits that roll back their own transaction keep the error
// ---------------------------------------------------------------------------

// Own transaction only: a refused bulk copy inside a caller's transaction
// and the id counter of a refused copy are covered by
// (test_fix133_op_scope.cpp, test_fix133_selection.cpp).
TEST_CASE(CopySelection_OwnTxn_KeepsError) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    const std::uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});
    select_ids(db, {a, b, c});
    db.set_entity_limit(db.size() + 2);
    const DocState before = capture(db);
    ASSERT_EQ(db.copy_selection({20.0, 0.0}), 0u);
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    const DocState after = capture(db);
    ASSERT_EQ(after.count, before.count);
    ASSERT_TRUE(after.entities == before.entities);
    ASSERT_FALSE(after.in_txn);
    ASSERT_EQ(after.undo_depth, before.undo_depth);
    ASSERT_TRUE(after.selection == before.selection);
    return true;
}

// Own transaction only: a refused transform inside a caller's transaction is
// covered by (test_fix133_op_scope.cpp).
TEST_CASE(TransformSelection_OwnTxn_KeepsError) {
    CadDatabase db;
    SelectionSet sel;
    for (int i = 0; i < 4; ++i) {
        const double x = static_cast<double>(i);
        (void)sel.add(db.add_line({x, 0.0}, {x, 10.0}));
    }
    (void)sel.add(db.add_line({0.0, 20.0}, {1.0, 20.0}));   // degenerate after the scaling
    db.set_selection(sel);
    const DocState before = capture(db);
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(1e-7, 1.0)), 0u);
    ASSERT_TRUE(unchanged(before, db));
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    return true;
}

// ---------------------------------------------------------------------------
// measure_chain / measure_stacked_tiers
// ---------------------------------------------------------------------------
//
// Every dimension is built and checked (counting the dimensions the same
// call inserts before it) before the first write, so a refused call leaves
// the entities, the next id, the dimension style table and the caller's
// transaction exactly as they were. The old code inserted one dimension at
// a time and removed the inserted ones again on failure, which consumed ids,
// kept the new style and left Add, DrawOrder and Remove deltas behind.

namespace {

enum class DimOp { Chain, StackedInner, StackedOuter };
enum class DimRefusal { EntityLimit, LayerLocked };

// Chain: 3 segments. Stacked tiers: an inner chain of 3 segments, then the
// outer tier.
std::vector<std::uint64_t> run_dims(CadDatabase& db, DimOp op, const DimStyle& style,
                                   const char* layer) {
    if (op == DimOp::Chain) {
        const std::vector<Point2D> pts = {{0.0, 0.0}, {10.0, 0.0}, {20.0, 0.0}, {30.0, 0.0}};
        return Dimension::measure_chain(db, pts, 1.5, style, layer);
    }
    const std::vector<Point2D> mids = {{10.0, 0.0}, {20.0, 0.0}};
    return Dimension::measure_stacked_tiers(db, {0.0, 0.0}, {30.0, 0.0}, mids, 2.0, style, layer);
}

DimStyle dim_style_on() {
    DimStyle style;
    style.name = "FIX127";
    return style;
}

// The entity limit admits the first dimension (Chain, StackedInner) or the
// whole inner chain (StackedOuter), so the refusal comes after the old code
// had already inserted something.
bool dims_refused(DimOp op, DimRefusal why, bool in_txn) {
    CadDatabase db;
    ASSERT_TRUE(add_locked_layer(db));
    ASSERT_TRUE(db.add_line({0.0, 5.0}, {10.0, 5.0}) != 0);
    if (why == DimRefusal::EntityLimit) {
        db.set_entity_limit(db.size() + (op == DimOp::StackedOuter ? 3u : 1u));
    } else {
        ASSERT_TRUE(db.set_layer_locked("LCK", true));
    }
    if (in_txn) ASSERT_TRUE(db.begin_transaction());

    const DimStyle style = dim_style_on();
    const char* layer = why == DimRefusal::LayerLocked ? "LCK" : "0";
    const DocState before = capture(db);
    ASSERT_TRUE(run_dims(db, op, style, layer).empty());
    // The two leaks of the old remove-on-failure, checked first by name.
    ASSERT_EQ(next_id_of(db), before.next_id);
    ASSERT_EQ(db.transaction_delta_count(), before.deltas);
    ASSERT_TRUE(unchanged(before, db));
    const KernelError expected =
        why == DimRefusal::EntityLimit ? KernelError::EntityLimitExceeded : KernelError::LayerLocked;
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_FALSE(db.has_dim_style("FIX127"));

    if (in_txn) {
        // The caller's transaction is still usable and commits nothing.
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_EQ(db.undo_depth(), before.undo_depth);
    }
    return true;
}

} // namespace

TEST_CASE(Chain_EntityLimit_NoTxn_Unchanged) {
    return dims_refused(DimOp::Chain, DimRefusal::EntityLimit, false);
}

TEST_CASE(Chain_EntityLimit_InUserTxn_Unchanged) {
    return dims_refused(DimOp::Chain, DimRefusal::EntityLimit, true);
}

TEST_CASE(Chain_LayerLocked_NoTxn_Unchanged) {
    return dims_refused(DimOp::Chain, DimRefusal::LayerLocked, false);
}

TEST_CASE(Chain_LayerLocked_InUserTxn_Unchanged) {
    return dims_refused(DimOp::Chain, DimRefusal::LayerLocked, true);
}

TEST_CASE(StackedTiers_EntityLimitInInnerChain_NoTxn_Unchanged) {
    return dims_refused(DimOp::StackedInner, DimRefusal::EntityLimit, false);
}

TEST_CASE(StackedTiers_EntityLimitInInnerChain_InUserTxn_Unchanged) {
    return dims_refused(DimOp::StackedInner, DimRefusal::EntityLimit, true);
}

TEST_CASE(StackedTiers_EntityLimitAtOuterTier_NoTxn_Unchanged) {
    return dims_refused(DimOp::StackedOuter, DimRefusal::EntityLimit, false);
}

TEST_CASE(StackedTiers_EntityLimitAtOuterTier_InUserTxn_Unchanged) {
    return dims_refused(DimOp::StackedOuter, DimRefusal::EntityLimit, true);
}

TEST_CASE(StackedTiers_LayerLocked_NoTxn_Unchanged) {
    return dims_refused(DimOp::StackedInner, DimRefusal::LayerLocked, false);
}

TEST_CASE(StackedTiers_LayerLocked_InUserTxn_Unchanged) {
    return dims_refused(DimOp::StackedInner, DimRefusal::LayerLocked, true);
}

// The checks keep the order of the old one-by-one inserts: the style name
// of the first dimension is checked before the entity limit.
TEST_CASE(Chain_BadStyleNameBeforeEntityLimit) {
    CadDatabase db;
    db.set_entity_limit(db.size());
    DimStyle style = dim_style_on();
    style.name = "BAD\nNAME";
    const DocState before = capture(db);
    ASSERT_TRUE(run_dims(db, DimOp::Chain, style, "0").empty());
    ASSERT_TRUE(unchanged(before, db));
    ASSERT_EQ(db.last_error(), KernelError::InvalidDimStyle);
    return true;
}

// Success is unchanged: an entity limit that fits exactly is accepted, the
// ids follow the old next id, the outer tier comes last, the style is added,
// and inside a transaction there is one DimStyleTable delta plus one Add per
// dimension, all undone by a rollback.
TEST_CASE(ChainAndStackedTiers_Success_Unchanged) {
    for (const DimOp op : {DimOp::Chain, DimOp::StackedInner}) {
        for (const bool in_txn : {false, true}) {
            CadDatabase db;
            ASSERT_TRUE(db.add_line({0.0, 5.0}, {10.0, 5.0}) != 0);
            const std::size_t n = op == DimOp::Chain ? 3u : 4u;
            db.set_entity_limit(db.size() + n);
            if (in_txn) ASSERT_TRUE(db.begin_transaction());

            const DocState before = capture(db);
            const std::vector<std::uint64_t> ids = run_dims(db, op, dim_style_on(), "0");
            ASSERT_EQ(ids.size(), n);
            for (std::size_t i = 0; i < n; ++i) {
                ASSERT_EQ(ids[i], before.next_id + i);
                ASSERT_TRUE(db.get_entity(ids[i]) != nullptr);
            }
            ASSERT_EQ(db.size(), before.count + n);
            ASSERT_EQ(next_id_of(db), before.next_id + n);
            ASSERT_EQ(db.last_error(), KernelError::None);
            ASSERT_TRUE(db.has_dim_style("FIX127"));
            if (op == DimOp::StackedInner) {
                ASSERT_NEAR(db.get_entity(ids.back())->measured_value(), 30.0, 1e-9);
            }
            if (in_txn) {
                ASSERT_EQ(db.transaction_delta_count(), before.deltas + 1 + n);
                ASSERT_TRUE(db.rollback_transaction());
                ASSERT_EQ(db.size(), before.count);
                ASSERT_TRUE(document_without_next_id(db) == before.entities);
            }
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// undo / redo pre-flight
// ---------------------------------------------------------------------------
//
// undo() and redo() check the whole step before it leaves the journal. A
// refused step returns false with the specific error and changes neither
// the document (entities, layer table, next id) nor the journals: the undo
// depth and can_redo() stay the same, and the step works once the reason
// is gone. Undo and redo respect layer locks; only rollback bypasses them.

namespace {

enum class Step { Undo, Redo };

bool run_step(CadDatabase& db, Step step) {
    return step == Step::Undo ? db.undo() : db.redo();
}

// Refuses `step` with `expected` and leaves everything unchanged.
bool step_refused(CadDatabase& db, Step step, KernelError expected) {
    const DocState before = capture(db);
    ASSERT_FALSE(run_step(db, step));
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_TRUE(unchanged(before, db));
    return true;
}

double start_x(const CadDatabase& db, std::uint64_t id) {
    const CadEntity* e = db.get_entity(id);
    return e != nullptr ? e->start_pt().x : -1.0;
}

// txn{move b (on LCK), move a (on "0")}: b is moved first, so undo (last
// to first) reaches it last and the old code had already reverted a.
bool locked_after_commit(Step step) {
    CadDatabase db;
    ASSERT_TRUE(add_locked_layer(db));
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 5.0}, {10.0, 5.0}, "LCK");
    ASSERT_TRUE(a != 0 && b != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(b, {1.0, 0.0}));
    ASSERT_TRUE(db.move_entity(a, {1.0, 0.0}));
    ASSERT_TRUE(db.commit_transaction());
    if (step == Step::Redo) ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.set_layer_locked("LCK", true));

    ASSERT_TRUE(step_refused(db, step, KernelError::LayerLocked));
    const double moved = step == Step::Undo ? 1.0 : 0.0;
    ASSERT_NEAR(start_x(db, a), moved, 1e-12);
    ASSERT_NEAR(start_x(db, b), moved, 1e-12);

    // The step is still in its journal and applies once the layer is unlocked.
    ASSERT_TRUE(db.set_layer_locked("LCK", false));
    ASSERT_TRUE(run_step(db, step));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(start_x(db, a), 1.0 - moved, 1e-12);
    ASSERT_NEAR(start_x(db, b), 1.0 - moved, 1e-12);
    ASSERT_EQ(db.undo_depth(), step == Step::Undo ? std::size_t{0} : std::size_t{1});
    ASSERT_EQ(db.can_redo(), step == Step::Undo);
    return true;
}

} // namespace

TEST_CASE(Undo_LayerLockedAfterCommit_RefusesUnchanged) {
    return locked_after_commit(Step::Undo);
}

TEST_CASE(Redo_LayerLockedAfterUndo_RefusesUnchanged) {
    return locked_after_commit(Step::Redo);
}

// update_entity() moved an entity between "0" and LCK. With LCK locked
// later, undo and redo are refused whether LCK is the entity's current
// (old) layer or the layer it would return to (new).
TEST_CASE(UndoRedo_LayerChangeToOrFromLockedLayer_Refuses) {
    for (const bool to_locked : {true, false}) {
        for (const Step step : {Step::Undo, Step::Redo}) {
            CadDatabase db;
            ASSERT_TRUE(add_locked_layer(db));
            const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0}, to_locked ? "0" : "LCK");
            ASSERT_TRUE(a != 0);
            CadEntity next = *db.get_entity(a);
            next.layer = to_locked ? "LCK" : "0";
            ASSERT_TRUE(db.begin_transaction());
            ASSERT_TRUE(db.update_entity(next));
            ASSERT_TRUE(db.commit_transaction());
            if (step == Step::Redo) ASSERT_TRUE(db.undo());
            ASSERT_TRUE(db.set_layer_locked("LCK", true));
            ASSERT_TRUE(step_refused(db, step, KernelError::LayerLocked));
        }
    }
    return true;
}

// txn{remove b, move a}: undo re-adds b last. With the limit lowered to
// the current size after the commit, the old code reverted the move,
// failed the re-add, consumed the transaction and pushed a partial redo.
TEST_CASE(Undo_EntityLimit_RefusesUnchanged) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_TRUE(a != 0 && b != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(b));
    ASSERT_TRUE(db.move_entity(a, {1.0, 0.0}));
    ASSERT_TRUE(db.commit_transaction());
    db.set_entity_limit(db.size());

    ASSERT_TRUE(step_refused(db, Step::Undo, KernelError::EntityLimitExceeded));
    ASSERT_NEAR(start_x(db, a), 1.0, 1e-12);
    ASSERT_TRUE(db.get_entity(b) == nullptr);

    db.set_entity_limit(db.size() + 1);
    ASSERT_TRUE(db.undo());
    ASSERT_NEAR(start_x(db, a), 0.0, 1e-12);
    ASSERT_TRUE(db.get_entity(b) != nullptr);
    return true;
}

// txn{add c, move a}, undone; redo re-adds c last.
TEST_CASE(Redo_EntityLimit_RefusesUnchanged) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(a != 0);
    ASSERT_TRUE(db.begin_transaction());
    const std::uint64_t c = db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_TRUE(c != 0);
    ASSERT_TRUE(db.move_entity(a, {1.0, 0.0}));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    db.set_entity_limit(db.size());

    ASSERT_TRUE(step_refused(db, Step::Redo, KernelError::EntityLimitExceeded));
    ASSERT_NEAR(start_x(db, a), 0.0, 1e-12);
    ASSERT_TRUE(db.get_entity(c) == nullptr);

    db.set_entity_limit(db.size() + 1);
    ASSERT_TRUE(db.redo());
    ASSERT_NEAR(start_x(db, a), 1.0, 1e-12);
    ASSERT_TRUE(db.get_entity(c) != nullptr);
    ASSERT_FALSE(db.can_redo());
    return true;
}

// The limit is checked with the count the earlier deltas leave: undo of
// txn{remove b, add c} removes c before it re-adds b, so it fits a limit
// equal to the current size (success unchanged).
TEST_CASE(Undo_EntityLimit_NetCountFits) {
    CadDatabase db;
    const std::uint64_t b = db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_TRUE(b != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(b));
    const std::uint64_t c = db.add_line({0.0, 7.0}, {10.0, 7.0});
    ASSERT_TRUE(c != 0);
    ASSERT_TRUE(db.commit_transaction());
    db.set_entity_limit(db.size());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.get_entity(b) != nullptr);
    ASSERT_TRUE(db.get_entity(c) == nullptr);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.get_entity(b) == nullptr);
    ASSERT_TRUE(db.get_entity(c) != nullptr);
    return true;
}

// Surprise #1: txn{add_layer TMP}, then a line on TMP outside any
// transaction. Undo used to drop TMP and leave the line on a missing layer.
TEST_CASE(Undo_LayerTableDropsUsedLayer_RefusesLayerInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadLayer tmp;
    tmp.name = "TMP";
    ASSERT_TRUE(db.add_layer(tmp));
    ASSERT_TRUE(db.commit_transaction());
    const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0}, "TMP");
    ASSERT_TRUE(line != 0);

    ASSERT_TRUE(step_refused(db, Step::Undo, KernelError::LayerInUse));
    ASSERT_TRUE(db.has_layer("TMP"));

    // Once no entity uses TMP the undo applies.
    ASSERT_TRUE(db.remove_entity(line));
    ASSERT_TRUE(db.undo());
    ASSERT_FALSE(db.has_layer("TMP"));
    return true;
}

// Redo restores the layer table recorded after the add, which lacks a
// layer added outside the history after the undo.
TEST_CASE(Redo_LayerTableDropsUsedLayer_RefusesLayerInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadLayer tmp;
    tmp.name = "TMP";
    ASSERT_TRUE(db.add_layer(tmp));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    CadLayer other;
    other.name = "OTHER";
    ASSERT_TRUE(db.add_layer(other));
    const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0}, "OTHER");
    ASSERT_TRUE(line != 0);

    ASSERT_TRUE(step_refused(db, Step::Redo, KernelError::LayerInUse));
    ASSERT_FALSE(db.has_layer("TMP"));
    ASSERT_TRUE(db.has_layer("OTHER"));
    return true;
}

// A layer table restore that would drop a locked layer is refused too.
TEST_CASE(Undo_LayerTableDropsLockedLayer_Refuses) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadLayer tmp;
    tmp.name = "TMP";
    ASSERT_TRUE(db.add_layer(tmp));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.set_layer_locked("TMP", true));
    ASSERT_TRUE(step_refused(db, Step::Undo, KernelError::LayerLocked));
    ASSERT_TRUE(db.has_layer("TMP"));
    return true;
}

// A layer state change of a layer that is locked now is refused unless it
// only unlocks it. Here undo of set_layer_visible after a later lock would
// restore the whole recorded layer, visible and unlocked.
TEST_CASE(Undo_LayerStateOfLockedLayer_Refuses) {
    CadDatabase db;
    ASSERT_TRUE(add_locked_layer(db));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.set_layer_visible("LCK", false));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.set_layer_locked("LCK", true));
    ASSERT_TRUE(step_refused(db, Step::Undo, KernelError::LayerLocked));
    ASSERT_FALSE(db.get_layer("LCK")->visible);
    return true;
}

// Redo of an add whose id was taken again outside the history: the target
// must be absent (DuplicateEntityId), nothing is applied.
TEST_CASE(Redo_TargetIdTaken_RefusesUnchanged) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(a != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(a, {1.0, 0.0}));
    const std::uint64_t c = db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_TRUE(c != 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    CadEntity again;
    again.become(EntityType::Circle);
    again.id = c;
    again.center_pt() = {50.0, 50.0};
    again.radius() = 1.0;
    ASSERT_EQ(db.add_entity(again), c);

    ASSERT_TRUE(step_refused(db, Step::Redo, KernelError::DuplicateEntityId));
    ASSERT_NEAR(start_x(db, a), 0.0, 1e-12);
    ASSERT_EQ(db.get_entity(c)->type(), EntityType::Circle);
    return true;
}

// A Move entry keeps the entity as it was, so undo restores that
// value instead of translating back by -delta. This test used to pin the
// translation: after a later move outside the history (a to 9e6), undo
// translated a to 1.4e7, out of the coordinate range, and was refused with
// CoordinateOutOfRange. Undo now restores both lines exactly.
TEST_CASE(Undo_MoveAfterLaterMove_RestoresPreMoveValue) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_TRUE(a != 0 && b != 0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(a, {-5.0e6, 0.0}));
    ASSERT_TRUE(db.move_entity(b, {1.0, 0.0}));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.move_entity(a, {1.4e7, 0.0}));

    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(start_x(db, a), 0.0, 0.0);
    ASSERT_NEAR(start_x(db, b), 0.0, 0.0);
    return true;
}

// Success is unchanged: a transaction that adds a layer and puts a line on
// it undoes (line first, then the layer) and redoes (layer first, then the
// line); a committed lock and unlock stay undoable even though the layer is
// locked before the step.
TEST_CASE(UndoRedo_Success_Unchanged) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadLayer tmp;
    tmp.name = "TMP";
    ASSERT_TRUE(db.add_layer(tmp));
    const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0}, "TMP");
    ASSERT_TRUE(line != 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_FALSE(db.has_layer("TMP"));
    ASSERT_TRUE(db.get_entity(line) == nullptr);
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.has_layer("TMP"));
    ASSERT_TRUE(db.get_entity(line) != nullptr);

    for (const bool lock : {true, false}) {
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.set_layer_locked("TMP", lock));
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.undo());
        ASSERT_EQ(db.get_layer("TMP")->locked, !lock);
        ASSERT_TRUE(db.redo());
        ASSERT_EQ(db.get_layer("TMP")->locked, lock);
    }
    ASSERT_EQ(db.undo_depth(), std::size_t{3});
    ASSERT_FALSE(db.can_redo());
    return true;
}

TEST_CASE(LayerInUse_ErrorCodeAppended) {
    ASSERT_EQ(static_cast<int>(KernelError::LayerInUse), 40);
    const std::string msg = to_string(KernelError::LayerInUse);
    ASSERT_TRUE(msg.rfind("LayerInUse", 0) == 0);
    return true;
}
