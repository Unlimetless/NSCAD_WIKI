// OffsetRings.cpp - Multi-ring Polygon2D offset via one arrangement.
//
// Public entry points:
//   offset_rings                       - single-ring offset with arrangement fallback
//   detail::offset_rings_by_boolean    - constructs inset/outset rings from strips and corner pieces
//
// Internal steps / helpers (in file order):
//   detail::OffsetLine                 - oriented offset line for one source edge
//   detail::construction_slack         - conservative bounding-box slack for construction strips
//   detail::construction_ring          - clean CCW ring for offset construction
//   detail::offset_lines               - builds OffsetLine list for each edge of ring
//   detail::corner_join                - miter/bevel corner piece between consecutive edges
//   detail::edge_piece                 - rectangular strip along one offset edge
//   detail::add_piece                  - validates and appends a construction piece
//   detail::run_piece                  - merged strip for a collinear run of edges
//   detail::EdgeRun                    - contiguous collinear edge run descriptor
//   detail::construction_pieces        - builds all strip and corner pieces for ring
//   detail::arrange_parts              - one arrangement of P and every piece
//   detail::drop_exactly_collinear     - removes exactly collinear intermediate vertices
//   detail::OnLine                     - segment match along an OffsetLine
//   detail::lines_under_edge           - finds OffsetLines supporting a result edge
//   detail::RingOwner                  - tracks which source edges own a result ring
//   detail::note_owner                 - records edge ownership on RingOwner
//   detail::tag_ring_edge              - tags a result edge with its supporting OffsetLine
//   detail::run_successor              - checks if a ring edges form a valid cyclic run
//   detail::TaggedRing                 - result ring paired with its edge-owner tags
//   detail::tag_and_rotate             - tags ring edges and rotates to canonical start
//   detail::ring_order                 - deterministic ordering of TaggedRings
//
// Shared with: PolygonOffset.cpp via src/internal/polygon_internal.hpp
// Tests: tests/geometry/offset_rings.cpp, tests/geometry/polygon_offset.cpp, tests/geometry/concave_ortho_offset_closure.cpp
// Contract: never a wrong result; may return empty
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/offset_rings.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/precision.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/loop_width.hpp"
#include "internal/offset_construction.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/polygon_internal.hpp"
#include "internal/tolerance.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace detail {

// Source edge i of the counter-clockwise copy and its line shifted by
// distance along the left normal.
struct OffsetLine {
    Point2D p1{};
    Point2D p2{};
    Point2D normal{};
    Point2D a{};
    Point2D b{};
};

// Rounding allowance used only to recognise which shifted line a ring
// edge lies on. It never moves or rejects geometry.
double construction_slack(const Polygon2D& ring, const Polygon2D& src) noexcept {
    double magnitude = 1.0;
    for (const Point2D& p : ring.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    for (const Point2D& p : src.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    return detail::clearance_slack(magnitude);
}

// Counter-clockwise copy without consecutive vertices within
// GEOMETRIC_EPS. Such a pair is one point in the tolerance model and has
// no edge normal.
Polygon2D construction_ring(const Polygon2D& src) {
    Polygon2D ring = src;
    if (!ring.is_ccw()) {
        ring.ensure_ccw();
    }
    std::vector<Point2D> kept;
    kept.reserve(ring.size());
    for (const Point2D& p : ring.vertices) {
        if (kept.empty() || !internal::within_geometric_eps(kept.back(), p)) {
            kept.push_back(p);
        }
    }
    while (kept.size() > 1 && internal::within_geometric_eps(kept.back(), kept.front())) {
        kept.pop_back();
    }
    ring.vertices = std::move(kept);
    return ring;
}

std::vector<OffsetLine> offset_lines(const Polygon2D& ring, double distance) {
    const std::size_t n = ring.size();
    std::vector<OffsetLine> lines;
    lines.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D a = ring[i];
        const Point2D b = ring[(i + 1) % n];
        const Point2D tangent = (b - a) / (b - a).length();
        const Point2D normal{-tangent.y, tangent.x};
        const Point2D shift = normal * distance;
        lines.push_back(OffsetLine{a + shift, b + shift, normal, a, b});
    }
    return lines;
}

// Y8 join at vertex i between shifted lines i-1 and i, on the convex side
// of the offset only. join is empty on the concave side, where the two
// strips overlap and their far edges cross. Otherwise it is the miter
// point M while |M - V| <= L = miter_limit*|distance|, else the two hits
// of the shifted lines with the square cut at L (line i-1 hit first).
//
// Everything is evaluated relative to V from the unit edge directions u
// (incoming) and w (outgoing) and their left normals, never from
// differences of shifted points: near a straight vertex those differences
// cancel to the coordinate rounding while the quantities they feed are
// of the order of the turn. With t = u + w, M - V = (n_u + n_w) *
// distance / (1 + u.w) and |M - V| = 2*|distance| / |t|. On the convex
// side M - V points along u - w, the bisector b of the cut; the hit on
// line i-1 is V + n_u*distance + u*s with (n_u*distance + u*s).b = L, and
// likewise on line i. false: the cut has no finite hits.
bool corner_join(const Polygon2D& ring, std::size_t i, double distance, double miter_limit,
                 std::vector<Point2D>& join) {
    join.clear();
    const std::size_t n = ring.size();
    const Point2D prev = ring[(i + n - 1) % n];
    const Point2D vertex = ring[i];
    const Point2D next = ring[(i + 1) % n];
    if (!internal::offset_corner_is_convex_side(prev, vertex, next, distance, distance)) {
        return true;
    }
    const Point2D u = (vertex - prev) / (vertex - prev).length();
    const Point2D w = (next - vertex) / (next - vertex).length();
    const Point2D shift_u = Point2D{-u.y, u.x} * distance;
    const Point2D shift_w = Point2D{-w.y, w.x} * distance;
    const double limit_len = miter_limit * std::abs(distance);
    if (!(2.0 * std::abs(distance) > limit_len * (u + w).length())) {
        join.push_back(vertex + (shift_u + shift_w) * (1.0 / (1.0 + u.dot(w))));
        return true;
    }
    const Point2D b = (u - w) / (u - w).length();
    const double s_prev = (limit_len - shift_u.dot(b)) / u.dot(b);
    const double s_curr = (limit_len - shift_w.dot(b)) / w.dot(b);
    const Point2D hit_prev = vertex + (shift_u + u * s_prev);
    const Point2D hit_curr = vertex + (shift_w + w * s_curr);
    if (!std::isfinite(hit_prev.x) || !std::isfinite(hit_prev.y) ||
        !std::isfinite(hit_curr.x) || !std::isfinite(hit_curr.y)) {
        return false;
    }
    join.push_back(hit_prev);
    join.push_back(hit_curr);
    return true;
}

// Piece of edge i: its strip (a, b, b+shift, a+shift) with the Y8 corner
// region at its end vertex b attached when that vertex has a join: after
// b come the start of shifted line i+1 and the join hits in reverse order.
// The corner region (b, b+shift, J..., start of shifted line i+1) lies
// beyond the strip's end edge, so the piece is simple. With extend_start
// the far edge continues along shifted line i to the start join, so that
// shifted line i is one input edge from join to join; the segment from a
// to that join then lies inside the corner region carried by the piece of
// edge i-1.
std::vector<Point2D> edge_piece(const OffsetLine& line, const OffsetLine& next,
                                const std::vector<Point2D>& start_join,
                                const std::vector<Point2D>& end_join, bool extend_start) {
    std::vector<Point2D> piece;
    piece.reserve(6);
    piece.push_back(line.a);
    piece.push_back(line.b);
    if (end_join.empty()) {
        piece.push_back(line.p2);
    } else {
        piece.push_back(next.p1);
        piece.insert(piece.end(), end_join.rbegin(), end_join.rend());
    }
    piece.push_back(extend_start && !start_join.empty() ? start_join.back() : line.p1);
    return piece;
}

// Appends piece unless it is narrower than 2*GEOMETRIC_EPS (validate()
// reports DegeneratePolygon): such a piece covers no area at the kernel
// resolution. false: the piece is invalid in any other way.
bool add_piece(std::vector<Point2D> piece, std::vector<std::vector<Point2D>>& pieces) {
    const KernelError err = Polygon2D(piece).validate();
    if (err == KernelError::DegeneratePolygon) {
        return true;
    }
    if (err != KernelError::None) {
        return false;
    }
    pieces.push_back(std::move(piece));
    return true;
}

// Piece of the run of count consecutive edges starting at edge s (indices
// modulo n). Every vertex strictly inside the run has a join. Near side:
// the source vertices of the run. Far side, backwards: the end part of
// edge_piece at the run's end vertex, then the join hits of each inner
// vertex in reverse order (the shifted lines meet there on the convex
// side), then the start of shifted line s (or its start join with
// extend_start). With count 1 this is exactly edge_piece.
std::vector<Point2D> run_piece(const std::vector<OffsetLine>& lines,
                               const std::vector<std::vector<Point2D>>& joins, std::size_t s,
                               std::size_t count, bool extend_start) {
    const std::size_t n = lines.size();
    if (count == 1) {
        return edge_piece(lines[s], lines[(s + 1) % n], joins[s], joins[(s + 1) % n],
                          extend_start);
    }
    const std::size_t e = (s + count - 1) % n;
    const std::size_t after = (e + 1) % n;
    std::vector<Point2D> piece;
    piece.reserve(2 * count + 4);
    for (std::size_t k = 0; k < count; ++k) {
        piece.push_back(lines[(s + k) % n].a);
    }
    piece.push_back(lines[e].b);
    if (joins[after].empty()) {
        piece.push_back(lines[e].p2);
    } else {
        piece.push_back(lines[after].p1);
        piece.insert(piece.end(), joins[after].rbegin(), joins[after].rend());
    }
    for (std::size_t k = count - 1; k >= 1; --k) {
        const std::vector<Point2D>& join = joins[(s + k) % n];
        piece.insert(piece.end(), join.rbegin(), join.rend());
    }
    piece.push_back(extend_start && !joins[s].empty() ? joins[s].back() : lines[s].p1);
    return piece;
}

// One run of consecutive edges whose region is applied as one piece.
struct EdgeRun {
    std::size_t start;
    std::size_t count;
};

// All pieces of the construction in application order. Each edge starts
// as its own run. Piece i > 0 is extended to its start join, which lies in
// the corner region of piece i-1, applied before it. Piece 0 is applied
// first without the extension and again last with it, when the corner
// region of piece n-1 is in place; the second application covers only
// material already removed (inset) or added (outset) and makes shifted
// line 0 one input edge.
//
// A piece narrower than 2*GEOMETRIC_EPS (validate() reports
// DegeneratePolygon, for an edge shorter than that) cannot be an operand,
// but its region is not negligible: the corner region it carries reaches
// |d| from the source vertex, so dropping it leaves a slot down to the
// source. Such a run is joined to its neighbour across a vertex with a
// join (the previous run when its start vertex has one, else the next run
// when its end vertex has one), where the shifted lines meet on the convex
// side and the joined piece stays simple, until no thin run can be joined.
// A thin run with no join at either end vertex lies where both
// neighbouring strips overlap it and is not applied. When no piece is
// thin the runs are single edges and the pieces are the per-edge pieces.
bool construction_pieces(const Polygon2D& ring, const std::vector<OffsetLine>& lines,
                         double distance, double miter_limit,
                         std::vector<std::vector<Point2D>>& pieces) {
    const std::size_t n = ring.size();
    if (n == 0) {
        // No edge holds edge 0, so there is no run to apply first.
        return false;
    }
    std::vector<std::vector<Point2D>> joins(n);
    for (std::size_t i = 0; i < n; ++i) {
        if (!corner_join(ring, i, distance, miter_limit, joins[i])) {
            return false;
        }
    }
    std::vector<EdgeRun> runs;
    runs.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        runs.push_back(EdgeRun{i, 1});
    }
    // The run applied first is the one that holds edge 0; it is the only
    // run applied without its start extension (the first time).
    const auto holds_edge0 = [n](const EdgeRun& r) { return r.start + r.count > n || r.start == 0; };
    const auto thin = [&](const EdgeRun& r) {
        const bool extend = !holds_edge0(r);
        return Polygon2D(run_piece(lines, joins, r.start, r.count, extend)).validate() ==
               KernelError::DegeneratePolygon;
    };
    bool joined = true;
    while (joined && runs.size() > 1) {
        joined = false;
        for (std::size_t g = 0; g < runs.size(); ++g) {
            if (!thin(runs[g])) {
                continue;
            }
            const std::size_t m = runs.size();
            const std::size_t prev = (g + m - 1) % m;
            const std::size_t next = (g + 1) % m;
            const std::size_t end_vertex = (runs[g].start + runs[g].count) % n;
            if (!joins[runs[g].start].empty()) {
                runs[prev].count += runs[g].count;
                runs.erase(runs.begin() + static_cast<std::ptrdiff_t>(g));
            } else if (!joins[end_vertex].empty()) {
                runs[g].count += runs[next].count;
                runs.erase(runs.begin() + static_cast<std::ptrdiff_t>(next));
            } else {
                continue;
            }
            joined = true;
            break;
        }
    }
    std::size_t first = 0;
    while (first < runs.size() && !holds_edge0(runs[first])) {
        ++first;
    }
    if (first == runs.size()) {
        return false;
    }
    pieces.clear();
    pieces.reserve(runs.size() + 1);
    for (std::size_t k = 0; k < runs.size(); ++k) {
        const EdgeRun& r = runs[(first + k) % runs.size()];
        if (!add_piece(run_piece(lines, joins, r.start, r.count, k > 0), pieces)) {
            return false;
        }
    }
    const EdgeRun& r0 = runs[first];
    if (!joins[r0.start].empty() &&
        !add_piece(run_piece(lines, joins, r0.start, r0.count, true), pieces)) {
        return false;
    }
    return true;
}

