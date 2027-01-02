// NSCAD 2D CAD Kernel - SnapEngine implementation.
#include "nscad/snap_engine.hpp"
#include "nscad/database.hpp"
#include "nscad/math.hpp"
#include "nscad/limits.hpp"
#include "nscad/precision.hpp"
#include "nscad/grip.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/arc_angle.hpp"
#include "internal/finite_point.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace nscad::kernel {

namespace {

int mode_priority(SnapMode m) noexcept {
    switch (m) {
        case SnapMode::Grip:          return 7;
        case SnapMode::Endpoint:      return 6;
        case SnapMode::Intersection:  return 5;
        case SnapMode::Center:        return 4;
        case SnapMode::Midpoint:      return 3;
        case SnapMode::Perpendicular: return 2;
        case SnapMode::Nearest:       return 1;
        default:                      return 0;
    }
}

bool is_discrete(SnapMode m) noexcept {
    return m == SnapMode::Grip     || m == SnapMode::Endpoint ||
           m == SnapMode::Midpoint || m == SnapMode::Center   ||
           m == SnapMode::Intersection;
}

void test_candidate_point(const Point2D& cursor,
                          const Point2D& pt,
                          SnapMode mode,
                          uint64_t entity_id,
                          double tolerance,
                          SnapResult& best) noexcept {
    const double dist = cursor.distance_to(pt);
    if (dist > tolerance) {
        return;
    }

    if (!best.snapped) {
        best.snapped = true;
        best.point = pt;
        best.mode = mode;
        best.entity_id = entity_id;
        best.distance = dist;
        return;
    }

    const bool curr_discrete = is_discrete(mode);
    const bool best_discrete = is_discrete(best.mode);

    // Discrete snap points (Endpoint/Midpoint/Center/Intersection) always
    // take precedence over continuous projections (Perpendicular/Nearest)
    // within the snap tolerance range.
    if (curr_discrete && !best_discrete) {
        best.point = pt;
        best.mode = mode;
        best.entity_id = entity_id;
        best.distance = dist;
        return;
    }
    if (!curr_discrete && best_discrete) {
        return;
    }

    // Among the same tier (both discrete or both continuous):
    // closer point wins.
    if (dist < best.distance - policy::GEOMETRIC_EPS) {
        best.point = pt;
        best.mode = mode;
        best.entity_id = entity_id;
        best.distance = dist;
    } else if (std::abs(dist - best.distance) <= policy::GEOMETRIC_EPS) {
        if (mode_priority(mode) > mode_priority(best.mode)) {
            best.point = pt;
            best.mode = mode;
            best.entity_id = entity_id;
            best.distance = dist;
        }
    }
}

Point2D project_on_segment(const Point2D& p, const Point2D& a, const Point2D& b, double& t) noexcept {
    const Point2D v = b - a;
    const double len_sq = v.length_sq();
    if (detail::is_degenerate_length_sq(len_sq)) {
        t = 0.0;
        return a;
    }
    t = (p - a).dot(v) / len_sq;
    return a + (v * t);
}

// Snap keeps its own nearest-point rule: a segment shorter than
// MIN_LEN_SQ is degenerate, and the projection is the same
// project_on_segment that point_on_segment uses. The boolean kernel
// writes axis-parallel coordinates exactly and treats only a zero
// length as degenerate, so the two stay separate.
Point2D closest_on_segment(const Point2D& p, const Point2D& a, const Point2D& b) noexcept {
    double t = 0.0;
    const Point2D proj = project_on_segment(p, a, b, t);
    if (t <= 0.0) return a;
    if (t >= 1.0) return b;
    return proj;
}

bool point_on_segment(const Point2D& p, const Point2D& a, const Point2D& b) noexcept {
    const double min_x = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;
    const double max_x = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;
    const double min_y = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;
    const double max_y = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;
    if (p.x < min_x || p.x > max_x || p.y < min_y || p.y > max_y) {
        return false;
    }
    double t = 0.0;
    const Point2D proj = project_on_segment(p, a, b, t);
    return detail::param_on_segment(t, (b - a).length()) &&
           p.distance_to_sq(proj) <= policy::MIN_LEN_SQ;
}

// Finite-segment intersection for intersection snap: uses segment_parallel_tol
// and param_on_segment on both segments without clamping onto the first
// segment, so the returned hit is independent of cursor/candidate ordering.
bool intersect_snap_segments(const Point2D& p1, const Point2D& p2,
                             const Point2D& p3, const Point2D& p4,
                             Point2D& out_intersection) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > detail::segment_parallel_tol(len1, len2) * len1 * len2)) {
        return false;
    }
    const Point2D d31 = p3 - p1;
    const double rhs_t = d31.cross(d2);
    const double rhs_u = d31.cross(d1);
    if (!std::isfinite(rhs_t) || !std::isfinite(rhs_u)) {
        return false;
    }
    const double t = rhs_t / det;
    const double u = rhs_u / det;
    if (!std::isfinite(t) || !std::isfinite(u)) {
        return false;
    }
    if (!detail::param_on_segment(t, len1) || !detail::param_on_segment(u, len2)) {
        return false;
    }
    const Point2D hit = p1 + d1 * t;
    if (!finite_pt(hit)) {
        return false;
    }
    out_intersection = hit;
    return true;
}

