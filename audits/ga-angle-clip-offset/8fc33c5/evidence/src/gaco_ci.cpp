// Caller-impact probe for ga-angle-clip-offset.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/math.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/transform2d.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/polygon_boolean_internal.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::CadBlock;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::GripRole;
using nscad::kernel::HatchKernel;
using nscad::kernel::HatchResult;
using nscad::kernel::HATCH_NONE;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::PolygonBoolOp;
using nscad::kernel::PolyBoolResult;
using nscad::kernel::Region;
using nscad::kernel::SelectionSet;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::SNAP_MIDPOINT;
using nscad::kernel::SNAP_NEAREST;
using nscad::kernel::StretchResult;
using nscad::kernel::Transform2D;
using nscad::kernel::TWO_PI;
using nscad::kernel::grip_points;
using nscad::kernel::internal::Edge;
using nscad::kernel::internal::chain_loops;
using nscad::kernel::internal::normalize_ccw;
using nscad::kernel::internal::split_repeated_vertices;
using nscad::kernel::polygon_boolean;
using nscad::kernel::snap_tangent;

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

static CadEntity make_arc(double cx, double cy, double r, double s, double e) {
    CadEntity ent;
    ent.become(EntityType::Arc);
    ent.center_pt() = vp(cx, cy);
    ent.radius() = vd(r);
    ent.start_angle() = vd(s);
    ent.end_angle() = vd(e);
    return ent;
}