[[nodiscard]] bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

[[nodiscard]] Point2D ray_frame(const Point2D& p, bool rotated) noexcept {
    return rotated ? Point2D{p.y, -p.x} : p;
}

[[nodiscard]] bool ray_crosses(const Point2D& pt, Point2D a, Point2D b) noexcept {
    if (b.y < a.y || (!(a.y < b.y) && b.x < a.x)) {
        std::swap(a, b);
    }
    if (!(a.y <= pt.y && pt.y < b.y)) {
        return false;
    }
    return (b - a).cross(pt - a) > 0.0;
}

[[nodiscard]] bool point_outside_segment_box(const Point2D& p, const Point2D& a,
                                             const Point2D& b) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    return p.x < std::min(a.x, b.x) - eps || p.x > std::max(a.x, b.x) + eps ||
           p.y < std::min(a.y, b.y) - eps || p.y > std::max(a.y, b.y) + eps;
}

[[nodiscard]] bool segments_apart(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                                  const Point2D& b2) noexcept {
    return std::max(a1.x, a2.x) < std::min(b1.x, b2.x) ||
           std::max(b1.x, b2.x) < std::min(a1.x, a2.x) ||
           std::max(a1.y, a2.y) < std::min(b1.y, b2.y) ||
           std::max(b1.y, b2.y) < std::min(a1.y, a2.y);
}

[[nodiscard]] bool point_outside_piece_box(const Point2D& p,
                                           const std::vector<Point2D>& piece) noexcept {
    if (piece.empty()) {
        return true;
    }
    double min_x = piece[0].x;
    double max_x = piece[0].x;
    double min_y = piece[0].y;
    double max_y = piece[0].y;
    for (std::size_t i = 1; i < piece.size(); ++i) {
        min_x = std::min(min_x, piece[i].x);
        max_x = std::max(max_x, piece[i].x);
        min_y = std::min(min_y, piece[i].y);
        max_y = std::max(max_y, piece[i].y);
    }
    const double eps = policy::GEOMETRIC_EPS;
    return p.x < min_x - eps || p.x > max_x + eps || p.y < min_y - eps || p.y > max_y + eps;
}

[[nodiscard]] int winding_on_ray(const Point2D& pt, const std::vector<Point2D>& ring, bool rotated,
                                 const Point2D& skip_from, const Point2D& skip_to) noexcept {
    int winding = 0;
    const Point2D q = ray_frame(pt, rotated);
    const std::size_t n = ring.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a0 = ring[i];
        const Point2D& b0 = ring[(i + 1) % n];
        if (internal::coincident(skip_from, a0, b0) && internal::coincident(skip_to, a0, b0) &&
            internal::coincident(pt, a0, b0)) {
            continue;
        }
        const Point2D a = ray_frame(a0, rotated);
        const Point2D b = ray_frame(b0, rotated);
        if (ray_crosses(q, a, b)) {
            winding += a.y < b.y ? 1 : -1;
        }
    }
    return winding;
}

[[nodiscard]] int ring_dir_on_segment(const std::vector<Point2D>& ring, const Point2D& from,
                                      const Point2D& to) noexcept {
    int dir = 0;
    const std::size_t n = ring.size();
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a = ring[i];
        const Point2D& b = ring[(i + 1) % n];
        if (point_outside_segment_box(from, a, b) || point_outside_segment_box(to, a, b) ||
            point_outside_segment_box(mid, a, b)) {
            continue;
        }
        if (!internal::coincident(from, a, b) || !internal::coincident(to, a, b) ||
            !internal::coincident(mid, a, b)) {
            continue;
        }
        const Point2D edge = b - a;
        const double along = (to - from).dot(edge);
        if (along > 0.0) {
            ++dir;
        } else if (along < 0.0) {
            --dir;
        }
    }
    return dir;
}

struct Sides {
    bool left = false;
    bool right = false;
};

[[nodiscard]] Sides ring_sides(const std::vector<Point2D>& ring, const Point2D& from,
                               const Point2D& to) noexcept {
    const int dir = ring_dir_on_segment(ring, from, to);
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const int w = winding_on_ray(mid, ring, !steep, from, to);
    const int left = rise < 0.0 ? w : w + dir;
    const int right = rise < 0.0 ? w - dir : w;
    return Sides{left != 0, right != 0};
}

[[nodiscard]] bool ring_material(const std::vector<Point2D>& ring, const Point2D& from,
                                 const Point2D& to, bool left) noexcept {
    const Sides sides = ring_sides(ring, from, to);
    return left ? sides.left : sides.right;
}

[[nodiscard]] bool ring_material(const Polygon2D& ring, const Point2D& from, const Point2D& to,
                                 bool left) noexcept {
    return ring_material(ring.vertices, from, to, left);
}

[[nodiscard]] bool piece_union_material(const std::vector<std::vector<Point2D>>& pieces,
                                        const Point2D& from, const Point2D& to, bool left) noexcept {
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    for (const std::vector<Point2D>& piece : pieces) {
        if (point_outside_piece_box(mid, piece)) {
            continue;
        }
        if (ring_material(piece, from, to, left)) {
            return true;
        }
        if (detail::budget_exceeded()) {
            return false;
        }
    }
    return false;
}

[[nodiscard]] bool offset_material(const Polygon2D& ring,
                                   const std::vector<std::vector<Point2D>>& pieces, bool inset,
                                   const Point2D& from, const Point2D& to, bool left) noexcept {
    const bool in_p = ring_material(ring, from, to, left);
    const bool in_pieces = piece_union_material(pieces, from, to, left);
    return inset ? (in_p && !in_pieces) : (in_p || in_pieces);
}

