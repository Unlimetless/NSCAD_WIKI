// NSCAD 2D CAD Kernel - per-block undo/redo tests
//
// The block table is journalled per block: one delta per CHANGED block
// carries the lookup name plus the previous state of that single block
// (its original map key spelling and its previous value). An empty
// pre_block is a valid state: the block did not exist before the change.
//
// These tests pin the observable contract of that per-block delta:
//   * a rollback restores exactly the previous content of the touched block,
//   * a rollback restores the ORIGINAL key spelling (the block table is
//     case-insensitive, so "Open" and "OPEN" are the same entry),
//   * undo/redo of a committed transaction restores the exact table,
//   * blocks that were not touched are never modified,
//   * a random oracle cross-checks the block table after every step.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/undo_stack.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// One entry of a block table snapshot: the map key (with its exact
// spelling) and the stored block value.
struct TableEntry {
    std::string key;
    CadBlock block;
};

using TableView = std::vector<TableEntry>;

// Copies the block table through the public API.
TableView snapshot_table(const CadDatabase& db) {
    TableView out;
    for (const auto& entry : db.blocks()) {
        out.push_back(TableEntry{entry.first, entry.second});
    }
    return out;
}

// True when both tables have the same keys (exact spelling), the same key
// order, and the same block content (name, base point, entity count and
// entity ids).
bool same_table(const TableView& a, const TableView& b, std::string& why) {
    if (a.size() != b.size()) {
        why = "table size differs (" + std::to_string(a.size()) + " vs " +
              std::to_string(b.size()) + ")";
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        const std::string at = " at index " + std::to_string(i);
        if (a[i].key != b[i].key) {
            why = "key spelling differs" + at + " (" + a[i].key + " vs " + b[i].key + ")";
            return false;
        }
        if (a[i].block.name != b[i].block.name) {
            why = "block name differs" + at + " (" + a[i].block.name + " vs " +
                  b[i].block.name + ")";
            return false;
        }
        if (!a[i].block.base_point.exact_equal(b[i].block.base_point)) {
            why = "base point differs" + at;
            return false;
        }
        if (a[i].block.entities.size() != b[i].block.entities.size()) {
            why = "entity count differs" + at;
            return false;
        }
        for (std::size_t j = 0; j < a[i].block.entities.size(); ++j) {
            if (a[i].block.entities[j].id != b[i].block.entities[j].id) {
                why = "entity id differs" + at;
                return false;
            }
        }
    }
    return true;
}

// A straight LINE entity (never degenerate: start and end differ).
CadEntity make_line(uint64_t id, double x0, double y0, double x1, double y1) {
    CadEntity e;
    e.become(EntityType::Line);
    e.id = id;
    e.start_pt() = Point2D{x0, y0};
    e.end_pt() = Point2D{x1, y1};
    return e;
}

// A block with deterministic content derived from `seed`: the base point and
// the entity ids change with the seed, so two blocks with the same name but
// different seeds are distinguishable.
CadBlock make_block(const std::string& name, uint32_t seed) {
    CadBlock b;
    b.name = name;
    b.base_point = Point2D{static_cast<double>(seed), static_cast<double>(seed) * 0.5};
    const uint64_t count = uint64_t{1} + static_cast<uint64_t>(seed % 3U);
    for (uint64_t i = 0; i < count; ++i) {
        const uint64_t id = static_cast<uint64_t>(seed) * uint64_t{10} + i + uint64_t{1};
        const double x = static_cast<double>(seed);
        b.entities.push_back(make_line(id, x, static_cast<double>(i),
                                       x + 1.0, static_cast<double>(i) + 2.0));
    }
    return b;
}

// Deterministic pseudo random generator (LCG), so the oracle is repeatable.
class Lcg {
public:
    explicit Lcg(uint64_t seed) : state_(seed) {}

    uint64_t next() {
        state_ = state_ * 6364136223846793005ULL + 1442695040888963407ULL;
        return state_;
    }

    uint32_t below(uint32_t bound) {
        return static_cast<uint32_t>((next() >> 33) % static_cast<uint64_t>(bound));
    }

private:
    uint64_t state_;
};

// The 20 base names of the oracle, each used with a random letter case.
std::string oracle_name(uint32_t index) {
    std::string out = "blk";
    out += static_cast<char>('0' + static_cast<char>(index / 10));
    out += static_cast<char>('0' + static_cast<char>(index % 10));
    return out;
}

