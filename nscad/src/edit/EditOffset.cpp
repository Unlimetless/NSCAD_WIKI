// EditOffset.cpp - Entity offset operations for Line, Polyline, Arc, and Circle.
//
// Public entry points:
//   CadDatabase::offset_entity    - creates offset entity(ies) in the database
//
// Internal steps / helpers (in file order):
//   left_normal                   - unit left normal of segment a->b
//   kOpenMiterLimit               - miter limit factor (4.0) for open-polyline corners
//   open_chain_crosses            - true when any non-adjacent edges of an open chain cross
//   open_offset_keeps_clearance   - verifies open offset clearance against source polyline
//   OpenEdge                      - offset segment data for one open-polyline edge
//   OpenJoin                      - result of joining two consecutive OpenEdges
//   join_open_corner              - joins two consecutive OpenEdges with miter or bevel
//   build_open_offset             - constructs offset vertices for an open polyline
//
// Uses from src/internal/polygon_internal.hpp:
//   internal::offset_corner_is_convex_side, internal::within_geometric_eps,
//   internal::segments_cross, internal::miter_cut_hits
//
// Shared with: EditTrim.cpp, EditFillet.cpp via src/internal/edit_internal.hpp
// Tests: tests/edit/edit_offset.cpp, tests/input_gate/edit_api_errors.cpp, tests/atomicity/edit_all_or_nothing.cpp
// Contract: never a wrong result; may return empty
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/offset_rings.hpp"
#include "nscad/precision.hpp"
#include "internal/edit_guards.hpp"
#include "internal/edit_internal.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/offset_curve.hpp"
#include "internal/polygon_internal.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/tolerance.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace nscad::kernel {

namespace {

Point2D left_normal(const Point2D& a, const Point2D& b) noexcept {
    const Point2D d = b - a;
    const double len = d.length();
    if (len <= policy::GEOMETRIC_EPS) return {0.0, 0.0};
    return Point2D{-d.y / len, d.x / len};
}


// Open polylines use the same adjacent corner as a closed ring. The corner
// helpers are shared with PolygonOffset.cpp through
// src/internal/polygon_internal.hpp, so the join is the Y8 rule: the
// exact intersection on the concave side, and on the convex side the
// miter while it lies within 4 times |d| or the square cut at that
// distance. A backward edge is dropped and the surviving lines are
// joined again with that same rule. Parallel or anti-parallel survivors
// are not averaged to a midpoint. The finished chain must keep the
// closed ring's clearance from the source open polyline. A miss is a
// failure. The ring's per-vertex cut ranking is not repeated.
constexpr double kOpenMiterLimit = 4.0;

bool open_chain_crosses(const std::vector<Point2D>& pts) noexcept {
    const std::size_t n = pts.size();
    if (n < 4) {
        return false;
    }
    // Open chain: only j == i + 1 is adjacent. The first and last
    // edges do not share a vertex, so that pair stays in the test.
    // pad 0 is enough: segments_cross is a proper open crossing.
    std::vector<detail::SweepSegment> segs = detail::chain_sweep_segments(pts);
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    if (!detail::sweep_overlap_pairs(segs, 0.0, pairs)) {
        return true;
    }
    for (const auto& pair : pairs) {
        const std::size_t i = pair.first;
        const std::size_t j = pair.second;
        if (j == i + 1) {
            continue;
        }
        if (!detail::charge_work()) {
            return true;
        }
        if (internal::segments_cross(pts[i], pts[i + 1], pts[j], pts[j + 1])) {
            return true;
        }
    }
    return false;
}

// Same slack and same segment tests as the closed ring's
// offset_keeps_clearance. The source is an open chain: the last vertex
// is not joined to the first, and neither is the result.
bool open_offset_keeps_clearance(const std::vector<Point2D>& result,
                                 const std::vector<Point2D>& src,
                                 double distance, bool corners_resolved) noexcept {
    // Parallel or anti-parallel survivors with a gap have no Y8 point:
    // not the intersection, not the miter, and not the square cut. The
    // chain is not repaired by averaging those endpoints.
    if (!corners_resolved) {
        return false;
    }
    const double min_abs = std::abs(distance);
    double magnitude = 1.0;
    for (const Point2D& p : result) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    for (const Point2D& p : src) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    const double slack = detail::clearance_slack(magnitude);
    const double need = min_abs - slack;
    if (!(need > 0.0)) {
        return true;
    }
    std::vector<detail::SweepSegment> out_edges = detail::chain_sweep_segments(result);
    std::vector<detail::SweepSegment> src_edges = detail::chain_sweep_segments(src);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_cross_pairs(out_edges, src_edges, need, cand)) {
        return false;
    }
    for (const auto& pair : cand) {
        const Point2D& a = result[pair.first];
        const Point2D& b = result[pair.first + 1];
        const Point2D& c = src[pair.second];
        const Point2D& d = src[pair.second + 1];
        if (internal::segments_cross(a, b, c, d) ||
            Geometry::distance_to_segment(a, c, d) < need ||
            Geometry::distance_to_segment(b, c, d) < need ||
            Geometry::distance_to_segment(c, a, b) < need ||
            Geometry::distance_to_segment(d, a, b) < need) {
            return false;
        }
    }
    return true;
}

