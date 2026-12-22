// Verifier probe: normalize_angle callers of ga-angle-clip-offset (independent driver).
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/transform2d.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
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
using nscad::kernel::policy::ANGLE_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

double keep(double x) {
    volatile double slot = x;
    return slot;
}

Point2D mkpt(double x, double y) {
    return Point2D{keep(x), keep(y)};
}

void show(const char* key, double v) {
    std::printf(" %s=", key);
    if (std::isnan(v)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(v)) {
        std::fputs(v > 0.0 ? "+inf" : "-inf", stdout);
    } else if (v <= 0.0 && v >= 0.0 && std::signbit(v)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", v);
    }
}

void showi(const char* key, int v) {
    std::printf(" %s=%d", key, v);
}

void showz(const char* key, std::size_t v) {
    std::printf(" %s=%zu", key, v);
}

CadEntity arc_of(double radius, double start, double end) {
    CadEntity e;
    e.become(EntityType::Arc);
    e.center_pt() = mkpt(0.0, 0.0);
    e.radius() = keep(radius);
    e.start_angle() = keep(start);
    e.end_angle() = keep(end);
    return e;
}

Point2D grip_at(const std::vector<GripPoint>& grips, std::size_t idx) {
    if (idx >= grips.size()) {
        return Point2D{std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()};
    }
    return grips[idx].position;
}

} // namespace

