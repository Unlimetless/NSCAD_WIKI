// NSCAD 2D CAD Kernel - entity index integrity
//
// get_entity_mut() used to be public. Through the
// returned CadEntity* a caller could change the id or the type of a stored
// entity: id_index_ then mapped the old id to a slot holding another id, the
// reindex in remove_entity() followed the new id, and get_entity(old id)
// read past the end of the entity vector (abort under _GLIBCXX_ASSERTIONS,
// a stale read in Release). Two entities could share an id, and since
// an id raised that way produced a save that does not reload.
// Contract: get_entity_mut() is kernel-internal; the only public mutation of
// a stored entity is update_entity(), whose id selects the target, so the
// id index, the spatial index, the layer index and the bounds always
// describe the stored entities, and every save reloads.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <set>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// True when the database type exposes a mutable entity pointer to callers.
template <typename Db>
concept HasPublicMutableEntityAccess = requires(Db& db, std::uint64_t id) {
    { db.get_entity_mut(id) };
};

// The A1/T6 misuse: change a stored id in place. Returns false when the
// API makes that impossible (it does not compile for a private accessor).
template <typename Db>
bool set_id_in_place(Db& db, std::uint64_t id, std::uint64_t new_id) {
    if constexpr (HasPublicMutableEntityAccess<Db>) {
        db.get_entity_mut(id)->id = new_id;
        return true;
    } else {
        (void)db;
        (void)id;
        (void)new_id;
        return false;
    }
}

template <typename Db>
bool set_type_in_place(Db& db, std::uint64_t id, EntityType type) {
    if constexpr (HasPublicMutableEntityAccess<Db>) {
        db.get_entity_mut(id)->become(type);
        return true;
    } else {
        (void)db;
        (void)id;
        (void)type;
        return false;
    }
}

// A CadEntity* held across a query, then written: the caches were marked
// dirty only when the pointer was handed out, so they stayed stale.
template <typename Db>
bool move_in_place_after_query(Db& db, std::uint64_t id, const Point2D& center) {
    if constexpr (HasPublicMutableEntityAccess<Db>) {
        CadEntity* held = db.get_entity_mut(id);
        (void)db.query_point(center, 0.0);
        (void)db.bounds();
        held->center_pt() = center;
        return true;
    } else {
        (void)db;
        (void)id;
        (void)center;
        return false;
    }
}

// Public-API view of the index: every stored entity is found by its own id
// at its own address, and ids are non-zero and unique.
bool index_consistent(const CadDatabase& db) {
    std::set<std::uint64_t> seen;
    for (const CadEntity& e : db.entities()) {
        if (e.id == 0 || !seen.insert(e.id).second) return false;
        if (db.get_entity(e.id) != &e) return false;
    }
    return seen.size() == db.size();
}

// The save reloads with the same ids, types and order, and the next id of
// the reloaded document does not collide with a stored one.
bool reloads_same(const CadDatabase& db) {
    const std::string json = serialize_database(db);
    if (json.empty()) return false;
    CadDatabase copy;
    if (!deserialize_database(copy, json).ok || copy.size() != db.size()) return false;
    for (std::size_t i = 0; i < db.size(); ++i) {
        if (copy.entities()[i].id != db.entities()[i].id) return false;
        if (copy.entities()[i].type() != db.entities()[i].type()) return false;
    }
    const std::uint64_t fresh = copy.add_line({0.0, -50.0}, {1.0, -50.0});
    return fresh != 0 && db.get_entity(fresh) == nullptr && index_consistent(copy);
}

bool contains(const std::vector<std::uint64_t>& ids, std::uint64_t id) {
    for (const std::uint64_t v : ids) {
        if (v == id) return true;
    }
    return false;
}

// A horizontal segment. Its box has no height, so a query counts only when
// the box contains that whole segment, not when the box merely crosses it.
CadBlock segment_block(const char* name, double x0, double x1) {
    CadBlock blk;
    blk.name = name;
    blk.base_point = {0.0, 0.0};
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {x0, 0.0};
    line.end_pt() = {x1, 0.0};
    blk.entities.push_back(std::move(line));
    return blk;
}

