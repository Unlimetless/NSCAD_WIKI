// NSCAD 2D CAD Kernel - the constraint table is saved and loaded
// Format 0.8.0 and later write "constraints"; load checks each record as
// add_constraint does (CorruptConstraint). 0.8.0 may contain the key.
// 0.6.0 and 0.7.0 files have none.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/policy.hpp"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

Constraint make(ConstraintKind kind, std::uint64_t a, std::uint64_t b = 0) {
    Constraint c;
    c.kind = kind;
    c.entity_a = a;
    c.entity_b = b;
    return c;
}

std::string replaced(std::string s, const std::string& from, const std::string& to) {
    const std::size_t at = s.find(from);
    return at == std::string::npos ? std::string() : s.replace(at, from.size(), to);
}

} // namespace

TEST_CASE(ConstraintSave_RoundTrip) {
    CadDatabase db;
    const std::uint64_t w = db.add_line({0.0, 0.0}, {10.0, 5.0});
    const std::uint64_t w2 = db.add_line({0.0, 2.0}, {10.0, 9.0});
    const std::uint64_t circ = db.add_circle({3.0, 3.0}, 2.0);
    Constraint origin = make(ConstraintKind::Coincident, circ);
    origin.target_point = Point2D{0.0, 0.0};
    Constraint off = make(ConstraintKind::FixedDistance, w);
    off.distance = 0.1;
    off.enabled = false;
    off.anchor_b = {1e-300, -2.5};
    const Constraint all[] = {
        origin, make(ConstraintKind::Coincident, w), make(ConstraintKind::Horizontal, w),
        make(ConstraintKind::Vertical, circ, w2), make(ConstraintKind::Parallel, w, w2),
        make(ConstraintKind::Perpendicular, w2, w), off};
    for (const Constraint& c : all) ASSERT_TRUE(db.add_constraint(c));
    const std::string saved = db.serialize();
    CadDatabase back;
    ASSERT_TRUE(back.deserialize(saved));
    ASSERT_TRUE(back.serialize() == saved);
    ASSERT_EQ(back.constraints().size(), std::size_t{7});
    ASSERT_TRUE(back.constraints().constraints()[0].target_point.has_value());
    ASSERT_FALSE(back.constraints().constraints()[1].target_point.has_value());
    ASSERT_FALSE(back.constraints().constraints()[6].enabled);
    return true;
}

TEST_CASE(ConstraintLoad_RefusesBadRecord) {
    CadDatabase src;
    const std::uint64_t w = src.add_line({0.0, 0.0}, {10.0, 5.0});
    const std::uint64_t circ = src.add_circle({3.0, 3.0}, 2.0);
    ASSERT_TRUE(w == 1 && circ == 2);
    ASSERT_TRUE(src.add_constraint(make(ConstraintKind::Horizontal, w)));
    const std::string good = src.serialize();
    const std::string bad[] = {
        replaced(good, R"("entity_a": 1)", R"("entity_a": 99)"),
        replaced(good, R"("Horizontal")", R"("Sideways")"),
        replaced(good, R"("entity_a": 1)", R"("entity_a": 2)"),
        replaced(good, R"("entity_b": 0)", R"("entity_b": 1)"),
        replaced(good, R"("enabled")", R"("enabeld")"),
        replaced(good, R"("enabled": true)", R"("enabled": 1)"),
    };
    CadDatabase db;
    ASSERT_TRUE(db.deserialize(good));
    for (const std::string& doc : bad) {
        ASSERT_FALSE(doc.empty());
        const PersistenceResult res = deserialize_database(db, doc);
        ASSERT_FALSE(res.ok);
        ASSERT_TRUE(res.error == PersistenceError::CorruptConstraint);
        ASSERT_TRUE(db.serialize() == good);
    }
    ASSERT_TRUE(std::string(to_string(PersistenceError::CorruptConstraint)) == "CorruptConstraint");
    return true;
}

TEST_CASE(ConstraintLoad_OlderVersionHasNone) {
    CadDatabase db;
    const std::uint64_t w = db.add_line({0.0, 0.0}, {10.0, 5.0});
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Horizontal, w)));
    for (const char* ver : {"0.7.0", "0.6.0"}) {
        const std::string old = std::string(R"({"format": "nscad", "version": ")") + ver + R"(", "entities": []})";
        CadDatabase loaded;
        ASSERT_TRUE(loaded.add_constraint(make(ConstraintKind::Coincident, 0)));
        ASSERT_TRUE(loaded.deserialize(old));
        ASSERT_EQ(loaded.constraints().size(), std::size_t{0});
        ASSERT_TRUE(loaded.serialize().find(R"("constraints": [)") != std::string::npos);
    }
    const std::string version_key = std::string("\"version\": \"") + NSCAD_FORMAT_VERSION + "\"";
    const std::string with_key = replaced(db.serialize(), version_key, R"("version": "0.7.0")");
    CadDatabase refused;
    const PersistenceResult res = deserialize_database(refused, with_key);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::InvalidJson);

    // 0.8.0 already wrote constraints. Drop the current-version record arrays
    // and the file still loads.
    std::string v08 = replaced(db.serialize(), version_key, R"("version": "0.8.0")");
    const std::string token = "\"fields\": []";
    for (;;) {
        const std::size_t at = v08.find(token);
        if (at == std::string::npos) break;
        const std::size_t comma = v08.rfind(',', at);
        ASSERT_TRUE(comma != std::string::npos);
        v08.erase(comma, at + token.size() - comma);
    }
    CadDatabase kept;
    const PersistenceResult loaded = deserialize_database(kept, v08);
    ASSERT_TRUE(loaded.ok);
    ASSERT_EQ(kept.constraints().size(), std::size_t{1});
    return true;
}

// The table holds at most policy::MAX_CONSTRAINTS records. The next add
// is refused and the table is left at the cap.
TEST_CASE(ConstraintTable_AddBeyondCapRefused) {
    CadDatabase db;
    const std::uint64_t line = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(line != 0);
    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    c.entity_a = line;
    for (std::size_t i = 0; i < policy::MAX_CONSTRAINTS; ++i) {
        ASSERT_TRUE(db.add_constraint(c));
    }
    ASSERT_EQ(db.constraints().size(), policy::MAX_CONSTRAINTS);
    ASSERT_FALSE(db.add_constraint(c));
    ASSERT_EQ(db.last_error(), KernelError::InvalidConstraint);
    ASSERT_EQ(db.constraints().size(), policy::MAX_CONSTRAINTS);
    return true;
}