int main() {
    const double large = vd(1.0e7);
    const double n_large = Geometry::normalize_angle(large);
    const double n_zero = Geometry::normalize_angle(vd(0.0));
    const double n_half = Geometry::normalize_angle(vd(1.0));
    const double atan_east = nscad::kernel::math::atan2(vd(0.0), vd(1.0));
    const double n_atan_east = Geometry::normalize_angle(atan_east);

    std::fputs("direct_normalize", stdout);
    kv("large", n_large);
    kv("zero", n_zero);
    kv("one", n_half);
    kv("atan_east", n_atan_east);
    std::fputc('\n', stdout);

    // F01 callers: signed_area
    const Point2D ccw[4] = {vp(0.0, 0.0), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
    const Point2D cw[4] = {vp(0.0, 0.0), vp(0.0, 10.0), vp(10.0, 10.0), vp(10.0, 0.0)};
    const double bulges0[4] = {vd(0.0), vd(0.0), vd(0.0), vd(0.0)};
    const double area_ccw = Geometry::bulge_ring_signed_area(ccw, bulges0);
    const double area_cw = Geometry::bulge_ring_signed_area(cw, bulges0);
    std::fputs("bulge_ring_signed_area", stdout);
    kv("ccw", area_ccw);
    kv("cw", area_cw);
    std::fputc('\n', stdout);

    const std::vector<Point2D> ccw_v(ccw, ccw + 4);
    const std::vector<Point2D> cw_v(cw, cw + 4);
    const std::vector<Point2D> nccw = normalize_ccw(cw_v);
    const double nccw_area = Geometry::signed_area(nccw);
    std::fputs("normalize_ccw", stdout);
    kvz("n", nccw.size());
    kv("first_x", nccw.empty() ? vd(0.0) : nccw.front().x);
    kv("first_y", nccw.empty() ? vd(0.0) : nccw.front().y);
    kv("area", nccw_area);
    std::fputc('\n', stdout);

    const std::vector<std::vector<Point2D>> split_ccw = split_repeated_vertices(ccw_v);
    const std::vector<Point2D> degen = {vp(0.0, 0.0), vp(1.0, 0.0), vp(2.0, 0.0)};
    const std::vector<std::vector<Point2D>> split_degen = split_repeated_vertices(degen);
    std::fputs("split_repeated_vertices", stdout);
    kvz("ccw_loops", split_ccw.size());
    kvz("degen_loops", split_degen.size());
    if (!split_ccw.empty()) {
        kv("ccw_area", Geometry::signed_area(split_ccw.front()));
    }
    std::fputc('\n', stdout);

    std::vector<Edge> edges = {
        Edge{vp(0.0, 0.0), vp(10.0, 0.0)},
        Edge{vp(10.0, 0.0), vp(10.0, 10.0)},
        Edge{vp(10.0, 10.0), vp(0.0, 10.0)},
        Edge{vp(0.0, 10.0), vp(0.0, 0.0)},
    };
    bool all_closed = false;
    const std::vector<std::vector<Point2D>> chained = chain_loops(edges, &all_closed);
    std::fputs("chain_loops", stdout);
    kvi("closed", all_closed ? 1 : 0);
    kvz("loops", chained.size());
    if (!chained.empty()) {
        kv("area", Geometry::signed_area(chained.front()));
    }
    std::fputc('\n', stdout);

    const Point2D clip[4] = {vp(5.0, 5.0), vp(15.0, 5.0), vp(15.0, 15.0), vp(5.0, 15.0)};
    const PolyBoolResult uni = polygon_boolean(ccw, clip, PolygonBoolOp::Union);
    const PolyBoolResult inter = polygon_boolean(ccw, clip, PolygonBoolOp::Intersection);
    std::fputs("polygon_boolean", stdout);
    kvi("union_err", static_cast<int>(uni.error));
    kvz("union_n", uni.polygons.size());
    if (!uni.polygons.empty()) {
        kv("union_area", Geometry::signed_area(uni.polygons.front()));
        kv("union_first_x", uni.polygons.front().front().x);
    }
    kvi("inter_err", static_cast<int>(inter.error));
    kvz("inter_n", inter.polygons.size());
    if (!inter.polygons.empty()) {
        kv("inter_area", Geometry::signed_area(inter.polygons.front()));
    }
    std::fputc('\n', stdout);

    // F03 callers that take public or stored angles
    const bool on_small = Geometry::is_angle_on_arc(vd(0.5), vd(0.0), vd(1.0));
    const bool on_large = Geometry::is_angle_on_arc(large, vd(0.0), vd(3.0));
    const bool on_large_true = Geometry::is_angle_on_arc(n_large, vd(0.0), vd(3.0));
    const bool on_out = Geometry::is_angle_on_arc(vd(4.0), vd(0.0), vd(1.0));
    std::fputs("is_angle_on_arc", stdout);
    kvi("small", on_small ? 1 : 0);
    kvi("large", on_large ? 1 : 0);
    kvi("large_as_norm", on_large_true ? 1 : 0);
    kvi("out", on_out ? 1 : 0);
    std::fputc('\n', stdout);

    BulgeArc arc{};
    const bool bulge_ok = Geometry::bulge_arc(vp(1.0, 0.0), vp(-1.0, 0.0), vd(1.0), arc);
    Point2D bc{};
    double br = 0.0;
    double bs = 0.0;
    double be = 0.0;
    const bool bta_ok = Geometry::bulge_to_arc(vp(1.0, 0.0), vp(-1.0, 0.0), vd(1.0), bc, br, bs, be);
    std::fputs("bulge_arc", stdout);
    kvi("ok", bulge_ok ? 1 : 0);
    kv("start", arc.start_angle);
    kv("sweep", arc.sweep);
    std::fputc('\n', stdout);
    std::fputs("bulge_to_arc", stdout);
    kvi("ok", bta_ok ? 1 : 0);
    kv("start", bs);
    kv("end", be);
    std::fputc('\n', stdout);

    CadDatabase db;
    const uint64_t arc_small_id = db.add_arc(vp(0.0, 0.0), vd(10.0), vd(0.0), vd(1.0));
    const KernelError err_small = db.last_error();
    const uint64_t arc_large_id = db.add_arc(vp(20.0, 0.0), vd(10.0), large, large + vd(1.0));
    const KernelError err_large = db.last_error();
    const uint64_t arc_nan_id = db.add_arc(vp(40.0, 0.0), vd(10.0), vd(std::numeric_limits<double>::quiet_NaN()), vd(1.0));
    const KernelError err_nan = db.last_error();
    std::fputs("arc_angles_error", stdout);
    kvi("small", arc_small_id != 0 ? 1 : 0);
    kvi("small_err", static_cast<int>(err_small));
    kvi("large", arc_large_id != 0 ? 1 : 0);
    kvi("large_err", static_cast<int>(err_large));
    kvi("nan", arc_nan_id != 0 ? 1 : 0);
    kvi("nan_err", static_cast<int>(err_nan));
    std::fputc('\n', stdout);
    std::fputs("add_arc", stdout);
    kvi("small", arc_small_id != 0 ? 1 : 0);
    kvi("large", arc_large_id != 0 ? 1 : 0);
    std::fputc('\n', stdout);

    CadEntity arc_small = make_arc(0.0, 0.0, 10.0, 0.0, 1.0);
    CadEntity arc_large = make_arc(0.0, 0.0, 10.0, 1.0e7, 1.0e7 + 1.0);
    CadEntity arc_true = make_arc(0.0, 0.0, 10.0, n_large, Geometry::normalize_angle(large + vd(1.0)));
    const Bounds2D b_small = arc_small.bounds();
    const Bounds2D b_large = arc_large.bounds();
    const Bounds2D b_true = arc_true.bounds();
    std::fputs("bounds", stdout);
    kv("small_minx", b_small.min_pt.x);
    kv("small_maxx", b_small.max_pt.x);
    kv("small_miny", b_small.min_pt.y);
    kv("small_maxy", b_small.max_pt.y);
    kv("large_minx", b_large.min_pt.x);
    kv("large_maxx", b_large.max_pt.x);
    kv("large_miny", b_large.min_pt.y);
    kv("large_maxy", b_large.max_pt.y);
    kv("true_minx", b_true.min_pt.x);
    kv("true_maxx", b_true.max_pt.x);
    kv("true_miny", b_true.min_pt.y);
    kv("true_maxy", b_true.max_pt.y);
    std::fputc('\n', stdout);

    const std::vector<GripPoint> g_small = grip_points(arc_small);
    const std::vector<GripPoint> g_large = grip_points(arc_large);
    const std::vector<GripPoint> g_true = grip_points(arc_true);
    std::fputs("grip_points", stdout);
    kvz("small_n", g_small.size());
    kvz("large_n", g_large.size());
    if (g_small.size() >= 3) {
        kv("small_mid_x", g_small[2].position.x);
        kv("small_mid_y", g_small[2].position.y);
    }
    if (g_large.size() >= 3) {
        kv("large_mid_x", g_large[2].position.x);
        kv("large_mid_y", g_large[2].position.y);
    }
    if (g_true.size() >= 3) {
        kv("true_mid_x", g_true[2].position.x);
        kv("true_mid_y", g_true[2].position.y);
    }
    std::fputc('\n', stdout);

    SnapEngine snapper;
    snapper.set_active_modes(SNAP_MIDPOINT | SNAP_NEAREST);
    snapper.set_tolerance(vd(1.0));
    const CadEntity* cands_small[1] = {&arc_small};
    const CadEntity* cands_large[1] = {&arc_large};
    const SnapResult sm_small = snapper.snap(vp(8.0, 5.0), std::span<const CadEntity* const>(cands_small, 1));
    const SnapResult sm_large = snapper.snap(vp(8.0, 5.0), std::span<const CadEntity* const>(cands_large, 1));
    std::fputs("snap", stdout);
    kvi("small", sm_small.snapped ? 1 : 0);
    kv("small_x", sm_small.point.x);
    kv("small_y", sm_small.point.y);
    kvi("large", sm_large.snapped ? 1 : 0);
    kv("large_x", sm_large.point.x);
    kv("large_y", sm_large.point.y);
    std::fputc('\n', stdout);

    const SnapResult tan_small = snap_tangent(vp(20.0, 0.0), vp(10.0, 0.0), arc_small, vd(2.0));
    const SnapResult tan_large = snap_tangent(vp(20.0, 0.0), vp(10.0, 0.0), arc_large, vd(2.0));
    std::fputs("snap_tangent", stdout);
    kvi("small", tan_small.snapped ? 1 : 0);
    kv("small_x", tan_small.point.x);
    kv("small_y", tan_small.point.y);
    kvi("large", tan_large.snapped ? 1 : 0);
    kv("large_x", tan_large.point.x);
    kv("large_y", tan_large.point.y);
    std::fputc('\n', stdout);

    const uint64_t line_a = db.add_line(vp(0.0, 0.0), vp(10.0, 0.0));
    const uint64_t line_b = db.add_line(vp(10.0, 0.0), vp(10.0, 10.0));
    const uint64_t fillet_id = db.fillet_lines(line_a, line_b, vd(1.0));
    std::fputs("fillet_lines", stdout);
    kvi("ok", fillet_id != 0 ? 1 : 0);
    if (fillet_id != 0) {
        const CadEntity* fe = db.get_entity(fillet_id);
        if (fe != nullptr) {
            kv("start", fe->start_angle());
            kv("end", fe->end_angle());
            kv("radius", fe->radius());
        }
    }
    std::fputc('\n', stdout);

    CadDatabase db2;
    const uint64_t circ = db2.add_circle(vp(0.0, 0.0), vd(10.0));
    const uint64_t cut = db2.add_line(vp(-20.0, 0.0), vp(20.0, 0.0));
    const bool trim_ok = db2.trim_entity(circ, std::vector<uint64_t>{cut}, vp(0.0, 10.0));
    std::fputs("trim_entity", stdout);
    kvi("ok", trim_ok ? 1 : 0);
    kvi("err", static_cast<int>(db2.last_error()));
    std::fputc('\n', stdout);

    CadDatabase db3;
    const uint64_t aid = db3.add_arc(vp(0.0, 0.0), vd(10.0), vd(0.0), vd(1.5));
    const uint64_t cutter = db3.add_line(vp(0.0, -20.0), vp(0.0, 20.0));
    const bool trim_arc = db3.trim_entity(aid, std::vector<uint64_t>{cutter}, vp(8.0, 6.0));
    std::fputs("trim_arc", stdout);
    kvi("ok", trim_arc ? 1 : 0);
    kvi("err", static_cast<int>(db3.last_error()));
    if (aid != 0) {
        const CadEntity* te = db3.get_entity(aid);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

    CadDatabase db4;
    const uint64_t large_arc = db4.add_arc(vp(0.0, 0.0), vd(10.0), large, large + vd(1.5));
    const uint64_t large_cut = db4.add_line(vp(-20.0, 0.0), vp(20.0, 0.0));
    bool trim_large = false;
    if (large_arc != 0 && large_cut != 0) {
        const CadEntity* la = db4.get_entity(large_arc);
        Point2D pick = vp(0.0, 0.0);
        if (la != nullptr) {
            double s = 0.0;
            double c = 0.0;
            nscad::kernel::detail::sincos_reduced(la->start_angle() + vd(0.75), s, c);
            pick = vp(c * 10.0, s * 10.0);
        }
        trim_large = db4.trim_entity(large_arc, std::vector<uint64_t>{large_cut}, pick);
    }
    std::fputs("trim_large_arc", stdout);
    kvi("added", large_arc != 0 ? 1 : 0);
    kvi("ok", trim_large ? 1 : 0);
    kvi("err", static_cast<int>(db4.last_error()));
    std::fputc('\n', stdout);

    CadDatabase db5;
    const uint64_t stretch_id = db5.add_arc(vp(0.0, 0.0), vd(10.0), vd(0.0), vd(1.0));
    StretchResult sr = StretchResult::NoEntity;
    if (stretch_id != 0) {
        const CadEntity* se = db5.get_entity(stretch_id);
        if (se != nullptr) {
            const std::vector<GripPoint> gs = grip_points(*se);
            if (!gs.empty()) {
                GripPoint endg = gs.back();
                sr = db5.stretch_grip(stretch_id, endg, vp(0.0, 10.0));
            }
        }
    }
    std::fputs("stretch_grip", stdout);
    kvi("res", static_cast<int>(sr));
    if (stretch_id != 0) {
        const CadEntity* se = db5.get_entity(stretch_id);
        if (se != nullptr) {
            kv("end", se->end_angle());
        }
    }
    std::fputc('\n', stdout);

    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = vd(1.0);
    hk.angle_rad = vd(0.0);
    Region shape;
    shape.outer.vertices = {vp(0.0, 0.0), vp(20.0, 0.0), vp(20.0, 20.0), vp(0.0, 20.0)};
    hk.boundary_loops.push_back(shape);
    const HatchResult hf0 = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    hk.angle_rad = large;
    const HatchResult hfL = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    hk.angle_rad = n_large;
    const HatchResult hfN = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    std::fputs("compute_hatch_fill", stdout);
    kvi("z_err", static_cast<int>(hf0.error));
    kvz("z_n", hf0.segments.size());
    if (!hf0.segments.empty()) {
        kv("z_p1x", hf0.segments.front().p1.x);
        kv("z_p1y", hf0.segments.front().p1.y);
    }
    kvi("L_err", static_cast<int>(hfL.error));
    kvz("L_n", hfL.segments.size());
    if (!hfL.segments.empty()) {
        kv("L_p1x", hfL.segments.front().p1.x);
        kv("L_p1y", hfL.segments.front().p1.y);
    }
    kvi("N_err", static_cast<int>(hfN.error));
    kvz("N_n", hfN.segments.size());
    if (!hfN.segments.empty()) {
        kv("N_p1x", hfN.segments.front().p1.x);
        kv("N_p1y", hfN.segments.front().p1.y);
    }
    std::fputc('\n', stdout);

    CadDatabase db6;
    CadEntity hat;
    hat.become(EntityType::Hatch);
    HatchKernel hk2 = hk;
    hk2.angle_rad = large;
    hat.hatch() = hk2;
    const uint64_t hid = db6.add_hatch_baked(hk2);
    std::size_t moved = 0;
    double hat_ang = 0.0;
    if (hid != 0) {
        SelectionSet sel;
        sel.add(hid);
        db6.set_selection(sel);
        moved = db6.transform_selection(Transform2D::rotation(vd(0.0)));
        const CadEntity* he = db6.get_entity(hid);
        if (he != nullptr) {
            hat_ang = he->hatch().angle_rad;
        }
    }
    std::fputs("transform_selection", stdout);
    kvi("added", hid != 0 ? 1 : 0);
    kvz("moved", moved);
    kv("angle", hat_ang);
    kv("direct_norm", n_large);
    std::fputc('\n', stdout);

    CadDatabase db7;
    const uint64_t arid = db7.add_arc(vp(0.0, 0.0), vd(10.0), large, large + vd(1.0));
    std::size_t amoved = 0;
    double astart = 0.0;
    double aend = 0.0;
    if (arid != 0) {
        SelectionSet sel;
        sel.add(arid);
        db7.set_selection(sel);
        amoved = db7.transform_selection(Transform2D::identity());
        const CadEntity* ae = db7.get_entity(arid);
        if (ae != nullptr) {
            astart = ae->start_angle();
            aend = ae->end_angle();
        }
    }
    std::fputs("transform_selection_arc", stdout);
    kvi("added", arid != 0 ? 1 : 0);
    kvz("moved", amoved);
    kv("start", astart);
    kv("end", aend);
    std::fputc('\n', stdout);

    CadBlock blk;
    blk.name = "B";
    CadEntity barc = make_arc(0.0, 0.0, 10.0, large, large + vd(1.0));
    blk.entities.push_back(barc);
    CadDatabase db8;
    const bool blk_ok = db8.add_block(blk);
    const uint64_t iid = blk_ok ? db8.add_insert("B", vp(0.0, 0.0), vp(1.0, 1.0), vd(0.0)) : 0;
    std::fputs("transform_entity", stdout);
    kvi("block", blk_ok ? 1 : 0);
    kvi("insert", iid != 0 ? 1 : 0);
    if (iid != 0) {
        const CadEntity* ie = db8.get_entity(iid);
        if (ie != nullptr) {
            const std::vector<CadEntity> exploded = db8.explode_insert(*ie);
            kvz("n", exploded.size());
            if (!exploded.empty() && exploded.front().type() == EntityType::Arc) {
                kv("start", exploded.front().start_angle());
                kv("end", exploded.front().end_angle());
            }
        }
    }
    std::fputc('\n', stdout);

    std::fputs("CELL F03.rad.C5 via=is_angle_on_arc in=", stdout);
    put(large);
    kv("norm", n_large);
    kvi("on_arc", on_large ? 1 : 0);
    kvi("on_norm", on_large_true ? 1 : 0);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.C9 via=bounds large_span_from=", stdout);
    put(large);
    kv("large_maxx", b_large.max_pt.x);
    kv("true_maxx", b_true.max_pt.x);
    kv("large_maxy", b_large.max_pt.y);
    kv("true_maxy", b_true.max_pt.y);
    std::fputc('\n', stdout);

    std::fputs("CELL F01.C8 via=bulge_ring_signed_area fwd=", stdout);
    put(area_ccw);
    kv("rev", area_cw);
    std::fputc('\n', stdout);

    std::fputs("CELL F01.C9 via=polygon_boolean union_area=", stdout);
    put(uni.polygons.empty() ? vd(0.0) : Geometry::signed_area(uni.polygons.front()));
    kv("inter_area", inter.polygons.empty() ? vd(0.0) : Geometry::signed_area(inter.polygons.front()));
    std::fputc('\n', stdout);

    return 0;
}
