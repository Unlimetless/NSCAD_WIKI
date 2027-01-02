// Hatch pattern angle under reflection, negative INSERT scale, and rotation.
#include "test_framework.h"
#include "kernel.h"

#include <cmath>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> kSquare{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

HatchKernel pattern_fill(const char* name, double angle_rad) {
    HatchKernel hk;
    hk.pattern_id = name;
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    hk.angle_rad = angle_rad;
    PolygonWithHoles shape;
    shape.outer = Polygon2D(kSquare);
    hk.boundary_loops.push_back(shape);
    return hk;
}

double pattern_base(const char* name) {
    const HatchPattern* pat = PatternTable::instance().get(name);
    if (pat != nullptr && !pat->lines.empty()) {
        return pat->lines[0].angle_rad;
    }
    return 0.0;
}

bool fill_parallel_to(const HatchKernel& hk, double world_angle) {
    const HatchResult res = compute_hatch_fill(hk);
    if (res.error != KernelError::None || res.segments.empty()) {
        return false;
    }
    double sn = 0.0;
    double cs = 0.0;
    math::sincos(world_angle, sn, cs);
    for (const HatchSegment& seg : res.segments) {
        const double dx = seg.p2.x - seg.p1.x;
        const double dy = seg.p2.y - seg.p1.y;
        const double len = math::hypot(dx, dy);
        if (!(len > 0.0)) {
            return false;
        }
        if (std::abs(dx * sn - dy * cs) > 1e-6 * len) {
            return false;
        }
    }
    return true;
}

bool fill_uses_family_angles(const HatchKernel& hk, const std::vector<double>& worlds) {
    const HatchResult res = compute_hatch_fill(hk);
    if (res.error != KernelError::None || res.segments.empty() || worlds.empty()) {
        return false;
    }
    std::vector<double> sn(worlds.size());
    std::vector<double> cs(worlds.size());
    for (std::size_t i = 0; i < worlds.size(); ++i) {
        math::sincos(worlds[i], sn[i], cs[i]);
    }
    for (const HatchSegment& seg : res.segments) {
        const double dx = seg.p2.x - seg.p1.x;
        const double dy = seg.p2.y - seg.p1.y;
        const double len = math::hypot(dx, dy);
        if (!(len > 0.0)) {
            return false;
        }
        bool matched = false;
        for (std::size_t i = 0; i < worlds.size(); ++i) {
            if (std::abs(dx * sn[i] - dy * cs[i]) <= 1e-6 * len) {
                matched = true;
                break;
            }
        }
        if (!matched) {
            return false;
        }
    }
    return true;
}

Point2D reflected_dir(const Transform2D& m, double world_angle) {
    double sn = 0.0;
    double cs = 0.0;
    math::sincos(world_angle, sn, cs);
    return m.transform_vector(Point2D{cs, sn});
}

double dir_angle(const Point2D& v) {
    return Geometry::normalize_angle(math::atan2(v.y, v.x));
}

uint64_t add_baked(CadDatabase& db, const HatchKernel& hk) {
    return db.add_hatch_baked(hk);
}

bool transform_one(CadDatabase& db, uint64_t id, const Transform2D& m) {
    SelectionSet sel;
    if (!sel.add(id) || !db.set_selection(sel)) {
        return false;
    }
    return db.transform_selection(m) == 1u;
}

} // namespace

TEST_CASE(HatchMirror_Ansi31MirrorXStores270AndFill315) {
    CadDatabase db;
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", 0.0));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_x()));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    ASSERT_NEAR(hk.angle_rad, 1.5 * PI, 1e-12);
    ASSERT_TRUE(fill_parallel_to(hk, -0.25 * PI));
    return true;
}

TEST_CASE(HatchMirror_Ansi31MirrorYStores90AndFill135) {
    CadDatabase db;
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", 0.0));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_y()));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    ASSERT_NEAR(hk.angle_rad, 0.5 * PI, 1e-12);
    ASSERT_TRUE(fill_parallel_to(hk, 0.75 * PI));
    return true;
}

TEST_CASE(HatchMirror_Ansi31MirrorYEqualsXKeeps45) {
    CadDatabase db;
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", 0.0));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror({0.0, 0.0}, {1.0, 1.0})));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    ASSERT_NEAR(hk.angle_rad, 0.0, 1e-12);
    ASSERT_TRUE(fill_parallel_to(hk, 0.25 * PI));
    return true;
}

