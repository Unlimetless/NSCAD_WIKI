// OffsetRings.cpp - Multi-ring Polygon2D offset via boolean construction.
//
// Public entry points:
//   offset_rings                       - single-ring offset with boolean multi-ring fallback
//   detail::offset_rings_by_boolean    - constructs inset/outset rings from strips and corner pieces
//
// Internal steps / helpers (in file order):
//   detail::OffsetLine                 - oriented offset line for one source edge
//   detail::construction_slack         - conservative bounding-box slack for construction strips
//   detail::construction_ring          - clean CCW ring for boolean offset construction
//   detail::offset_lines               - builds OffsetLine list for each edge of ring
//   detail::corner_join                - miter/bevel corner piece between consecutive edges
//   detail::edge_piece                 - rectangular strip along one offset edge
//   detail::add_piece                  - validates and appends a construction piece
//   detail::run_piece                  - merged strip for a collinear run of edges
//   detail::EdgeRun                    - contiguous collinear edge run descriptor
//   detail::construction_pieces        - builds all strip and corner pieces for ring
//   detail::reach_bounds               - bounding box of a point list
//   detail::ccw_ring                   - ensures CCW orientation for boolean input
//   detail::subtract_piece             - subtracts an inset strip from candidate polygons
//   detail::OutsetRegion               - outer boundary and holes for outset union
//   detail::shrink_holes               - subtracts an outset strip from outset holes
//   detail::union_piece                - unions an outset strip into OutsetRegion
//   detail::inset_parts                - subtracts all inset pieces from source ring
//   detail::outset_parts               - unions all outset pieces onto source ring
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
#include "nscad/offset_rings.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/precision.hpp"
#include "nscad/polygon_boolean.hpp"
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

// Bounds grown by GEOMETRIC_EPS, the reach of the boolean's coincidence
// rule. A part outside them cannot be changed by the piece.
Bounds2D reach_bounds(const std::vector<Point2D>& pts) noexcept {
    Bounds2D box;
    for (const Point2D& p : pts) {
        box.expand(p);
    }
    box.expand(Point2D{box.min_pt.x - policy::GEOMETRIC_EPS, box.min_pt.y - policy::GEOMETRIC_EPS});
    box.expand(Point2D{box.max_pt.x + policy::GEOMETRIC_EPS, box.max_pt.y + policy::GEOMETRIC_EPS});
    return box;
}

Polygon2D ccw_ring(const Polygon2D& ring) {
    Polygon2D out = ring;
    if (!out.is_ccw()) {
        out.ensure_ccw();
    }
    return out;
}

// parts minus piece. Erosion by pieces that each touch the boundary of P
// leaves the complement connected, so a hole is a boolean defect.
bool subtract_piece(std::vector<Polygon2D>& parts, const std::vector<Point2D>& piece,
                    OffsetConstructionStats& stats) {
    const Bounds2D box = reach_bounds(piece);
    std::vector<Polygon2D> next;
    next.reserve(parts.size() + 1);
    for (Polygon2D& part : parts) {
        if (!part.bounds().intersects(box)) {
            next.push_back(std::move(part));
            continue;
        }
        const PolyBoolResult res = polygon_boolean(part.vertices, piece, PolygonBoolOp::Difference);
        if (res.error != KernelError::None) {
            stats.fail_reason = 20 + static_cast<int>(res.error);
            return false;
        }
        if (res.has_holes()) {
            ++stats.inset_holes;
            stats.fail_reason = 4;
            return false;
        }
        for (const PolygonWithHoles& shape : res.shapes) {
            next.push_back(ccw_ring(shape.outer));
        }
    }
    parts.swap(next);
    return true;
}

// Outset region: one outer ring and the holes it encloses.
struct OutsetRegion {
    Polygon2D outer;
    std::vector<Polygon2D> holes;
};