const Bounds2D kOldSegment({-1.0, -1.0}, {11.0, 1.0});
const Bounds2D kNewSegment({99.0, -1.0}, {111.0, 1.0});
const Bounds2D kCrossing({104.0, -1.0}, {106.0, 1.0});

} // namespace

// A1: renumber b, remove a, look up b. The renumber is impossible in place
// and refused through update_entity; every later lookup stays correct.
TEST_CASE(EntityIndex_RemoveAfterRenumberAttemptKeepsLookups) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 1.0}, {1.0, 1.0});
    const std::uint64_t c = db.add_line({0.0, 2.0}, {1.0, 2.0});
    ASSERT_TRUE(a != 0 && b != 0 && c != 0);

    ASSERT_FALSE(set_id_in_place(db, b, 77));
    CadEntity renamed = *db.get_entity(b);
    renamed.id = 77;
    ASSERT_FALSE(db.update_entity(renamed));
    ASSERT_TRUE(db.last_error() == KernelError::UnknownEntity);
    ASSERT_TRUE(db.get_entity(77) == nullptr);

    ASSERT_TRUE(db.remove_entity(a));
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_TRUE(db.get_entity(a) == nullptr);
    const CadEntity* eb = db.get_entity(b);
    ASSERT_TRUE(eb != nullptr);
    ASSERT_EQ(eb->id, b);
    ASSERT_NEAR(eb->start_pt().y, 1.0, 1e-12);
    ASSERT_TRUE(index_consistent(db));

    ASSERT_TRUE(db.move_to_back(c));
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(db.remove_entity(b));
    ASSERT_TRUE(db.get_entity(b) == nullptr);
    ASSERT_TRUE(db.get_entity(c) != nullptr);
    ASSERT_NEAR(db.get_entity(c)->start_pt().y, 2.0, 1e-12);
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(reloads_same(db));
    return true;
}

// The id and the type of a stored entity cannot change in place. Through
// update_entity a zero or unknown id is refused, and a type change is a
// validated full replacement that keeps the id.
TEST_CASE(EntityIndex_IdAndTypeChangeImpossibleOrRejected) {
    CadDatabase db;
    const std::uint64_t id = db.add_line({0.0, 0.0}, {4.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_FALSE(set_id_in_place(db, id, id + 1000));
    ASSERT_FALSE(set_type_in_place(db, id, EntityType::Circle));

    CadEntity edit = *db.get_entity(id);
    edit.id = 0;
    ASSERT_FALSE(db.update_entity(edit));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityId);
    edit.id = id + 1000;
    ASSERT_FALSE(db.update_entity(edit));
    ASSERT_TRUE(db.last_error() == KernelError::UnknownEntity);

    // An invalid replacement (negative radius) leaves the entity unchanged.
    edit.id = id;
    edit.become(EntityType::Circle);
    edit.radius() = -1.0;
    ASSERT_FALSE(db.update_entity(edit));
    ASSERT_TRUE(db.get_entity(id)->type() == EntityType::Line);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 4.0, 1e-12);

    edit.center_pt() = {2.0, 0.0};
    edit.radius() = 1.0;
    ASSERT_TRUE(db.update_entity(edit));
    ASSERT_TRUE(db.get_entity(id)->type() == EntityType::Circle);
    ASSERT_EQ(db.get_entity(id)->id, id);
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(reloads_same(db));
    return true;
}

