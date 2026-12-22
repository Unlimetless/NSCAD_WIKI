// Caller-impact CELL lines through real normalize_angle callers.
#include "nscad/database.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/transform2d.hpp"

#include <cmath>
#include <cstdio>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadBlock;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::GripPoint;
using nscad::kernel::HatchKernel;
using nscad::kernel::HatchResult;
using nscad::kernel::HATCH_NONE;
using nscad::kernel::Point2D;
using nscad::kernel::Region;
using nscad::kernel::SelectionSet;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::SNAP_MIDPOINT;
using nscad::kernel::Transform2D;
using nscad::kernel::grip_points;
using nscad::kernel::policy::ANGLE_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static void put(double x) {
    std::printf("%.17g", x);
}

static CadEntity make_arc(double r, double s, double e) {
    CadEntity ent;
    ent.become(EntityType::Arc);
    ent.center_pt() = vp(0.0, 0.0);
    ent.radius() = vd(r);
    ent.start_angle() = vd(s);
    ent.end_angle() = vd(e);
    return ent;
}

int main() {
    const double large = vd(1.0e7);
    const double true_s = vd(2.707543636322236);
    CadEntity mixL = make_arc(MAX_COORDINATE, 1.0e7, 1.0);
    CadEntity mixT = make_arc(MAX_COORDINATE, true_s, 1.0);
    const std::vector<GripPoint> gL = grip_points(mixL);
    const std::vector<GripPoint> gT = grip_points(mixT);
    std::fputs("CELL F03.rad.C5 via=grip_points d_mx=", stdout);
    put(gL[2].position.x - gT[2].position.x);
    std::fputs(" d_my=", stdout);
    put(gL[2].position.y - gT[2].position.y);
    std::fputc('\n', stdout);

    SnapEngine snapper;
    snapper.set_active_modes(SNAP_MIDPOINT);
    snapper.set_tolerance(vd(1.0));
    const CadEntity* cL[1] = {&mixL};
    const CadEntity* cT[1] = {&mixT};
    const SnapResult smL = snapper.snap(gT[2].position, std::span<const CadEntity* const>(cL, 1));
    const SnapResult smT = snapper.snap(gT[2].position, std::span<const CadEntity* const>(cT, 1));
    std::fputs("CELL F03.C9 via=snap d_x=", stdout);
    put(smL.point.x - smT.point.x);
    std::fputs(" d_y=", stdout);
    put(smL.point.y - smT.point.y);
    std::fputc('\n', stdout);

    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = vd(1.0);
    Region shape;
    const double box = vd(1.0e7);
    shape.outer.vertices = {vp(-box, -box), vp(box, -box), vp(box, box), vp(-box, box)};
    hk.boundary_loops.push_back(shape);
    hk.angle_rad = large;
    const HatchResult hL = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    hk.angle_rad = true_s;
    const HatchResult hT = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    std::fputs("CELL F03.C8 via=compute_hatch_fill d_p1x=", stdout);
    put(hL.segments.front().p1.x - hT.segments.front().p1.x);
    std::fputc('\n', stdout);

    CadDatabase db;
    const uint64_t aid = db.add_arc(vp(0.0, 0.0), vd(MAX_COORDINATE), large, large + vd(1.0));
    SelectionSet sel;
    sel.add(aid);
    db.set_selection(sel);
    const std::size_t moved = db.transform_selection(Transform2D::identity());
    const CadEntity* ae = db.get_entity(aid);
    std::fputs("CELL F03.C11 via=transform_selection moved=", stdout);
    std::printf("%zu", moved);
    if (ae != nullptr) {
        std::fputs(" stored=", stdout);
        put(ae->start_angle());
        const std::vector<GripPoint> ga = grip_points(*ae);
        CadEntity raw = make_arc(MAX_COORDINATE, 1.0e7, 1.0e7 + 1.0);
        const std::vector<GripPoint> gr = grip_points(raw);
        std::fputs(" d_sx=", stdout);
        put(ga[1].position.x - gr[1].position.x);
        std::fputs(" d_sy=", stdout);
        put(ga[1].position.y - gr[1].position.y);
    }
    std::fputc('\n', stdout);

    const double tiny = true_s + vd(1.1) * ANGLE_EPS;
    CadEntity mixTiny = make_arc(MAX_COORDINATE, 1.0e7, tiny);
    CadEntity truTiny = make_arc(MAX_COORDINATE, true_s, tiny);
    const Bounds2D bMix = mixTiny.bounds();
    const Bounds2D bTru = truTiny.bounds();
    std::fputs("CELL F03.C10 via=bounds mix_maxx=", stdout);
    put(bMix.max_pt.x);
    std::fputs(" tru_maxx=", stdout);
    put(bTru.max_pt.x);
    std::fputc('\n', stdout);

    CadBlock blk;
    blk.name = "B";
    blk.entities.push_back(make_arc(MAX_COORDINATE, 1.0e7, 1.0e7 + 1.0));
    CadDatabase dbB;
    const bool bok = dbB.add_block(blk);
    const uint64_t iid = bok ? dbB.add_insert("B") : 0;
    std::vector<CadEntity> exploded;
    if (iid != 0) {
        const CadEntity* ie = dbB.get_entity(iid);
        if (ie != nullptr) {
            exploded = dbB.explode_insert(*ie);
        }
    }
    std::fputs("CELL F03.rad.C4 via=explode_insert n=", stdout);
    std::printf("%zu", exploded.size());
    if (!exploded.empty()) {
        std::fputs(" start=", stdout);
        put(exploded.front().start_angle());
    }
    std::fputc('\n', stdout);

    return 0;
}