struct Graph {
    std::vector<Point2D> nodes;
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    std::vector<Polygon2D> arranged;
};

[[nodiscard]] bool lex_less(const Point2D& a, const Point2D& b) noexcept {
    if (a.x < b.x) {
        return true;
    }
    if (b.x < a.x) {
        return false;
    }
    return a.y < b.y;
}

// Coincident points become one cluster without chaining. Each point joins
// the nearest representative already visited that it is coincident with,
// or else becomes a representative. Two representatives are never
// coincident, and no point moves by more than GEOMETRIC_EPS.
std::vector<std::size_t> cluster_points(const std::vector<Point2D>& pts) {
    const std::size_t n = pts.size();
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) {
        order[i] = i;
    }
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (lex_less(pts[b], pts[a])) {
            return true;
        }
        if (lex_less(pts[a], pts[b])) {
            return false;
        }
        return a < b;
    });
    std::vector<std::size_t> rep(n, n);
    std::multimap<double, std::size_t> reps_by_x;
    for (const std::size_t i : order) {
        const Point2D& p = pts[i];
        std::size_t best = n;
        double best_sq = 0.0;
        for (auto it = reps_by_x.lower_bound(p.x - policy::GEOMETRIC_EPS);
             it != reps_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {
            const std::size_t r = it->second;
            if (!internal::coincident(p, pts[r], pts[r])) {
                continue;
            }
            const double d_sq = (p - pts[r]).length_sq();
            if (best == n || d_sq < best_sq ||
                (!(best_sq < d_sq) && lex_less(pts[best], pts[r]))) {
                best = r;
                best_sq = d_sq;
            }
        }
        if (best == n) {
            rep[i] = i;
            reps_by_x.emplace(p.x, i);
        } else {
            rep[i] = best;
        }
    }
    return rep;
}

void add_edge(Graph& g, std::size_t a, std::size_t b) {
    if (a == b) {
        return;
    }
    if (a > b) {
        std::swap(a, b);
    }
    for (const auto& e : g.edges) {
        if (e.first == a && e.second == b) {
            return;
        }
    }
    if (!detail::charge_work()) {
        return;
    }
    g.edges.emplace_back(a, b);
}

[[nodiscard]] bool proper_crossing(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                                   const Point2D& b2, Point2D& hit) noexcept {
    if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&
        detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {
        return detail::exact::exact_proper_crossing(a1, a2, b1, b2, hit) &&
               internal::coincident(hit, a1, a2) && internal::coincident(hit, b1, b2);
    }
    return Geometry::intersect_segments(a1, a2, b1, b2, hit);
}

[[nodiscard]] std::size_t node_near(const Graph& g, const Point2D& p) {
    std::size_t best = g.nodes.size();
    double best_sq = 0.0;
    for (std::size_t i = 0; i < g.nodes.size(); ++i) {
        if (!detail::charge_work()) {
            return g.nodes.size();
        }
        if (!internal::coincident(p, g.nodes[i], g.nodes[i])) {
            continue;
        }
        const double d_sq = (p - g.nodes[i]).length_sq();
        if (best == g.nodes.size() || d_sq < best_sq || (!(best_sq < d_sq) && i < best)) {
            best = i;
            best_sq = d_sq;
        }
    }
    return best;
}

void split_edges_at_nodes(Graph& g, const std::vector<std::pair<std::size_t, std::size_t>>& spans) {
    g.edges.clear();
    for (const auto& span : spans) {
        if (span.first == span.second) {
            continue;
        }
        const Point2D& a = g.nodes[span.first];
        const Point2D& b = g.nodes[span.second];
        const Point2D d = b - a;
        std::vector<std::pair<double, std::size_t>> along;
        along.emplace_back(0.0, span.first);
        along.emplace_back(d.dot(d), span.second);
        for (std::size_t n = 0; n < g.nodes.size(); ++n) {
            if (!detail::charge_work()) {
                return;
            }
            if (n == span.first || n == span.second) {
                continue;
            }
            if (!internal::coincident(g.nodes[n], a, b)) {
                continue;
            }
            along.emplace_back((g.nodes[n] - a).dot(d), n);
        }
        std::sort(along.begin(), along.end(), [](const auto& x, const auto& y) {
            if (x.first < y.first) {
                return true;
            }
            if (y.first < x.first) {
                return false;
            }
            return x.second < y.second;
        });
        for (std::size_t k = 0; k + 1 < along.size(); ++k) {
            add_edge(g, along[k].second, along[k + 1].second);
            if (detail::budget_exceeded()) {
                return;
            }
        }
    }
}