int main() {
    const double big = keep(1.0e7);
    const double true_start = keep(2.707543636322236);
    const double one = keep(1.0);
    const double radius_env = keep(MAX_COORDINATE);
    const double kern_start = Geometry::normalize_angle(big);

    // ---- grip_points and snap on the mixed arc (F-1) ----
    const CadEntity mixed = arc_of(MAX_COORDINATE, 1.0e7, 1.0);
    const CadEntity truthful = arc_of(MAX_COORDINATE, 2.707543636322236, 1.0);
    const std::vector<GripPoint> g_mixed = grip_points(mixed);
    const std::vector<GripPoint> g_true = grip_points(truthful);
    const Point2D mid_mixed = grip_at(g_mixed, 2);
    const Point2D mid_true = grip_at(g_true, 2);
    std::fputs("W1", stdout);
    showz("mixed_n", g_mixed.size());
    showz("true_n", g_true.size());
    show("mixed_mid_x", mid_mixed.x);
    show("mixed_mid_y", mid_mixed.y);
    show("true_mid_x", mid_true.x);
    show("true_mid_y", mid_true.y);
    show("d_mid_x", mid_mixed.x - mid_true.x);
    show("d_mid_y", mid_mixed.y - mid_true.y);
    const Point2D start_mixed = grip_at(g_mixed, 1);
    const Point2D start_true = grip_at(g_true, 1);
    show("d_start_x", start_mixed.x - start_true.x);
    show("d_start_y", start_mixed.y - start_true.y);
    std::fputc(10, stdout);

    SnapEngine engine;
    engine.set_active_modes(SNAP_MIDPOINT);
    engine.set_tolerance(keep(1.0));
    const CadEntity* ref_mixed[1] = {&mixed};
    const CadEntity* ref_true[1] = {&truthful};
    const SnapResult snap_mixed = engine.snap(mid_true, std::span<const CadEntity* const>(ref_mixed, 1));
    const SnapResult snap_true = engine.snap(mid_true, std::span<const CadEntity* const>(ref_true, 1));
    std::fputs("W2", stdout);
    showi("mixed_snapped", snap_mixed.snapped ? 1 : 0);
    show("mixed_x", snap_mixed.point.x);
    show("mixed_y", snap_mixed.point.y);
    showi("true_snapped", snap_true.snapped ? 1 : 0);
    show("true_x", snap_true.point.x);
    show("true_y", snap_true.point.y);
    show("d_snap_x", snap_mixed.point.x - snap_true.point.x);
    show("d_snap_y", snap_mixed.point.y - snap_true.point.y);
    std::fputc(10, stdout);

    // ---- same-magnitude pair (not-defect claim) ----
    const CadEntity same_l = arc_of(1.0e7, 1.0e7, 1.0e7 + 1.0);
    const CadEntity same_t = arc_of(1.0e7, 2.707543636322236, 3.707543636322236);
    const std::vector<GripPoint> gs_l = grip_points(same_l);
    const std::vector<GripPoint> gs_t = grip_points(same_t);
    const Point2D same_mid_l = grip_at(gs_l, 2);
    const Point2D same_mid_t = grip_at(gs_t, 2);
    std::fputs("W3", stdout);
    show("same_d_mid_x", same_mid_l.x - same_mid_t.x);
    show("same_d_mid_y", same_mid_l.y - same_mid_t.y);
    std::fputc(10, stdout);

    // ---- transform_selection rewrite (F-2) ----
    CadDatabase store;
    const std::uint64_t arc_id = store.add_arc(mkpt(0.0, 0.0), radius_env, big, big + one);
    double raw_sx = std::numeric_limits<double>::quiet_NaN();
    double raw_sy = std::numeric_limits<double>::quiet_NaN();
    if (arc_id != 0) {
        const CadEntity* before = store.get_entity(arc_id);
        if (before != nullptr) {
            const std::vector<GripPoint> gb = grip_points(*before);
            raw_sx = grip_at(gb, 1).x;
            raw_sy = grip_at(gb, 1).y;
        }
        SelectionSet chosen;
        chosen.add(arc_id);
        store.set_selection(chosen);
        const std::size_t moved = store.transform_selection(Transform2D::identity());
        const CadEntity* after = store.get_entity(arc_id);
        std::fputs("W4", stdout);
        showi("added", 1);
        showz("moved", moved);
        if (after != nullptr) {
            show("stored_start", after->start_angle());
            show("stored_end", after->end_angle());
            const std::vector<GripPoint> ga = grip_points(*after);
            show("after_sx", grip_at(ga, 1).x);
            show("after_sy", grip_at(ga, 1).y);
            show("d_sx", grip_at(ga, 1).x - raw_sx);
            show("d_sy", grip_at(ga, 1).y - raw_sy);
        }
        std::fputc(10, stdout);
    } else {
        std::fputs("W4 added=0\n", stdout);
    }

    // ---- explode_insert rewrite (F-2) ----
    CadBlock block;
    block.name = "VF";
    block.entities.push_back(arc_of(MAX_COORDINATE, 1.0e7, 1.0e7 + 1.0));
    CadDatabase store2;
    const bool block_ok = store2.add_block(block);
    const std::uint64_t insert_id = block_ok ? store2.add_insert("VF") : 0;
    std::fputs("W5", stdout);
    showi("block", block_ok ? 1 : 0);
    showi("insert", insert_id != 0 ? 1 : 0);
    if (insert_id != 0) {
        const CadEntity* ins = store2.get_entity(insert_id);
        if (ins != nullptr) {
            const std::vector<CadEntity> parts = store2.explode_insert(*ins);
            showz("n", parts.size());
            if (!parts.empty() && parts.front().type() == EntityType::Arc) {
                show("start", parts.front().start_angle());
                show("end", parts.front().end_angle());
                const std::vector<GripPoint> ge = grip_points(parts.front());
                const CadEntity truth_env = arc_of(MAX_COORDINATE, 2.707543636322236, 3.707543636322236);
                const std::vector<GripPoint> gt = grip_points(truth_env);
                show("d_sx", grip_at(ge, 1).x - grip_at(gt, 1).x);
                show("d_sy", grip_at(ge, 1).y - grip_at(gt, 1).y);
            }
        }
    }
    std::fputc(10, stdout);

    // ---- compute_hatch_fill (F-3) ----
    HatchKernel hatch;
    hatch.pattern_id = "ANSI31";
    hatch.flags = HATCH_NONE;
    hatch.scale = keep(1.0);
    Region area;
    const double half = keep(1.0e7);
    area.outer.vertices = {mkpt(-half, -half), mkpt(half, -half), mkpt(half, half), mkpt(-half, half)};
    hatch.boundary_loops.push_back(area);
    hatch.angle_rad = big;
    const HatchResult fill_big = nscad::kernel::compute_hatch_fill(hatch, keep(1.0e-6));
    hatch.angle_rad = true_start;
    const HatchResult fill_true = nscad::kernel::compute_hatch_fill(hatch, keep(1.0e-6));
    std::fputs("W6", stdout);
    showi("big_err", static_cast<int>(fill_big.error));
    showz("big_n", fill_big.segments.size());
    showi("true_err", static_cast<int>(fill_true.error));
    showz("true_n", fill_true.segments.size());
    if (!fill_big.segments.empty() && !fill_true.segments.empty()) {
        show("big_p1x", fill_big.segments.front().p1.x);
        show("true_p1x", fill_true.segments.front().p1.x);
        show("d_p1x", fill_big.segments.front().p1.x - fill_true.segments.front().p1.x);
    }
    std::fputc(10, stdout);

    // ---- add_arc degenerate span and bounds (F-4) ----
    const double tiny_end = true_start + keep(1.1) * ANGLE_EPS;
    CadDatabase store3;
    const std::uint64_t mixed_tiny = store3.add_arc(mkpt(0.0, 0.0), keep(10.0), big, tiny_end);
    const int mixed_err = static_cast<int>(store3.last_error());
    const std::uint64_t true_tiny = store3.add_arc(mkpt(20.0, 0.0), keep(10.0), true_start, tiny_end);
    const int true_err = static_cast<int>(store3.last_error());
    std::fputs("W7", stdout);
    showi("mixed_added", mixed_tiny != 0 ? 1 : 0);
    showi("mixed_err", mixed_err);
    showi("true_added", true_tiny != 0 ? 1 : 0);
    showi("true_err", true_err);
    show("kern_span", tiny_end - kern_start);
    show("true_span", tiny_end - true_start);
    std::fputc(10, stdout);

    const CadEntity tiny_mixed = arc_of(MAX_COORDINATE, 1.0e7, tiny_end);
    const CadEntity tiny_true = arc_of(MAX_COORDINATE, 2.707543636322236, tiny_end);
    const Bounds2D box_mixed = tiny_mixed.bounds();
    const Bounds2D box_true = tiny_true.bounds();
    std::fputs("W8", stdout);
    show("mixed_maxx", box_mixed.max_pt.x);
    show("mixed_maxy", box_mixed.max_pt.y);
    show("mixed_minx", box_mixed.min_pt.x);
    show("true_maxx", box_true.max_pt.x);
    show("true_maxy", box_true.max_pt.y);
    show("true_minx", box_true.min_pt.x);
    std::fputc(10, stdout);

    // ---- trim_entity on the mixed arc (F-5) ----
    double sin_half = 0.0;
    double cos_half = 0.0;
    nscad::kernel::math::sincos(keep(0.5), sin_half, cos_half);
    double sin_quarter = 0.0;
    double cos_quarter = 0.0;
    nscad::kernel::math::sincos(keep(0.25), sin_quarter, cos_quarter);
    const double cutter_x = radius_env * cos_half;

    CadDatabase trim_big;
    const std::uint64_t big_arc = trim_big.add_arc(mkpt(0.0, 0.0), radius_env, big, one);
    const std::uint64_t big_cut = trim_big.add_line(mkpt(cutter_x, -9.0e7), mkpt(cutter_x, 9.0e7));
    const bool big_ok = (big_arc != 0 && big_cut != 0) &&
                        trim_big.trim_entity(big_arc, std::vector<std::uint64_t>{big_cut},
                                             mkpt(radius_env * cos_quarter, radius_env * sin_quarter));
    CadDatabase trim_true;
    const std::uint64_t true_arc = trim_true.add_arc(mkpt(0.0, 0.0), radius_env, true_start, one);
    const std::uint64_t true_cut = trim_true.add_line(mkpt(cutter_x, -9.0e7), mkpt(cutter_x, 9.0e7));
    const bool true_ok = (true_arc != 0 && true_cut != 0) &&
                         trim_true.trim_entity(true_arc, std::vector<std::uint64_t>{true_cut},
                                               mkpt(radius_env * cos_quarter, radius_env * sin_quarter));
    std::fputs("W9", stdout);
    showi("big_ok", big_ok ? 1 : 0);
    showi("true_ok", true_ok ? 1 : 0);
    if (big_arc != 0 && true_arc != 0) {
        const CadEntity* left = trim_big.get_entity(big_arc);
        const CadEntity* right = trim_true.get_entity(true_arc);
        if (left != nullptr && right != nullptr) {
            show("big_start", left->start_angle());
            show("true_start", right->start_angle());
            show("big_end", left->end_angle());
            show("true_end", right->end_angle());
            const std::vector<GripPoint> gl = grip_points(*left);
            const std::vector<GripPoint> gr = grip_points(*right);
            showz("big_grips", gl.size());
            show("d_start_grip_x", grip_at(gl, 1).x - grip_at(gr, 1).x);
            show("d_start_grip_y", grip_at(gl, 1).y - grip_at(gr, 1).y);
            show("d_mid_grip_x", grip_at(gl, 2).x - grip_at(gr, 2).x);
            show("d_mid_grip_y", grip_at(gl, 2).y - grip_at(gr, 2).y);
            show("d_end_grip_x", grip_at(gl, 3).x - grip_at(gr, 3).x);
            show("d_end_grip_y", grip_at(gl, 3).y - grip_at(gr, 3).y);
        }
    }
    std::fputc(10, stdout);

    return 0;
}