TEST_CASE(HatchMirror_ArbitraryAxisFollowsWorldDirection) {
    CadDatabase db;
    const double stored = Geometry::deg_to_rad(15.0);
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", stored));
    ASSERT_TRUE(id != 0);
    const Transform2D m = Transform2D::mirror({0.0, 0.0}, {2.0, 1.0});
    ASSERT_TRUE(transform_one(db, id, m));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    const double base = pattern_base("ANSI31");
    const double world = Geometry::normalize_angle(base + stored);
    const double mapped = dir_angle(reflected_dir(m, world));
    ASSERT_NEAR(hk.angle_rad, Geometry::normalize_angle(mapped - base), 1e-12);
    ASSERT_TRUE(fill_parallel_to(hk, mapped));
    return true;
}

TEST_CASE(HatchMirror_NegativeInsertScaleMatchesAxisMirror) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "HATCHMIR";
    CadEntity hatch;
    hatch.become(EntityType::Hatch);
    hatch.hatch() = pattern_fill("ANSI31", 0.0);
    blk.entities.push_back(hatch);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    // scale (-1, 1) is x' = -x, the same linear map as mirror_y.
    const uint64_t ins_y = db.add_insert("HATCHMIR", {0.0, 0.0}, {-1.0, 1.0}, 0.0);
    ASSERT_TRUE(ins_y != 0);
    const std::vector<CadEntity> parts_y = db.explode_insert(*db.get_entity(ins_y));
    ASSERT_EQ(parts_y.size(), std::size_t{1});
    ASSERT_TRUE(parts_y[0].type() == EntityType::Hatch);
    ASSERT_NEAR(parts_y[0].hatch().angle_rad, 0.5 * PI, 1e-12);
    ASSERT_TRUE(fill_parallel_to(parts_y[0].hatch(), 0.75 * PI));

    // scale (1, -1) is y' = -y, the same linear map as mirror_x.
    const uint64_t ins_x = db.add_insert("HATCHMIR", {0.0, 0.0}, {1.0, -1.0}, 0.0);
    ASSERT_TRUE(ins_x != 0);
    const std::vector<CadEntity> parts_x = db.explode_insert(*db.get_entity(ins_x));
    ASSERT_EQ(parts_x.size(), std::size_t{1});
    ASSERT_TRUE(parts_x[0].type() == EntityType::Hatch);
    ASSERT_NEAR(parts_x[0].hatch().angle_rad, 1.5 * PI, 1e-12);
    ASSERT_TRUE(fill_parallel_to(parts_x[0].hatch(), -0.25 * PI));
    return true;
}

TEST_CASE(HatchMirror_SelectionAloneAndAssociative) {
    CadDatabase baked;
    const uint64_t hid = add_baked(baked, pattern_fill("ANSI31", 0.0));
    ASSERT_TRUE(hid != 0);
    ASSERT_TRUE(transform_one(baked, hid, Transform2D::mirror_x()));
    ASSERT_NEAR(baked.get_entity(hid)->hatch().angle_rad, 1.5 * PI, 1e-12);

    CadDatabase assoc;
    const uint64_t pl = assoc.add_polyline(kSquare, true);
    HatchKernel hk = pattern_fill("ANSI31", 0.0);
    const uint64_t hat = assoc.add_hatch_associative(hk, {pl});
    ASSERT_TRUE(pl != 0 && hat != 0);
    SelectionSet both;
    both.add(pl);
    both.add(hat);
    ASSERT_TRUE(assoc.set_selection(both));
    ASSERT_EQ(assoc.transform_selection(Transform2D::mirror_x()), std::size_t{2});
    ASSERT_NEAR(assoc.get_entity(hat)->hatch().angle_rad, 1.5 * PI, 1e-12);
    ASSERT_TRUE(assoc.get_entity(hat)->hatch().is_associative());
    ASSERT_TRUE(fill_parallel_to(assoc.get_entity(hat)->hatch(), -0.25 * PI));
    return true;
}

