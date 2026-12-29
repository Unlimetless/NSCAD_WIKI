// EditFillet.cpp - Fillet and chamfer operations on two intersecting Line entities.
//
// Public entry points:
//   CadDatabase::fillet_lines   - trims two lines to a tangent fillet arc (or sharp corner if radius == 0)
//   CadDatabase::chamfer_lines  - trims two lines by dist_a, dist_b and connects them with a chamfer line
//
// Internal steps / helpers (in file order):
//   corner_frame                - computes intersection corner and unit keep-directions u, v
//   reach_error                 - checks that the corner-to-tangent distances fit within both lines
//   fillet_points               - computes corner, tangent points, and arc center for a fillet
//   move_near_end               - moves the line endpoint nearest to corner to parked
//
// Shared with: EditTrim.cpp, EditOffset.cpp via src/internal/edit_internal.hpp
// Tests: tests/edit/edit_fillet.cpp, tests/tolerance/fillet_chamfer_reach.cpp, tests/input_gate/edit_api_errors.cpp
// Contract: atomic via TransactionGuard; returns 0 with last_error() set on invalid/non-intersecting/out-of-reach lines.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/edit_guards.hpp"
#include "internal/edit_internal.hpp"
#include "internal/tolerance.hpp"
#include <cmath>

namespace nscad::kernel {

namespace {

// The corner rule of fillet and chamfer, in one place. The lines
// meet at corner; u and v are the unit directions from the corner to the
// midpoint of each line, the side that line keeps. Parallel lines have no
// corner, and a corner at the midpoint of a line leaves no side to keep:
// both are NoIntersection (before: InvalidCoordinates).
KernelError corner_frame(const CadEntity& line_a, const CadEntity& line_b,
                         Point2D& corner, Point2D& u, Point2D& v) {
    if (!Geometry::intersect_lines(line_a.start_pt(), line_a.end_pt(), line_b.start_pt(), line_b.end_pt(), corner)) {
        return KernelError::NoIntersection;
    }
    u = ((line_a.start_pt() + line_a.end_pt()) * 0.5) - corner;
    v = ((line_b.start_pt() + line_b.end_pt()) * 0.5) - corner;
    if (detail::is_degenerate_length_sq(u.length_sq()) ||
        detail::is_degenerate_length_sq(v.length_sq())) {
        return KernelError::NoIntersection;
    }
    u = u / u.length();
    v = v / v.length();
    return KernelError::None;
}

// Each line must reach its new end, need_a along u and need_b
// along v from the corner; a radius or distance that puts the new end past
// the far end of a line is OutOfReach (before: InvalidCoordinates).
KernelError reach_error(const CadEntity& line_a, const CadEntity& line_b, const Point2D& corner,
                        const Point2D& u, const Point2D& v, double need_a, double need_b) {
    const double far_a = std::max((line_a.start_pt() - corner).dot(u), (line_a.end_pt() - corner).dot(u));
    const double far_b = std::max((line_b.start_pt() - corner).dot(v), (line_b.end_pt() - corner).dot(v));
    if (!detail::length_reaches(far_a, need_a) || !detail::length_reaches(far_b, need_b)) {
        return KernelError::OutOfReach;
    }
    return KernelError::None;
}

KernelError fillet_points(const CadEntity& line_a, const CadEntity& line_b, double radius, Point2D& corner,
                          Point2D& out_pa, Point2D& out_pb, Point2D& out_center, double& out_phi) {
    Point2D u;
    Point2D v;
    if (const KernelError err = corner_frame(line_a, line_b, corner, u, v); err != KernelError::None) {
        return err;
    }
    const double dot = std::clamp(u.dot(v), -1.0, 1.0);
    const double phi = math::acos(dot);
    // The kept sides point the same or opposite ways: no single corner.
    if (phi <= policy::ANGLE_EPS || phi >= PI - policy::ANGLE_EPS) {
        return KernelError::NoIntersection;
    }
    const double tlen = radius / math::tan(phi * 0.5);
    if (const KernelError err = reach_error(line_a, line_b, corner, u, v, tlen, tlen); err != KernelError::None) {
        return err;
    }
    out_pa = corner + u * tlen;
    out_pb = corner + v * tlen;
    const Point2D sum = u + v;
    out_center = corner + (sum / sum.length()) * (radius / math::sin(phi * 0.5));
    out_phi = phi;
    return KernelError::None;
}

void move_near_end(CadEntity& line, const Point2D& corner, const Point2D& dir, const Point2D& parked) {
    const double ts = (line.start_pt() - corner).dot(dir);
    const double te = (line.end_pt() - corner).dot(dir);
    if (ts <= te) line.start_pt() = parked;
    else line.end_pt() = parked;
}

} // namespace

uint64_t CadDatabase::fillet_lines(uint64_t id_a, uint64_t id_b, double radius) {
    if (id_a == id_b) {
        last_error_ = KernelError::InvalidEntityId;
        return 0;
    }
    if (!(radius > 0.0) || !std::isfinite(radius)) {
        last_error_ = KernelError::InvalidRadius;
        return 0;
    }
    const CadEntity* ea = get_entity(id_a);
    const CadEntity* eb = get_entity(id_b);
    if (ea == nullptr || eb == nullptr) {
        last_error_ = KernelError::UnknownEntity;
        return 0;
    }
    if (ea->type() != EntityType::Line || eb->type() != EntityType::Line) {
        last_error_ = KernelError::InvalidEntityType;
        return 0;
    }
    // Check both lines before any point is read.
    for (const CadEntity* e : {ea, eb}) {
        if (const KernelError err = detail::edit_shape_error(*e); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
    }
    Point2D corner, pa, pb, center;
    double phi = 0.0;
    if (const KernelError err = fillet_points(*ea, *eb, radius, corner, pa, pb, center, phi); err != KernelError::None) {
        last_error_ = err;
        return 0;
    }
    const Point2D u = (pa - corner) / radius * math::tan(phi * 0.5);
    const Point2D v = (pb - corner) / radius * math::tan(phi * 0.5);

    const double a1 = math::atan2(pa.y - center.y, pa.x - center.x);
    const double a2 = math::atan2(pb.y - center.y, pb.x - center.x);
    double sweep = Geometry::normalize_angle(a2 - a1);
    if (sweep <= 0.0) sweep += TWO_PI;
    const double target = PI - phi;
    double start = a1;
    double span = sweep;
    if (std::abs((TWO_PI - sweep) - target) < std::abs(sweep - target)) {
        start = a2;
        span = TWO_PI - sweep;
    }

    CadEntity arc;
    internal::copy_style(arc, *ea);
    arc.become(EntityType::Arc);
    arc.center_pt() = center;
    arc.radius() = radius;
    arc.start_angle() = start;
    arc.end_angle() = start + span;

    CadEntity next_a = *ea;
    CadEntity next_b = *eb;
    move_near_end(next_a, corner, u, pa);
    move_near_end(next_b, corner, v, pb);

    // Check both trimmed lines and the arc before the first write,
    // so a refused fillet changes nothing, also inside a caller's
    // transaction, and reports the real error (LayerLocked,
    // EntityLimitExceeded, ...).
    for (const KernelError err : {check_update(next_a), check_update(next_b), check_insert(arc)}) {
        if (err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
    }
    TransactionGuard scope(*this);
    const bool updated = update_entity(next_a) && update_entity(next_b);
    const uint64_t arc_id = updated ? add_entity(std::move(arc)) : 0;
    end_op_scope(scope, arc_id != 0);
    return arc_id;
}

uint64_t CadDatabase::chamfer_lines(uint64_t id_a, uint64_t id_b, double dist_a, double dist_b) {
    if (id_a == id_b) {
        last_error_ = KernelError::InvalidEntityId;
        return 0;
    }
    if (!(dist_a > 0.0) || !(dist_b > 0.0) || !std::isfinite(dist_a) || !std::isfinite(dist_b)) {
        last_error_ = KernelError::InvalidCoordinates;
        return 0;
    }
    const CadEntity* ea = get_entity(id_a);
    const CadEntity* eb = get_entity(id_b);
    if (ea == nullptr || eb == nullptr) {
        last_error_ = KernelError::UnknownEntity;
        return 0;
    }
    if (ea->type() != EntityType::Line || eb->type() != EntityType::Line) {
        last_error_ = KernelError::InvalidEntityType;
        return 0;
    }
    // Check both lines before any point is read.
    for (const CadEntity* e : {ea, eb}) {
        if (const KernelError err = detail::edit_shape_error(*e); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
    }
    Point2D corner, u, v;
    KernelError shape = corner_frame(*ea, *eb, corner, u, v);
    if (shape == KernelError::None) shape = reach_error(*ea, *eb, corner, u, v, dist_a, dist_b);
    if (shape != KernelError::None) {
        last_error_ = shape;
        return 0;
    }
    const Point2D pa = corner + u * dist_a;
    const Point2D pb = corner + v * dist_b;

    CadEntity bridge;
    internal::copy_style(bridge, *ea);
    bridge.become(EntityType::Line);
    bridge.start_pt() = pa;
    bridge.end_pt() = pb;

    CadEntity next_a = *ea;
    CadEntity next_b = *eb;
    move_near_end(next_a, corner, u, pa);
    move_near_end(next_b, corner, v, pb);

    // Same all-or-nothing order as fillet_lines().
    for (const KernelError err : {check_update(next_a), check_update(next_b), check_insert(bridge)}) {
        if (err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
    }
    TransactionGuard scope(*this);
    const bool updated = update_entity(next_a) && update_entity(next_b);
    const uint64_t bridge_id = updated ? add_entity(std::move(bridge)) : 0;
    end_op_scope(scope, bridge_id != 0);
    return bridge_id;
}


} // namespace nscad::kernel