// Conservative axis-aligned box of an entity the intersection section can
// pair. False for a null pointer and for every other entity type (those
// never produce an intersection here). On true, writes the box. `finite`
// is false when a coordinate is not finite.
bool intersection_conservative_box(const CadEntity* e,
                                   double& min_x, double& max_x,
                                   double& min_y, double& max_y,
                                   bool& finite) noexcept {
    if (!e) return false;

    switch (e->type()) {
        case EntityType::Line:
            min_x = std::min(e->start_pt().x, e->end_pt().x);
            max_x = std::max(e->start_pt().x, e->end_pt().x);
            min_y = std::min(e->start_pt().y, e->end_pt().y);
            max_y = std::max(e->start_pt().y, e->end_pt().y);
            break;
        case EntityType::Circle:
        case EntityType::Arc: {
            const double rad = std::abs(e->radius());
            min_x = e->center_pt().x - rad;
            max_x = e->center_pt().x + rad;
            min_y = e->center_pt().y - rad;
            max_y = e->center_pt().y + rad;
            break;
        }
        case EntityType::Ellipse: {
            const Bounds2D box = Geometry::ellipse_bounds(
                e->center_pt(), e->major_axis(), e->axis_ratio(),
                e->start_angle(), e->end_angle());
            if (box.is_empty()) {
                return false;
            }
            min_x = box.min_pt.x;
            max_x = box.max_pt.x;
            min_y = box.min_pt.y;
            max_y = box.max_pt.y;
            break;
        }
        default:
            return false;
    }

    finite = std::isfinite(min_x) && std::isfinite(max_x) &&
             std::isfinite(min_y) && std::isfinite(max_y);
    return true;
}

// Squared distance from the cursor to the conservative box above.
// A cursor inside the box has distance 0. A non-finite box has no finite
// distance and sorts after every finite box.
double cursor_box_dist_sq(const Point2D& cursor,
                           double min_x, double max_x,
                           double min_y, double max_y,
                           bool finite) noexcept {
    if (!finite) {
        return std::numeric_limits<double>::infinity();
    }
    double dx = 0.0;
    if (cursor.x < min_x) {
        dx = min_x - cursor.x;
    } else if (cursor.x > max_x) {
        dx = cursor.x - max_x;
    }
    double dy = 0.0;
    if (cursor.y < min_y) {
        dy = min_y - cursor.y;
    } else if (cursor.y > max_y) {
        dy = cursor.y - max_y;
    }
    return dx * dx + dy * dy;
}

struct NearCandidate {
    const CadEntity* entity;
    double box_dist_sq;
};

// Conservative "is this entity close enough to the cursor" test
// used by the intersection snap section.
//
// Root cause: the intersection section computed the intersection of every
// i<j pair of the candidate list and then discarded almost all of them,
// because test_candidate_point() rejects every point that is farther than
// tolerance_ from the cursor.
//
// Math: an intersection p that is accepted for the cursor lies on BOTH
// entities and is within tolerance_ of the cursor. Therefore each entity's
// conservative bounding box, expanded by
//     r = tolerance_ + 2 * policy::GEOMETRIC_EPS
// (the point_on_segment GEOMETRIC_EPS tolerance plus one GEOMETRIC_EPS margin), must contain the
// cursor. Filtering the candidates by that box therefore never drops a
// valid result.
//
// The box is intentionally conservative: for an arc the full circle box is
// used, which is a superset of the arc box. The same box (not the expanded
// one) is the sort key for the pair cap.
//
// A non-finite box cannot disprove proximity: the entity is kept.
bool near_cursor_for_intersection(const Point2D& cursor, const CadEntity* e, double r) noexcept {
    double min_x = 0.0;
    double max_x = 0.0;
    double min_y = 0.0;
    double max_y = 0.0;
    bool finite = false;
    if (!intersection_conservative_box(e, min_x, max_x, min_y, max_y, finite)) {
        return false;
    }
    if (!finite) {
        return true;
    }
    return (min_x - r <= cursor.x) && (cursor.x <= max_x + r) &&
           (min_y - r <= cursor.y) && (cursor.y <= max_y + r);
}

} // namespace

