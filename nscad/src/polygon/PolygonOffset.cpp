// PolygonOffset.cpp - Single-ring Polygon2D uniform and per-edge mitered offset.
//
// Public entry points:
//   offset        - uniform inset/outset with miter limit
//   offset_edges  - per-edge offset with miter/bevel joins and clearance gate
//
// offset_edges steps (call order):
//   prepare_shifted_lines  - build shifted lines, has_line, prev_lined, lined_count, and chord chain
//   try_candidates         - run the 4 candidate passes with clearance test and return first passing ring
//   build_ring             - build one candidate ring via iterative collapse and pocket closure
//   compute_corners        - compute corner, miter, and bevel cut points for active edges
//   check_collapse         - detect collapsed or flipped edges and return the worst index
//   close_pocket           - close notch mouths (full or partial) along antiparallel edge pairs
//   remove_worst_edge      - drop the worst collapsed edge from active or report finished
//
// Internal steps / helpers (in file order):
//   edges_parallel                           - true when unit edge directions are parallel (same or opposite)
//   notch_snap                               - minimum step below which a notch edge collapses
//   internal::offset_corner_is_convex_side   - true when corner offset stays on the convex side
//   internal::within_geometric_eps           - true when two points are within GEOMETRIC_EPS
//   internal::segments_cross                 - true on proper open-segment crossing
//   offset_keeps_clearance                   - verifies offset ring clearance and non-self-intersection
//   internal::miter_cut_hits                 - intersects miter corner ray with bevel limit line
//   chord                                    - source vector between two vertices from prefix chain
//   shifted_sep                              - signed separation of two shifted lines along -normal_a
//   line_gap                                 - perpendicular gap between two shifted lines
//   prepare_shifted_lines                    - build shifted lines, has_line, prev_lined, lined_count, and chord chain
//   compute_corners                          - compute corner, miter, and bevel cut points for active edges
//   check_collapse                           - detect collapsed or flipped edges and return the worst index
//   close_pocket                             - close notch mouths (full or partial) along antiparallel edge pairs
//   remove_worst_edge                        - drop the worst collapsed edge from active or report finished
//   build_ring                               - build one candidate ring via iterative collapse and pocket closure
//   try_candidates                           - run the 4 candidate passes with clearance test and return first passing ring
//
// Shared with: OffsetRings.cpp, EditOffset.cpp via src/internal/polygon_internal.hpp
// Tests: tests/geometry/polygon_offset.cpp, tests/geometry/concave_ortho_offset.cpp
// Contract: never a wrong result; may return empty
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/precision.hpp"
#include "internal/loop_width.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/polygon_internal.hpp"
#include "internal/tolerance.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