// T6: no public operation sequence yields two entities with one id.
TEST_CASE(EntityIndex_DuplicateIdsCannotBeProduced) {
    CadDatabase db;
    std::vector<std::uint64_t> ids;
    for (int i = 0; i < 8; ++i) {
        ids.push_back(db.add_line({0.0, static_cast<double>(i)}, {1.0, static_cast<double>(i)}));
        ASSERT_TRUE(ids.back() != 0);
    }
    ASSERT_FALSE(set_id_in_place(db, ids[0], ids[1]));

    // A copy of ids[0] that carries ids[1] replaces ids[1]; ids[0] stays.
    CadEntity clash = *db.get_entity(ids[0]);
    clash.id = ids[1];
    ASSERT_TRUE(db.update_entity(clash));
    ASSERT_TRUE(db.get_entity(ids[0]) != nullptr);
    ASSERT_NEAR(db.get_entity(ids[1])->start_pt().y, 0.0, 1e-12);
    ASSERT_TRUE(index_consistent(db));

    // Deterministic mixed sequence; the index holds after every operation.
    std::uint64_t seed = 12345;
    auto next = [&seed]() {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        return seed >> 33;
    };
    for (int step = 0; step < 400; ++step) {
        const std::size_t n = db.size();
        const std::uint64_t pick = n == 0 ? 0 : db.entities()[next() % n].id;
        const std::uint64_t other = n == 0 ? 0 : db.entities()[next() % n].id;
        const double y = static_cast<double>(next() % 1000) * 0.5;
        switch (next() % 8) {
            case 0:
                (void)db.add_line({0.0, y}, {2.0, y});
                break;
            case 1:
                if (pick != 0) {
                    CadEntity e = *db.get_entity(pick);
                    e.id = other;   // Retarget: replaces `other`, never adds an id.
                    e.start_pt() = {0.0, y};
                    e.end_pt() = {3.0, y + 1.0};
                    (void)db.update_entity(e);
                }
                break;
            case 2:
                if (pick != 0) (void)db.remove_entity(pick);
                break;
            case 3:
                if (pick != 0) (void)db.move_to_front(pick);
                break;
            case 4:
                if (pick != 0 && other != 0 && pick != other) (void)db.move_below(pick, other);
                break;
            case 5:
                ASSERT_TRUE(db.begin_transaction());
                (void)db.add_line({5.0, y}, {6.0, y});
                if (pick != 0) (void)db.remove_entity(pick);
                if (next() % 2 == 0) {
                    ASSERT_TRUE(db.rollback_transaction());
                } else {
                    ASSERT_TRUE(db.commit_transaction());
                }
                break;
            case 6:
                (void)db.undo();
                break;
            default:
                (void)db.redo();
                break;
        }
        ASSERT_TRUE(index_consistent(db));
        if (step % 50 == 49) {
            ASSERT_TRUE(reloads_same(db));
        }
    }
    return true;
}

// Every mutation the public API allows produces a document that reloads.
TEST_CASE(EntityIndex_SaveAfterAllowedMutationAlwaysReloads) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"L2"}));
    const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t circle = db.add_circle({5.0, 5.0}, 2.0);
    CadBlock blk;
    blk.name = "B";
    CadEntity part;
    part.become(EntityType::Line);
    part.start_pt() = {0.0, 0.0};
    part.end_pt() = {1.0, 1.0};
    blk.entities.push_back(part);
    AttributeDef def{"TAG", "Tag", "0", 0};
    const std::uint64_t def_id = blk.add_attribute_def(def);
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const std::uint64_t ins = db.add_insert("B", {20.0, 20.0});
    ASSERT_TRUE(line != 0 && circle != 0 && ins != 0);
    ASSERT_FALSE(set_id_in_place(db, line, 1000));
    ASSERT_TRUE(reloads_same(db));

    CadEntity e = *db.get_entity(line);
    e.end_pt() = {12.0, 3.0};
    e.layer = "L2";
    ASSERT_TRUE(db.update_entity(e));
    ASSERT_TRUE(reloads_same(db));

    CadEntity i = *db.get_entity(ins);
    AttributeValue av;
    av.tag_def_id = def_id;
    av.value = "V";
    i.attribute_values().push_back(av);
    ASSERT_TRUE(db.update_entity(i));
    ASSERT_TRUE(reloads_same(db));

    ASSERT_TRUE(db.move_entity(circle, {1.0, -1.0}));
    ASSERT_TRUE(db.move_to_back(circle));
    ASSERT_TRUE(reloads_same(db));

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(line));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(line) != nullptr);
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(reloads_same(db));
    return true;
}