// One arrangement graph of P and every piece. Vertex nodes use the
// boolean coincidence rules: clusters do not chain, a cluster that lies
// on an edge of an operand that does not already own it snaps onto that
// edge, and a proper crossing is one node.
[[nodiscard]] bool build_graph(const Polygon2D& ring,
                               const std::vector<std::vector<Point2D>>& pieces, Graph& g,
                               bool keep_near_crossings) {
    std::vector<Polygon2D> rings;
    rings.push_back(ring);
    for (const std::vector<Point2D>& piece : pieces) {
        rings.emplace_back(piece);
    }
    std::vector<Point2D> cand;
    std::vector<std::size_t> operand;
    std::vector<std::size_t> ring_first;
    std::vector<std::size_t> ring_count;
    for (std::size_t r = 0; r < rings.size(); ++r) {
        ring_first.push_back(cand.size());
        std::size_t count = 0;
        for (std::size_t i = 0; i < rings[r].size(); ++i) {
            const Point2D& p = rings[r][i];
            const Point2D& q = rings[r][(i + 1) % rings[r].size()];
            if (!finite_pt(p) || !finite_pt(q)) {
                return false;
            }
            if (internal::coincident(p, q, q)) {
                continue;
            }
            cand.push_back(p);
            operand.push_back(r);
            ++count;
        }
        ring_count.push_back(count);
        if (count < 3) {
            return false;
        }
    }
    // P vertices cluster with each other. Piece vertices cluster with
    // each other. A piece vertex joins a P vertex only when the two
    // stored points are exactly equal. At a large shift the offset start
    // of the next edge can land within GEOMETRIC_EPS of the previous
    // source vertex; merging them moves the far-edge crossing onto P.
    std::vector<Point2D> p_cand;
    std::vector<Point2D> piece_cand;
    std::vector<std::size_t> p_index;
    std::vector<std::size_t> piece_index;
    for (std::size_t i = 0; i < cand.size(); ++i) {
        if (operand[i] == 0) {
            p_index.push_back(i);
            p_cand.push_back(cand[i]);
        }
    }
    const std::vector<std::size_t> p_rep = cluster_points(p_cand);
    std::vector<std::size_t> cluster_of(cand.size(), 0);
    std::vector<Point2D> q;
    std::vector<std::size_t> p_node(p_cand.size(), p_cand.size());
    for (std::size_t i = 0; i < p_cand.size(); ++i) {
        const std::size_t r = p_rep[i];
        if (p_node[r] == p_cand.size()) {
            p_node[r] = q.size();
            q.push_back(p_cand[r]);
        }
        cluster_of[p_index[i]] = p_node[r];
    }
    for (std::size_t i = 0; i < cand.size(); ++i) {
        if (operand[i] == 0) {
            continue;
        }
        bool on_p = false;
        for (std::size_t j = 0; j < p_cand.size(); ++j) {
            if (cand[i].exact_equal(p_cand[j])) {
                cluster_of[i] = cluster_of[p_index[j]];
                on_p = true;
                break;
            }
        }
        if (!on_p) {
            piece_index.push_back(i);
            piece_cand.push_back(cand[i]);
        }
    }
    const std::vector<std::size_t> piece_rep =
        piece_cand.empty() ? std::vector<std::size_t>{} : cluster_points(piece_cand);
    std::vector<std::size_t> piece_node(piece_cand.size(), piece_cand.size());
    for (std::size_t i = 0; i < piece_cand.size(); ++i) {
        const std::size_t r = piece_rep[i];
        if (piece_node[r] == piece_cand.size()) {
            piece_node[r] = q.size();
            q.push_back(piece_cand[r]);
        }
        cluster_of[piece_index[i]] = piece_node[r];
    }
    const std::size_t m = q.size();
    std::vector<std::vector<char>> in_op(m, std::vector<char>(rings.size(), 0));
    for (std::size_t i = 0; i < cand.size(); ++i) {
        in_op[cluster_of[i]][operand[i]] = 1;
    }
    // Clustering can move one end of an axis-aligned piece edge onto a
    // parallel line a few ulps away. The other end still sits on the
    // original line, so the edge tilts and the later stay rule refuses
    // the snap that would put both ends on one line. Move that other end
    // onto the clustered line when the shift is within GEOMETRIC_EPS.
    for (std::size_t r = 1; r < rings.size(); ++r) {
        for (std::size_t i = 0; i < ring_count[r]; ++i) {
            const std::size_t ia = ring_first[r] + i;
            const std::size_t ib = ring_first[r] + (i + 1) % ring_count[r];
            const std::size_t ka = cluster_of[ia];
            const std::size_t kb = cluster_of[ib];
            if (ka == kb) {
                continue;
            }
            const Point2D& pa = cand[ia];
            const Point2D& pb = cand[ib];
            const auto same = [](double u, double v) {
                return Point2D{u, 0.0}.exact_equal(Point2D{v, 0.0});
            };
            if (same(pa.x, pb.x) && !same(q[ka].x, q[kb].x) &&
                std::abs(q[ka].x - q[kb].x) <= policy::GEOMETRIC_EPS) {
                if (same(q[ka].x, pa.x) && !same(q[kb].x, pb.x)) {
                    q[ka].x = q[kb].x;
                } else if (same(q[kb].x, pb.x) && !same(q[ka].x, pa.x)) {
                    q[kb].x = q[ka].x;
                }
            } else if (same(pa.y, pb.y) && !same(q[ka].y, q[kb].y) &&
                       std::abs(q[ka].y - q[kb].y) <= policy::GEOMETRIC_EPS) {
                if (same(q[ka].y, pa.y) && !same(q[kb].y, pb.y)) {
                    q[ka].y = q[kb].y;
                } else if (same(q[kb].y, pb.y) && !same(q[ka].y, pa.y)) {
                    q[kb].y = q[ka].y;
                }
            }
        }
    }
    std::vector<Point2D> foot(q);
    std::vector<char> proposes(m, 0);
    for (std::size_t k = 0; k < m; ++k) {
        double best_sq = 0.0;
        bool found = false;
        Point2D best = q[k];
        for (std::size_t r = 0; r < rings.size(); ++r) {
            if (in_op[k][r] != 0) {
                continue;
            }
            // An offset vertex stays off P. Snapping it onto a source
            // vertex within EPS collapses the same corner the split
            // cluster keeps apart.
            if (r == 0 && in_op[k][0] == 0) {
                continue;
            }
            for (std::size_t i = 0; i < ring_count[r]; ++i) {
                const std::size_t ia = cluster_of[ring_first[r] + i];
                const std::size_t ib = cluster_of[ring_first[r] + (i + 1) % ring_count[r]];
                if (ia == ib) {
                    continue;
                }
                Point2D a = q[ia];
                Point2D b = q[ib];
                if (lex_less(b, a)) {
                    std::swap(a, b);
                }
                if (point_outside_segment_box(q[k], a, b)) {
                    continue;
                }
                if (!detail::charge_work()) {
                    return false;
                }
                if (!internal::coincident(q[k], a, b)) {
                    continue;
                }
                const Point2D hit = internal::closest_on_segment(q[k], a, b);
                const double d_sq = (q[k] - hit).length_sq();
                if (!found || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(best, hit))) {
                    found = true;
                    best_sq = d_sq;
                    best = hit;
                }
            }
        }
        // A vertex that already lies on one foreign edge can still be a
        // near miss of a second foreign edge. The nearest foot is then
        // the vertex itself, so the near miss would stay. Move it onto
        // the second edge when that foot remains on every edge the
        // vertex already lies on.
        if (found && best.exact_equal(q[k])) {
            bool second = false;
            double second_sq = 0.0;
            Point2D second_hit = q[k];
            for (std::size_t r = 0; r < rings.size(); ++r) {
                if (in_op[k][r] != 0) {
                    continue;
                }
                if (r == 0 && in_op[k][0] == 0) {
                    continue;
                }
                for (std::size_t i = 0; i < ring_count[r]; ++i) {
                    const std::size_t ia = cluster_of[ring_first[r] + i];
                    const std::size_t ib = cluster_of[ring_first[r] + (i + 1) % ring_count[r]];
                    if (ia == ib) {
                        continue;
                    }
                    Point2D a = q[ia];
                    Point2D b = q[ib];
                    if (lex_less(b, a)) {
                        std::swap(a, b);
                    }
                    if (point_outside_segment_box(q[k], a, b)) {
                        continue;
                    }
                    if (!detail::charge_work()) {
                        return false;
                    }
                    if (!internal::coincident(q[k], a, b)) {
                        continue;
                    }
                    const Point2D hit = internal::closest_on_segment(q[k], a, b);
                    if (hit.exact_equal(q[k])) {
                        continue;
                    }
                    bool stays = true;
                    for (std::size_t s = 0; s < rings.size() && stays; ++s) {
                        if (in_op[k][s] != 0) {
                            continue;
                        }
                        for (std::size_t j = 0; j < ring_count[s]; ++j) {
                            const std::size_t ja = cluster_of[ring_first[s] + j];
                            const std::size_t jb =
                                cluster_of[ring_first[s] + (j + 1) % ring_count[s]];
                            if (ja == jb) {
                                continue;
                            }
                            Point2D c = q[ja];
                            Point2D d = q[jb];
                            if (lex_less(d, c)) {
                                std::swap(c, d);
                            }
                            if (point_outside_segment_box(q[k], c, d) &&
                                point_outside_segment_box(hit, c, d)) {
                                continue;
                            }
                            if (!detail::charge_work()) {
                                return false;
                            }
                            if (internal::closest_on_segment(q[k], c, d).exact_equal(q[k]) &&
                                !internal::coincident(hit, c, d)) {
                                stays = false;
                                break;
                            }
                        }
                    }
                    if (!stays) {
                        continue;
                    }
                    const double d_sq = (q[k] - hit).length_sq();
                    if (!second || d_sq < second_sq ||
                        (!(second_sq < d_sq) && lex_less(second_hit, hit))) {
                        second = true;
                        second_sq = d_sq;
                        second_hit = hit;
                    }
                }
            }
            if (second) {
                best = second_hit;
            }
        }
        // A piece vertex stays off P. It may not leave its own offset
        // line to sit on another piece edge, unless one left edge is
        // parallel to the line that receives the foot. A P vertex may
        // still snap onto a piece edge.
        if (!best.exact_equal(q[k]) && in_op[k][0] == 0) {
            bool onto_p = false;
            for (std::size_t i = 0; i < ring_count[0]; ++i) {
                const std::size_t ia = cluster_of[ring_first[0] + i];
                const std::size_t ib = cluster_of[ring_first[0] + (i + 1) % ring_count[0]];
                if (ia == ib) {
                    continue;
                }
                Point2D a = q[ia];
                Point2D b = q[ib];
                if (lex_less(b, a)) {
                    std::swap(a, b);
                }
                if (point_outside_segment_box(best, a, b)) {
                    continue;
                }
                if (!detail::charge_work()) {
                    return false;
                }
                if (internal::closest_on_segment(best, a, b).exact_equal(best)) {
                    onto_p = true;
                    break;
                }
            }
            if (onto_p) {
                // A piece edge can repeat a source edge. The foot is then
                // on P even though the search skipped P. An offset vertex
                // stays off P.
                best = q[k];
            } else {
                bool left_edge = false;
                bool left_parallel = false;
                for (std::size_t r = 1; r < rings.size(); ++r) {
                    if (in_op[k][r] == 0) {
                        continue;
                    }
                    for (std::size_t i = 0; i < ring_count[r]; ++i) {
                        const std::size_t ia = cluster_of[ring_first[r] + i];
                        const std::size_t ib =
                            cluster_of[ring_first[r] + (i + 1) % ring_count[r]];
                        if (ia == ib) {
                            continue;
                        }
                        Point2D a = q[ia];
                        Point2D b = q[ib];
                        if (lex_less(b, a)) {
                            std::swap(a, b);
                        }
                        if (point_outside_segment_box(q[k], a, b) &&
                            point_outside_segment_box(best, a, b)) {
                            continue;
                        }
                        if (!detail::charge_work()) {
                            return false;
                        }
                        if (internal::closest_on_segment(q[k], a, b).exact_equal(q[k]) &&
                            !internal::closest_on_segment(best, a, b).exact_equal(best)) {
                            // An endpoint lies on two edges. A snap onto the
                            // neighbouring offset line leaves the other edge.
                            // Keep the snap when one left edge is parallel to
                            // the line that receives the foot. Two offset
                            // lines a few ulps apart count as parallel when
                            // their cross product is within rounding.
                            left_edge = true;
                            const Point2D own = b - a;
                            bool parallel = false;
                            for (std::size_t s = 1; s < rings.size() && !parallel; ++s) {
                                if (in_op[k][s] != 0) {
                                    continue;
                                }
                                for (std::size_t j = 0; j < ring_count[s]; ++j) {
                                    const std::size_t ja = cluster_of[ring_first[s] + j];
                                    const std::size_t jb =
                                        cluster_of[ring_first[s] + (j + 1) % ring_count[s]];
                                    if (ja == jb) {
                                        continue;
                                    }
                                    Point2D c = q[ja];
                                    Point2D d = q[jb];
                                    if (lex_less(d, c)) {
                                        std::swap(c, d);
                                    }
                                    if (point_outside_segment_box(best, c, d)) {
                                        continue;
                                    }
                                    if (!detail::charge_work()) {
                                        return false;
                                    }
                                    if (!internal::closest_on_segment(best, c, d).exact_equal(best)) {
                                        continue;
                                    }
                                    const Point2D other = d - c;
                                    const double cross = own.cross(other);
                                    const double olen = math::hypot(own.x, own.y);
                                    const double tlen = math::hypot(other.x, other.y);
                                    const double cross_bound =
                                        64.0 * std::numeric_limits<double>::epsilon() * olen * tlen;
                                    if (!(std::abs(cross) > cross_bound)) {
                                        parallel = true;
                                        break;
                                    }
                                }
                            }
                            if (parallel) {
                                left_parallel = true;
                            }
                        }
                    }
                }
                if (left_edge && !left_parallel) {
                    best = q[k];
                }
            }
        }
        foot[k] = best;
        proposes[k] = best.exact_equal(q[k]) ? 0 : 1;
    }
    std::vector<Point2D> moved(q);
    for (std::size_t k = 0; k < m; ++k) {
        if (proposes[k] != 0) {
            moved[k] = foot[k];
        }
    }
    for (std::size_t i = 0; i < cand.size(); ++i) {
        const std::size_t k = cluster_of[i];
        if (proposes[k] != 0 && !internal::coincident(foot[k], cand[i], cand[i])) {
            moved[k] = q[k];
        }
    }
    std::vector<std::size_t> group(m, 0);
    for (;;) {
        std::vector<std::size_t> grep = cluster_points(moved);
        // The same P/piece separation as the first cluster. A later
        // regroup must not put an offset vertex back onto a source
        // vertex that is only within GEOMETRIC_EPS of it.
        for (std::size_t k = 0; k < m; ++k) {
            if (in_op[k][0] != 0) {
                continue;
            }
            const std::size_t r = grep[k];
            bool mixed_p = false;
            bool exact_p = false;
            for (std::size_t j = 0; j < m; ++j) {
                if (!detail::charge_work()) {
                    return false;
                }
                if (grep[j] != r || in_op[j][0] == 0) {
                    continue;
                }
                mixed_p = true;
                if (moved[k].exact_equal(moved[j])) {
                    exact_p = true;
                    break;
                }
            }
            if (mixed_p && !exact_p) {
                grep[k] = k;
            }
        }
        for (std::size_t k = 0; k < m; ++k) {
            if (in_op[k][0] != 0 || grep[k] != k) {
                continue;
            }
            for (std::size_t j = 0; j < m; ++j) {
                if (!detail::charge_work()) {
                    return false;
                }
                if (j == k || in_op[j][0] != 0 || grep[j] == k) {
                    continue;
                }
                if (grep[j] != j) {
                    continue;
                }
                if (internal::coincident(moved[k], moved[j], moved[j])) {
                    grep[k] = j;
                    break;
                }
            }
        }
        std::vector<char> bad(m, 0);
        for (std::size_t i = 0; i < cand.size(); ++i) {
            const std::size_t r = grep[cluster_of[i]];
            if (!internal::coincident(moved[r], cand[i], cand[i])) {
                bad[r] = 1;
            }
        }
        bool any = false;
        for (std::size_t k = 0; k < m; ++k) {
            if (bad[grep[k]] != 0 && !moved[k].exact_equal(q[k])) {
                moved[k] = q[k];
                any = true;
            }
        }
        if (!any) {
            group = grep;
            break;
        }
    }
    std::vector<std::size_t> reps;
    for (std::size_t k = 0; k < m; ++k) {
        if (group[k] == k) {
            reps.push_back(k);
        }
    }
    std::sort(reps.begin(), reps.end(),
              [&](std::size_t a, std::size_t b) { return lex_less(moved[a], moved[b]); });
    std::vector<std::size_t> node_of_rep(m, 0);
    g.nodes.clear();
    for (const std::size_t r : reps) {
        node_of_rep[r] = g.nodes.size();
        if (!detail::charge_work()) {
            return false;
        }
        g.nodes.push_back(moved[r]);
    }
    std::vector<std::size_t> node_of(cand.size(), 0);
    for (std::size_t i = 0; i < cand.size(); ++i) {
        node_of[i] = node_of_rep[group[cluster_of[i]]];
    }
    std::vector<std::pair<std::size_t, std::size_t>> spans;
    std::vector<std::size_t> span_first;
    std::vector<std::size_t> span_count;
    for (std::size_t r = 0; r < rings.size(); ++r) {
        span_first.push_back(spans.size());
        std::size_t count = 0;
        for (std::size_t i = 0; i < ring_count[r]; ++i) {
            const std::size_t a = node_of[ring_first[r] + i];
            const std::size_t b = node_of[ring_first[r] + (i + 1) % ring_count[r]];
            if (a != b) {
                spans.emplace_back(a, b);
                ++count;
            }
        }
        span_count.push_back(count);
    }
    std::vector<Point2D> hits;
    std::vector<Point2D> input_hits;
    struct NearCross {
        Point2D hit{};
        Point2D ends[4]{};
    };
    std::vector<NearCross> near_crosses;
    // A proper crossing of two input edges stays a node when the only
    // nearby vertices are the endpoints of those two edges. ChannelNeck
    // square cuts cross 5e-7 from their stored tips; merging that
    // crossing into a tip changes the locked chamfer point.
    for (std::size_t r = 0; r < rings.size(); ++r) {
        for (std::size_t i = 0; i < ring_count[r]; ++i) {
            const Point2D& a1 = cand[ring_first[r] + i];
            const Point2D& a2 = cand[ring_first[r] + (i + 1) % ring_count[r]];
            for (std::size_t s = r + 1; s < rings.size(); ++s) {
                for (std::size_t j = 0; j < ring_count[s]; ++j) {
                    if (!detail::charge_work()) {
                        return false;
                    }
                    const Point2D& b1 = cand[ring_first[s] + j];
                    const Point2D& b2 = cand[ring_first[s] + (j + 1) % ring_count[s]];
                    if (segments_apart(a1, a2, b1, b2)) {
                        continue;
                    }
                    Point2D hit{};
                    if (!proper_crossing(a1, a2, b1, b2, hit)) {
                        continue;
                    }
                    bool exact = false;
                    bool foreign = false;
                    for (const Point2D& node : g.nodes) {
                        if (!detail::charge_work()) {
                            return false;
                        }
                        if (node.exact_equal(hit)) {
                            exact = true;
                            break;
                        }
                        if (!internal::coincident(hit, node, node)) {
                            continue;
                        }
                        const bool on_edge =
                            node.exact_equal(a1) || node.exact_equal(a2) ||
                            node.exact_equal(b1) || node.exact_equal(b2) ||
                            internal::coincident(node, a1, a1) ||
                            internal::coincident(node, a2, a2) ||
                            internal::coincident(node, b1, b1) ||
                            internal::coincident(node, b2, b2);
                        if (!on_edge) {
                            foreign = true;
                            break;
                        }
                    }
                    const bool end_a = internal::coincident(hit, a1, a1) ||
                                       internal::coincident(hit, a2, a2);
                    const bool end_b = internal::coincident(hit, b1, b1) ||
                                       internal::coincident(hit, b2, b2);
                    if (keep_near_crossings && !exact && !foreign && end_a && end_b) {
                        input_hits.push_back(hit);
                        near_crosses.push_back(NearCross{hit, {a1, a2, b1, b2}});
                    }
                }
            }
        }
    }
    for (std::size_t i = 0; i < spans.size(); ++i) {
        for (std::size_t j = i + 1; j < spans.size(); ++j) {
            if (!detail::charge_work()) {
                return false;
            }
            if (spans[i].first == spans[j].first || spans[i].first == spans[j].second ||
                spans[i].second == spans[j].first || spans[i].second == spans[j].second) {
                continue;
            }
            Point2D hit{};
            if (segments_apart(g.nodes[spans[i].first], g.nodes[spans[i].second],
                               g.nodes[spans[j].first], g.nodes[spans[j].second])) {
                continue;
            }
            if (proper_crossing(g.nodes[spans[i].first], g.nodes[spans[i].second],
                                g.nodes[spans[j].first], g.nodes[spans[j].second], hit)) {
                if (node_near(g, hit) == g.nodes.size()) {
                    if (detail::budget_exceeded()) {
                        return false;
                    }
                    hits.push_back(hit);
                }
            }
        }
    }
    const auto add_hits = [&](const std::vector<Point2D>& src_hits, bool exact_only) {
        if (src_hits.empty()) {
            return true;
        }
        const std::vector<std::size_t> hrep = cluster_points(src_hits);
        std::vector<std::size_t> hreps;
        for (std::size_t h = 0; h < src_hits.size(); ++h) {
            if (hrep[h] == h) {
                hreps.push_back(h);
            }
        }
        std::sort(hreps.begin(), hreps.end(),
                  [&](std::size_t a, std::size_t b) { return lex_less(src_hits[a], src_hits[b]); });
        for (const std::size_t h : hreps) {
            bool have = false;
            if (exact_only) {
                for (const Point2D& node : g.nodes) {
                    if (node.exact_equal(src_hits[h])) {
                        have = true;
                        break;
                    }
                }
            } else {
                have = node_near(g, src_hits[h]) != g.nodes.size();
                if (detail::budget_exceeded()) {
                    return false;
                }
            }
            if (have) {
                continue;
            }
            if (!detail::charge_work()) {
                return false;
            }
            g.nodes.push_back(src_hits[h]);
        }
        return true;
    };
    if (!add_hits(input_hits, true) || !add_hits(hits, false)) {
        return false;
    }
    // The stored tips of the two cuts sit within GEOMETRIC_EPS of their
    // crossing. Leaving all three as nodes makes a needle whose material
    // sides are not stable at a large shift. Move those endpoints onto
    // the crossing and keep one node.
    if (!near_crosses.empty()) {
        for (const NearCross& nc : near_crosses) {
            for (Point2D& node : g.nodes) {
                if (node.exact_equal(nc.hit) || !internal::coincident(node, nc.hit, nc.hit)) {
                    continue;
                }
                bool endpoint = false;
                for (const Point2D& end : nc.ends) {
                    if (node.exact_equal(end) || internal::coincident(node, end, end)) {
                        endpoint = true;
                        break;
                    }
                }
                if (endpoint) {
                    node = nc.hit;
                }
            }
        }
        std::vector<std::size_t> remap(g.nodes.size(), 0);
        std::vector<Point2D> uniq;
        for (std::size_t n = 0; n < g.nodes.size(); ++n) {
            std::size_t found = uniq.size();
            for (std::size_t u = 0; u < uniq.size(); ++u) {
                if (uniq[u].exact_equal(g.nodes[n])) {
                    found = u;
                    break;
                }
            }
            if (found == uniq.size()) {
                uniq.push_back(g.nodes[n]);
            }
            remap[n] = found;
        }
        g.nodes.swap(uniq);
        for (auto& span : spans) {
            span.first = remap[span.first];
            span.second = remap[span.second];
        }
    }
    split_edges_at_nodes(g, spans);
    g.arranged.clear();
    for (std::size_t r = 0; r < rings.size(); ++r) {
        std::vector<Point2D> verts;
        for (std::size_t s = 0; s < span_count[r]; ++s) {
            const auto& span = spans[span_first[r] + s];
            const Point2D& a = g.nodes[span.first];
            const Point2D& b = g.nodes[span.second];
            const Point2D d = b - a;
            std::vector<std::pair<double, std::size_t>> along;
            along.emplace_back(0.0, span.first);
            along.emplace_back(d.dot(d), span.second);
            for (std::size_t n = 0; n < g.nodes.size(); ++n) {
                if (!detail::charge_work()) {
                    return false;
                }
                if (n == span.first || n == span.second) {
                    continue;
                }
                if (point_outside_segment_box(g.nodes[n], a, b)) {
                    continue;
                }
                if (internal::coincident(g.nodes[n], a, b)) {
                    along.emplace_back((g.nodes[n] - a).dot(d), n);
                }
            }
            std::sort(along.begin(), along.end(), [](const auto& x, const auto& y) {
                if (x.first < y.first) {
                    return true;
                }
                if (y.first < x.first) {
                    return false;
                }
                return x.second < y.second;
            });
            for (std::size_t k = 0; k + 1 < along.size(); ++k) {
                const Point2D& p = g.nodes[along[k].second];
                if (verts.empty() || !verts.back().exact_equal(p)) {
                    verts.push_back(p);
                }
            }
        }
        if (verts.size() > 1 && verts.front().exact_equal(verts.back())) {
            verts.pop_back();
        }
        if (verts.size() < 3) {
            return false;
        }
        g.arranged.emplace_back(std::move(verts));
    }
    return !detail::budget_exceeded() && !g.nodes.empty() && !g.edges.empty() &&
           g.arranged.size() == rings.size();
}

