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
#include "internal/arrangement.hpp"
#include "internal/segment_sweep.hpp"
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

struct PieceBox {
    double min_x = 0.0;
    double max_x = 0.0;
    double min_y = 0.0;
    double max_y = 0.0;
    Point2D centre{};
    Point2D axis_u{1.0, 0.0};
    Point2D axis_v{0.0, 1.0};
    double half_u = 0.0;
    double half_v = 0.0;
    bool oriented = false;
};

[[nodiscard]] PieceBox piece_box(const std::vector<Point2D>& piece) noexcept {
    PieceBox box;
    if (piece.empty()) {
        return box;
    }
    box.min_x = box.max_x = piece[0].x;
    box.min_y = box.max_y = piece[0].y;
    std::size_t longest = 0;
    double longest_len = -1.0;
    for (std::size_t i = 0; i < piece.size(); ++i) {
        box.min_x = std::min(box.min_x, piece[i].x);
        box.max_x = std::max(box.max_x, piece[i].x);
        box.min_y = std::min(box.min_y, piece[i].y);
        box.max_y = std::max(box.max_y, piece[i].y);
        const double len = (piece[(i + 1) % piece.size()] - piece[i]).length();
        if (len > longest_len) {
            longest_len = len;
            longest = i;
        }
    }
    if (!(longest_len > 0.0) || piece.size() < 2) {
        return box;
    }
    const Point2D dir = piece[(longest + 1) % piece.size()] - piece[longest];
    box.axis_u = dir / longest_len;
    box.axis_v = Point2D{-box.axis_u.y, box.axis_u.x};
    double min_u = piece[0].dot(box.axis_u);
    double max_u = min_u;
    double min_v = piece[0].dot(box.axis_v);
    double max_v = min_v;
    for (const Point2D& q : piece) {
        const double u = q.dot(box.axis_u);
        const double v = q.dot(box.axis_v);
        min_u = std::min(min_u, u);
        max_u = std::max(max_u, u);
        min_v = std::min(min_v, v);
        max_v = std::max(max_v, v);
    }
    box.half_u = 0.5 * (max_u - min_u);
    box.half_v = 0.5 * (max_v - min_v);
    box.centre = box.axis_u * (0.5 * (min_u + max_u)) + box.axis_v * (0.5 * (min_v + max_v));
    box.oriented = std::isfinite(box.half_u) && std::isfinite(box.half_v) &&
                   std::isfinite(box.centre.x) && std::isfinite(box.centre.y);
    return box;
}

[[nodiscard]] bool point_outside_piece_box(const Point2D& p, const PieceBox& box) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    if (p.x < box.min_x - eps || p.x > box.max_x + eps || p.y < box.min_y - eps ||
        p.y > box.max_y + eps) {
        return true;
    }
    if (!box.oriented) {
        return false;
    }
    const Point2D d = p - box.centre;
    return std::abs(d.dot(box.axis_u)) > box.half_u + eps ||
           std::abs(d.dot(box.axis_v)) > box.half_v + eps;
}

struct OffsetSideIndex {
    arrangement::RingSideIndex source;
    std::vector<arrangement::RingSideIndex> pieces;
};

[[nodiscard]] OffsetSideIndex make_offset_index(const Polygon2D& ring,
                                                const std::vector<std::vector<Point2D>>& pieces) {
    OffsetSideIndex index;
    index.source = arrangement::RingSideIndex(ring.vertices);
    index.pieces.reserve(pieces.size());
    for (const std::vector<Point2D>& piece : pieces) {
        index.pieces.emplace_back(piece);
    }
    return index;
}

[[nodiscard]] bool piece_union_contains(const OffsetSideIndex& index,
                                        const std::vector<PieceBox>& boxes, const Point2D& p) noexcept {
    for (std::size_t i = 0; i < index.pieces.size(); ++i) {
        if (point_outside_piece_box(p, boxes[i])) {
            continue;
        }
        if (index.pieces[i].winding_at(p) != 0) {
            return true;
        }
        if (detail::budget_exceeded()) {
            return false;
        }
    }
    return false;
}

[[nodiscard]] bool offset_point_material(const OffsetSideIndex& index,
                                         const std::vector<PieceBox>& boxes, bool inset,
                                         const Point2D& p) noexcept {
    const bool in_p = index.source.winding_at(p) != 0;
    if (inset) {
        if (!in_p) {
            return false;
        }
        return !piece_union_contains(index, boxes, p);
    }
    if (in_p) {
        return true;
    }
    return piece_union_contains(index, boxes, p);
}

struct OffsetMaterialCtx {
    const OffsetSideIndex* index = nullptr;
    const std::vector<PieceBox>* boxes = nullptr;
    bool inset = false;
};

bool offset_face_material(void* ctx, const Point2D& sample) {
    const auto* material = static_cast<const OffsetMaterialCtx*>(ctx);
    if (material == nullptr || material->index == nullptr || material->boxes == nullptr) {
        return false;
    }
    return offset_point_material(*material->index, *material->boxes, material->inset, sample);
}

