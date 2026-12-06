// Load contract gate tests
//
// These tests are test-only: the kernel is NOT modified. They pin the
// observable contract of a document load:
//   a load is rejected while a transaction is open and the open
//          document is left byte-for-byte unchanged,
//   a load into an existing document yields a pristine document:
//          no undo history, no redo history, no selection, no constraints.

#include "test_framework.h"
#include "kernel.h"
#include <cstdio>
#include <string>

using namespace nscad::kernel;

namespace {

// Builds a document that is "dirty" in every way the load contract cares
// about: entities, undo/redo history, a selection and a constraint.
CadDatabase make_dirty(int adds) {
    CadDatabase db;
    for (int i = 0; i < adds; ++i) {
        db.add_line(Point2D{static_cast<double>(i), 0.0},
                    Point2D{static_cast<double>(i + 1), 0.0});
    }
    db.begin_transaction();
    db.add_line(Point2D{100.0, 100.0}, Point2D{110.0, 100.0});
    db.commit_transaction();
    db.undo();  // leaves redo history available

    SelectionSet sel;
    sel.add(1);
    db.set_selection(sel);

    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    c.entity_a = 1;
    c.entity_b = 0;
    db.add_constraint(c);

    return db;
}

// The document that gets loaded: a single line at x = 500.
std::string source_json() {
    CadDatabase src;
    src.add_line(Point2D{500.0, 500.0}, Point2D{600.0, 500.0});
    return src.serialize();
}

// Replaces the first occurrence of `from` with `to`.
std::string replace_str(std::string s, const std::string& from, const std::string& to) {
    const std::size_t p = s.find(from);
    if (p != std::string::npos) {
        s.replace(p, from.size(), to);
    }
    return s;
}

}  // namespace

TEST_CASE(LoadContract_RejectedWhileTransactionOpen) {
    CadDatabase db;
    db.begin_transaction();
    db.add_line(Point2D{1.0, 1.0}, Point2D{2.0, 2.0});
    const std::string before = db.serialize();

    ASSERT_FALSE(db.deserialize(source_json()));
    ASSERT_TRUE(db.serialize() == before);
    ASSERT_TRUE(db.last_error() == KernelError::TransactionActive);
    ASSERT_TRUE(db.in_transaction());

    return true;
}

TEST_CASE(LoadContract_FileLoad_NewDocumentUntouched) {
    const char* path = "load_contract_tmp.nscad";

    CadDatabase src;
    src.add_line(Point2D{500.0, 500.0}, Point2D{600.0, 500.0});
    ASSERT_TRUE(src.save(path));

    {
        auto db = make_dirty(1);
        ASSERT_TRUE(db.can_redo());
        ASSERT_TRUE(db.load(path));

        ASSERT_FALSE(db.can_undo());
        ASSERT_FALSE(db.can_redo());
        ASSERT_TRUE(db.selection().ids().empty());
        ASSERT_EQ(db.constraints().size(), 0u);
        ASSERT_FALSE(db.undo());
        ASSERT_FALSE(db.redo());
        ASSERT_EQ(db.remove_selection(), 0u);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    }

    {
        auto db = make_dirty(2);
        ASSERT_TRUE(db.can_redo());
        ASSERT_TRUE(db.load(path));

        ASSERT_FALSE(db.can_undo());
        ASSERT_FALSE(db.can_redo());
        ASSERT_TRUE(db.selection().ids().empty());
        ASSERT_EQ(db.constraints().size(), 0u);
        ASSERT_FALSE(db.undo());
        ASSERT_FALSE(db.redo());
        ASSERT_EQ(db.remove_selection(), 0u);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    }

    {
        auto db = make_dirty(3);
        ASSERT_TRUE(db.can_redo());
        ASSERT_TRUE(db.load(path));

        ASSERT_FALSE(db.can_undo());
        ASSERT_FALSE(db.can_redo());
        ASSERT_TRUE(db.selection().ids().empty());
        ASSERT_EQ(db.constraints().size(), 0u);
        ASSERT_FALSE(db.undo());
        ASSERT_FALSE(db.redo());
        ASSERT_EQ(db.remove_selection(), 0u);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    }

    std::remove(path);

    return true;
}