// region.holes minus piece. A piece touches P, so it cannot sit inside a
// hole; a hole of a hole is a boolean defect.
bool shrink_holes(OutsetRegion& region, const std::vector<Point2D>& piece,
                  OffsetConstructionStats& stats) {
    const Bounds2D box = reach_bounds(piece);
    std::vector<Polygon2D> next;
    next.reserve(region.holes.size());
    for (Polygon2D& hole : region.holes) {
        if (!hole.bounds().intersects(box)) {
            next.push_back(std::move(hole));
            continue;
        }
        const PolyBoolResult res = polygon_boolean(hole.vertices, piece, PolygonBoolOp::Difference);
        if (res.error != KernelError::None) {
            stats.fail_reason = 20 + static_cast<int>(res.error);
            return false;
        }
        if (res.has_holes()) {
            stats.fail_reason = 4;
            return false;
        }
        for (const PolygonWithHoles& shape : res.shapes) {
            next.push_back(ccw_ring(shape.outer));
        }
    }
    region.holes.swap(next);
    return true;
}

// region union piece. The piece shares its base edge with P, so the union
// is one shape. Its holes join the region's remaining holes.
bool union_piece(OutsetRegion& region, const std::vector<Point2D>& piece,
                 OffsetConstructionStats& stats) {
    if (!shrink_holes(region, piece, stats)) {
        return false;
    }
    const PolyBoolResult res = polygon_boolean(region.outer.vertices, piece, PolygonBoolOp::Union);
    if (res.error != KernelError::None) {
        stats.fail_reason = 20 + static_cast<int>(res.error);
        return false;
    }
    if (res.shapes.size() != 1) {
        stats.fail_reason = 5;
        return false;
    }
    region.outer = ccw_ring(res.shapes[0].outer);
    for (const Polygon2D& hole : res.shapes[0].holes) {
        region.holes.push_back(ccw_ring(hole));
    }
    return true;
}

bool inset_parts(const Polygon2D& ring, const std::vector<std::vector<Point2D>>& pieces,
                 std::vector<Polygon2D>& parts, OffsetConstructionStats& stats) {
    parts.clear();
    parts.push_back(ring);
    for (const std::vector<Point2D>& piece : pieces) {
        if (!subtract_piece(parts, piece, stats)) {
            return false;
        }
    }
    return true;
}

bool outset_parts(const Polygon2D& ring, const std::vector<std::vector<Point2D>>& pieces,
                  std::vector<Polygon2D>& parts, OffsetConstructionStats& stats) {
    OutsetRegion region{ring, {}};
    for (const std::vector<Point2D>& piece : pieces) {
        if (!union_piece(region, piece, stats)) {
            return false;
        }
    }
    if (!region.holes.empty()) {
        stats.outset_holes = static_cast<int>(region.holes.size());
        stats.fail_reason = 6;
        return false;
    }
    parts.assign(1, std::move(region.outer));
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
    std::vector<Polygon2D> parts;
    const bool built = distance > 0.0 ? inset_parts(ring, pieces, parts, stats)
                                      : outset_parts(ring, pieces, parts, stats);
    if (!built) {
        return {};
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
    const bool was_ccw = src.is_ccw();
    std::vector<Polygon2D> rings;
    rings.reserve(tagged.size());
    for (TaggedRing& item : tagged) {
        if (!was_ccw) {
            std::reverse(item.ring.vertices.begin(), item.ring.vertices.end());
        }
        rings.push_back(std::move(item.ring));
    }
    // Provisional construction: the clearance bound proven for one boolean
    // does not carry over the chain of booleans that builds the list, so
    // the list is returned only when the exact output check against the
    // original source passes. A rejected list is empty, like every other
    // construction failure (offset_entity then sets DegeneratePolyline).
    const int check = check_offset_rings(src, distance, rings);
    if (check != 0) {
        stats.fail_reason = 7;
        stats.check_failure = check;
        return {};
    }
    return rings;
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
    // offset() is empty: every component of the region the strips and Y8
    // corner pieces leave (inset) or form with P (outset).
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