// Randomizes the letter case of a name ("blk3" -> "BLk3").
std::string mixed_case(const std::string& name, Lcg& rng) {
    std::string out;
    out.reserve(name.size());
    for (const char c : name) {
        if (c >= 'a' && c <= 'z' && rng.below(2) == 0) {
            out += static_cast<char>(c - 'a' + 'A');
        } else {
            out += c;
        }
    }
    return out;
}

} // namespace

// 1) A block added inside a transaction is gone after the rollback, and a
//    redefinition inside a transaction is reverted to the old definition.
TEST_CASE(BlockUndo_RollbackRestoresPreviousBlockState) {
    CadDatabase db;

    // 1a) Add inside a transaction: the rollback removes the block.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(make_block("Alpha", 1)));
    ASSERT_TRUE(db.has_block("Alpha"));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_FALSE(db.has_block("Alpha"));
    ASSERT_TRUE(db.blocks().empty());

    // 1b) Redefine inside a transaction: the rollback brings the old
    //     definition back.
    ASSERT_TRUE(db.add_block(make_block("Alpha", 2)));
    const TableView before = snapshot_table(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(make_block("Alpha", 3)));
    ASSERT_TRUE(db.rollback_transaction());
    std::string why;
    ASSERT_TRUE(same_table(snapshot_table(db), before, why));
    return true;
}

// 2) A block removed inside a transaction is back after the rollback, with
//    its original key spelling.
TEST_CASE(BlockUndo_RollbackRestoresRemovedBlock) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_block("Open", 1)));

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_block("Open"));
    ASSERT_FALSE(db.has_block("Open"));
    ASSERT_TRUE(db.rollback_transaction());

    ASSERT_TRUE(db.has_block("Open"));
    const TableView after = snapshot_table(db);
    ASSERT_EQ(after.size(), std::size_t{1});
    ASSERT_EQ(after[0].key, std::string("Open"));
    return true;
}

// 3) The block table is case-insensitive: "Open" and "OPEN" are the same
//    entry. The rollback restores the original key spelling and the old
//    content, the redo brings the new content back.
TEST_CASE(BlockUndo_CaseInsensitiveRedefineUndoRedo) {
    CadDatabase db;
    const CadBlock marker = make_block("Open", 1);
    ASSERT_TRUE(db.add_block(marker));
    const TableView before = snapshot_table(db);

    const CadBlock marker_upper = make_block("OPEN", 2);

    // 3a) The same sequence inside a transaction, undone by the rollback.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(marker_upper));
    ASSERT_TRUE(db.rollback_transaction());
    std::string why;
    ASSERT_TRUE(same_table(snapshot_table(db), before, why));
    ASSERT_EQ(snapshot_table(db)[0].key, std::string("Open"));

    // 3b) The same sequence committed and undone.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(marker_upper));
    ASSERT_TRUE(db.commit_transaction());
    {
        const TableView now = snapshot_table(db);
        ASSERT_EQ(now.size(), std::size_t{1});
        ASSERT_TRUE(now[0].block.base_point.exact_equal(marker_upper.base_point));
    }
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(same_table(snapshot_table(db), before, why));
    ASSERT_EQ(snapshot_table(db)[0].key, std::string("Open"));

    // 3c) The redo brings the new content back.
    ASSERT_TRUE(db.redo());
    {
        const TableView now = snapshot_table(db);
        ASSERT_EQ(now.size(), std::size_t{1});
        ASSERT_TRUE(now[0].block.base_point.exact_equal(marker_upper.base_point));
        ASSERT_EQ(now[0].block.entities.size(), marker_upper.entities.size());
    }
    return true;
}

// 4) Several adds, redefinitions and removals of the same and of different
//    names inside ONE transaction: the undo restores the exact table before
//    the transaction, the redo the exact table after it. Repeated three
//    times.
TEST_CASE(BlockUndo_MixedChangesInOneTransaction) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_block("A", 1)));
    ASSERT_TRUE(db.add_block(make_block("b", 2)));
    const TableView before = snapshot_table(db);

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(make_block("C", 3)));    // new block
    ASSERT_TRUE(db.add_block(make_block("A", 4)));    // redefine "A"
    ASSERT_TRUE(db.remove_block("B"));               // remove "b" (any case)
    ASSERT_TRUE(db.add_block(make_block("b", 5)));    // redefine "b"
    ASSERT_TRUE(db.add_block(make_block("c", 6)));    // redefine "C" (any case)
    const TableView after = snapshot_table(db);
    ASSERT_TRUE(db.commit_transaction());

    std::string why;
    ASSERT_TRUE(same_table(snapshot_table(db), after, why));

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(same_table(snapshot_table(db), before, why));

    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(same_table(snapshot_table(db), after, why));

    // The same undo/redo pair three more times.
    for (int i = 0; i < 3; ++i) {
        ASSERT_TRUE(db.undo());
        ASSERT_TRUE(same_table(snapshot_table(db), before, why));
        ASSERT_TRUE(db.redo());
        ASSERT_TRUE(same_table(snapshot_table(db), after, why));
    }
    return true;
}