TEST_CASE(LoadContract_Deserialize_NewDocumentUntouched) {
    {
        auto db = make_dirty(1);
        ASSERT_TRUE(db.can_redo());
        ASSERT_TRUE(db.deserialize(source_json()));

        ASSERT_FALSE(db.can_undo());
        ASSERT_FALSE(db.can_redo());
        ASSERT_TRUE(db.selection().ids().empty());
        ASSERT_EQ(db.constraints().size(), 0u);
        ASSERT_FALSE(db.undo());
        ASSERT_FALSE(db.redo());
        ASSERT_EQ(db.remove_selection(), 0u);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    }

    {
        auto db = make_dirty(2);
        ASSERT_TRUE(db.can_redo());
        ASSERT_TRUE(db.deserialize(source_json()));

        ASSERT_FALSE(db.can_undo());
        ASSERT_FALSE(db.can_redo());
        ASSERT_TRUE(db.selection().ids().empty());
        ASSERT_EQ(db.constraints().size(), 0u);
        ASSERT_FALSE(db.undo());
        ASSERT_FALSE(db.redo());
        ASSERT_EQ(db.remove_selection(), 0u);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    }

    {
        auto db = make_dirty(3);
        ASSERT_TRUE(db.can_redo());
        ASSERT_TRUE(db.deserialize(source_json()));

        ASSERT_FALSE(db.can_undo());
        ASSERT_FALSE(db.can_redo());
        ASSERT_TRUE(db.selection().ids().empty());
        ASSERT_EQ(db.constraints().size(), 0u);
        ASSERT_FALSE(db.undo());
        ASSERT_FALSE(db.redo());
        ASSERT_EQ(db.remove_selection(), 0u);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    }

    return true;
}

// A failed load must leave the open document untouched:
// the document is parsed into a temporary database and swapped in only on
// success.
TEST_CASE(LoadContract_CorruptLayer_DocumentUntouched) {
    CadDatabase db;
    db.add_line(Point2D{1.0, 1.0}, Point2D{2.0, 2.0});
    db.add_line(Point2D{3.0, 3.0}, Point2D{4.0, 4.0});
    ASSERT_EQ(db.size(), 2u);

    const std::string before = serialize_database(db);

    // A document whose entities carry a duplicate id: the second entity id
    // is rewritten to the first one, which makes the file corrupt.
    CadDatabase src;
    src.add_line(Point2D{10.0, 10.0}, Point2D{11.0, 11.0});
    src.add_line(Point2D{20.0, 20.0}, Point2D{21.0, 21.0});
    std::string bad = src.serialize();
    bad = replace_str(bad, "\"id\": 2", "\"id\": 1");

    auto res = deserialize_database(db, bad);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::CorruptEntity));
    ASSERT_EQ(db.size(), 2u);
    ASSERT_TRUE(serialize_database(db) == before);

    return true;
}

// A successful load replaces the whole document and keeps
// the caller-owned resolve budget.
TEST_CASE(LoadContract_Success_ReplacesDocumentAndKeepsBudget) {
    const char* path = "load_contract_success_tmp.nscad";

    CadDatabase src;
    src.add_line(Point2D{500.0, 500.0}, Point2D{600.0, 500.0});
    ASSERT_TRUE(src.save(path));

    CadDatabase db;
    db.add_line(Point2D{1.0, 1.0}, Point2D{2.0, 2.0});
    db.set_resolve_budget(1234);
    ASSERT_EQ(db.resolve_budget(), 1234u);

    ASSERT_TRUE(db.load(path));

    // The document is replaced by the loaded one.
    ASSERT_EQ(db.size(), 1u);
    ASSERT_TRUE(db.entities()[0].start_pt().x > 499.9 && db.entities()[0].start_pt().x < 500.1);
    ASSERT_TRUE(db.entities()[0].end_pt().x > 599.9 && db.entities()[0].end_pt().x < 600.1);

    // The resolve budget is a caller-owned policy setting and survives the
    // document swap.
    ASSERT_EQ(db.resolve_budget(), 1234u);

    std::remove(path);

    return true;
}

// A file load during an open transaction is refused before the path
// is opened. A missing path is TransactionActive, and the document,
// including the open transaction, stays as it was.
TEST_CASE(LoadContract_FileLoad_RejectedWhileTransactionOpen) {
    CadDatabase db;
    db.add_line(Point2D{1.0, 1.0}, Point2D{2.0, 2.0});
    ASSERT_TRUE(db.begin_transaction());
    const std::string before = db.serialize();
    const char* missing = "no_such_file_open_transaction.nscad";

    ASSERT_FALSE(db.load(missing));
    ASSERT_EQ(db.last_error(), KernelError::TransactionActive);
    ASSERT_TRUE(db.in_transaction());
    ASSERT_TRUE(db.serialize() == before);

    const PersistenceResult res = load_database(db, missing);
    ASSERT_FALSE(res.ok);
    ASSERT_EQ(static_cast<int>(res.error), static_cast<int>(PersistenceError::TransactionActive));
    ASSERT_TRUE(db.in_transaction());
    ASSERT_TRUE(db.serialize() == before);
    return true;
}