TEST_CASE(HatchMirror_RotationKeepsAnglePlusRot) {
    CadDatabase db;
    const double stored = Geometry::deg_to_rad(12.0);
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", stored));
    ASSERT_TRUE(id != 0);
    const double requested = Geometry::deg_to_rad(30.0);
    const Transform2D turned = Transform2D::rotation(requested);
    ASSERT_TRUE(transform_one(db, id, turned));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    const double rot = math::atan2(turned.m10(), turned.m00());
    ASSERT_NEAR(hk.angle_rad, Geometry::normalize_angle(stored + rot), 0.0);
    ASSERT_TRUE(fill_parallel_to(hk, pattern_base("ANSI31") + stored + rot));
    return true;
}

TEST_CASE(HatchMirror_NonZeroStoredAngles) {
    CadDatabase db31;
    const double a31 = Geometry::deg_to_rad(15.0);
    const uint64_t id31 = add_baked(db31, pattern_fill("ANSI31", a31));
    ASSERT_TRUE(id31 != 0);
    ASSERT_TRUE(transform_one(db31, id31, Transform2D::mirror_x()));
    const HatchKernel& hk31 = db31.get_entity(id31)->hatch();
    const double world31 = Geometry::normalize_angle(pattern_base("ANSI31") + a31);
    ASSERT_TRUE(fill_parallel_to(hk31, -world31));

    CadDatabase db37;
    const double a37 = Geometry::deg_to_rad(10.0);
    const uint64_t id37 = add_baked(db37, pattern_fill("ANSI37", a37));
    ASSERT_TRUE(id37 != 0);
    ASSERT_TRUE(transform_one(db37, id37, Transform2D::mirror_x()));
    const HatchKernel& hk37 = db37.get_entity(id37)->hatch();
    const HatchPattern* p37 = PatternTable::instance().get("ANSI37");
    ASSERT_TRUE(p37 != nullptr && p37->lines.size() == 2u);
    ASSERT_TRUE(fill_uses_family_angles(
        hk37, {-(p37->lines[0].angle_rad + a37), -(p37->lines[1].angle_rad + a37)}));

    CadDatabase dbgrid;
    const double ag = Geometry::deg_to_rad(20.0);
    const uint64_t idg = add_baked(dbgrid, pattern_fill("GRID", ag));
    ASSERT_TRUE(idg != 0);
    ASSERT_TRUE(transform_one(dbgrid, idg, Transform2D::mirror_x()));
    const HatchKernel& hkg = dbgrid.get_entity(idg)->hatch();
    const HatchPattern* pg = PatternTable::instance().get("GRID");
    ASSERT_TRUE(pg != nullptr && pg->lines.size() == 2u);
    ASSERT_TRUE(fill_uses_family_angles(
        hkg, {-(pg->lines[0].angle_rad + ag), -(pg->lines[1].angle_rad + ag)}));
    return true;
}

TEST_CASE(HatchMirror_DoubleMirrorXIsInvolution) {
    CadDatabase db;
    const double stored = Geometry::deg_to_rad(15.0);
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", stored));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_x()));
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_x()));
    ASSERT_NEAR(db.get_entity(id)->hatch().angle_rad, stored, 1e-12);
    ASSERT_TRUE(fill_parallel_to(db.get_entity(id)->hatch(),
                                 pattern_base("ANSI31") + stored));
    return true;
}

TEST_CASE(HatchMirror_MirrorXThenMirrorYAddsHalfTurn) {
    CadDatabase db;
    const double stored = Geometry::deg_to_rad(15.0);
    const uint64_t id = add_baked(db, pattern_fill("ANSI31", stored));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_x()));
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_y()));
    ASSERT_NEAR(db.get_entity(id)->hatch().angle_rad,
                Geometry::normalize_angle(stored + PI), 1e-12);
    return true;
}

TEST_CASE(HatchMirror_Ansi37MirrorXKeepsCrossDirections) {
    CadDatabase db;
    const uint64_t id = add_baked(db, pattern_fill("ANSI37", 0.0));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_x()));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    ASSERT_TRUE(fill_uses_family_angles(hk, {0.25 * PI, 0.75 * PI}));
    return true;
}

TEST_CASE(HatchMirror_Ansi32MirrorXLocksAngleAndDirection) {
    CadDatabase db;
    const uint64_t id = add_baked(db, pattern_fill("ANSI32", 0.0));
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(transform_one(db, id, Transform2D::mirror_x()));
    const HatchKernel& hk = db.get_entity(id)->hatch();
    ASSERT_NEAR(hk.angle_rad, 1.5 * PI, 1e-12);
    ASSERT_TRUE(fill_parallel_to(hk, -0.25 * PI));
    return true;
}
