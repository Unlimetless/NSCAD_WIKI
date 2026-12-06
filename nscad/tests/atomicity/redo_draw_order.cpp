// NSCAD 2D CAD Kernel - redo keeps the draw order
//
// A step records the draw order once, before its first reorder
// or removal. When the step added an entity after that snapshot and then
// moved it (for example a MARK marker sent behind the OUTLN lines), redo put
// the entity back at the end of the drawing: 4 1 3 2 came back as 1 3 2 4.
// Undo and redo now give the opposite journal one full draw order that is
// applied after every entity is back. These tests check that redo, and
// undo after redo, give exactly the committed drawing and draw order. The
// allocation side is checked in tests/test_fix138_alloc_redo.cpp.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// The document without its "next_id" line: undo does not give back ids.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

std::vector<uint64_t> draw_order(const CadDatabase& db) {
    std::vector<uint64_t> ids;
    for (const CadEntity& e : db.entities()) {
        ids.push_back(e.id);
    }
    return ids;
}

uint64_t segment(CadDatabase& db, double x0, double y0, double x1, double y1) {
    CadEntity e;
    e.become(EntityType::Line);
    e.layer = "OUTLN";
    e.start_pt() = {x0, y0};
    e.end_pt() = {x1, y1};
    return db.add_entity(e);
}

// A OUTLN layer, a MARK marker block and three lines (ids 1, 2, 3).
std::vector<uint64_t> plan(CadDatabase& db) {
    CadLayer outln;
    outln.name = "OUTLN";
    db.add_layer(outln);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.0, 0.9};
    mark.entities.push_back(leaf);
    db.add_block(mark);
    return {segment(db, 0.0, 0.0, 10.0, 0.0), segment(db, 10.0, 0.0, 10.0, 8.0),
            segment(db, 10.0, 8.0, 0.0, 8.0)};
}

} // namespace

// The reported case: line 2 to the front, a marker added and sent to the
// back in the same step gives 4 1 3 2; redo used to give 1 3 2 4.
TEST_CASE(Redo_MarkerAddedAndSentBack_KeepsPosition) {
    CadDatabase db;
    const std::vector<uint64_t> w = plan(db);
    const std::vector<uint64_t> before = draw_order(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_to_front(w[1]));
    const uint64_t marker = db.add_insert("MARK", {4.0, 0.0});
    ASSERT_TRUE(marker != 0);
    ASSERT_TRUE(db.move_to_back(marker));
    ASSERT_TRUE(db.commit_transaction());
    const std::vector<uint64_t> committed{marker, w[0], w[2], w[1]};
    ASSERT_TRUE(draw_order(db) == committed);
    const std::string after = drawing(db);
    for (int round = 0; round < 2; ++round) {
        ASSERT_TRUE(db.undo());
        ASSERT_TRUE(draw_order(db) == before);
        ASSERT_TRUE(db.redo());
        ASSERT_TRUE(draw_order(db) == committed);
        ASSERT_TRUE(drawing(db) == after);
    }
    return true;
}

// A removal takes the snapshot; the marker added after it and both moves
// must come back on redo: 4 3 2, not 3 2 4.
TEST_CASE(Redo_RemoveAddReorder_SameStep) {
    CadDatabase db;
    const std::vector<uint64_t> w = plan(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(w[0]));
    const uint64_t marker = db.add_insert("MARK", {4.0, 0.0});
    ASSERT_TRUE(db.move_to_back(marker));
    ASSERT_TRUE(db.move_to_front(w[1]));
    ASSERT_TRUE(db.commit_transaction());
    const std::vector<uint64_t> committed{marker, w[2], w[1]};
    ASSERT_TRUE(draw_order(db) == committed);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(draw_order(db) == w);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(draw_order(db) == committed);
    return true;
}