SnapResult SnapEngine::snap(
    const Point2D& cursor,
    std::span<const CadEntity* const> candidates) const noexcept {

    SnapResult best;

    // A cursor with a non-finite coordinate cannot be snapped.
    // The caller gets the reason instead of a silently empty result.
    if (!std::isfinite(cursor.x) || !std::isfinite(cursor.y)) {
        SnapResult invalid;
        invalid.snapped = false;
        invalid.error = KernelError::InvalidCoordinates;
        return invalid;
    }

    // 1. Single entity snap points (Endpoint, Midpoint, Center,
    // Perpendicular, Nearest)
    for (const auto* ent : candidates) {
        if (!ent) continue;

        if (flags_ & SNAP_GRIP) {
            const auto grips = grip_points(*ent);
            for (const auto& gp : grips) {
                test_candidate_point(cursor, gp.position, SnapMode::Grip, ent->id, tolerance_, best);
            }
        }

        switch (ent->type()) {
            case EntityType::Line: {
                if (flags_ & SNAP_ENDPOINT) {
                    test_candidate_point(cursor, ent->start_pt(), SnapMode::Endpoint, ent->id, tolerance_, best);
                    test_candidate_point(cursor, ent->end_pt(), SnapMode::Endpoint, ent->id, tolerance_, best);
                }
                if (flags_ & SNAP_MIDPOINT) {
                    const Point2D mid = (ent->start_pt() + ent->end_pt()) * 0.5;
                    test_candidate_point(cursor, mid, SnapMode::Midpoint, ent->id, tolerance_, best);
                }
                if (flags_ & SNAP_PERPENDICULAR) {
                    double t = 0.0;
                    const Point2D foot = project_on_segment(cursor, ent->start_pt(), ent->end_pt(), t);
                    if (t >= 0.0 && t <= 1.0) {
                        test_candidate_point(cursor, foot, SnapMode::Perpendicular, ent->id, tolerance_, best);
                    }
                }
                if (flags_ & SNAP_NEAREST) {
                    const Point2D near_pt = closest_on_segment(cursor, ent->start_pt(), ent->end_pt());
                    test_candidate_point(cursor, near_pt, SnapMode::Nearest, ent->id, tolerance_, best);
                }
                break;
            }

            case EntityType::Polyline: {
                const auto& pts = ent->points();
                if (pts.size() < 2) break;

                if (flags_ & SNAP_ENDPOINT) {
                    for (const auto& p : pts) {
                        test_candidate_point(cursor, p, SnapMode::Endpoint, ent->id, tolerance_, best);
                    }
                }
                const std::size_t seg_count = ent->is_closed() ? pts.size() : (pts.size() - 1);
                for (std::size_t i = 0; i < seg_count; ++i) {
                    const Point2D& p1 = pts[i];
                    const Point2D& p2 = pts[(i + 1) % pts.size()];

                    if (flags_ & SNAP_MIDPOINT) {
                        // The arc midpoint of Geometry::bulge_midpoint. It
                        // used to be put on the left of p1 to p2, the side
                        // opposite the arc that bounds and tessellation use,
                        // and a bulge under GEOMETRIC_EPS was ignored.
                        const double b = (i < ent->bulges().size()) ? ent->bulges()[i] : 0.0;
                        const Point2D mid = Geometry::bulge_midpoint(p1, p2, b);
                        test_candidate_point(cursor, mid, SnapMode::Midpoint, ent->id, tolerance_, best);
                    }
                    if (flags_ & SNAP_PERPENDICULAR) {
                        double t = 0.0;
                        const Point2D foot = project_on_segment(cursor, p1, p2, t);
                        if (t >= 0.0 && t <= 1.0) {
                            test_candidate_point(cursor, foot, SnapMode::Perpendicular, ent->id, tolerance_, best);
                        }
                    }
                    if (flags_ & SNAP_NEAREST) {
                        const Point2D near_pt = closest_on_segment(cursor, p1, p2);
                        test_candidate_point(cursor, near_pt, SnapMode::Nearest, ent->id, tolerance_, best);
                    }
                }
                break;
            }

            case EntityType::Circle: {
                if (flags_ & SNAP_CENTER) {
                    test_candidate_point(cursor, ent->center_pt(), SnapMode::Center, ent->id, tolerance_, best);
                }
                if (flags_ & SNAP_NEAREST) {
                    const Point2D delta = cursor - ent->center_pt();
                    const double d = delta.length();
                    // F23-3: d is a DISTANCE (cursor to center), not an angle.
                    // ANGLE_EPS (1e-9) was used as the distance threshold.
                    // Use the distance tolerance GEOMETRIC_EPS (1 um).
                    if (d > policy::GEOMETRIC_EPS) {
                        const Point2D pt_on_circ = ent->center_pt() + (delta / d) * ent->radius();
                        test_candidate_point(cursor, pt_on_circ, SnapMode::Nearest, ent->id, tolerance_, best);
                    }
                }
                break;
            }

            case EntityType::Arc: {
                if (flags_ & SNAP_CENTER) {
                    test_candidate_point(cursor, ent->center_pt(), SnapMode::Center, ent->id, tolerance_, best);
                }
                double s_sin = 0.0;
                double s_cos = 0.0;
                detail::sincos_reduced(ent->start_angle(), s_sin, s_cos);
                const Point2D p_start = ent->center_pt() + Point2D{s_cos, s_sin} * ent->radius();
                double e_sin = 0.0;
                double e_cos = 0.0;
                detail::sincos_reduced(ent->end_angle(), e_sin, e_cos);
                const Point2D p_end = ent->center_pt() + Point2D{e_cos, e_sin} * ent->radius();

                if (flags_ & SNAP_ENDPOINT) {
                    test_candidate_point(cursor, p_start, SnapMode::Endpoint, ent->id, tolerance_, best);
                    test_candidate_point(cursor, p_end, SnapMode::Endpoint, ent->id, tolerance_, best);
                }
                if (flags_ & SNAP_MIDPOINT) {
                    double span = Geometry::normalize_angle(ent->end_angle()) - Geometry::normalize_angle(ent->start_angle());
                    if (span <= 0.0) span += TWO_PI;
                    const double mid_ang = ent->start_angle() + span * 0.5;
                    double m_sin = 0.0;
                    double m_cos = 0.0;
                    detail::sincos_reduced(mid_ang, m_sin, m_cos);
                    const Point2D p_mid = ent->center_pt() + Point2D{m_cos, m_sin} * ent->radius();
                    test_candidate_point(cursor, p_mid, SnapMode::Midpoint, ent->id, tolerance_, best);
                }
                if (flags_ & SNAP_NEAREST) {
                    const Point2D delta = cursor - ent->center_pt();
                    const double d = delta.length();
                    // F23-3: d is a DISTANCE (cursor to center), not an angle.
                    // ANGLE_EPS (1e-9) was used as the distance threshold.
                    // Use the distance tolerance GEOMETRIC_EPS (1 um).
                    if (d > policy::GEOMETRIC_EPS) {
                        const double ang = math::atan2(delta.y, delta.x);
                        double norm_ang = Geometry::normalize_angle(ang);
                        double norm_s   = Geometry::normalize_angle(ent->start_angle());
                        double norm_e   = Geometry::normalize_angle(ent->end_angle());
                        double span     = norm_e - norm_s;
                        if (span <= 0.0) span += TWO_PI;
                        double cur_span = norm_ang - norm_s;
                        if (cur_span < 0.0) cur_span += TWO_PI;

                        if (cur_span <= span) {
                            const Point2D pt_on_arc = ent->center_pt() + (delta / d) * ent->radius();
                            test_candidate_point(cursor, pt_on_arc, SnapMode::Nearest, ent->id, tolerance_, best);
                        } else {
                            test_candidate_point(cursor, p_start, SnapMode::Nearest, ent->id, tolerance_, best);
                            test_candidate_point(cursor, p_end, SnapMode::Nearest, ent->id, tolerance_, best);
                        }
                    }
                }
                break;
            }

            case EntityType::Ellipse: {
                if ((flags_ & SNAP_CENTER) && finite_pt(ent->center_pt())) {
                    test_candidate_point(cursor, ent->center_pt(), SnapMode::Center, ent->id, tolerance_, best);
                }
                double ns = Geometry::normalize_angle(ent->start_angle());
                double span = Geometry::normalize_angle(ent->end_angle()) - ns;
                if (span < 0.0) {
                    span += TWO_PI;
                }
                const bool full = span <= policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS;
                if (!full) {
                    if (flags_ & SNAP_ENDPOINT) {
                        const Point2D p_start = Geometry::ellipse_point(
                            ent->center_pt(), ent->major_axis(), ent->axis_ratio(), ent->start_angle());
                        const Point2D p_end = Geometry::ellipse_point(
                            ent->center_pt(), ent->major_axis(), ent->axis_ratio(), ent->end_angle());
                        if (finite_pt(p_start)) {
                            test_candidate_point(cursor, p_start, SnapMode::Endpoint, ent->id, tolerance_, best);
                        }
                        if (finite_pt(p_end)) {
                            test_candidate_point(cursor, p_end, SnapMode::Endpoint, ent->id, tolerance_, best);
                        }
                    }
                    if (flags_ & SNAP_MIDPOINT) {
                        const Point2D p_mid = Geometry::ellipse_point(
                            ent->center_pt(), ent->major_axis(), ent->axis_ratio(), ns + span * 0.5);
                        if (finite_pt(p_mid)) {
                            test_candidate_point(cursor, p_mid, SnapMode::Midpoint, ent->id, tolerance_, best);
                        }
                    }
                }
                if (flags_ & SNAP_NEAREST) {
                    const Point2D near_pt = Geometry::closest_point_on_ellipse(
                        cursor, ent->center_pt(), ent->major_axis(), ent->axis_ratio(),
                        ent->start_angle(), ent->end_angle());
                    if (finite_pt(near_pt)) {
                        test_candidate_point(cursor, near_pt, SnapMode::Nearest, ent->id, tolerance_, best);
                    }
                }
                break;
            }

            default:
                break;
        }
    }

    // 2. Intersection snap between candidate pairs
    if (flags_ & SNAP_INTERSECTION) {
        // Only the candidates whose conservative box (expanded by
        // the snap tolerance) contains the cursor can produce an intersection
        // that survives test_candidate_point().
        const double near_radius = tolerance_ + 2.0 * policy::GEOMETRIC_EPS;
        std::vector<NearCandidate> near;
        near.reserve(candidates.size());
        for (const auto* ent : candidates) {
            if (!near_cursor_for_intersection(cursor, ent, near_radius)) {
                continue;
            }
            double min_x = 0.0;
            double max_x = 0.0;
            double min_y = 0.0;
            double max_y = 0.0;
            bool finite = false;
            if (!intersection_conservative_box(ent, min_x, max_x, min_y, max_y, finite)) {
                continue;
            }
            NearCandidate item;
            item.entity = ent;
            item.box_dist_sq = cursor_box_dist_sq(cursor, min_x, max_x, min_y, max_y, finite);
            near.push_back(item);
        }

        // Closest box first, then ascending entity id. The order is a
        // function of the cursor and the entities, not of the span or of
        // query_crossing.
        std::sort(near.begin(), near.end(), [](const NearCandidate& lhs, const NearCandidate& rhs) noexcept {
            if (lhs.box_dist_sq < rhs.box_dist_sq) return true;
            if (rhs.box_dist_sq < lhs.box_dist_sq) return false;
            const uint64_t lhs_id = lhs.entity ? lhs.entity->id : 0;
            const uint64_t rhs_id = rhs.entity ? rhs.entity->id : 0;
            return lhs_id < rhs_id;
        });

        const std::size_t n = near.size();
        std::size_t pair_tests = 0;
        bool stopped = false;
        for (std::size_t i = 0; i < n; ++i) {
            const auto* e1 = near[i].entity;
            if (!e1) continue;

            for (std::size_t j = i + 1; j < n; ++j) {
                const auto* e2 = near[j].entity;
                if (!e2) continue;
                // The next test would pass the cap. Do not compute it.
                if (pair_tests >= policy::MAX_SNAP_PAIR_TESTS) {
                    stopped = true;
                    break;
                }
                ++pair_tests;

                Point2D pts[4];
                int count = 0;

                // Line vs Line
                if (e1->type() == EntityType::Line && e2->type() == EntityType::Line) {
                    Point2D inter;
                    if (intersect_snap_segments(e1->start_pt(), e1->end_pt(),
                                                e2->start_pt(), e2->end_pt(), inter)) {
                        pts[count++] = inter;
                    }
                }
                // Line vs Circle
                else if (e1->type() == EntityType::Line && e2->type() == EntityType::Circle) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_line_circle(e1->start_pt(), e1->end_pt(), e2->center_pt(), e2->radius(), i1, i2, c)) {
                        if (c >= 1 && point_on_segment(i1, e1->start_pt(), e1->end_pt())) pts[count++] = i1;
                        if (c >= 2 && point_on_segment(i2, e1->start_pt(), e1->end_pt())) pts[count++] = i2;
                    }
                }
                else if (e1->type() == EntityType::Circle && e2->type() == EntityType::Line) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_line_circle(e2->start_pt(), e2->end_pt(), e1->center_pt(), e1->radius(), i1, i2, c)) {
                        if (c >= 1 && point_on_segment(i1, e2->start_pt(), e2->end_pt())) pts[count++] = i1;
                        if (c >= 2 && point_on_segment(i2, e2->start_pt(), e2->end_pt())) pts[count++] = i2;
                    }
                }
                // Line vs Arc
                else if (e1->type() == EntityType::Line && e2->type() == EntityType::Arc) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_line_arc(e1->start_pt(), e1->end_pt(), e2->center_pt(), e2->radius(), e2->start_angle(), e2->end_angle(), i1, i2, c)) {
                        if (c >= 1 && point_on_segment(i1, e1->start_pt(), e1->end_pt())) pts[count++] = i1;
                        if (c >= 2 && point_on_segment(i2, e1->start_pt(), e1->end_pt())) pts[count++] = i2;
                    }
                }
                else if (e1->type() == EntityType::Arc && e2->type() == EntityType::Line) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_line_arc(e2->start_pt(), e2->end_pt(), e1->center_pt(), e1->radius(), e1->start_angle(), e1->end_angle(), i1, i2, c)) {
                        if (c >= 1 && point_on_segment(i1, e2->start_pt(), e2->end_pt())) pts[count++] = i1;
                        if (c >= 2 && point_on_segment(i2, e2->start_pt(), e2->end_pt())) pts[count++] = i2;
                    }
                }
                // Circle vs Circle
                else if (e1->type() == EntityType::Circle && e2->type() == EntityType::Circle) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {
                        if (c >= 1) pts[count++] = i1;
                        if (c >= 2) pts[count++] = i2;
                    }
                }
                // Circle vs Arc
                else if (e1->type() == EntityType::Circle && e2->type() == EntityType::Arc) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {
                        if (c >= 1 && detail::angle_on_arc(math::atan2(i1.y - e2->center_pt().y, i1.x - e2->center_pt().x), e2->start_angle(), e2->end_angle(), e2->radius())) pts[count++] = i1;
                        if (c >= 2 && detail::angle_on_arc(math::atan2(i2.y - e2->center_pt().y, i2.x - e2->center_pt().x), e2->start_angle(), e2->end_angle(), e2->radius())) pts[count++] = i2;
                    }
                }
                else if (e1->type() == EntityType::Arc && e2->type() == EntityType::Circle) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_circle_circle(e2->center_pt(), e2->radius(), e1->center_pt(), e1->radius(), i1, i2, c)) {
                        if (c >= 1 && detail::angle_on_arc(math::atan2(i1.y - e1->center_pt().y, i1.x - e1->center_pt().x), e1->start_angle(), e1->end_angle(), e1->radius())) pts[count++] = i1;
                        if (c >= 2 && detail::angle_on_arc(math::atan2(i2.y - e1->center_pt().y, i2.x - e1->center_pt().x), e1->start_angle(), e1->end_angle(), e1->radius())) pts[count++] = i2;
                    }
                }
                // Arc vs Arc
                else if (e1->type() == EntityType::Arc && e2->type() == EntityType::Arc) {
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {
                        for (int k = 0; k < c; ++k) {
                            const Point2D& p = (k == 0) ? i1 : i2;
                            const double a1 = math::atan2(p.y - e1->center_pt().y, p.x - e1->center_pt().x);
                            const double a2 = math::atan2(p.y - e2->center_pt().y, p.x - e2->center_pt().x);
                            if (detail::angle_on_arc(a1, e1->start_angle(), e1->end_angle(), e1->radius()) &&
                                detail::angle_on_arc(a2, e2->start_angle(), e2->end_angle(), e2->radius())) {
                                pts[count++] = p;
                            }
                        }
                    }
                }
                else if ((e1->type() == EntityType::Line && e2->type() == EntityType::Ellipse) ||
                         (e1->type() == EntityType::Ellipse && e2->type() == EntityType::Line)) {
                    const CadEntity* line = (e1->type() == EntityType::Line) ? e1 : e2;
                    const CadEntity* oval = (e1->type() == EntityType::Ellipse) ? e1 : e2;
                    Point2D i1, i2;
                    int c = 0;
                    if (Geometry::intersect_line_ellipse(
                            line->start_pt(), line->end_pt(), oval->center_pt(), oval->major_axis(),
                            oval->axis_ratio(), oval->start_angle(), oval->end_angle(), i1, i2, c)) {
                        if (c >= 1 && point_on_segment(i1, line->start_pt(), line->end_pt())) pts[count++] = i1;
                        if (c >= 2 && point_on_segment(i2, line->start_pt(), line->end_pt())) pts[count++] = i2;
                    }
                }
                else if ((e1->type() == EntityType::Circle && e2->type() == EntityType::Ellipse) ||
                         (e1->type() == EntityType::Ellipse && e2->type() == EntityType::Circle)) {
                    const CadEntity* circ = (e1->type() == EntityType::Circle) ? e1 : e2;
                    const CadEntity* oval = (e1->type() == EntityType::Ellipse) ? e1 : e2;
                    Point2D hits[4];
                    int c = 0;
                    if (Geometry::intersect_circle_ellipse(
                            circ->center_pt(), circ->radius(), oval->center_pt(), oval->major_axis(),
                            oval->axis_ratio(), oval->start_angle(), oval->end_angle(), hits, c)) {
                        for (int k = 0; k < c && count < 4; ++k) {
                            pts[count++] = hits[k];
                        }
                    }
                }
                else if ((e1->type() == EntityType::Arc && e2->type() == EntityType::Ellipse) ||
                         (e1->type() == EntityType::Ellipse && e2->type() == EntityType::Arc)) {
                    const CadEntity* arc = (e1->type() == EntityType::Arc) ? e1 : e2;
                    const CadEntity* oval = (e1->type() == EntityType::Ellipse) ? e1 : e2;
                    Point2D hits[4];
                    int c = 0;
                    if (Geometry::intersect_arc_ellipse(
                            arc->center_pt(), arc->radius(), arc->start_angle(), arc->end_angle(),
                            oval->center_pt(), oval->major_axis(), oval->axis_ratio(),
                            oval->start_angle(), oval->end_angle(), hits, c)) {
                        for (int k = 0; k < c && count < 4; ++k) {
                            pts[count++] = hits[k];
                        }
                    }
                }
                else if (e1->type() == EntityType::Ellipse && e2->type() == EntityType::Ellipse) {
                    Point2D hits[4];
                    int c = 0;
                    if (Geometry::intersect_ellipse_ellipse(
                            e1->center_pt(), e1->major_axis(), e1->axis_ratio(),
                            e1->start_angle(), e1->end_angle(),
                            e2->center_pt(), e2->major_axis(), e2->axis_ratio(),
                            e2->start_angle(), e2->end_angle(), hits, c)) {
                        for (int k = 0; k < c && count < 4; ++k) {
                            pts[count++] = hits[k];
                        }
                    }
                }

                for (int k = 0; k < count; ++k) {
                    test_candidate_point(cursor, pts[k], SnapMode::Intersection, e1->id, tolerance_, best);
                }
            }
            if (stopped) break;
        }
        best.pair_tests = pair_tests;
        best.truncated = stopped;
    }

    return best;
}

