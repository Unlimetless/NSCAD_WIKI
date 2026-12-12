// Associative hatch loops obey the same vertex cap as a stored loop.
// policy::MAX_SIMPLE_CHECK_VERTICES is 4096. A derived ring is the
// tessellation of its boundary. A regular n-gon of radius 1000 has chord
// length 2*1000*sin(pi/n): about 1.53 at n=4096 and 1.26 at n=5000, both
// far above GEOMETRIC_EPS, so every vertex counts. A closed polyline of
// 17 vertices at radius 10000 with bulge 1 is 17 semicircles. The arc
// radius is 10000*sin(pi/17), about 1837. The chord error 0.01 asks for
// more than 256 steps on each semicircle (dtheta about 0.006598,
// ceil(pi / 0.006598) = 477), and the tessellator clamps the step count
// to 256. A closed ring keeps n*steps points: 17*256 = 4352, which is
// over 4096. The step chord is about 22, far above MIN_LEN_SQ, so the
// cap sees all 4352.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> kSquare = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

std::vector<Point2D> regular(std::size_t n, double radius) {
    std::vector<Point2D> pts;
    pts.reserve(n);
    const double turn = 2.0 * std::numbers::pi / static_cast<double>(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double a = turn * static_cast<double>(i);
        pts.push_back({radius * std::cos(a), radius * std::sin(a)});
    }
    return pts;
}

bool same_ring(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!a[i].exact_equal(b[i])) return false;
    }
    return true;
}

struct Stamp {
    std::size_t count{0};
    std::size_t depth{0};
    bool redo{false};
    std::string json;
};

Stamp take(const CadDatabase& db) {
    return {db.size(), db.undo_depth(), db.can_redo(), serialize_database(db)};
}

bool same_doc(const CadDatabase& db, const Stamp& before) {
    const Stamp now = take(db);
    return now.count == before.count && now.depth == before.depth && now.redo == before.redo &&
           now.json == before.json;
}