struct Half {
    std::size_t from = 0;
    std::size_t to = 0;
    std::size_t twin = 0;
};

[[nodiscard]] double heading(const Point2D& a, const Point2D& b) noexcept {
    return math::atan2(b.y - a.y, b.x - a.x);
}

[[nodiscard]] bool build_halves(const Graph& g, std::vector<Half>& halves) {
    halves.clear();
    halves.reserve(g.edges.size() * 2);
    for (const auto& e : g.edges) {
        const std::size_t i = halves.size();
        halves.push_back(Half{e.first, e.second, i + 1});
        halves.push_back(Half{e.second, e.first, i});
    }
    return !halves.empty();
}

[[nodiscard]] bool drop_thin(const std::vector<Point2D>& loop) noexcept {
    if (loop.size() < 3) {
        return true;
    }
    return detail::thinner_than_width_cut(loop);
}

void split_repeated_nodes(std::vector<std::size_t> cycle,
                          std::vector<std::vector<std::size_t>>& out) {
    std::vector<std::vector<std::size_t>> pending;
    pending.push_back(std::move(cycle));
    while (!pending.empty()) {
        std::vector<std::size_t> cur = std::move(pending.back());
        pending.pop_back();
        std::size_t ia = cur.size();
        std::size_t ib = cur.size();
        for (std::size_t j = 0; j < cur.size() && ia == cur.size(); ++j) {
            for (std::size_t k = 0; k < j; ++k) {
                if (cur[k] == cur[j]) {
                    ia = k;
                    ib = j;
                    break;
                }
            }
        }
        if (ia == cur.size()) {
            if (cur.size() >= 3) {
                out.push_back(std::move(cur));
            }
            continue;
        }
        std::vector<std::size_t> between(cur.begin() + static_cast<std::ptrdiff_t>(ia),
                                         cur.begin() + static_cast<std::ptrdiff_t>(ib));
        std::vector<std::size_t> rest(cur.begin(), cur.begin() + static_cast<std::ptrdiff_t>(ia));
        rest.insert(rest.end(), cur.begin() + static_cast<std::ptrdiff_t>(ib), cur.end());
        pending.push_back(std::move(between));
        pending.push_back(std::move(rest));
    }
}

