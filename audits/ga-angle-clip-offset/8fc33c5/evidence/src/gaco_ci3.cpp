// Caller-impact: mixed-magnitude spans, hatch at envelope, transform rewrite.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/transform2d.hpp"
#include "internal/angle_reduce.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadBlock;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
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
using nscad::kernel::policy::MAX_COORDINATE;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static void put(double x) {
    if (std::isnan(x)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(x)) {
        std::fputs(x > 0.0 ? "+inf" : "-inf", stdout);
    } else if (x == 0.0 && std::signbit(x)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", x);
    }
}

static void kv(const char* key, double x) {
    std::printf(" %s=", key);
    put(x);
}

static void kvi(const char* key, int x) {
    std::printf(" %s=%d", key, x);
}

static void kvz(const char* key, std::size_t x) {
    std::printf(" %s=%zu", key, x);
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
    const double kern_s = Geometry::normalize_angle(large);
    const double one = vd(1.0);
    const double n_one = Geometry::normalize_angle(one);

    std::fputs("mixed_span", stdout);
    kv("kern_s", kern_s);
    kv("n_one", n_one);
    kv("kern_span_raw", n_one - kern_s);
    std::fputc('\n', stdout);

    CadEntity mixL = make_arc(MAX_COORDINATE, 1.0e7, 1.0);
    CadEntity mixT = make_arc(MAX_COORDINATE, 2.707543636322236, 1.0);
    const Bounds2D bmL = mixL.bounds();
    const Bounds2D bmT = mixT.bounds();
    const std::vector<GripPoint> gmL = grip_points(mixL);
    const std::vector<GripPoint> gmT = grip_points(mixT);
    std::fputs("mixed_env", stdout);
    kv("L_minx", bmL.min_pt.x);
    kv("T_minx", bmT.min_pt.x);
    kv("L_maxx", bmL.max_pt.x);
    kv("T_maxx", bmT.max_pt.x);
    kv("L_miny", bmL.min_pt.y);
    kv("T_miny", bmT.min_pt.y);
    kv("L_maxy", bmL.max_pt.y);
    kv("T_maxy", bmT.max_pt.y);
    kv("d_minx", bmL.min_pt.x - bmT.min_pt.x);
    kv("d_maxy", bmL.max_pt.y - bmT.max_pt.y);
    if (gmL.size() >= 3 && gmT.size() >= 3) {
        kv("L_mx", gmL[2].position.x);
        kv("T_mx", gmT[2].position.x);
        kv("L_my", gmL[2].position.y);
        kv("T_my", gmT[2].position.y);
        kv("d_mx", gmL[2].position.x - gmT[2].position.x);
        kv("d_my", gmL[2].position.y - gmT[2].position.y);
    }
    std::fputc('\n', stdout);

    const bool on_true_start = Geometry::is_angle_on_arc(true_s, large, one);
    const bool on_kern_start = Geometry::is_angle_on_arc(kern_s, large, one);
    const bool on_before = Geometry::is_angle_on_arc(true_s - vd(5.0e-10), large, one);
    const bool on_small = Geometry::is_angle_on_arc(true_s, true_s, one);
    std::fputs("mixed_on_arc", stdout);
    kvi("true_start", on_true_start ? 1 : 0);
    kvi("kern_start", on_kern_start ? 1 : 0);
    kvi("before", on_before ? 1 : 0);
    kvi("small", on_small ? 1 : 0);
    std::fputc('\n', stdout);

    SnapEngine snapper;
    snapper.set_active_modes(SNAP_MIDPOINT);
    snapper.set_tolerance(vd(1.0));
    const CadEntity* cL[1] = {&mixL};
    const CadEntity* cT[1] = {&mixT};
    Point2D midT = vp(0.0, 0.0);
    if (gmT.size() >= 3) {
        midT = gmT[2].position;
    }
    const SnapResult smL = snapper.snap(midT, std::span<const CadEntity* const>(cL, 1));
    const SnapResult smT = snapper.snap(midT, std::span<const CadEntity* const>(cT, 1));
    std::fputs("mixed_snap", stdout);
    kvi("L", smL.snapped ? 1 : 0);
    kv("L_x", smL.point.x);
    kv("L_y", smL.point.y);
    kvi("T", smT.snapped ? 1 : 0);
    kv("T_x", smT.point.x);
    kv("T_y", smT.point.y);
    kv("d_x", smL.point.x - smT.point.x);
    kv("d_y", smL.point.y - smT.point.y);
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
    std::fputs("hatch_1e7", stdout);
    kvi("L_err", static_cast<int>(hL.error));
    kvz("L_n", hL.segments.size());
    kvi("T_err", static_cast<int>(hT.error));
    kvz("T_n", hT.segments.size());
    kvi("L_trunc", hL.truncated ? 1 : 0);
    kvi("T_trunc", hT.truncated ? 1 : 0);
    if (!hL.segments.empty() && !hT.segments.empty()) {
        kv("L_p1x", hL.segments.front().p1.x);
        kv("T_p1x", hT.segments.front().p1.x);
        kv("L_p1y", hL.segments.front().p1.y);
        kv("T_p1y", hT.segments.front().p1.y);
        kv("d_p1x", hL.segments.front().p1.x - hT.segments.front().p1.x);
        kv("d_p1y", hL.segments.front().p1.y - hT.segments.front().p1.y);
    }
    std::fputc('\n', stdout);

    CadDatabase db;
    const uint64_t aid = db.add_arc(vp(0.0, 0.0), vd(MAX_COORDINATE), large, large + vd(1.0));
    double before_sx = 0.0;
    double before_sy = 0.0;
    if (aid != 0) {
        const CadEntity* ae = db.get_entity(aid);
        if (ae != nullptr) {
            const std::vector<GripPoint> gb = grip_points(*ae);
            if (gb.size() >= 2) {
                before_sx = gb[1].position.x;
                before_sy = gb[1].position.y;
            }
        }
        SelectionSet sel;
        sel.add(aid);
        db.set_selection(sel);
        const std::size_t moved = db.transform_selection(Transform2D::identity());
        const CadEntity* ae2 = db.get_entity(aid);
        std::fputs("xform_arc_env", stdout);
        kvi("added", 1);
        kvz("moved", moved);
        if (ae2 != nullptr) {
            kv("start", ae2->start_angle());
            kv("end", ae2->end_angle());
            const std::vector<GripPoint> ga = grip_points(*ae2);
            const Bounds2D ba = ae2->bounds();
            if (ga.size() >= 2) {
                kv("after_sx", ga[1].position.x);
                kv("after_sy", ga[1].position.y);
                kv("d_sx", ga[1].position.x - before_sx);
                kv("d_sy", ga[1].position.y - before_sy);
            }
            kv("maxx", ba.max_pt.x);
            kv("maxy", ba.max_pt.y);
        }
        std::fputc('\n', stdout);
    } else {
        std::fputs("xform_arc_env added=0\n", stdout);
    }

    CadEntity raw = make_arc(MAX_COORDINATE, 1.0e7, 1.0e7 + 1.0);
    CadEntity rewritten = make_arc(MAX_COORDINATE, kern_s, Geometry::normalize_angle(large + vd(1.0)));
    CadEntity truthful = make_arc(MAX_COORDINATE, true_s, vd(3.707543636322236));
    const std::vector<GripPoint> gr = grip_points(raw);
    const std::vector<GripPoint> gw = grip_points(rewritten);
    const std::vector<GripPoint> gt = grip_points(truthful);
    std::fputs("rewrite_vs_true", stdout);
    if (gr.size() >= 2 && gw.size() >= 2 && gt.size() >= 2) {
        kv("raw_sx", gr[1].position.x);
        kv("raw_sy", gr[1].position.y);
        kv("rew_sx", gw[1].position.x);
        kv("rew_sy", gw[1].position.y);
        kv("tru_sx", gt[1].position.x);
        kv("tru_sy", gt[1].position.y);
        kv("d_rew_x", gw[1].position.x - gt[1].position.x);
        kv("d_rew_y", gw[1].position.y - gt[1].position.y);
        kv("d_raw_x", gr[1].position.x - gt[1].position.x);
        kv("d_raw_y", gr[1].position.y - gt[1].position.y);
    }
    std::fputc('\n', stdout);

    CadBlock blk;
    blk.name = "B";
    blk.entities.push_back(make_arc(MAX_COORDINATE, 1.0e7, 1.0e7 + 1.0));
    CadDatabase db2;
    const bool bok = db2.add_block(blk);
    const uint64_t iid = bok ? db2.add_insert("B") : 0;
    std::fputs("explode_env", stdout);
    kvi("block", bok ? 1 : 0);
    kvi("insert", iid != 0 ? 1 : 0);
    if (iid != 0) {
        const CadEntity* ie = db2.get_entity(iid);
        if (ie != nullptr) {
            const std::vector<CadEntity> ex = db2.explode_insert(*ie);
            kvz("n", ex.size());
            if (!ex.empty() && ex.front().type() == EntityType::Arc) {
                kv("start", ex.front().start_angle());
                kv("end", ex.front().end_angle());
                const std::vector<GripPoint> ge = grip_points(ex.front());
                if (ge.size() >= 2) {
                    kv("sx", ge[1].position.x);
                    kv("sy", ge[1].position.y);
                    kv("d_sx", ge[1].position.x - gt[1].position.x);
                    kv("d_sy", ge[1].position.y - gt[1].position.y);
                }
            }
        }
    }
    std::fputc('\n', stdout);

    CadDatabase db3;
    const uint64_t hid = db3.add_arc(vp(0.0, 0.0), vd(10.0), vd(0.0), vd(1.5));
    const uint64_t cut = db3.add_line(vp(-20.0, 0.0), vp(20.0, 0.0));
    const bool tok = (hid != 0 && cut != 0) &&
                     db3.trim_entity(hid, std::vector<uint64_t>{cut}, vp(8.0, 6.0));
    std::fputs("trim_small_ok", stdout);
    kvi("ok", tok ? 1 : 0);
    kvi("err", static_cast<int>(db3.last_error()));
    if (hid != 0) {
        const CadEntity* te = db3.get_entity(hid);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

    std::fputs("CELL F03.rad.C5 via=transform_selection stored=", stdout);
    if (aid != 0) {
        const CadEntity* ae2 = db.get_entity(aid);
        if (ae2 != nullptr) {
            put(ae2->start_angle());
        }
    }
    kv("true_s", true_s);
    kv("kern_s", kern_s);
    std::fputc('\n', stdout);

    return 0;
}