SnapResult SnapEngine::snap(const Point2D& cursor, const CadDatabase& db) const {
    // A cursor with a non-finite coordinate cannot be snapped.
    if (!std::isfinite(cursor.x) || !std::isfinite(cursor.y)) {
        SnapResult invalid;
        invalid.snapped = false;
        invalid.error = KernelError::InvalidCoordinates;
        return invalid;
    }

    const Bounds2D query_box(
        Point2D{cursor.x - tolerance_, cursor.y - tolerance_},
        Point2D{cursor.x + tolerance_, cursor.y + tolerance_}
    );

    const auto ids = db.query_crossing(query_box);
    std::vector<const CadEntity*> candidates;
    candidates.reserve(ids.size());

    for (uint64_t id : ids) {
        const auto* ent = db.get_entity(id);
        if (ent) {
            candidates.push_back(ent);
        }
    }

    return snap(cursor, candidates);
}

namespace {

Point2D point_on_circle(const Point2D& center, double radius, double angle) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(angle, s, c);
    return center + Point2D{c, s} * radius;
}

} // namespace

// Non-finite input (base point, cursor) leaves the cursor unchanged.
Point2D snap_ortho(const Point2D& base, const Point2D& cursor) noexcept {
    if (!finite_pt(base) || !finite_pt(cursor)) return cursor;
    const double dx = cursor.x - base.x;
    const double dy = cursor.y - base.y;
    if (std::abs(dx) >= std::abs(dy)) return {cursor.x, base.y};
    return {base.x, cursor.y};
}