// A vertex that lies on the segment between its neighbours only splits a
// straight run. The arrangement resolves nodes within GEOMETRIC_EPS, so
// that vertex is removed even when the stored cross product is not zero.
void drop_needle_tips(std::vector<Point2D>& loop) {
    const double close = 2.0 * policy::GEOMETRIC_EPS;
    bool changed = true;
    while (changed && loop.size() > 3) {
        changed = false;
        const std::size_t m = loop.size();
        std::vector<char> drop(m, 0);
        for (std::size_t i = 0; i < m; ++i) {
            const Point2D& a = loop[(i + m - 1) % m];
            const Point2D& b = loop[i];
            const Point2D& c = loop[(i + 1) % m];
            const double chord = (c - a).length();
            if (!internal::coincident(b, a, c) || !(chord > close)) {
                continue;
            }
            const bool near_a = (b - a).length() <= close;
            const bool near_c = (c - b).length() <= close;
            // Only a needle tip beside a crossing: the close neighbour
            // itself has two close neighbours. Two stored tips 1e-6 apart
            // with no crossing between them stay, so the chamfer remains.
            if (near_a == near_c) {
                continue;
            }
            const std::size_t close_i = near_a ? (i + m - 1) % m : (i + 1) % m;
            const Point2D& ca = loop[(close_i + m - 1) % m];
            const Point2D& cc = loop[(close_i + 1) % m];
            if (!((loop[close_i] - ca).length() <= close &&
                  (cc - loop[close_i]).length() <= close)) {
                continue;
            }
            drop[i] = 1;
        }
        std::vector<Point2D> kept;
        kept.reserve(m);
        for (std::size_t i = 0; i < m; ++i) {
            if (drop[i] == 0) {
                kept.push_back(loop[i]);
            } else {
                changed = true;
            }
        }
        if (kept.size() < 3) {
            break;
        }
        loop.swap(kept);
    }
}

void drop_pass_through(std::vector<Point2D>& loop) {
    std::size_t i = 0;
    while (loop.size() > 3 && i < loop.size()) {
        const std::size_t m = loop.size();
        const Point2D& a = loop[(i + m - 1) % m];
        const Point2D& b = loop[i];
        const Point2D& c = loop[(i + 1) % m];
        const Point2D u = b - a;
        const Point2D v = c - b;
        const double path = u.length() + v.length();
        const double chord = (c - a).length();
        if (internal::coincident(b, a, c) && u.dot(v) > 0.0 &&
            path <= chord + 16.0 * std::numeric_limits<double>::epsilon() * std::max(path, chord)) {
            loop.erase(loop.begin() + static_cast<std::ptrdiff_t>(i));
            i = i == 0 ? 0 : i - 1;
            continue;
        }
        ++i;
    }
}

[[nodiscard]] bool edges_cross_open(const Point2D& a, const Point2D& b, const Point2D& c,
                                    const Point2D& d) noexcept {
    Point2D hit{};
    return proper_crossing(a, b, c, d, hit);
}