struct OpenEdge {
    std::size_t index{0};
    Point2D a{0.0, 0.0};
    Point2D b{0.0, 0.0};
    Point2D sa{0.0, 0.0};
    Point2D sb{0.0, 0.0};
};

// One or two join vertices. split puts `first` on the previous line
// and `second` on the next line.
struct OpenJoin {
    bool split{false};
    // False when the two shifted lines have no Y8 join. The endpoints
    // are kept and the clearance test rejects the chain.
    bool resolved{true};
    Point2D first{0.0, 0.0};
    Point2D second{0.0, 0.0};
};

OpenJoin join_open_corner(const std::vector<Point2D>& pts, const OpenEdge& prev,
                          const OpenEdge& curr, double distance) noexcept {
    OpenJoin join;
    Point2D isect{0.0, 0.0};
    const bool intersected = Geometry::intersect_lines(prev.sa, prev.sb, curr.sa, curr.sb, isect);
    // Parallel or anti-parallel: no intersection, and the square cut's
    // direction is perpendicular to both edges, so it has no hit. The two
    // shifted endpoints are kept. They are not replaced by their midpoint.
    // Endpoints that already meet, on one straight run, are that vertex.
    if (!intersected) {
        const Point2D prev_dir = prev.b - prev.a;
        const Point2D curr_dir = curr.b - curr.a;
        if (prev_dir.dot(curr_dir) > 0.0 && internal::within_geometric_eps(prev.sb, curr.sa)) {
            join.first = prev.sb;
            join.second = prev.sb;
            return join;
        }
        join.split = true;
        join.resolved = false;
        join.first = prev.sb;
        join.second = curr.sa;
        return join;
    }
    const Point2D vertex = pts[prev.index + 1];
    const Point2D next_b = pts[curr.index + 1];
    const bool convex = internal::offset_corner_is_convex_side(prev.a, vertex, next_b,
                                                               distance, distance);
    const double limit_len = kOpenMiterLimit * std::abs(distance);
    const double miter_len = vertex.distance_to(isect);
    const bool over = convex && std::abs(distance) > policy::GEOMETRIC_EPS &&
                      miter_len > limit_len;
    Point2D single = isect;
    if (over) {
        Point2D hit_prev{0.0, 0.0};
        Point2D hit_curr{0.0, 0.0};
        if (internal::miter_cut_hits(vertex, isect, limit_len, prev.sa, prev.sb, curr.sa, curr.sb,
                                     hit_prev, hit_curr)) {
            const bool hits_close = internal::within_geometric_eps(hit_prev, hit_curr);
            const bool near_miter = internal::within_geometric_eps(hit_prev, isect) ||
                                    internal::within_geometric_eps(hit_curr, isect);
            if (hits_close || near_miter) {
                single = isect;
            } else {
                join.split = true;
                join.first = hit_prev;
                join.second = hit_curr;
                return join;
            }
        }
    }
    join.first = single;
    join.second = single;
    return join;
}