// A nested guard that reorders, adds a marker and sends it back inside the
// outer step: committed, the marker keeps its place on redo; rolled back,
// only the outer change is redone.
TEST_CASE(Redo_NestedGuard_CommitAndRollback) {
    CadDatabase db;
    const std::vector<uint64_t> w = plan(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_to_front(w[0]));
    uint64_t marker = 0;
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.move_to_front(w[2]));
        marker = db.add_insert("MARK", {4.0, 0.0});
        ASSERT_TRUE(db.move_to_back(marker));
        guard.commit();
    }
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.move_to_back(w[2]));
        ASSERT_TRUE(db.add_insert("MARK", {6.0, 0.0}) != 0);
        guard.rollback();
    }
    ASSERT_TRUE(db.commit_transaction());
    const std::vector<uint64_t> committed{marker, w[1], w[0], w[2]};
    ASSERT_TRUE(draw_order(db) == committed);
    const std::string after = drawing(db);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(draw_order(db) == w);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(draw_order(db) == committed);
    ASSERT_TRUE(drawing(db) == after);
    return true;
}

// Twelve steps that each add a marker and send it to the back undo and redo
// to the committed draw order twice; the second round keeps undo_bytes().
TEST_CASE(UndoRedo_ManySteps_TwoRounds) {
    CadDatabase db;
    const std::vector<uint64_t> w = plan(db);
    std::vector<std::vector<uint64_t>> orders{draw_order(db)};
    const std::size_t base = db.undo_depth();
    for (std::size_t i = 0; i < 12; ++i) {
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.move_to_front(w[i % 3]));
        const uint64_t marker = db.add_insert("MARK", {static_cast<double>(i), 0.0});
        ASSERT_TRUE(db.move_to_back(marker));
        ASSERT_TRUE(db.commit_transaction());
        orders.push_back(draw_order(db));
    }
    std::size_t bytes = 0;
    for (int round = 0; round < 2; ++round) {
        for (std::size_t k = 12; k > 0; --k) {
            ASSERT_TRUE(db.undo());
            ASSERT_TRUE(draw_order(db) == orders[k - 1]);
        }
        for (std::size_t k = 1; k <= 12; ++k) {
            ASSERT_TRUE(db.redo());
            ASSERT_TRUE(draw_order(db) == orders[k]);
        }
        ASSERT_EQ(db.undo_depth(), base + 12);
        if (round == 1) ASSERT_EQ(db.undo_bytes(), bytes);
        bytes = db.undo_bytes();
    }
    return true;
}

// Seeded steps of adds, removals and moves (some inside a nested guard
// that commits or rolls back): every undo and redo, over two rounds,
// gives exactly the drawing that was committed at that point.
TEST_CASE(UndoRedo_SeededSteps_MatchCommittedDrawing) {
    for (unsigned seed = 1; seed <= 40; ++seed) {
        std::mt19937 rng(seed);
        CadDatabase db;
        plan(db);
        const auto pick = [&db, &rng]() -> uint64_t {
            if (db.size() == 0) return 0;
            const std::size_t k = static_cast<std::size_t>(rng() % db.size());
            return draw_order(db)[k];
        };
        const auto edit = [&db, &rng, &pick]() {
            const uint64_t id = pick();
            switch (rng() % 5) {
                case 0: db.remove_entity(id); break;
                case 1: db.move_to_front(id); break;
                case 2: db.move_to_back(id); break;
                default: db.add_insert("MARK", {static_cast<double>(rng() % 50), 0.0}); break;
            }
        };
        std::vector<std::string> states{drawing(db)};
        const std::size_t base = db.undo_depth();
        for (int s = 0; s < 8; ++s) {
            ASSERT_TRUE(db.begin_transaction());
            for (int i = 0; i < 4; ++i) edit();
            if (rng() % 3 == 0) {
                TransactionGuard guard(db);
                for (int i = 0; i < 3; ++i) edit();
                if (rng() % 2 == 0) guard.rollback(); else guard.commit();
            }
            for (int i = 0; i < 4; ++i) edit();
            ASSERT_TRUE(db.commit_transaction());
            if (db.undo_depth() - base == states.size()) states.push_back(drawing(db));
        }
        const std::size_t steps = states.size() - 1;
        for (int round = 0; round < 2; ++round) {
            for (std::size_t k = steps; k > 0; --k) {
                ASSERT_TRUE(db.undo());
                ASSERT_TRUE(drawing(db) == states[k - 1]);
            }
            for (std::size_t k = 1; k <= steps; ++k) {
                ASSERT_TRUE(db.redo());
                ASSERT_TRUE(drawing(db) == states[k]);
            }
        }
    }
    return true;
}