[[nodiscard]] bool drop_thin(const std::vector<Point2D>& loop) noexcept {
    if (loop.size() < 3) {
        return true;
    }
    return detail::thinner_than_width_cut(loop);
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
            if (!detail::charge_work()) {
                return;
            }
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
        if (!detail::charge_work()) {
            return;
        }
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
    std::vector<std::vector<Point2D>> rings;
    rings.push_back(ring.vertices);
    rings.insert(rings.end(), pieces.begin(), pieces.end());
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Offset;
    policy.keep_near_crossings = keep_near_crossings;
    policy.split_first_cluster = true;
    policy.no_snap_onto_first = true;
    policy.stay_parallel = true;
    policy.axis_straighten = true;
    policy.skip_zero_edges = true;
    policy.second_edge_snap = true;
    const arrangement::Graph g = arrangement::build(rings, policy);
    if (g.error != KernelError::None || g.nodes.empty() || g.edges.empty() ||
        g.arranged.size() != rings.size()) {
        set_arrange_fail(stats);
        return false;
    }
    std::vector<arrangement::Half> halves;
    if (!arrangement::build_halves(g, halves)) {
        set_arrange_fail(stats);
        return false;
    }
    std::vector<char> keep(halves.size(), 0);
    std::vector<std::vector<Point2D>> arranged_pieces;
    arranged_pieces.reserve(g.arranged.size() - 1);
    for (std::size_t p = 1; p < g.arranged.size(); ++p) {
        arranged_pieces.push_back(g.arranged[p]);
    }
    const Polygon2D arranged_p(g.arranged[0]);
    std::vector<PieceBox> piece_boxes;
    piece_boxes.reserve(arranged_pieces.size());
    for (const std::vector<Point2D>& piece : arranged_pieces) {
        piece_boxes.push_back(piece_box(piece));
    }
    const OffsetSideIndex side_index = make_offset_index(arranged_p, arranged_pieces);
    OffsetMaterialCtx material_ctx{&side_index, &piece_boxes, inset};
    if (!arrangement::classify_faces(g, halves, offset_face_material, &material_ctx, keep)) {
        set_arrange_fail(stats);
        return false;
    }
    std::vector<std::vector<Point2D>> loops;
    KernelError trace_error = KernelError::None;
    if (!arrangement::trace_selected_loops(g, halves, keep, loops, trace_error)) {
        set_arrange_fail(stats);
        return false;
    }
    for (std::vector<Point2D>& loop : loops) {
        drop_needle_tips(loop);
        arrangement::cut_thin_parts(loop);
        drop_pass_through(loop);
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
    if (!detail::charge_work()) {
        stats.fail_reason = 20 + static_cast<int>(KernelError::WorkBudgetExceeded);
        return {};
    }
    if (!ring.is_simple()) {
        stats.fail_reason = 2;
        return {};
    }
    // An inset of distance d is empty when d is at least half the shorter
    // side of the axis-aligned box: every interior point is at most that
    // far from the boundary. The construction pieces of such an inset
    // cover the ring and need not be arranged.
    if (distance > 0.0) {
        const Bounds2D box = ring.bounds();
        const double span = std::min(box.width(), box.height());
        if (box.is_empty() || !std::isfinite(span) || !(span > 0.0) || distance >= 0.5 * span) {
            return {};
        }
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
        std::vector<detail::SweepSegment> segs;
        segs.reserve(edges.size());
        for (std::size_t i = 0; i < edges.size(); ++i) {
            segs.push_back(detail::SweepSegment{edges[i].first, edges[i].second, i});
        }
        std::vector<std::pair<std::size_t, std::size_t>> cand;
        if (!detail::sweep_overlap_pairs(segs, 0.0, cand)) {
            return false;
        }
        for (const auto& pair : cand) {
            const std::size_t i = pair.first;
            const std::size_t j = pair.second;
            if (arrangement::segments_apart(edges[i].first, edges[i].second, edges[j].first,
                                            edges[j].second)) {
                continue;
            }
            if (!detail::charge_work()) {
                return false;
            }
            Point2D hit{};
            if (arrangement::proper_crossing(edges[i].first, edges[i].second, edges[j].first,
                                             edges[j].second, hit)) {
                hits.push_back(hit);
            }
        }
        std::vector<Point2D> out_pts;
        for (const Polygon2D& out : rings) {
            out_pts.insert(out_pts.end(), out.vertices.begin(), out.vertices.end());
        }
        std::vector<detail::SweepSegment> hit_segs;
        hit_segs.reserve(hits.size());
        for (std::size_t h = 0; h < hits.size(); ++h) {
            hit_segs.push_back(detail::SweepSegment{hits[h], hits[h], h});
        }
        std::vector<std::pair<std::size_t, std::size_t>> near;
        if (!detail::sweep_point_hits(out_pts, hit_segs, policy::GEOMETRIC_EPS, near)) {
            return false;
        }
        for (const auto& item : near) {
            if (item.first >= out_pts.size() || item.second >= hits.size()) {
                continue;
            }
            if (!detail::charge_work()) {
                return false;
            }
            const Point2D& v = out_pts[item.first];
            const Point2D& hit = hits[item.second];
            if (internal::coincident(v, hit, hit) &&
                (v - hit).length() > policy::CLEARANCE_SLACK) {
                return true;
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