// Straight chords. A stored bulge is left unused, as before: the offset
// follows the chord, and the copy carries no bulge. An edge whose offset
// runs backward is dropped and the chain is joined again. A chain that
// still reverses, crosses itself, or fails the source clearance test is
// a failure: the caller sets DegeneratePolyline and writes nothing.
bool build_open_offset(const std::vector<Point2D>& pts, double distance,
                       std::vector<Point2D>& out) {
    std::vector<OpenEdge> edges;
    edges.reserve(pts.size());
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const Point2D nrm = left_normal(pts[i], pts[i + 1]);
        if (nrm.length_sq() <= policy::MIN_LEN_SQ) {
            continue;
        }
        OpenEdge edge;
        edge.index = i;
        edge.a = pts[i];
        edge.b = pts[i + 1];
        edge.sa = pts[i] + nrm * distance;
        edge.sb = pts[i + 1] + nrm * distance;
        edges.push_back(edge);
    }
    for (;;) {
        if (!detail::charge_work()) {
            return false;
        }
        const std::size_t m = edges.size();
        if (m == 0) {
            break;
        }
        out.clear();
        out.push_back(edges.front().sa);
        std::vector<Point2D> seg_start(m, edges.front().sa);
        std::vector<Point2D> seg_end(m);
        bool corners_resolved = true;
        for (std::size_t j = 0; j + 1 < m; ++j) {
            const OpenJoin join = join_open_corner(pts, edges[j], edges[j + 1], distance);
            if (!join.resolved) {
                corners_resolved = false;
            }
            if (join.split) {
                out.push_back(join.first);
                out.push_back(join.second);
                seg_end[j] = join.first;
                seg_start[j + 1] = join.second;
            } else {
                out.push_back(join.first);
                seg_end[j] = join.first;
                seg_start[j + 1] = join.first;
            }
        }
        seg_end.back() = edges.back().sb;
        out.push_back(edges.back().sb);

        bool reversed = false;
        std::size_t worst = 0;
        double worst_dot = 0.0;
        for (std::size_t j = 0; j < m; ++j) {
            const Point2D orig = edges[j].b - edges[j].a;
            const Point2D off = seg_end[j] - seg_start[j];
            const double dot = orig.dot(off);
            if (dot <= 0.0 || detail::is_degenerate_length_sq(off.length_sq())) {
                if (!reversed || dot < worst_dot) {
                    reversed = true;
                    worst = j;
                    worst_dot = dot;
                }
            }
        }
        if (!reversed) {
            return !open_chain_crosses(out) &&
                   open_offset_keeps_clearance(out, pts, distance, corners_resolved);
        }
        edges.erase(edges.begin() + static_cast<std::ptrdiff_t>(worst));
    }
    return false;
}

} // namespace