// The spatial index, the layer index and the bounds follow a geometry or
// layer change made after they were built, and follow its undo.
TEST_CASE(EntityIndex_SpatialLayerAndBoundsFollowGeometryUpdate) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"A"}));
    ASSERT_TRUE(db.add_layer(CadLayer{"B"}));
    const std::uint64_t id = db.add_circle({0.0, 0.0}, 1.0, "A");
    const std::uint64_t keep = db.add_line({-5.0, -5.0}, {-4.0, -5.0}, "A");
    ASSERT_TRUE(id != 0 && keep != 0);

    // Build every cache first.
    ASSERT_TRUE(contains(db.query_point({1.0, 0.0}, 0.01), id));
    ASSERT_EQ(db.find_by_layer("A").size(), std::size_t{2});
    ASSERT_NEAR(db.bounds().max_pt.x, 1.0, 1e-9);
    ASSERT_FALSE(move_in_place_after_query(db, id, Point2D{100.0, 100.0}));

    CadEntity moved = *db.get_entity(id);
    moved.center_pt() = {100.0, 100.0};
    moved.layer = "B";
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.update_entity(moved));
    ASSERT_TRUE(db.commit_transaction());

    ASSERT_FALSE(contains(db.query_point({1.0, 0.0}, 0.01), id));
    ASSERT_TRUE(contains(db.query_point({101.0, 100.0}, 0.01), id));
    ASSERT_TRUE(contains(db.query_window(Bounds2D({98.0, 98.0}, {102.0, 102.0})), id));
    ASSERT_FALSE(contains(db.query_window(Bounds2D({-2.0, -2.0}, {2.0, 2.0})), id));
    ASSERT_NEAR(db.bounds().max_pt.x, 101.0, 1e-9);
    ASSERT_EQ(db.find_by_layer("A").size(), std::size_t{1});
    ASSERT_TRUE(contains(db.find_by_layer("B"), id));

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(contains(db.query_point({1.0, 0.0}, 0.01), id));
    ASSERT_FALSE(contains(db.query_point({101.0, 100.0}, 0.01), id));
    ASSERT_NEAR(db.bounds().max_pt.x, 1.0, 1e-9);
    ASSERT_TRUE(db.find_by_layer("B").empty());
    ASSERT_TRUE(index_consistent(db));
    return true;
}