[[nodiscard]] bool chord_is_clear(const std::vector<Point2D>& kept, std::size_t ia,
                                  std::size_t ib) noexcept {
    const Point2D& a = kept[ia];
    const Point2D& b = kept[ib];
    const std::size_t n = kept.size();
    for (std::size_t k = 0; k < n; ++k) {
        if (k != ia && k != ib && internal::coincident(kept[k], a, b)) {
            return false;
        }
        const std::size_t k2 = (k + 1) % n;
        if (k == ia || k == ib || k2 == ia || k2 == ib) {
            continue;
        }
        if (edges_cross_open(a, b, kept[k], kept[k2])) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] double part_twice_area(const std::vector<Point2D>& part) noexcept {
    const Point2D& o = part.front();
    double twice = 0.0;
    for (std::size_t k = 1; k + 1 < part.size(); ++k) {
        const Point2D a = part[k] - o;
        const Point2D b = part[k + 1] - o;
        twice += a.x * b.y - a.y * b.x;
    }
    return twice;
}

// Cut a needle no wider than 2*GEOMETRIC_EPS that hangs on a chord of
// that width, the same cut the polygon boolean applies to a traced loop.
void cut_thin_parts(std::vector<Point2D>& loop) {
    bool changed = true;
    while (changed && loop.size() > 3) {
        changed = false;
        const std::size_t m = loop.size();
        const double cut = 2.0 * policy::GEOMETRIC_EPS + detail::placement_ulp(loop);
        std::vector<std::pair<std::size_t, std::size_t>> pairs;
        for (std::size_t i = 0; i < m; ++i) {
            for (std::size_t j = i + 1; j < m; ++j) {
                if (!detail::charge_work()) {
                    return;
                }
                if (j == i + 1 || (i == 0 && j == m - 1)) {
                    continue;
                }
                if ((loop[j] - loop[i]).length_sq() > cut * cut) {
                    continue;
                }
                pairs.emplace_back(i, j);
            }
        }
        for (const auto& [i, j] : pairs) {
            std::vector<Point2D> inner(loop.begin() + static_cast<std::ptrdiff_t>(i),
                                       loop.begin() + static_cast<std::ptrdiff_t>(j) + 1);
            std::vector<Point2D> outer(loop.begin(),
                                       loop.begin() + static_cast<std::ptrdiff_t>(i) + 1);
            outer.insert(outer.end(), loop.begin() + static_cast<std::ptrdiff_t>(j), loop.end());
            const bool inner_thin = drop_thin(inner);
            const bool outer_thin = drop_thin(outer);
            if (inner_thin == outer_thin) {
                continue;
            }
            if (part_twice_area(inner_thin ? inner : outer) < 0.0) {
                continue;
            }
            if (inner_thin) {
                if (!chord_is_clear(outer, i, i + 1)) {
                    continue;
                }
                loop.erase(loop.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                           loop.begin() + static_cast<std::ptrdiff_t>(j));
            } else {
                if (!chord_is_clear(inner, 0, inner.size() - 1)) {
                    continue;
                }
                std::vector<Point2D> kept(loop.begin() + static_cast<std::ptrdiff_t>(i),
                                          loop.begin() + static_cast<std::ptrdiff_t>(j) + 1);
                loop.swap(kept);
            }
            changed = true;
            break;
        }
    }
}

void set_arrange_fail(OffsetConstructionStats& stats) {
    stats.fail_reason = 20 + static_cast<int>(detail::budget_exceeded()
                                                  ? KernelError::WorkBudgetExceeded
                                                  : KernelError::BooleanTopologyError);
}

// One arrangement of P and every strip/corner piece. Inset material is
// fill(P) minus the union of the pieces. Outset material is fill(P) union
// that union. offset_rings cannot represent a hole, so a hole empties the
// list.
bool arrange_parts(const Polygon2D& ring, const std::vector<std::vector<Point2D>>& pieces,
                   bool inset, std::vector<Polygon2D>& parts, OffsetConstructionStats& stats,
                   bool keep_near_crossings) {
    parts.clear();
    Graph g;
    if (!build_graph(ring, pieces, g, keep_near_crossings)) {
        set_arrange_fail(stats);
        return false;
    }
    std::vector<Half> halves;
    if (!build_halves(g, halves)) {
        set_arrange_fail(stats);
        return false;
    }
    std::vector<char> keep(halves.size(), 0);
    std::vector<std::vector<std::size_t>> boundary(g.nodes.size());
    std::vector<std::vector<Point2D>> arranged_pieces;
    arranged_pieces.reserve(g.arranged.size() - 1);
    for (std::size_t p = 1; p < g.arranged.size(); ++p) {
        arranged_pieces.push_back(g.arranged[p].vertices);
    }
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const Point2D& from = g.nodes[halves[i].from];
        const Point2D& to = g.nodes[halves[i].to];
        const bool left = offset_material(g.arranged[0], arranged_pieces, inset, from, to, true);
        const bool right = offset_material(g.arranged[0], arranged_pieces, inset, from, to, false);
        if (left != right && left) {
            keep[i] = 1;
            boundary[halves[i].from].push_back(i);
        }
        if (detail::budget_exceeded()) {
            set_arrange_fail(stats);
            return false;
        }
    }
    for (std::size_t n = 0; n < boundary.size(); ++n) {
        auto& edges = boundary[n];
        std::sort(edges.begin(), edges.end(), [&](std::size_t x, std::size_t y) {
            const double hx = heading(g.nodes[n], g.nodes[halves[x].to]);
            const double hy = heading(g.nodes[n], g.nodes[halves[y].to]);
            if (hx < hy) {
                return true;
            }
            if (hy < hx) {
                return false;
            }
            return x < y;
        });
    }
    std::vector<std::size_t> next(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0) {
            continue;
        }
        const auto& edges = boundary[halves[i].to];
        if (edges.empty()) {
            set_arrange_fail(stats);
            return false;
        }
        const double back = heading(g.nodes[halves[i].to], g.nodes[halves[i].from]);
        std::size_t best = edges.size() - 1;
        for (std::size_t t = 0; t < edges.size(); ++t) {
            const double hdg = heading(g.nodes[halves[i].to], g.nodes[halves[edges[t]].to]);
            if (back < hdg) {
                best = (t + edges.size() - 1) % edges.size();
                break;
            }
        }
        next[i] = edges[best];
    }

    std::vector<char> used(halves.size(), 0);
    std::vector<std::vector<Point2D>> loops;
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0 || used[i] != 0) {
            continue;
        }
        std::vector<std::size_t> cycle;
        std::size_t h = i;
        bool closed = false;
        for (std::size_t step = 0; step <= halves.size(); ++step) {
            used[h] = 1;
            cycle.push_back(halves[h].from);
            h = next[h];
            if (h == i) {
                closed = true;
                break;
            }
        }
        if (!closed || cycle.size() < 3) {
            set_arrange_fail(stats);
            return false;
        }
        std::vector<std::vector<std::size_t>> simple;
        split_repeated_nodes(std::move(cycle), simple);
        for (const std::vector<std::size_t>& nodes : simple) {
            std::vector<Point2D> loop;
            loop.reserve(nodes.size());
            for (const std::size_t n : nodes) {
                loop.push_back(g.nodes[n]);
            }
            drop_needle_tips(loop);
            cut_thin_parts(loop);
            drop_pass_through(loop);
            loops.push_back(std::move(loop));
        }
    }
    if (detail::budget_exceeded()) {
        set_arrange_fail(stats);
        return false;
    }

    std::vector<Polygon2D> outers;
    int holes = 0;
    for (std::vector<Point2D>& loop : loops) {
        if (drop_thin(loop)) {
            continue;
        }
        if (Geometry::signed_area(loop) > 0.0) {
            Polygon2D outer(loop);
            if (!outer.is_ccw()) {
                outer.ensure_ccw();
            }
            outers.push_back(std::move(outer));
        } else {
            ++holes;
        }
    }
    if (holes != 0) {
        if (inset) {
            stats.inset_holes = holes;
            stats.fail_reason = 4;
        } else {
            stats.outset_holes = holes;
            stats.fail_reason = 6;
        }
        return false;
    }
    if (!inset && outers.size() != 1) {
        stats.fail_reason = 5;
        return false;
    }
    parts = std::move(outers);
    return true;
}

// Removes vertices on the exact line through their neighbours, between
// them: the cross product is exactly zero and the dot product of the two
// edges is positive. Such a vertex encloses no area; the boolean leaves
// one wherever a node of another operand lies on a straight run.
void drop_exactly_collinear(Polygon2D& ring) {
    std::vector<Point2D>& v = ring.vertices;
    std::size_t i = 0;
    while (v.size() > 3 && i < v.size()) {
        const std::size_t m = v.size();
        const Point2D& a = v[(i + m - 1) % m];
        const Point2D& b = v[i];
        const Point2D& c = v[(i + 1) % m];
        const Point2D in = b - a;
        const Point2D out = c - b;
        const double turn = in.cross(out);
        if (!(turn < 0.0) && !(turn > 0.0) && in.dot(out) > 0.0) {
            v.erase(v.begin() + static_cast<std::ptrdiff_t>(i));
            i = i == 0 ? 0 : i - 1;
            continue;
        }
        ++i;
    }
}

// A shifted line that a ring edge AB lies on: parallel, same direction,
// both endpoints within band of the line. gap is how far AB stays outside
// the source span, piece the clamped span parameter of A.
struct OnLine {
    int index = -1;
    double gap = 0.0;
    double start_miss = 0.0;
    double piece = 0.0;
};

std::vector<OnLine> lines_under_edge(const std::vector<OffsetLine>& lines, const Point2D& A,
                                     const Point2D& B, double band) {
    std::vector<OnLine> hits;
    const Point2D u = (B - A) / (B - A).length();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const Point2D sd = lines[i].b - lines[i].a;
        const double sl = sd.length();
        const Point2D su = sd / sl;
        if (!(u.dot(su) > 0.0) || std::abs(u.cross(su)) > policy::PARALLEL_REL_TOL) {
            continue;
        }
        const double da = std::abs((A - lines[i].p1).dot(lines[i].normal));
        const double db = std::abs((B - lines[i].p1).dot(lines[i].normal));
        if (da > band || db > band) {
            continue;
        }
        const double tA = (A - lines[i].a).dot(su);
        const double tB = (B - lines[i].a).dot(su);
        const double lo = std::min(tA, tB);
        const double hi = std::max(tA, tB);
        OnLine hit;
        hit.index = static_cast<int>(i);
        hit.gap = hi < 0.0 ? -hi : (lo > sl ? lo - sl : 0.0);
        const double on = std::min(std::max(tA, 0.0), sl);
        hit.start_miss = std::abs(tA - on);
        hit.piece = on;
        hits.push_back(hit);
    }
    return hits;
}

// Source edges a ring touches, and the lowest of them with the piece of
// that edge nearest its start.
struct RingOwner {
    std::vector<char> seen;
    int min_tag = std::numeric_limits<int>::max();
    double min_t = 0.0;
};

void note_owner(RingOwner& owner, int index, double piece) {
    owner.seen[static_cast<std::size_t>(index)] = 1;
    if (index < owner.min_tag || (index == owner.min_tag && piece < owner.min_t)) {
        owner.min_tag = index;
        owner.min_t = piece;
    }
}

// Source edge of one ring edge. An edge over a source span takes the line
// whose span starts nearest A. An edge past every span is the extension
// of the nearest source edge; a tie takes the lowest index.
int tag_ring_edge(const std::vector<OnLine>& hits, double band, RingOwner& owner) {
    int tag = -1;
    double start_miss = 0.0;
    for (const OnLine& hit : hits) {
        if (hit.gap > band) {
            continue;
        }
        note_owner(owner, hit.index, hit.piece);
        if (tag < 0 || hit.start_miss < start_miss) {
            start_miss = hit.start_miss;
            tag = hit.index;
        }
    }
    if (tag >= 0) {
        return tag;
    }
    double best_gap = 0.0;
    for (const OnLine& hit : hits) {
        const bool closer = tag < 0 || hit.gap < best_gap - band;
        const bool tie = tag >= 0 && !(hit.gap > best_gap + band) && hit.index < tag;
        if (closer || tie) {
            tag = hit.index;
            best_gap = hit.gap;
        }
    }
    if (tag >= 0) {
        note_owner(owner, tag, 0.0);
    }
    return tag;
}