// Non-finite input (base point, cursor) or a non-finite increment
// leaves the cursor unchanged.
Point2D snap_polar(const Point2D& base, const Point2D& cursor, double increment) noexcept {
    if (!finite_pt(base) || !finite_pt(cursor)) return cursor;
    if (!std::isfinite(increment) || increment <= policy::ANGLE_EPS) return cursor;
    const Point2D delta = cursor - base;
    const double len = delta.length();
    if (len <= policy::GEOMETRIC_EPS) return base;
    const double angle = math::atan2(delta.y, delta.x);
    const double snapped = std::round(angle / increment) * increment;
    double s = 0.0;
    double c = 0.0;
    math::sincos(snapped, s, c);
    return base + Point2D{c, s} * len;
}

// Non-finite input (cursor, origin) or a non-finite spacing leaves
// the cursor unchanged.
Point2D snap_grid(const Point2D& cursor, double spacing, const Point2D& origin) noexcept {
    if (!finite_pt(cursor) || !finite_pt(origin)) return cursor;
    if (!std::isfinite(spacing) || spacing <= policy::GEOMETRIC_EPS) return cursor;
    const double x = origin.x + std::round((cursor.x - origin.x) / spacing) * spacing;
    const double y = origin.y + std::round((cursor.y - origin.y) / spacing) * spacing;
    return {x, y};
}