namespace nscad::kernel {

namespace {

bool edges_parallel(const Point2D& a, const Point2D& b, bool opposite) noexcept {
    const double scale = a.length() * b.length();
    if (!(scale > 0.0)) {
        return false;
    }
    const double dot = a.dot(b);
    if (opposite ? !(dot < 0.0) : !(dot > 0.0)) {
        return false;
    }
    return std::abs(a.cross(b)) <= policy::PARALLEL_REL_TOL * scale;
}

// GEOMETRIC_EPS widened by REL_TOL. The tie rounds an ulp over
// GEOMETRIC_EPS; a gap of 2*GEOMETRIC_EPS stays above this band.
double notch_snap() noexcept {
    return policy::GEOMETRIC_EPS * (1.0 + policy::REL_TOL);
}

// Convex side of the offset at `vertex`: the intersection lies past the
// end of the previous edge. s = (d_prev*cos - d_curr) / sin, so s and sin
// share a sign. The product stays positive for a turn of a few ulps,
// where the along-edge parameter does not.
} // namespace

namespace internal {

bool offset_corner_is_convex_side(const Point2D& prev_a, const Point2D& vertex,
                                  const Point2D& next_b, double d_prev,
                                  double d_curr) noexcept {
    const Point2D incoming = vertex - prev_a;
    const Point2D outgoing = next_b - vertex;
    const double incoming_len = incoming.length();
    const double outgoing_len = outgoing.length();
    if (!(incoming_len > policy::GEOMETRIC_EPS) || !(outgoing_len > policy::GEOMETRIC_EPS)) {
        return false;
    }
    const Point2D u = incoming / incoming_len;
    const Point2D w = outgoing / outgoing_len;
    const double along = d_prev * u.dot(w) - d_curr;
    return along * u.cross(w) > 0.0;
}

bool within_geometric_eps(const Point2D& a, const Point2D& b) noexcept {
    return a.distance_to_sq(b) <= policy::MIN_LEN_SQ;
}

// Proper crossing of the open segments. A shared endpoint is not a crossing.
bool segments_cross(const Point2D& a, const Point2D& b,
                    const Point2D& c, const Point2D& d) noexcept {
    const double o1 = (b - a).cross(c - a);
    const double o2 = (b - a).cross(d - a);
    const double o3 = (d - c).cross(a - c);
    const double o4 = (d - c).cross(b - c);
    const bool ab_splits = (o1 > 0.0 && o2 < 0.0) || (o1 < 0.0 && o2 > 0.0);
    const bool cd_splits = (o3 > 0.0 && o4 < 0.0) || (o3 < 0.0 && o4 > 0.0);
    return ab_splits && cd_splits;
}

} // namespace internal

namespace {

// Uniform-sign offsets stay at least min_abs from the source. A ring that
// crosses the source or comes closer is not a parallel curve.
bool offset_keeps_clearance(const Polygon2D& result, const Polygon2D& src,
                            double min_abs) noexcept {
    double magnitude = 1.0;
    for (const Point2D& p : result.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    for (const Point2D& p : src.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    const double slack = detail::clearance_slack(magnitude);
    const double need = min_abs - slack;
    if (!(need > 0.0)) {
        return true;
    }
    std::vector<detail::SweepSegment> out_edges = detail::ring_sweep_segments(result.vertices);
    std::vector<detail::SweepSegment> src_edges = detail::ring_sweep_segments(src.vertices);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_cross_pairs(out_edges, src_edges, need, cand)) {
        return false;
    }
    for (const auto& pair : cand) {
        const Point2D& a = result[pair.first];
        const Point2D& b = result[(pair.first + 1) % result.size()];
        const Point2D& c = src[pair.second];
        const Point2D& d = src[(pair.second + 1) % src.size()];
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

} // namespace

namespace internal {

// Hits of the two shifted lines with the line perpendicular to
// (toward - vertex) at distance `lim` from `vertex`.
bool miter_cut_hits(const Point2D& vertex, const Point2D& toward, double lim,
                    const Point2D& prev_a, const Point2D& prev_b,
                    const Point2D& curr_a, const Point2D& curr_b,
                    Point2D& hit_prev, Point2D& hit_curr) noexcept {
    const Point2D delta = toward - vertex;
    const double len = delta.length();
    if (!(len > 0.0) || !std::isfinite(len)) {
        return false;
    }
    const Point2D u = delta / len;
    const Point2D prev_dir = prev_b - prev_a;
    const Point2D curr_dir = curr_b - curr_a;
    const double den_prev = prev_dir.dot(u);
    const double den_curr = curr_dir.dot(u);
    if (!(std::abs(den_prev) > 0.0) || !(std::abs(den_curr) > 0.0)) {
        return false;
    }
    const double s_prev = (lim - (prev_a - vertex).dot(u)) / den_prev;
    const double s_curr = (lim - (curr_a - vertex).dot(u)) / den_curr;
    const Point2D a = prev_a + prev_dir * s_prev;
    const Point2D b = curr_a + curr_dir * s_curr;
    if (!std::isfinite(a.x) || !std::isfinite(a.y) ||
        !std::isfinite(b.x) || !std::isfinite(b.y)) {
        return false;
    }
    hit_prev = a;
    hit_curr = b;
    return true;
}

} // namespace internal

namespace {

struct ShiftedLine {
    Point2D p1, p2, normal;
};

struct OffsetInput {
    Polygon2D working;
    std::vector<double> working_dists;
    double miter_limit{4.0};
    size_t n{0};
    std::vector<ShiftedLine> lines;
    std::vector<char> has_line;
    std::vector<size_t> prev_lined;
    size_t lined_count{0};
    std::vector<Point2D> chain;
    std::vector<double> edge_ang;
    std::vector<std::size_t> dir_order;
};

struct RingState {
    std::vector<size_t> active;
    std::vector<char> pocket_edge;
    Polygon2D result;
    std::vector<Point2D> seg_start;
    std::vector<Point2D> seg_end;
};

Point2D chord(const OffsetInput& in, size_t from, size_t to) noexcept {
    return in.chain[to] - in.chain[from];
}

// Signed separation of shifted line b from shifted line a, along -normal_a.
// across is the source chord; the distances enter as scalars.
double shifted_sep(const OffsetInput& in, size_t a, size_t b) noexcept {
    const Point2D& na = in.lines[a].normal;
    const Point2D& nb = in.lines[b].normal;
    const double across = chord(in, a, b).dot(Point2D{-na.x, -na.y});
    return across + in.working_dists[a] - in.working_dists[b] * nb.dot(na);
}

// Perpendicular gap of two shifted lines that ought to be one line.
double line_gap(const OffsetInput& in, size_t a, size_t b) noexcept {
    const Point2D& na = in.lines[a].normal;
    const Point2D& nb = in.lines[b].normal;
    return std::abs(chord(in, a, b).dot(na) + in.working_dists[b] * nb.dot(na) -
                    in.working_dists[a]);
}

// Returns true when at least 3 edges have valid shifted lines.
bool prepare_shifted_lines(OffsetInput& in) {
    in.lines.resize(in.n);
    in.has_line.assign(in.n, 0);

    for (size_t i = 0; i < in.n; ++i) {
        const size_t next = (i + 1) % in.n;
        const Point2D v1 = in.working[i];
        const Point2D v2 = in.working[next];
        const Point2D edge = v2 - v1;
        const double len = edge.length();

        if (len > policy::GEOMETRIC_EPS) {
            const Point2D tangent = edge / len;
            const Point2D normal{-tangent.y, tangent.x}; // Inward normal for CCW
            const Point2D shift = normal * in.working_dists[i];
            in.lines[i] = {v1 + shift, v2 + shift, normal};
            in.has_line[i] = 1;
        }
    }

    // Nearest preceding edge that has a valid shifted line, so a dropped
    // short edge (len <= GEOMETRIC_EPS) never supplies a placeholder normal.
    in.prev_lined.assign(in.n, in.n);
    in.lined_count = 0;
    for (size_t i = 0; i < in.n; ++i) {
        if (in.has_line[i] != 0) {
            ++in.lined_count;
            size_t p = (i + in.n - 1) % in.n;
            while (in.has_line[p] == 0) {
                p = (p + in.n - 1) % in.n;
            }
            in.prev_lined[i] = p;
        }
    }
    if (in.lined_count < 3) {
        return false;
    }

    // Prefix of source edge vectors. chain[i] is vertex i minus vertex 0,
    // so a chord is a difference of two shape-scale sums. A shifted
    // endpoint (vertex + normal*distance) is a placed coordinate; subtracting
    // two of those moves the notch tie across the snap as the ring is
    // translated. The closure below never reads lines[].p1.
    in.chain.assign(in.n + 1, Point2D{0.0, 0.0});
    for (size_t i = 0; i < in.n; ++i) {
        in.chain[i + 1] = in.chain[i] + (in.working[(i + 1) % in.n] - in.working[i]);
    }
    in.edge_ang.assign(in.n, 0.0);
    in.dir_order.resize(in.n);
    for (size_t i = 0; i < in.n; ++i) {
        const Point2D edge = in.working[(i + 1) % in.n] - in.working[i];
        in.edge_ang[i] = math::atan2(edge.y, edge.x);
        in.dir_order[i] = i;
    }
    std::sort(in.dir_order.begin(), in.dir_order.end(), [&](std::size_t a, std::size_t b) {
        if (in.edge_ang[a] < in.edge_ang[b]) {
            return true;
        }
        if (in.edge_ang[b] < in.edge_ang[a]) {
            return false;
        }
        return a < b;
    });
    return true;
}

// Computes corner, miter, and bevel cut vertices and segment bounds for active edges.
void compute_corners(const OffsetInput& in, bool inherit, RingState& state) {
    const size_t m = state.active.size();
    for (size_t j = 0; j < m; ++j) {
        const size_t prev_edge_idx = state.active[(j + m - 1) % m];
        const size_t curr_edge_idx = state.active[j];
        const size_t pj = (j + m - 1) % m;

        Point2D isect{0.0, 0.0};
        const bool intersected = Geometry::intersect_lines(
            in.lines[prev_edge_idx].p1, in.lines[prev_edge_idx].p2,
            in.lines[curr_edge_idx].p1, in.lines[curr_edge_idx].p2,
            isect);
        // Still neighbours in the ring. After a collapse the join is
        // the same corner rule, clipped to the two lines that remain.
        const bool adjacent = in.prev_lined[curr_edge_idx] == prev_edge_idx;
        const Point2D parallel_mid =
            (in.lines[prev_edge_idx].p2 + in.lines[curr_edge_idx].p1) * 0.5;
        const Point2D ref = intersected ? isect : parallel_mid;

        // tier 2: the raw join is inside the offset distance.
        // tier 1: the vertex's own miter exceeds the limit.
        // tier 0: parallel survivors, cut at the offset distance.
        struct ChosenCut {
            bool chosen = false;
            int tier = -1;
            double rank = 0.0;
            double cut_dist = 0.0;
            Point2D vertex{};
            Point2D target{};
        } chosen;
        // A non-adjacent cut is the second candidate. The first pass
        // tries it; the plain pass keeps the intersection or midpoint.
        if (inherit || adjacent) {
        for (size_t v = (prev_edge_idx + 1) % in.n; ; v = (v + 1) % in.n) {
            if (in.has_line[v] == 0) {
                if (v == curr_edge_idx) {
                    break;
                }
                continue;
            }
            const size_t pred = in.prev_lined[v];
            if (state.pocket_edge[pred] != 0 || state.pocket_edge[v] != 0) {
                if (v == curr_edge_idx) {
                    break;
                }
                continue;
            }
            const Point2D pred_a = pred == (v + in.n - 1) % in.n
                ? in.working[pred]
                : in.working[v] - (in.working[(pred + 1) % in.n] - in.working[pred]);
            const bool on_outer = internal::offset_corner_is_convex_side(
                pred_a, in.working[v], in.working[(v + 1) % in.n],
                in.working_dists[pred], in.working_dists[v]);
            if (on_outer) {
                Point2D own{0.0, 0.0};
                const bool own_ok = Geometry::intersect_lines(
                    in.lines[pred].p1, in.lines[pred].p2, in.lines[v].p1, in.lines[v].p2, own);
                const double max_d = std::max(std::abs(in.working_dists[pred]),
                                              std::abs(in.working_dists[v]));
                const double min_d = std::min(std::abs(in.working_dists[pred]),
                                              std::abs(in.working_dists[v]));
                const double miter_len = own_ok ? in.working[v].distance_to(own) : 0.0;
                const bool over = own_ok && max_d > policy::GEOMETRIC_EPS &&
                                  miter_len > in.miter_limit * max_d;
                const double gap = in.working[v].distance_to(ref);
                int tier = -1;
                double cut_dist = 0.0;
                Point2D target{0.0, 0.0};
                if (adjacent) {
                    if (over && intersected) {
                        tier = 1;
                        cut_dist = in.miter_limit * max_d;
                        target = isect;
                    }
                } else if (intersected && own_ok && min_d > policy::GEOMETRIC_EPS &&
                           gap < min_d - detail::clearance_slack(std::max(
                                     1.0, std::max(
                                              std::max(std::abs(in.working[v].x),
                                                       std::abs(in.working[v].y)),
                                              std::max(std::abs(ref.x), std::abs(ref.y)))))) {
                    tier = 2;
                    cut_dist = over ? in.miter_limit * max_d : min_d;
                    target = own;
                } else if (over) {
                    tier = 1;
                    cut_dist = in.miter_limit * max_d;
                    target = own;
                } else if (!intersected && own_ok && min_d > policy::GEOMETRIC_EPS) {
                    tier = 0;
                    cut_dist = min_d;
                    target = own;
                }
                if (tier >= 0 && (!chosen.chosen || tier > chosen.tier ||
                                  (tier == chosen.tier && gap < chosen.rank))) {
                    chosen.chosen = true;
                    chosen.tier = tier;
                    chosen.rank = gap;
                    chosen.cut_dist = cut_dist;
                    chosen.vertex = in.working[v];
                    chosen.target = target;
                }
            }
            if (v == curr_edge_idx) {
                break;
            }
        }
        }

        if (chosen.chosen) {
            const Point2D cdir = chosen.target - chosen.vertex;
            const double clen = cdir.length();
            if (clen > 0.0) {
                const Point2D udir = cdir / clen;
                double extra = 0.0;
                for (size_t k = (prev_edge_idx + 1) % in.n; k != curr_edge_idx; k = (k + 1) % in.n) {
                    if (in.has_line[k] == 0) {
                        extra = std::max(extra, (in.working[k] - chosen.vertex).dot(udir));
                        extra = std::max(extra, (in.working[(k + 1) % in.n] - chosen.vertex).dot(udir));
                    }
                }
                chosen.cut_dist += extra;
            }
        } else if (!intersected && (prev_edge_idx + 1) % in.n != curr_edge_idx &&
                   (edges_parallel(in.lines[prev_edge_idx].normal,
                                   in.lines[curr_edge_idx].normal, true) ||
                    (!adjacent &&
                     edges_parallel(in.lines[prev_edge_idx].normal,
                                    in.lines[curr_edge_idx].normal, false)))) {
            // Dropped short-edge chain between antiparallel (or parallel
            // after a neighbour collapsed) lined edges: cap on the convex
            // side at the offset distance.
            const double d_avg =
                0.5 * (in.working_dists[prev_edge_idx] + in.working_dists[curr_edge_idx]);
            size_t k = (prev_edge_idx + 1) % in.n;
            while (k != curr_edge_idx) {
                if (in.has_line[k] != 0) {
                    k = (k + 1) % in.n;
                    continue;
                }
                const size_t k_start = k;
                const size_t prev_s = (k_start + in.n - 1) % in.n;
                while (k != curr_edge_idx && in.has_line[k] == 0) {
                    k = (k + 1) % in.n;
                }
                const size_t next_e = k;
                const Point2D run_chord = in.working[next_e] - in.working[k_start];
                const double run_len = run_chord.length();
                if (run_len > 0.0) {
                    const Point2D u_s =
                        (in.working[k_start] - in.working[prev_s]).normalized();
                    if (d_avg * u_s.cross(run_chord) < 0.0) {
                        const Point2D run_n{-run_chord.y / run_len,
                                            run_chord.x / run_len};
                        const Point2D bdir =
                            (d_avg < 0.0) ? Point2D{-run_n.x, -run_n.y} : run_n;
                        double extra = 0.0;
                        for (size_t v_idx = k_start;; v_idx = (v_idx + 1) % in.n) {
                            extra = std::max(
                                extra, (in.working[v_idx] - in.working[next_e]).dot(bdir));
                            if (v_idx == next_e) {
                                break;
                            }
                        }
                        chosen.chosen = true;
                        chosen.tier = 0;
                        chosen.vertex = in.working[next_e];
                        chosen.target = chosen.vertex + bdir;
                        chosen.cut_dist =
                            std::min(std::abs(in.working_dists[prev_edge_idx]),
                                     std::abs(in.working_dists[curr_edge_idx])) +
                            extra;
                        break;
                    }
                }
            }
        }

        bool split = false;
        Point2D cut_a{0.0, 0.0};
        Point2D cut_b{0.0, 0.0};
        Point2D single = ref;
        if (chosen.chosen) {
            Point2D hit_prev{0.0, 0.0};
            Point2D hit_curr{0.0, 0.0};
            if (internal::miter_cut_hits(chosen.vertex, chosen.target, chosen.cut_dist,
                                         in.lines[prev_edge_idx].p1, in.lines[prev_edge_idx].p2,
                                         in.lines[curr_edge_idx].p1, in.lines[curr_edge_idx].p2,
                                         hit_prev, hit_curr)) {
                // A nearly straight cut lands its two hits, and each
                // hit and the miter point, inside GEOMETRIC_EPS. One
                // point keeps the ring simple.
                const bool hits_close = internal::within_geometric_eps(hit_prev, hit_curr);
                const bool near_miter = adjacent && intersected &&
                    (internal::within_geometric_eps(hit_prev, isect) ||
                     internal::within_geometric_eps(hit_curr, isect));
                if (adjacent && intersected && (hits_close || near_miter)) {
                    single = isect;
                } else if (hits_close) {
                    single = (hit_prev + hit_curr) * 0.5;
                } else {
                    split = true;
                    cut_a = hit_prev;
                    cut_b = hit_curr;
                }
            }
        }
        if (split) {
            state.result.add_vertex(cut_a);
            state.result.add_vertex(cut_b);
            state.seg_end[pj] = cut_a;
            state.seg_start[j] = cut_b;
        } else {
            state.result.add_vertex(single);
            state.seg_end[pj] = single;
            state.seg_start[j] = single;
        }
    }

}

// Returns index in state.active of the worst collapsed or flipped edge, or -1 if none.
int check_collapse(const OffsetInput& in, const RingState& state) {
    const size_t m = state.active.size();
    // Check for collapsed or flipped edges
    int worst_collapse_idx = -1;
    double min_dot = 0.0;

    for (size_t j = 0; j < m; ++j) {
        const size_t curr_edge_idx = state.active[j];
        const Point2D orig_edge = in.working[(curr_edge_idx + 1) % in.n] - in.working[curr_edge_idx];
        const Point2D off_edge = state.seg_end[j] - state.seg_start[j];
        const double dot = orig_edge.dot(off_edge);
        const double len_sq = off_edge.length_sq();

        if (dot <= 0.0 || detail::is_degenerate_length_sq(len_sq)) {
            if (worst_collapse_idx == -1 || dot < min_dot) {
                min_dot = dot;
                worst_collapse_idx = static_cast<int>(j);
            }
        }
    }

    return worst_collapse_idx;
}

// Returns true if one or more notch mouths or a partial pocket were closed (restart loop).
bool close_pocket(const OffsetInput& in, double sep_limit, bool aggressive,
                  int worst_collapse_idx, RingState& state) {
    const size_t m = state.active.size();
    // build_ring calls this only with m >= 3. The check keeps that
    // precondition visible here, so no index below is taken modulo 0.
    if (m < 3) {
        return false;
    }
    // A notch whose edges have met. The mouth is an antiparallel pair
    // with the gap outside the material and the shifted separation,
    // from the source chord and the two distances, within sep_limit
    // (a crossed mouth is negative and still within it). The chord is
    // a sum of edge vectors. At a large placement those vectors lose
    // an ulp, so a gap of about 1e-6 can fall on either side of the
    // snap. The caller tries the snap first and, if that ring is not
    // valid, the other side of the tie.
    // Full close: the two neighbours already lie on one shifted line
    // and every vertex of the chain between them is on that line's
    // material side. The whole chain drops. A second mouth that does
    // not share those edges drops in the same pass. Merging the caps
    // first would delete the other mouth's edge (the slot and the
    // step). Largest span, then lowest index, skipping a span that
    // overlaps one already chosen.
    // Partial close, only when nothing has flipped: one edge's
    // projection covers the other, and the chain between them stays
    // in the strip. The covered edge drops and the longer edge stays,
    // so a corner bite becomes the plain outer corner.
    const double snap = notch_snap();
    struct Pocket {
        bool found = false;
        bool partial = false;
        bool keep_first = false;
        size_t begin = 0;
        size_t span = 0;
        size_t id_before = 0;
        size_t id_after = 0;
    };
    std::vector<Pocket> fulls;
    Pocket part;
    const auto on_segment = [&](size_t edge, size_t vertex) noexcept -> bool {
        const Point2D dir = in.working[(edge + 1) % in.n] - in.working[edge];
        const double elen = dir.length();
        if (!(elen > policy::GEOMETRIC_EPS)) {
            return false;
        }
        const double t = chord(in, edge, vertex).dot(dir) / elen;
        return t >= -snap && t <= elen + snap;
    };
    const auto covers = [&](size_t cover, size_t inner) noexcept -> bool {
        return on_segment(cover, inner) && on_segment(cover, (inner + 1) % in.n);
    };
    std::vector<std::vector<size_t>> anti_span(m);
    {
        std::vector<size_t> active_of(in.n, m);
        for (size_t j = 0; j < m; ++j) {
            active_of[state.active[j]] = j;
        }
        const double window = 2.0 * policy::PARALLEL_REL_TOL;
        const auto wrap = [](double ang) noexcept {
            while (ang > PI) {
                ang -= 2.0 * PI;
            }
            while (ang < -PI) {
                ang += 2.0 * PI;
            }
            return ang;
        };
        for (size_t j = 0; j < m; ++j) {
            const size_t a0 = state.active[j];
            const double target = wrap(in.edge_ang[a0] + PI);
            const auto consider = [&](double lo, double hi) {
                auto it = std::lower_bound(
                    in.dir_order.begin(), in.dir_order.end(), lo, [&](std::size_t edge, double v) {
                        return in.edge_ang[edge] < v;
                    });
                for (; it != in.dir_order.end() && !(in.edge_ang[*it] > hi); ++it) {
                    if (active_of[*it] >= m || active_of[*it] == j) {
                        continue;
                    }
                    const size_t span = (active_of[*it] + m - j) % m + 1;
                    if (span >= 2 && span + 2 <= m) {
                        anti_span[j].push_back(span);
                    }
                }
            };
            consider(target - window, target + window);
            if (target - window < -PI) {
                consider(target - window + 2.0 * PI, PI);
            }
            if (target + window > PI) {
                consider(-PI, target + window - 2.0 * PI);
            }
            std::sort(anti_span[j].begin(), anti_span[j].end());
            anti_span[j].erase(std::unique(anti_span[j].begin(), anti_span[j].end()),
                               anti_span[j].end());
        }
    }
    for (size_t j = 0; j < m; ++j) {
        const size_t a0 = state.active[j];
        const size_t cap = state.active[(j + m - 1) % m];
        const Point2D& cap_n = in.lines[cap].normal;
        // worst covers every vertex from a0 through the current span.
        // anti_span is sorted, so the walk continues from the previous
        // candidate instead of restarting at a0.
        double worst = chord(in, cap, a0).dot(cap_n);
        size_t walked = a0;
        for (const size_t span : anti_span[j]) {
            const size_t b = state.active[(j + span - 1) % m];
            const Point2D ea = in.working[(a0 + 1) % in.n] - in.working[a0];
            const Point2D eb = in.working[(b + 1) % in.n] - in.working[b];
            if (!edges_parallel(ea, eb, true)) {
                continue;
            }
            const Point2D disp_early = chord(in, a0, b);
            const bool outside_early =
                disp_early.dot(in.lines[a0].normal) < -policy::GEOMETRIC_EPS &&
                disp_early.dot(in.lines[b].normal) > policy::GEOMETRIC_EPS;
            const bool short_early = span == 2 && in.prev_lined[b] == a0 && (a0 + 1) % in.n != b;
            if (!outside_early && !short_early) {
                continue;
            }
            const size_t end_v = (b + 1) % in.n;
            size_t v = walked;
            bool stuck = false;
            for (size_t guard = 0; guard <= in.n; ++guard) {
                if (v == end_v) {
                    break;
                }
                v = (v + 1) % in.n;
                const double side = chord(in, cap, v).dot(cap_n);
                if (side < worst) {
                    worst = side;
                }
                if (guard == in.n) {
                    stuck = true;
                }
            }
            walked = end_v;
            if (stuck) {
                break;
            }
            const Point2D disp = chord(in, a0, b);
            bool outside =
                disp.dot(in.lines[a0].normal) < -policy::GEOMETRIC_EPS &&
                disp.dot(in.lines[b].normal) > policy::GEOMETRIC_EPS;
            bool short_pinch = false;
            double pinch_sep = 0.0;
            if (!outside && span == 2 && in.prev_lined[b] == a0 && (a0 + 1) % in.n != b) {
                const double d_avg =
                    0.5 * (in.working_dists[a0] + in.working_dists[b]);
                const double cross = ea.cross(disp);
                if (d_avg * cross > 0.0) {
                    short_pinch = true;
                    pinch_sep = (cross > 0.0) ? -shifted_sep(in, a0, b) : shifted_sep(in, a0, b);
                }
            }
            const bool sep_ok = short_pinch ? (pinch_sep <= sep_limit)
                                            : (shifted_sep(in, a0, b) <= sep_limit);
            if ((!outside && !short_pinch) || !sep_ok) {
                continue;
            }
            const size_t after = state.active[(j + span) % m];
            const Point2D e_before = in.working[(cap + 1) % in.n] - in.working[cap];
            const Point2D e_after = in.working[(after + 1) % in.n] - in.working[after];
            const bool one_line = edges_parallel(e_before, e_after, false) &&
                                  line_gap(in, cap, after) <= snap;
            if (one_line && (worst >= -snap || short_pinch)) {
                // Span 2 or 3, and only while no edge has flipped: the
                // mouth the collapse pass closes. The bridge length is
                // a placed measurement, so it is not part of the
                // decision; at 1e6 it moves the tie off the snap. A
                // longer chain, or a mouth found after a flip, is the
                // aggressive pass.
                const bool head_ok = worst_collapse_idx < 0 && span <= 3;
                if (aggressive || head_ok) {
                    if (aggressive || fulls.empty()) {
                        Pocket mouth;
                        mouth.found = true;
                        mouth.begin = j;
                        mouth.span = span;
                        mouth.id_before = cap;
                        mouth.id_after = after;
                        fulls.push_back(mouth);
                    }
                }
                continue;
            }
            // Partial close is the corner bite the span rule cannot see.
            // It runs only on the aggressive pass, after the collapse
            // pass has already kept a valid ring.
            if (worst_collapse_idx >= 0 || !aggressive) {
                continue;
            }
            const bool b_covers = covers(b, a0);
            const bool a_covers = covers(a0, b);
            if (b_covers == a_covers) {
                continue;
            }
            const size_t keeper = b_covers ? b : a0;
            bool in_pocket = true;
            size_t u = (a0 + 1) % in.n;
            for (size_t guard = 0; guard <= in.n; ++guard) {
                const double side_b = chord(in, a0, b).dot(in.lines[a0].normal);
                const double dv = chord(in, a0, u).dot(in.lines[a0].normal);
                const double lo = std::min(0.0, side_b) - snap;
                const double hi = std::max(0.0, side_b) + snap;
                if (dv < lo || dv > hi || !on_segment(keeper, u)) {
                    in_pocket = false;
                    break;
                }
                if (u == b) {
                    break;
                }
                u = (u + 1) % in.n;
                if (guard == in.n) {
                    in_pocket = false;
                }
            }
            if (!in_pocket) {
                continue;
            }
            if (!part.found || span < part.span ||
                (span == part.span && j < part.begin)) {
                part.found = true;
                part.partial = true;
                part.keep_first = a_covers;
                part.begin = j;
                part.span = span;
            }
        }
    }
    std::vector<Pocket> mouths;
    if (!fulls.empty()) {
        std::vector<char> taken(m, 0);
        while (mouths.size() < fulls.size()) {
            bool have = false;
            Pocket best;
            for (const Pocket& cand : fulls) {
                bool hit = false;
                for (size_t k = 0; k < cand.span; ++k) {
                    if (taken[(cand.begin + k) % m] != 0) {
                        hit = true;
                    }
                }
                if (hit) {
                    continue;
                }
                if (!have || cand.span > best.span ||
                    (cand.span == best.span && cand.begin < best.begin)) {
                    have = true;
                    best = cand;
                }
            }
            if (!have) {
                break;
            }
            for (size_t k = 0; k < best.span; ++k) {
                taken[(best.begin + k) % m] = 1;
            }
            mouths.push_back(best);
        }
    }
    if (!mouths.empty() || part.found) {
        const bool partial = mouths.empty();
        std::vector<char> drop(m, 0);
        if (partial) {
            for (size_t k = 0; k < part.span; ++k) {
                const bool keeper =
                    (part.keep_first && k == 0) ||
                    (!part.keep_first && k + 1 == part.span);
                if (!keeper) {
                    drop[(part.begin + k) % m] = 1;
                    // The aggressive pass owns the bite. Marking the
                    // same edges on the collapse pass stops the next
                    // flipped edge from being cut and removed.
                    if (aggressive) {
                        state.pocket_edge[state.active[(part.begin + k) % m]] = 1;
                    }
                }
            }
        } else {
            for (const Pocket& mouth : mouths) {
                for (size_t k = 0; k < mouth.span; ++k) {
                    drop[(mouth.begin + k) % m] = 1;
                    if (aggressive) {
                        state.pocket_edge[state.active[(mouth.begin + k) % m]] = 1;
                    }
                }
            }
        }
        std::vector<size_t> kept;
        kept.reserve(m);
        for (size_t i = 0; i < m; ++i) {
            if (drop[i] == 0) {
                kept.push_back(state.active[i]);
            }
        }
        state.active.swap(kept);
        if (!partial) {
            for (const Pocket& mouth : mouths) {
                const bool before_live =
                    std::find(state.active.begin(), state.active.end(), mouth.id_before) != state.active.end();
                const bool after_live =
                    std::find(state.active.begin(), state.active.end(), mouth.id_after) != state.active.end();
                if (!before_live || !after_live) {
                    continue;
                }
                const Point2D before_e =
                    in.working[(mouth.id_before + 1) % in.n] - in.working[mouth.id_before];
                const Point2D after_e =
                    in.working[(mouth.id_after + 1) % in.n] - in.working[mouth.id_after];
                if (edges_parallel(before_e, after_e, false) &&
                    line_gap(in, mouth.id_before, mouth.id_after) <= snap) {
                    const auto it = std::find(state.active.begin(), state.active.end(), mouth.id_after);
                    if (it != state.active.end()) {
                        state.active.erase(it);
                    }
                }
            }
        }
        return true;
    }
    return false;
}

// Returns true if the worst collapsed edge was removed; false when finished.
bool remove_worst_edge(int worst_collapse_idx, RingState& state) {
    if (worst_collapse_idx == -1) {
        return false;
    }

    // Edge collapsed: remove it from active loop and re-solve
    // adjacent edges
    state.active.erase(state.active.begin() + worst_collapse_idx);
    return true;
}

// Active edges set for iterative in-house edge collapse.
// inherit keeps a cut on a dropped vertex. The plain pass does not.
// sep_limit is the chord separation that still counts as closed.
// aggressive closes a mouth even after an edge has flipped, and it
// closes every non-overlapping mouth in one pass. The plain pass
// closes only a span of 2 or 3, and only when nothing has flipped,
// which is the ring a collapse already knows how to finish.
// Returns a valid simple candidate ring, or empty on failure.
Polygon2D build_ring(const OffsetInput& in, bool inherit, double sep_limit, bool aggressive) {
    if (in.n < 3) {
        return Polygon2D{};
    }
    RingState state;
    state.active.reserve(in.lined_count);
    for (size_t i = 0; i < in.n; ++i) {
        if (in.has_line[i] != 0) {
            state.active.push_back(i);
        }
    }
    // Edges removed by an aggressive pocket close. A closed mouth,
    // including one whose floor has flipped, is filled by the straight
    // shifted cap. Limit 1 does not cut a chamfer dip into that cap:
    // the edge tops belong to the dropped edges, so they are not cut
    // targets. The collapse pass does not mark them, because that cut
    // is what removes the next flipped edge. Outer corners of the edges
    // that remain still chamfer.
    state.pocket_edge.assign(in.n, 0);

    for (;;) {
        if (!detail::charge_work()) {
            return Polygon2D{};
        }
        const size_t m = state.active.size();
        if (m < 3) {
            break;
        }
        state.result.vertices.clear();
        state.result.vertices.reserve(m + m);

        // seg_start[j] / seg_end[j] bound shifted edge j. A square cut is
        // a new edge between them and must not be measured as edge j.
        state.seg_start.assign(m, Point2D{});
        state.seg_end.assign(m, Point2D{});

        compute_corners(in, inherit, state);
        const int worst_collapse_idx = check_collapse(in, state);
        if (close_pocket(in, sep_limit, aggressive, worst_collapse_idx, state)) {
            continue;
        }
        if (!remove_worst_edge(worst_collapse_idx, state)) {
            break;
        }
    }

    if (state.active.size() < 3) {
        return Polygon2D{};
    }
    if (state.result.signed_area() <= policy::MIN_LEN_SQ || !state.result.is_simple()) {
        return Polygon2D{};
    }
    return state.result;
}

// Returns the first candidate ring that passes the clearance test, or empty.
Polygon2D try_candidates(const OffsetInput& in) {
    // Same-sign distances have one clearance. The cut join is kept when
    // it is a simple ring at that clearance. If the cut comes closer or
    // crosses the source, the plain join is the other candidate.
    // The chord snap is the first decision. A mouth the span-2/3 rule
    // cannot see is the aggressive pass. A chord gap an ulp over the snap
    // whose open ring is not representable tries the wide band, still
    // from the source chord, not from placed coordinates. The last pass
    // leaves every mouth open. Empty only when none of these is a simple
    // ring at the clearance. Mixed signs skip the clearance test and keep
    // the first simple ring.
    double min_abs = std::abs(in.working_dists[0]);
    int sign = 0;
    bool same_sign = true;
    for (double dist : in.working_dists) {
        const double ad = std::abs(dist);
        if (ad < min_abs) {
            min_abs = ad;
        }
        if (ad > policy::GEOMETRIC_EPS) {
            const int s = dist > 0.0 ? 1 : -1;
            if (sign == 0) {
                sign = s;
            } else if (sign != s) {
                same_sign = false;
            }
        }
    }
    const auto keeps_clearance = [&](const Polygon2D& ring) -> bool {
        if (ring.size() < 3) {
            return false;
        }
        if (!same_sign) {
            return true;
        }
        return offset_keeps_clearance(ring, in.working, min_abs);
    };
    const double snap = notch_snap();
    // A few ulps of MAX_COORDINATE. The measured band at 9.9e7 runs up to
    // about 1.012e-6, and 2*GEOMETRIC_EPS stays above this.
    const double wide = snap + 16.0 * std::numeric_limits<double>::epsilon() *
                                  policy::MAX_COORDINATE;
    const double seps[] = {snap, snap, wide, -std::numeric_limits<double>::infinity()};
    const bool aggressive[] = {false, true, true, false};
    Polygon2D result;
    bool found = false;
    // Four passes, each trying inherit then plain: at most eight
    // build_ring calls. Mixed-sign rings skip the clearance test.
    for (size_t pass = 0; pass < 4 && !found; ++pass) {
        if (detail::budget_exceeded()) {
            return Polygon2D{};
        }
        result = build_ring(in, true, seps[pass], aggressive[pass]);
        found = keeps_clearance(result);
        if (!found && !detail::budget_exceeded()) {
            result = build_ring(in, false, seps[pass], aggressive[pass]);
            found = keeps_clearance(result);
        }
    }
    if (!found) {
        return Polygon2D{};
    }
    return result;
}

} // namespace

Polygon2D offset(const Polygon2D& polygon, double distance, double miter_limit) {
    // An invalid polygon has no offset result.
    if (polygon.validate() != KernelError::None) {
        return Polygon2D{};
    }
    const size_t n = polygon.vertices.size();
    if (n < 3) {
        return Polygon2D{};   // invalid input -> empty result
    }
    std::vector<double> dists(n, distance);
    return offset_edges(polygon, dists, miter_limit);
}

Polygon2D offset_edges(const Polygon2D& polygon, std::span<const double> distances, double miter_limit) {
    // An invalid polygon has no offset result.
    if (polygon.validate() != KernelError::None) {
        return Polygon2D{};
    }
    const size_t n = polygon.vertices.size();
    if (n < 3 || distances.size() < n) {
        return Polygon2D{};   // invalid input -> empty result
    }
    // Reject non-finite distances and a miter limit below 1.
    // The caller receives an empty polygon, the same result as an
    // invalid ring or a non-finite distance. No error code is set.
    // A limit of 1 is accepted (default remains 4).
    if (!std::isfinite(miter_limit) || miter_limit < 1.0) {
        return Polygon2D{};
    }
    for (size_t i = 0; i < n; ++i) {
        if (!std::isfinite(distances[i])) {
            return Polygon2D{};
        }
    }
    // An inset cannot survive when the axis-aligned box is narrower than
    // twice the smallest inset: every interior point is then closer than
    // that distance to the boundary. Returning empty here keeps the same
    // result as the collapse pass, without walking every edge off the ring.
    bool all_inset = true;
    double min_inset = std::numeric_limits<double>::infinity();
    for (size_t i = 0; i < n; ++i) {
        if (!(distances[i] > 0.0)) {
            all_inset = false;
            break;
        }
        if (distances[i] < min_inset) {
            min_inset = distances[i];
        }
    }
    if (all_inset) {
        const Bounds2D box = polygon.bounds();
        if (!box.empty && box.width() < 2.0 * min_inset && box.height() < 2.0 * min_inset) {
            return Polygon2D{};
        }
    }

    const bool was_ccw = polygon.is_ccw();
    OffsetInput in;
    in.working = polygon;
    in.working_dists.assign(distances.begin(), distances.begin() + static_cast<std::ptrdiff_t>(n));
    in.miter_limit = miter_limit;
    in.n = n;

    if (!was_ccw) {
        in.working.ensure_ccw();
        std::reverse(in.working_dists.begin(), in.working_dists.end());
        std::rotate(in.working_dists.begin(), in.working_dists.begin() + 1, in.working_dists.end());
    }

    const bool nested = detail::current_budget() != nullptr;
    detail::WorkBudget local;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    if (!prepare_shifted_lines(in)) {
        return Polygon2D{};
    }

    Polygon2D result = try_candidates(in);
    if (result.empty() || detail::budget_exceeded()) {
        return Polygon2D{};
    }

    if (!was_ccw) {
        std::reverse(result.vertices.begin(), result.vertices.end());
    }
    return result;
}

} // namespace nscad::kernel