// The source edge after the first run start: the first seen edge whose
// predecessor is unseen, then the next seen edge after it. -1 when every
// or no edge is seen.
int run_successor(const std::vector<char>& seen) {
    const std::size_t n = seen.size();
    for (std::size_t t = 0; t < n; ++t) {
        if (seen[t] == 0 || seen[(t + n - 1) % n] != 0) {
            continue;
        }
        for (std::size_t step = 1; step <= n; ++step) {
            if (seen[(t + step) % n] != 0) {
                return static_cast<int>((t + step) % n);
            }
        }
    }
    return -1;
}

struct TaggedRing {
    Polygon2D ring;
    int min_tag = 0;
    double min_t = 0.0;
};

// Starts the ring at the first edge of the source edge that follows the
// first run start, the rotation offset() uses for a collapsed ring, and
// records the lowest source edge the ring owns for the ring order.
TaggedRing tag_and_rotate(const Polygon2D& ring_src, const std::vector<OffsetLine>& lines,
                          Polygon2D ring) {
    const std::size_t m = ring.size();
    const double band = std::max(construction_slack(ring, ring_src), policy::GEOMETRIC_EPS);
    RingOwner owner;
    owner.seen.assign(lines.size(), 0);
    std::vector<int> tag(m, -1);
    for (std::size_t e = 0; e < m; ++e) {
        const Point2D& A = ring[e];
        const Point2D& B = ring[(e + 1) % m];
        if ((B - A).length() > band) {
            tag[e] = tag_ring_edge(lines_under_edge(lines, A, B, band), band, owner);
        }
    }
    const int succ = run_successor(owner.seen);
    for (std::size_t i = 0; succ >= 0 && i < m; ++i) {
        if (tag[i] == succ && tag[(i + m - 1) % m] != succ) {
            std::rotate(ring.vertices.begin(),
                        ring.vertices.begin() + static_cast<std::ptrdiff_t>(i), ring.vertices.end());
            break;
        }
    }
    TaggedRing out;
    out.ring = std::move(ring);
    out.min_tag = owner.min_tag == std::numeric_limits<int>::max() ? 0 : owner.min_tag;
    out.min_t = owner.min_tag == std::numeric_limits<int>::max() ? 0.0 : owner.min_t;
    return out;
}

bool ring_order(const TaggedRing& a, const TaggedRing& b) {
    if (a.min_tag != b.min_tag) {
        return a.min_tag < b.min_tag;
    }
    if (a.min_t < b.min_t || b.min_t < a.min_t) {
        return a.min_t < b.min_t;
    }
    if (a.ring[0].x < b.ring[0].x || b.ring[0].x < a.ring[0].x) {
        return a.ring[0].x < b.ring[0].x;
    }
    return a.ring[0].y < b.ring[0].y;
}

std::vector<Polygon2D> offset_rings_by_boolean(const Polygon2D& src, double distance,
                                               double miter_limit,
                                               OffsetConstructionStats* stats_out) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);
    OffsetConstructionStats local_stats;
    OffsetConstructionStats& stats = stats_out != nullptr ? *stats_out : local_stats;
    stats = OffsetConstructionStats{};
    if (!std::isfinite(distance) || !(std::abs(distance) > policy::GEOMETRIC_EPS)) {
        stats.fail_reason = 1;
        return {};
    }
    const Polygon2D ring = construction_ring(src);
    if (ring.size() < 3) {
        stats.fail_reason = 1;
        return {};
    }
    // The construction is defined for a simple ring P only: P minus the
    // pieces, or P union the pieces, is a region only when P is one, and
    // the corner pieces are attached by the turn at each vertex, which
    // describes the boundary only when it does not cross or touch itself.
    // A valid source that is not simple (for example an edge one to three
    // GEOMETRIC_EPS long that folds back at a convex corner, so that its
    // two neighbours cross) has no construction result: the list is empty,
    // as offset() is.
    const std::size_t simple_n = ring.size();
    if (simple_n >= 2 && !detail::charge_work(simple_n * (simple_n - 1) / 2)) {
        stats.fail_reason = 20 + static_cast<int>(KernelError::WorkBudgetExceeded);
        return {};
    }
    if (!ring.is_simple()) {
        stats.fail_reason = 2;
        return {};
    }
    const std::vector<OffsetLine> lines = offset_lines(ring, distance);
    std::vector<std::vector<Point2D>> pieces;
    if (!construction_pieces(ring, lines, distance, miter_limit, pieces)) {
        stats.fail_reason = 3;
        return {};
    }
    const bool was_ccw = src.is_ccw();
    const auto build_checked = [&](bool keep_near_crossings, std::vector<Polygon2D>& rings,
                                   int& check) {
        rings.clear();
        check = -1;
        stats = OffsetConstructionStats{};
        std::vector<Polygon2D> parts;
        if (!arrange_parts(ring, pieces, distance > 0.0, parts, stats, keep_near_crossings)) {
            return false;
        }
        std::vector<TaggedRing> tagged;
        tagged.reserve(parts.size());
        for (Polygon2D& part : parts) {
            drop_exactly_collinear(part);
            tagged.push_back(tag_and_rotate(ring, lines, std::move(part)));
        }
        // Rings that touch at one vertex can compare equal, and the input order is
        // deterministic, so a stable sort gives the same order with every standard library.
        std::stable_sort(tagged.begin(), tagged.end(), ring_order);
        rings.reserve(tagged.size());
        for (TaggedRing& item : tagged) {
            if (!was_ccw) {
                std::reverse(item.ring.vertices.begin(), item.ring.vertices.end());
            }
            rings.push_back(std::move(item.ring));
        }
        // The list is returned only when the exact output check against the
        // original source passes. A rejected list is empty, like every other
        // construction failure (offset_entity then sets DegeneratePolyline).
        check = check_offset_rings(src, distance, rings);
        return check == 0;
    };
    const auto misses_crossing = [&](const std::vector<Polygon2D>& rings) {
        std::vector<std::pair<Point2D, Point2D>> edges;
        for (std::size_t i = 0; i < ring.size(); ++i) {
            edges.emplace_back(ring[i], ring[(i + 1) % ring.size()]);
        }
        for (const std::vector<Point2D>& piece : pieces) {
            for (std::size_t i = 0; i < piece.size(); ++i) {
                edges.emplace_back(piece[i], piece[(i + 1) % piece.size()]);
            }
        }
        std::vector<Point2D> hits;
        for (std::size_t i = 0; i < edges.size(); ++i) {
            for (std::size_t j = i + 1; j < edges.size(); ++j) {
                if (segments_apart(edges[i].first, edges[i].second, edges[j].first,
                                   edges[j].second)) {
                    continue;
                }
                if (!detail::charge_work()) {
                    return false;
                }
                Point2D hit{};
                if (proper_crossing(edges[i].first, edges[i].second, edges[j].first,
                                    edges[j].second, hit)) {
                    hits.push_back(hit);
                }
            }
        }
        for (const Polygon2D& out : rings) {
            for (const Point2D& v : out.vertices) {
                for (const Point2D& hit : hits) {
                    if (!detail::charge_work()) {
                        return false;
                    }
                    if (internal::coincident(v, hit, hit) &&
                        (v - hit).length() > policy::CLEARANCE_SLACK) {
                        return true;
                    }
                }
            }
        }
        return false;
    };
    const auto budget_fail = [&]() {
        stats.fail_reason = 20 + static_cast<int>(KernelError::WorkBudgetExceeded);
        return std::vector<Polygon2D>{};
    };
    std::vector<Polygon2D> plain;
    std::vector<Polygon2D> kept;
    int plain_check = -1;
    int kept_check = -1;
    const bool plain_ok = build_checked(false, plain, plain_check);
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    if (plain_ok) {
        const bool missed = misses_crossing(plain);
        if (detail::budget_exceeded()) {
            return budget_fail();
        }
        if (!missed) {
            return plain;
        }
    }
    const bool kept_ok = build_checked(true, kept, kept_check);
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    if (kept_ok) {
        return kept;
    }
    if (plain_ok) {
        return plain;
    }
    if (plain_check > 0) {
        stats.fail_reason = 7;
        stats.check_failure = plain_check;
    }
    return {};
}

} // namespace detail

std::vector<Polygon2D> offset_rings(const Polygon2D& polygon, double distance, double miter_limit,
                                   KernelError* err) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);
    auto fail = [&](KernelError code) {
        if (err != nullptr) {
            *err = code;
        }
        return std::vector<Polygon2D>{};
    };
    const KernelError valid = polygon.validate();
    if (valid != KernelError::None) {
        return fail(valid);
    }
    if (!std::isfinite(distance) || !std::isfinite(miter_limit)) {
        return fail(KernelError::InvalidCoordinates);
    }
    if (miter_limit < 1.0) {
        return fail(KernelError::InvalidTolerance);
    }
    Polygon2D one = offset(polygon, distance, miter_limit);
    if (!one.empty()) {
        if (err != nullptr) {
            *err = KernelError::None;
        }
        return {std::move(one)};
    }
    // offset() is empty: every component of the one arrangement of P and
    // the strips and Y8 corner pieces (inset: P minus the pieces; outset:
    // P union the pieces).
    detail::OffsetConstructionStats stats;
    std::vector<Polygon2D> rings =
        detail::offset_rings_by_boolean(polygon, distance, miter_limit, &stats);
    if (detail::budget_exceeded()) {
        return fail(KernelError::WorkBudgetExceeded);
    }
    if (!rings.empty()) {
        if (err != nullptr) {
            *err = KernelError::None;
        }
        return rings;
    }
    if (stats.fail_reason == 2) {
        return fail(KernelError::SelfIntersectingPolygon);
    }
    if (stats.fail_reason >= 20) {
        return fail(static_cast<KernelError>(stats.fail_reason - 20));
    }
    if (stats.fail_reason == 0 || stats.fail_reason == 1) {
        return fail(KernelError::None);
    }
    return fail(KernelError::BooleanTopologyError);
}


} // namespace nscad::kernel