// 5) A chain of five committed transactions: undoing all of them gives the
//    initial table, redoing all of them gives the final table.
TEST_CASE(BlockUndo_TransactionChain) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_block("Start", 1)));
    const TableView initial = snapshot_table(db);

    for (int i = 0; i < 5; ++i) {
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.add_block(make_block("Step" + std::to_string(i),
                                            static_cast<uint32_t>(10 + i))));
        ASSERT_TRUE(db.add_block(make_block("Start", static_cast<uint32_t>(20 + i))));
        ASSERT_TRUE(db.commit_transaction());
    }
    const TableView final_table = snapshot_table(db);

    std::string why;
    for (int i = 0; i < 5; ++i) {
        ASSERT_TRUE(db.undo());
    }
    ASSERT_TRUE(same_table(snapshot_table(db), initial, why));

    for (int i = 0; i < 5; ++i) {
        ASSERT_TRUE(db.redo());
    }
    ASSERT_TRUE(same_table(snapshot_table(db), final_table, why));
    return true;
}

// 6) 200 blocks, one of them redefined inside a transaction: after the
//    rollback the other 199 blocks are unchanged.
TEST_CASE(BlockUndo_UntouchedBlocksAreUnchanged) {
    CadDatabase db;
    for (int i = 0; i < 200; ++i) {
        ASSERT_TRUE(db.add_block(make_block("blk" + std::to_string(i),
                                            static_cast<uint32_t>(i) + 1U)));
    }
    const TableView before = snapshot_table(db);
    ASSERT_EQ(before.size(), std::size_t{200});

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(make_block("blk100", 9999)));
    ASSERT_TRUE(db.rollback_transaction());

    const TableView after = snapshot_table(db);
    ASSERT_EQ(after.size(), std::size_t{200});
    std::string why;
    ASSERT_TRUE(same_table(after, before, why));
    return true;
}

// 7) Random oracle: snapshot history. Every committed transaction appends
//    the table snapshot; undo/redo move a cursor through the history; a
//    rolled back transaction must leave the current snapshot unchanged.
//    The history is trimmed like the UndoStack ring buffer (MAX_DEPTH).
TEST_CASE(BlockUndo_RandomOracle) {
    CadDatabase db;
    Lcg rng(20241013ULL);
    std::vector<TableView> history{snapshot_table(db)};
    std::size_t cursor = 0;

    const auto random_ops = [&](int step, uint32_t extra) {
        for (uint32_t k = 0; k < extra; ++k) {
            const std::string name = mixed_case(oracle_name(rng.below(20)), rng);
            if (rng.below(3) == 0) {
                (void)db.remove_block(name);
            } else {
                (void)db.add_block(make_block(name, static_cast<uint32_t>(step) * 8U + k + 1U));
            }
        }
    };

    for (int step = 0; step < 2000; ++step) {
        const uint32_t op = rng.below(4);
        if (op == 0) { // committed transaction
            ASSERT_TRUE(db.begin_transaction());
            const std::string first = mixed_case(oracle_name(rng.below(20)), rng);
            ASSERT_TRUE(db.add_block(make_block(first, static_cast<uint32_t>(step) * 8U)));
            random_ops(step, rng.below(4));
            ASSERT_TRUE(db.commit_transaction());
            history.resize(cursor + 1);
            history.push_back(snapshot_table(db));
            ++cursor;
            if (history.size() > UndoStack::MAX_DEPTH + 1) {
                history.erase(history.begin());
                --cursor;
            }
        } else if (op == 1) { // rolled back transaction
            ASSERT_TRUE(db.begin_transaction());
            random_ops(step, 1U + rng.below(4));
            ASSERT_TRUE(db.rollback_transaction());
        } else if (op == 2) { // undo
            if (cursor > 0) {
                ASSERT_TRUE(db.undo());
                --cursor;
            } else {
                ASSERT_FALSE(db.undo());
            }
        } else { // redo
            if (cursor + 1 < history.size()) {
                ASSERT_TRUE(db.redo());
                ++cursor;
            } else {
                ASSERT_FALSE(db.redo());
            }
        }

        std::string why;
        if (!same_table(snapshot_table(db), history[cursor], why)) {
            std::cerr << "  oracle mismatch at step " << step << ": " << why << "\n";
            return false;
        }
    }
    return true;
}