bool refuse_over_cap(CadDatabase& db, uint64_t boundary) {
    HatchKernel hk;
    ASSERT_EQ(db.add_hatch_associative(hk, {boundary}), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    hk.boundary_ids = {boundary};
    hk.flags = HATCH_SOLID | HATCH_ASSOCIATIVE;
    ASSERT_EQ(db.add_hatch(hk), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    CadEntity ent;
    ent.become(EntityType::Hatch);
    ent.hatch().boundary_ids = {boundary};
    ent.hatch().flags = HATCH_SOLID | HATCH_ASSOCIATIVE;
    ASSERT_EQ(db.add_entity(std::move(ent)), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    return true;
}

struct TempFile {
    std::filesystem::path path;
    explicit TempFile(const char* name) : path(std::filesystem::temp_directory_path() / name) {}
    ~TempFile() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
    std::string str() const { return path.string(); }
};

TEST_CASE(AssociativeHatch_OverCapStraight_RefusedUnchanged) {
    // 5000 > 4096, and each chord is about 1.26, so the cap sees 5000 vertices.
    CadDatabase db;
    const uint64_t boundary = db.add_polyline(regular(5000, 1000.0), true);
    ASSERT_TRUE(boundary != 0);
    ASSERT_EQ(db.get_entity(boundary)->points().size(), std::size_t{5000});
    const Stamp before = take(db);
    ASSERT_TRUE(refuse_over_cap(db, boundary));
    ASSERT_TRUE(same_doc(db, before));
    return true;
}

TEST_CASE(AssociativeHatch_OverCapBulge_RefusedUnchanged) {
    // 17 * 256 = 4352 derived vertices, over the cap of 4096.
    const std::vector<Point2D> pts = regular(17, 10000.0);
    const std::vector<double> bulges(17, 1.0);
    const std::vector<Point2D> ring = Geometry::tessellate_polyline(pts, bulges, true);
    ASSERT_EQ(ring.size(), std::size_t{4352});
    ASSERT_TRUE(ring.size() > policy::MAX_SIMPLE_CHECK_VERTICES);
    CadDatabase db;
    const uint64_t boundary = db.add_polyline(pts, bulges, true);
    ASSERT_TRUE(boundary != 0);
    const Stamp before = take(db);
    ASSERT_TRUE(refuse_over_cap(db, boundary));
    ASSERT_TRUE(same_doc(db, before));
    return true;
}

TEST_CASE(AssociativeHatch_AtCap_SaveLoadSameVertices) {
    // 4096 is not greater than the cap, so the associative hatch is stored.
    CadDatabase db;
    const std::vector<Point2D> pts = regular(4096, 1000.0);
    const uint64_t boundary = db.add_polyline(pts, true);
    ASSERT_TRUE(boundary != 0);
    HatchKernel hk;
    const uint64_t hatch = db.add_hatch_associative(hk, {boundary});
    ASSERT_TRUE(hatch != 0);
    ASSERT_EQ(db.last_error(), KernelError::None);
    const std::vector<Point2D> saved =
        db.get_entity(hatch)->hatch().boundary_loops[0].outer.vertices;
    ASSERT_EQ(saved.size(), policy::MAX_SIMPLE_CHECK_VERTICES);
    TempFile file("nscad_associative_hatch_at_cap.nscad");
    ASSERT_TRUE(save_database(db, file.str()).ok);
    CadDatabase loaded;
    ASSERT_TRUE(load_database(loaded, file.str()).ok);
    const CadEntity* back = loaded.get_entity(hatch);
    ASSERT_TRUE(back != nullptr);
    ASSERT_TRUE(same_ring(back->hatch().boundary_loops[0].outer.vertices, saved));
    return true;
}

TEST_CASE(AssociativeHatch_UpdateToOverCap_RefusedUnchanged) {
    // Naming a 5000-vertex boundary would store a ring over the cap.
    CadDatabase db;
    const uint64_t boundary = db.add_polyline(kSquare, true);
    const uint64_t big = db.add_polyline(regular(5000, 1000.0), true);
    ASSERT_TRUE(boundary != 0 && big != 0);
    HatchKernel hk;
    const uint64_t hatch = db.add_hatch_associative(hk, {boundary});
    ASSERT_TRUE(hatch != 0);
    const Stamp before = take(db);
    CadEntity next = *db.get_entity(hatch);
    next.hatch().boundary_ids = {big};
    ASSERT_FALSE(db.update_entity(next));
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    ASSERT_TRUE(same_doc(db, before));
    return true;
}

TEST_CASE(AssociativeHatch_BoundaryPastCap_DissociatesUndoRedo) {
    // Growing the boundary to 5000 vertices makes the derived ring illegal,
    // so the hatch keeps the 4-vertex loop and drops its boundary id and flag.
    CadDatabase db;
    const uint64_t boundary = db.add_polyline(kSquare, true);
    HatchKernel hk;
    const uint64_t hatch = db.add_hatch_associative(hk, {boundary});
    ASSERT_TRUE(boundary != 0 && hatch != 0);
    const std::vector<Point2D> kept =
        db.get_entity(hatch)->hatch().boundary_loops[0].outer.vertices;
    const Stamp before = take(db);
    CadEntity grown = *db.get_entity(boundary);
    grown.points() = regular(5000, 1000.0);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.update_entity(grown));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.commit_transaction());
    const CadEntity* edited = db.get_entity(hatch);
    ASSERT_FALSE(edited->hatch().is_associative());
    ASSERT_TRUE(edited->hatch().boundary_ids.empty());
    ASSERT_TRUE(same_ring(edited->hatch().boundary_loops[0].outer.vertices, kept));
    ASSERT_EQ(db.get_entity(boundary)->points().size(), std::size_t{5000});
    const std::string edited_json = serialize_database(db);
    TempFile file("nscad_associative_hatch_boundary_past_cap.nscad");
    ASSERT_TRUE(save_database(db, file.str()).ok);
    CadDatabase loaded;
    ASSERT_TRUE(load_database(loaded, file.str()).ok);
    const CadEntity* back = loaded.get_entity(hatch);
    ASSERT_TRUE(back != nullptr);
    ASSERT_FALSE(back->hatch().is_associative());
    ASSERT_TRUE(same_ring(back->hatch().boundary_loops[0].outer.vertices, kept));
    ASSERT_EQ(loaded.get_entity(boundary)->points().size(), std::size_t{5000});
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(serialize_database(db), before.json);
    ASSERT_TRUE(db.get_entity(hatch)->hatch().is_associative());
    ASSERT_TRUE(db.can_redo());
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(serialize_database(db), edited_json);
    ASSERT_FALSE(db.get_entity(hatch)->hatch().is_associative());
    ASSERT_EQ(db.get_entity(boundary)->points().size(), std::size_t{5000});
    return true;
}

TEST_CASE(AssociativeHatch_LockedHatchBoundaryPastCap_Unchanged) {
    // A hatch on a locked layer cannot be dissociated, so the
    // boundary edit fails.
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"A", 0xFFFFFF, 0.25, "CONTINUOUS", true, false}));
    const uint64_t boundary = db.add_polyline(kSquare, true);
    HatchKernel hk;
    const uint64_t hatch = db.add_hatch_associative(hk, {boundary}, "A");
    ASSERT_TRUE(boundary != 0 && hatch != 0);
    ASSERT_TRUE(db.set_layer_locked("A", true));
    const Stamp before = take(db);
    CadEntity grown = *db.get_entity(boundary);
    grown.points() = regular(5000, 1000.0);
    ASSERT_FALSE(db.update_entity(grown));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_TRUE(same_doc(db, before));
    ASSERT_TRUE(db.get_entity(hatch)->hatch().is_associative());
    ASSERT_EQ(db.get_entity(boundary)->points().size(), std::size_t{4});
    return true;
}

} // namespace
