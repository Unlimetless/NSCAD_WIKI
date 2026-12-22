// Caller-impact follow-up: large stored angles versus true 2*pi remainders.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/transform2d.hpp"
#include "internal/angle_reduce.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

using nscad::kernel::Bounds2D;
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
using nscad::kernel::SNAP_NEAREST;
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
    const double large_e = vd(1.0e7 + 1.0);
    const double true_s = vd(2.707543636322236);
    const double true_e = vd(3.707543636322236);
    const double kern_s = Geometry::normalize_angle(large);
    const double kern_e = Geometry::normalize_angle(large_e);
    const double r = vd(1.0e7);

    std::fputs("angles", stdout);
    kv("kern_s", kern_s);
    kv("kern_e", kern_e);
    kv("true_s", true_s);
    kv("true_e", true_e);
    kv("kern_span", kern_e - kern_s);
    kv("true_span", true_e - true_s);
    std::fputc('\n', stdout);

    CadEntity a_large = make_arc(1.0e7, 1.0e7, 1.0e7 + 1.0);
    CadEntity a_true = make_arc(1.0e7, 2.707543636322236, 3.707543636322236);
    CadEntity a_kern = make_arc(1.0e7, 2.7075436367120531, 3.7075436367120531);
    const Bounds2D b_large = a_large.bounds();
    const Bounds2D b_true = a_true.bounds();
    const Bounds2D b_kern = a_kern.bounds();
    std::fputs("bounds_r1e7", stdout);
    kv("L_minx", b_large.min_pt.x);
    kv("L_maxx", b_large.max_pt.x);
    kv("L_miny", b_large.min_pt.y);
    kv("L_maxy", b_large.max_pt.y);
    kv("T_minx", b_true.min_pt.x);
    kv("T_maxx", b_true.max_pt.x);
    kv("T_miny", b_true.min_pt.y);
    kv("T_maxy", b_true.max_pt.y);
    kv("K_minx", b_kern.min_pt.x);
    kv("K_maxx", b_kern.max_pt.x);
    kv("K_miny", b_kern.min_pt.y);
    kv("K_maxy", b_kern.max_pt.y);
    std::fputc('\n', stdout);

    const std::vector<GripPoint> g_large = grip_points(a_large);
    const std::vector<GripPoint> g_true = grip_points(a_true);
    std::fputs("grip_r1e7", stdout);
    if (g_large.size() >= 3 && g_true.size() >= 3) {
        kv("L_sx", g_large[1].position.x);
        kv("L_sy", g_large[1].position.y);
        kv("L_mx", g_large[2].position.x);
        kv("L_my", g_large[2].position.y);
        kv("T_sx", g_true[1].position.x);
        kv("T_sy", g_true[1].position.y);
        kv("T_mx", g_true[2].position.x);
        kv("T_my", g_true[2].position.y);
        kv("d_mx", g_large[2].position.x - g_true[2].position.x);
        kv("d_my", g_large[2].position.y - g_true[2].position.y);
    }
    std::fputc('\n', stdout);

    double ms = 0.0;
    double mc = 0.0;
    nscad::kernel::detail::sincos_reduced(true_s + vd(0.5), ms, mc);
    const Point2D mid_true = vp(mc * 1.0e7, ms * 1.0e7);
    SnapEngine snapper;
    snapper.set_active_modes(SNAP_MIDPOINT | SNAP_NEAREST);
    snapper.set_tolerance(vd(1.0));
    const CadEntity* cL[1] = {&a_large};
    const CadEntity* cT[1] = {&a_true};
    const SnapResult sL = snapper.snap(mid_true, std::span<const CadEntity* const>(cL, 1));
    const SnapResult sT = snapper.snap(mid_true, std::span<const CadEntity* const>(cT, 1));
    std::fputs("snap_r1e7", stdout);
    kvi("L", sL.snapped ? 1 : 0);
    kv("L_x", sL.point.x);
    kv("L_y", sL.point.y);
    kvi("T", sT.snapped ? 1 : 0);
    kv("T_x", sT.point.x);
    kv("T_y", sT.point.y);
    kv("d_x", sL.point.x - sT.point.x);
    kv("d_y", sL.point.y - sT.point.y);
    std::fputc('\n', stdout);

    const bool on_true_mid = Geometry::is_angle_on_arc(true_s + vd(0.5), large, large_e);
    const bool on_true_end = Geometry::is_angle_on_arc(true_e, large, large_e);
    const bool on_past = Geometry::is_angle_on_arc(true_e + vd(1.0e-8), large, large_e);
    const bool on_before = Geometry::is_angle_on_arc(true_s - vd(1.0e-8), large, large_e);
    const bool on_true_mid_small = Geometry::is_angle_on_arc(true_s + vd(0.5), true_s, true_e);
    std::fputs("is_angle_on_arc_bound", stdout);
    kvi("mid_large", on_true_mid ? 1 : 0);
    kvi("end_large", on_true_end ? 1 : 0);
    kvi("past_large", on_past ? 1 : 0);
    kvi("before_large", on_before ? 1 : 0);
    kvi("mid_true", on_true_mid_small ? 1 : 0);
    std::fputc('\n', stdout);

    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = vd(1.0);
    Region shape;
    const double box = vd(1.0e6);
    shape.outer.vertices = {vp(-box, -box), vp(box, -box), vp(box, box), vp(-box, box)};
    hk.boundary_loops.push_back(shape);
    hk.angle_rad = large;
    const HatchResult hL = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    hk.angle_rad = true_s;
    const HatchResult hT = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    hk.angle_rad = kern_s;
    const HatchResult hK = nscad::kernel::compute_hatch_fill(hk, vd(1.0e-6));
    std::fputs("hatch_r", stdout);
    kvi("L_err", static_cast<int>(hL.error));
    kvz("L_n", hL.segments.size());
    kvi("T_err", static_cast<int>(hT.error));
    kvz("T_n", hT.segments.size());
    kvi("K_err", static_cast<int>(hK.error));
    kvz("K_n", hK.segments.size());
    if (!hL.segments.empty()) {
        kv("L_p1x", hL.segments.front().p1.x);
        kv("L_p1y", hL.segments.front().p1.y);
        kv("L_p2x", hL.segments.front().p2.x);
        kv("L_p2y", hL.segments.front().p2.y);
    }
    if (!hT.segments.empty()) {
        kv("T_p1x", hT.segments.front().p1.x);
        kv("T_p1y", hT.segments.front().p1.y);
        kv("T_p2x", hT.segments.front().p2.x);
        kv("T_p2y", hT.segments.front().p2.y);
    }
    if (!hK.segments.empty()) {
        kv("K_p1x", hK.segments.front().p1.x);
        kv("K_p1y", hK.segments.front().p1.y);
    }
    std::fputc('\n', stdout);

    CadDatabase db;
    const uint64_t idL = db.add_arc(vp(0.0, 0.0), r, large, large_e);
    const uint64_t cut = db.add_line(vp(-2.0e7, 0.0), vp(2.0e7, 0.0));
    double ts = 0.0;
    double tc = 0.0;
    nscad::kernel::detail::sincos_reduced(true_s + vd(0.5), ts, tc);
    const bool trimL = (idL != 0 && cut != 0) &&
                       db.trim_entity(idL, std::vector<uint64_t>{cut}, vp(tc * 1.0e7, ts * 1.0e7));
    std::fputs("trim_large", stdout);
    kvi("added", idL != 0 ? 1 : 0);
    kvi("ok", trimL ? 1 : 0);
    kvi("err", static_cast<int>(db.last_error()));
    if (idL != 0) {
        const CadEntity* te = db.get_entity(idL);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

    CadDatabase db2;
    const uint64_t idT = db2.add_arc(vp(0.0, 0.0), r, true_s, true_e);
    const uint64_t cut2 = db2.add_line(vp(-2.0e7, 0.0), vp(2.0e7, 0.0));
    const bool trimT = (idT != 0 && cut2 != 0) &&
                       db2.trim_entity(idT, std::vector<uint64_t>{cut2}, vp(tc * 1.0e7, ts * 1.0e7));
    std::fputs("trim_true", stdout);
    kvi("added", idT != 0 ? 1 : 0);
    kvi("ok", trimT ? 1 : 0);
    kvi("err", static_cast<int>(db2.last_error()));
    if (idT != 0) {
        const CadEntity* te = db2.get_entity(idT);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

    CadDatabase db3;
    HatchKernel hk2 = hk;
    hk2.angle_rad = large;
    const uint64_t hid = db3.add_hatch_baked(hk2);
    double stored = 0.0;
    std::size_t moved = 0;
    if (hid != 0) {
        SelectionSet sel;
        sel.add(hid);
        db3.set_selection(sel);
        moved = db3.transform_selection(Transform2D::identity());
        const CadEntity* he = db3.get_entity(hid);
        if (he != nullptr) {
            stored = he->hatch().angle_rad;
        }
    }
    std::fputs("xform_hatch", stdout);
    kvi("added", hid != 0 ? 1 : 0);
    kvz("moved", moved);
    kv("stored", stored);
    std::fputc('\n', stdout);

    CadEntity a_env = make_arc(MAX_COORDINATE, 1.0e7, 1.0e7 + 1.0);
    CadEntity a_env_t = make_arc(MAX_COORDINATE, 2.707543636322236, 3.707543636322236);
    const Bounds2D beL = a_env.bounds();
    const Bounds2D beT = a_env_t.bounds();
    const std::vector<GripPoint> geL = grip_points(a_env);
    const std::vector<GripPoint> geT = grip_points(a_env_t);
    std::fputs("env", stdout);
    kv("L_maxx", beL.max_pt.x);
    kv("T_maxx", beT.max_pt.x);
    kv("L_maxy", beL.max_pt.y);
    kv("T_maxy", beT.max_pt.y);
    kv("d_maxx", beL.max_pt.x - beT.max_pt.x);
    kv("d_maxy", beL.max_pt.y - beT.max_pt.y);
    if (geL.size() >= 3 && geT.size() >= 3) {
        kv("d_mx", geL[2].position.x - geT[2].position.x);
        kv("d_my", geL[2].position.y - geT[2].position.y);
    }
    std::fputc('\n', stdout);

    std::fputs("CELL F03.rad.C4 via=grip_points r=1e7 d_mx=", stdout);
    if (g_large.size() >= 3 && g_true.size() >= 3) {
        put(g_large[2].position.x - g_true[2].position.x);
        kv("d_my", g_large[2].position.y - g_true[2].position.y);
    }
    std::fputc('\n', stdout);

    return 0;
}