// Replacing a block moves the boxes stored for its inserts. The query that
// runs first is what clears the flag left by add_insert. The replace is
// committed, because add_block does not open an undo step of its own.
TEST_CASE(EntityIndex_BlockRedefineRefreshesSpatialQuery) {
    const auto moved = [](const char* name) { return segment_block(name, 100.0, 110.0); };

    CadDatabase direct;
    ASSERT_TRUE(direct.add_block(segment_block("Geom", 0.0, 10.0)));
    const std::uint64_t id = direct.add_insert("Geom", {0.0, 0.0});
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(contains(direct.query_window(kOldSegment), id));
    ASSERT_FALSE(contains(direct.query_window(kNewSegment), id));
    ASSERT_TRUE(direct.begin_transaction());
    ASSERT_TRUE(direct.add_block(moved("Geom")));
    ASSERT_TRUE(direct.commit_transaction());
    ASSERT_FALSE(contains(direct.query_window(kOldSegment), id));
    ASSERT_TRUE(contains(direct.query_window(kNewSegment), id));
    ASSERT_FALSE(contains(direct.query_window(kCrossing), id));
    ASSERT_NEAR(direct.bounds().max_pt.x, 110.0, 1e-9);
    ASSERT_EQ(direct.get_entity(id)->id, id);
    ASSERT_TRUE(direct.undo());
    ASSERT_TRUE(contains(direct.query_window(kOldSegment), id));
    ASSERT_FALSE(contains(direct.query_window(kNewSegment), id));
    ASSERT_NEAR(direct.bounds().max_pt.x, 10.0, 1e-9);
    ASSERT_TRUE(direct.redo());
    ASSERT_TRUE(contains(direct.query_window(kNewSegment), id));
    ASSERT_FALSE(contains(direct.query_window(kOldSegment), id));
    ASSERT_TRUE(index_consistent(direct));

    CadDatabase nested;
    ASSERT_TRUE(nested.add_block(segment_block("Inner", 0.0, 10.0)));
    CadBlock outer;
    outer.name = "Outer";
    outer.base_point = {0.0, 0.0};
    CadEntity ref;
    ref.become(EntityType::Insert);
    ref.block_name() = "Inner";
    ref.insert_pt() = {0.0, 0.0};
    ref.scale() = {1.0, 1.0};
    outer.entities.push_back(std::move(ref));
    ASSERT_TRUE(nested.add_block(std::move(outer)));
    const std::uint64_t outer_id = nested.add_insert("Outer", {0.0, 0.0});
    ASSERT_TRUE(outer_id != 0);
    ASSERT_TRUE(contains(nested.query_window(kOldSegment), outer_id));
    ASSERT_TRUE(nested.begin_transaction());
    ASSERT_TRUE(nested.add_block(moved("Inner")));
    ASSERT_TRUE(nested.commit_transaction());
    ASSERT_FALSE(contains(nested.query_window(kOldSegment), outer_id));
    ASSERT_TRUE(contains(nested.query_window(kNewSegment), outer_id));
    ASSERT_NEAR(nested.bounds().max_pt.x, 110.0, 1e-9);
    ASSERT_TRUE(index_consistent(nested));

    CadDatabase tagged;
    CadBlock marked = segment_block("Tagged", 0.0, 10.0);
    const std::uint64_t old_def = marked.add_attribute_def(AttributeDef{"MARK", "Mark", "", 0});
    ASSERT_TRUE(old_def != 0);
    ASSERT_TRUE(tagged.add_block(std::move(marked)));
    const std::uint64_t tagged_id = tagged.add_insert("Tagged", {0.0, 0.0});
    ASSERT_TRUE(tagged_id != 0);
    CadEntity with_value = *tagged.get_entity(tagged_id);
    AttributeValue av;
    av.tag_def_id = old_def;
    av.value = "V";
    with_value.attribute_values().push_back(av);
    ASSERT_TRUE(tagged.update_entity(with_value));
    ASSERT_TRUE(contains(tagged.query_window(kOldSegment), tagged_id));
    CadBlock retagged = segment_block("Tagged", 100.0, 110.0);
    ASSERT_TRUE(retagged.add_attribute_def(AttributeDef{"PAD", "Pad", "", 0}) != 0);
    const std::uint64_t new_def = retagged.add_attribute_def(AttributeDef{"MARK", "Mark", "", 0});
    ASSERT_TRUE(new_def != old_def);
    ASSERT_TRUE(tagged.begin_transaction());
    ASSERT_TRUE(tagged.add_block(std::move(retagged)));
    ASSERT_TRUE(tagged.commit_transaction());
    ASSERT_TRUE(contains(tagged.query_window(kNewSegment), tagged_id));
    ASSERT_FALSE(contains(tagged.query_window(kOldSegment), tagged_id));
    const CadEntity* stored = tagged.get_entity(tagged_id);
    ASSERT_TRUE(stored != nullptr);
    ASSERT_EQ(stored->attribute_values().size(), std::size_t{1});
    ASSERT_EQ(stored->attribute_values()[0].tag_def_id, new_def);
    ASSERT_TRUE(stored->attribute_values()[0].value == "V");
    ASSERT_TRUE(index_consistent(tagged));
    return true;
}