SnapResult snap_tangent(const Point2D& from,
                        const Point2D& cursor,
                        const CadEntity& entity,
                        double tolerance) noexcept {
    SnapResult result;
    if (entity.type() != EntityType::Circle && entity.type() != EntityType::Arc) return result;
    if (!std::isfinite(entity.radius()) || entity.radius() <= policy::GEOMETRIC_EPS) return result;
    if (!finite_pt(from) || !finite_pt(cursor) || !finite_pt(entity.center_pt())) return result;
    if (!std::isfinite(tolerance) || tolerance < 0.0) return result;

    const double cursor_d = (cursor - entity.center_pt()).length();
    double gap = std::abs(cursor_d - entity.radius());
    if (entity.type() == EntityType::Arc) {
        // F23-3: cursor_d is a DISTANCE (cursor to center), not an angle.
        // ANGLE_EPS (1e-9) was used as the distance threshold. Use the
        // distance tolerance GEOMETRIC_EPS (1 um).
        if (cursor_d <= policy::GEOMETRIC_EPS ||
            !detail::angle_on_arc(math::atan2(cursor.y - entity.center_pt().y,
                                              cursor.x - entity.center_pt().x),
                                  entity.start_angle(), entity.end_angle(), entity.radius())) {
            const Point2D p0 = point_on_circle(entity.center_pt(), entity.radius(), entity.start_angle());
            const Point2D p1 = point_on_circle(entity.center_pt(), entity.radius(), entity.end_angle());
            gap = std::min(cursor.distance_to(p0), cursor.distance_to(p1));
        }
    }
    if (gap > tolerance) return result;

    const Point2D from_v = from - entity.center_pt();
    const double d = from_v.length();
    if (!std::isfinite(d) || detail::length_reaches(entity.radius(), d)) return result;

    const double alpha = math::acos(entity.radius() / d);
    const double base = math::atan2(from_v.y, from_v.x);
    const double angles[2] = {base + alpha, base - alpha};

    bool found = false;
    Point2D best;
    double best_dist = 0.0;
    for (double angle : angles) {
        if (entity.type() == EntityType::Arc &&
            !detail::angle_on_arc(angle, entity.start_angle(), entity.end_angle(), entity.radius())) {
            continue;
        }
        const Point2D pt = point_on_circle(entity.center_pt(), entity.radius(), angle);
        const double dist = cursor.distance_to(pt);
        if (!found || dist < best_dist) {
            found = true;
            best = pt;
            best_dist = dist;
        }
    }
    if (!found) return result;
    result.snapped = true;
    result.point = best;
    result.mode = SnapMode::Tangent;
    result.entity_id = entity.id;
    result.distance = best_dist;
    return result;
}

} // namespace nscad::kernel