std::vector<uint64_t> CadDatabase::offset_entity(uint64_t id, double distance) {
    const bool nested = detail::current_budget() != nullptr;
    detail::WorkBudget local;
    detail::BudgetScope budget_scope(nested ? *detail::current_budget() : local);
    if (!std::isfinite(distance)) {
        last_error_ = KernelError::InvalidCoordinates;
        return {};
    }
    const CadEntity* src = get_entity(id);
    if (src == nullptr) {
        last_error_ = KernelError::UnknownEntity;
        return {};
    }
    if (!internal::editable(src->type())) {
        last_error_ = KernelError::InvalidEntityType;
        return {};
    }
    // Check the geometry before any point is read.
    if (const KernelError err = detail::edit_shape_error(*src); err != KernelError::None) {
        last_error_ = err;
        return {};
    }

    // A closed ring can separate into several simple rings. Each one is
    // its own polyline. The source is kept. One undo step covers them all.
    if (src->type() == EntityType::Polyline && src->is_closed() &&
        (src->points().size() >= 3 ||
         (src->points().size() >= 2 && !src->bulges().empty()))) {
        KernelError ring_err = KernelError::None;
        BulgeRing src_ring;
        src_ring.vertices = src->points();
        src_ring.bulges = src->bulges();
        const std::vector<BulgeRing> rings = offset_rings(src_ring, distance, 4.0, &ring_err);
        if (rings.empty()) {
            last_error_ = (ring_err == KernelError::WorkBudgetExceeded)
                              ? KernelError::WorkBudgetExceeded
                              : KernelError::DegeneratePolyline;
            return {};
        }
        std::vector<CadEntity> copies;
        copies.reserve(rings.size());
        for (const BulgeRing& ring : rings) {
            CadEntity piece;
            internal::copy_style(piece, *src);
            piece.become(EntityType::Polyline);
            piece.points() = ring.vertices;
            piece.bulges() = ring.bulges;
            piece.is_closed() = true;
            piece.fields = src->fields;
            if (const KernelError err = check_insert(piece, copies.size()); err != KernelError::None) {
                last_error_ = err;
                return {};
            }
            copies.push_back(std::move(piece));
        }
        TransactionGuard scope(*this);
        std::vector<uint64_t> ids;
        ids.reserve(copies.size());
        bool ok = true;
        for (CadEntity& piece : copies) {
            const uint64_t new_id = add_entity(std::move(piece));
            if (new_id == 0) {
                ok = false;
                break;
            }
            ids.push_back(new_id);
        }
        end_op_scope(scope, ok);
        if (!ok) {
            return {};
        }
        return ids;
    }

    CadEntity copy;
    internal::copy_style(copy, *src);

    if (src->type() == EntityType::Line) {
        const Point2D n = left_normal(src->start_pt(), src->end_pt());
        if (n.length_sq() <= policy::MIN_LEN_SQ) {
            last_error_ = KernelError::DegeneratePolyline;
            return {};
        }
        copy.become(EntityType::Line);
        copy.start_pt() = src->start_pt() + n * distance;
        copy.end_pt() = src->end_pt() + n * distance;
    } else if (src->type() == EntityType::Circle || src->type() == EntityType::Arc) {
        const double radius = src->radius() + distance;
        if (!(radius > 0.0)) {
            last_error_ = KernelError::InvalidRadius;
            return {};
        }
        copy = *src;
        copy.id = 0;
        copy.radius() = radius;
    } else {
        if (src->points().size() < 2) {
            last_error_ = KernelError::DegeneratePolyline;
            return {};
        }
        BulgeRing chain;
        chain.vertices = src->points();
        chain.bulges = src->bulges();
        if (detail::ring_has_arc(chain)) {
            BulgeRing shifted;
            KernelError open_err = KernelError::None;
            if (!detail::offset_open_curve(chain, distance, shifted, open_err)) {
                last_error_ = (open_err == KernelError::WorkBudgetExceeded ||
                               detail::budget_exceeded())
                                  ? KernelError::WorkBudgetExceeded
                                  : KernelError::DegeneratePolyline;
                return {};
            }
            copy.become(EntityType::Polyline);
            copy.is_closed() = false;
            copy.points() = std::move(shifted.vertices);
            copy.bulges() = std::move(shifted.bulges);
        } else {
            std::vector<Point2D> shifted;
            if (!build_open_offset(src->points(), distance, shifted)) {
                last_error_ = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                        : KernelError::DegeneratePolyline;
                return {};
            }
            copy.become(EntityType::Polyline);
            copy.is_closed() = false;
            copy.points() = std::move(shifted);
        }
    }

    // Line and polyline offsets start blank, so the source records
    // are copied here. Circle and arc already copied the whole entity.
    if (src->type() == EntityType::Line || src->type() == EntityType::Polyline) {
        copy.fields = src->fields;
    }

    // Check the whole insert (shape, layer, entity limit) before
    // the transaction opens.
    if (const KernelError err = check_insert(copy); err != KernelError::None) {
        last_error_ = err;
        return {};
    }
    TransactionGuard scope(*this);
    const uint64_t new_id = add_entity(std::move(copy));
    end_op_scope(scope, new_id != 0);
    if (new_id == 0) {
        return {};
    }
    return {new_id};
}


} // namespace nscad::kernel
