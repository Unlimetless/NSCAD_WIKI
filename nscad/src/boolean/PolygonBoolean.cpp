// PolygonBoolean.cpp - Analytical 2D CSG boolean operations (Union, Intersection, Difference, Xor).
//
// Public entry points:
//   polygon_boolean          - evaluates Union, Intersection, Difference, or Xor on two polygons
//
// Internal steps / helpers (in file order):
//   validate_span            - validates a vertex span as a Polygon2D
//   edges_cross              - true when two open segments properly cross
//   is_self_intersecting     - true when any two non-adjacent edges cross or touch
//   ray_crosses              - upward ray crossing test for segment a->b
//   ray_inside               - signed winding count for a point against a polygon
//   point_in_poly            - point-in-polygon test (-1 outside, 0 on boundary, 1 inside)
//   order_by_x               - vertex indices sorted by (x, y)
//   lex_less                 - strict lexicographic comparison on Point2D
//   cluster_points           - clusters points within GEOMETRIC_EPS without chaining
//   Arrangement              - planar arrangement of nodes, edges, and member lists
//   RingEdges                - directed edges of one operand ring
//   ring_edges               - builds RingEdges from node indices
//   snapped_position         - nearest point on another operand edge within GEOMETRIC_EPS
//   build_vertex_nodes       - creates non-coincident vertex nodes for both operands
//   edge_alive               - true when an edge connects two distinct nodes
//   has_member               - true when a node is already in an edge member list
//   add_coincident_members   - adds vertex nodes coincident with each edge
//   crossing_point           - computes crossing point from segment parameter
//   proper_crossing          - computes proper open-segment crossing point
//   canonical_crossing       - order-independent proper crossing of two segments
//   vertex_node_at           - finds a coincident vertex node for a crossing point
//   add_member               - appends a node to an edge member list
//   edge_chain               - ordered node chain along an edge
//   add_crossings            - computes and clusters all edge-edge crossings into nodes
//   order_members            - sorts edge members by projection along the edge
//   build_arrangement        - builds the complete planar Arrangement for S and C
//   Piece                    - routed sub-edge between two arrangement nodes
//   pieces_of                - extracts all routed Pieces for an operand
//   Segment                  - undirected node-pair segment with operand piece counts
//   add_edge_once            - appends an edge index to a list if not already present
//   segment_key              - packs an ordered node pair into a 64-bit key
//   tally_segments           - groups Pieces into Segments and counts operand winding
//   RayIndex                 - spatial y-interval index for winding-number ray casts
//   Sides                    - boolean inside/outside state on left and right of a segment
//   operand_sides            - computes subject/clip winding on both sides of a segment
//   apply_op                 - evaluates PolygonBoolOp on two boolean inside flags
//   BoundaryEdge             - directed segment selected for the output boundary
//   select_boundary          - selects boundary edges where the boolean result changes side
//   turn_angle               - signed turn angle between incoming reversed and outgoing edge
//   split_at_repeated_nodes  - splits a closed node cycle at repeated vertices
//   common_edges             - intersection of two sorted edge-index lists
//   Step                     - one directed step in a traced boundary cycle
//   loop_nodes               - extracts node indices from a Step cycle
//   trace_cycles             - traces closed cycles from selected BoundaryEdges
//   fewer_than_three_distinct - true when a loop has fewer than three distinct points
//   drop_thin_loop           - true when a loop is degenerate or narrower than 2*GEOMETRIC_EPS
//   chord_is_clear           - true when chord between ia and ib is shorter than 2*GEOMETRIC_EPS
//   part_twice_area          - twice signed area of a sub-loop
//   cut_thin_parts           - collapses needle sub-loops narrower than 2*GEOMETRIC_EPS
//   trace_loops              - traces and simplifies all boundary loops
//   as_clockwise             - reverses a loop if its signed area is positive
//   close_coincident_gaps    - closes complement gaps no wider than GEOMETRIC_EPS
//   loops_to_result          - drops thin loops, nests holes in outers, builds PolyBoolResult
//
// Shared with: none (uses src/internal/polygon_boolean_internal.hpp, exact_crossing.hpp, loop_width.hpp)
// Tests: tests/geometry/boolean_basics.cpp, tests/boolean/coincidence_predicate_contract.cpp, tests/boolean/eps_boundary_contract.cpp
// Contract: never a wrong result; may return empty
//
// NSCAD 2D CAD Kernel - PolygonBoolean implementation.
// Analytical 2D CSG operations: Union, Intersection, Difference, and Xor.
//
// All four operations run on one planar arrangement of the two boundaries.
// Every geometric decision about a point and an edge is made once, by one
// predicate: internal::coincident(p, a, b), the Euclidean distance from p
// to the finite segment a->b is at most GEOMETRIC_EPS (closed).
//
//  1. Vertex nodes (build_vertex_nodes), decided in one pass against the
//     input coordinates. The vertices of both rings are clustered without
//     chaining (cluster_points): visited in decreasing lexicographic order
//     of their coordinates (for Difference, subject vertices first), each
//     joins the nearest representative it is coincident with or becomes
//     one. A cluster is never more than GEOMETRIC_EPS from any of its
//     vertices, and two representatives are never coincident.
//  2. Vertex onto edge. A cluster of one operand only that is coincident
//     with an edge of the other operand proposes its nearest point on that
//     edge. A proposal is taken only when it is within GEOMETRIC_EPS of
//     the input position of every vertex of the cluster. Clusters whose
//     positions then coincide are one node only when that node is within
//     GEOMETRIC_EPS of the input position of every vertex they hold;
//     otherwise their moves are undone and the grouping is repeated.
//     Proven bound: every input vertex ends at a node within
//     GEOMETRIC_EPS of its input position (as coincident() decides it),
//     however many vertices lie near one another; no two nodes are
//     coincident. Nodes are numbered in lexicographic order, so the
//     nodes depend only on the two rings as point sets with their edges,
//     not on where a ring starts, its direction, or (Union, Intersection,
//     Xor) which ring is the subject.
//  3. Crossings, on the routed pieces: each edge is first cut at the
//     vertex nodes coincident with it, and pieces that share a node do not
//     cross. A proper crossing (computed from a canonical order of the
//     four ends) that is coincident with a vertex node is that node: an
//     end node of either crossing piece first, else the nearest. The other
//     crossings are clustered among themselves by coordinates only, and
//     each cluster is a new node. So no two nodes are ever coincident and
//     the result does not depend on the order edges are visited.
//  4. Edge members. A node is on an edge when it is coincident with the
//     edge's finite segment (between its two end nodes). The nearest point
//     of a segment to a point past its end is that end as stored, and no
//     node is coincident with another, so every member lies strictly
//     between the edge's ends. Each edge is cut at its members, ordered
//     along the edge. Every piece runs between two nodes and carries one
//     coordinate per node, so both operands share every meeting point.
//     An edge's end nodes are within GEOMETRIC_EPS of its input ends and
//     its members within GEOMETRIC_EPS of the edge between them, so every
//     boundary piece lies within 2*GEOMETRIC_EPS of its input edge. This
//     bound holds for one call; it is not a bound for a chain of calls.
//  5. Segments. Pieces with the same unordered node pair are one segment.
//     Each operand covers a face where its winding number is not 0. The
//     winding number on one side of a segment is a signed ray count across
//     that operand's pieces (the ray runs across the segment's longer
//     axis); the other side differs by the operand's net direction on the
//     segment. Routing an edge through nodes within GEOMETRIC_EPS may fold
//     a ring over itself (winding 2 or -1 in a sliver); winding numbers
//     keep the sides one labelling of the faces.
//  6. Selection. The operation is evaluated on each side of each segment.
//     A segment is emitted, with the result on its left, exactly when the
//     result differs between its two sides. A face of the complement no
//     wider than GEOMETRIC_EPS (traced with the same turn rule on the
//     emitted segments reversed) is closed: its segments are not emitted,
//     as two shapes exactly GEOMETRIC_EPS apart are one region. A wider
//     gap is kept.
//  7. Loops are traced on node identities and cut where a node repeats.
//     A part of a loop that encloses result, hangs on a chord between two
//     of its nodes no longer than 2*GEOMETRIC_EPS (plus one ulp), and is
//     itself no wider than that while the rest is wider, is a needle: the
//     chord replaces it. A part that encloses complement (a slot) is not
//     filled. A node the result passes once, between two boundary
//     segments that lie on one common input edge, only splits that edge;
//     the loop runs straight along the input edge past it. A loop no wider
//     than 2*GEOMETRIC_EPS is dropped and each hole is nested in the
//     smallest outer that strictly contains one of its vertices.
#include "nscad/polygon_boolean.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/loop_width.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <numeric>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace {

using internal::closest_on_segment;
using internal::coincident;
using internal::normalize_ccw;

// Input validation helper: builds a Polygon2D from a vertex span
// and returns its validation code (None when the polygon is usable).
[[nodiscard]] KernelError validate_span(std::span<const Point2D> poly) noexcept {
    return Polygon2D(std::vector<Point2D>(poly.begin(), poly.end())).validate();
}

// ---------------------------------------------------------------------------
// Input bow-tie guard: a proper crossing of two non-adjacent edges of one
// ring rejects the ring. Two edges where an endpoint of one is coincident
// with the other touch; the arrangement resolves a touch as a node on
// that edge (step 4), so a touch is not a crossing. Without a touch the
// two segments are more than GEOMETRIC_EPS apart unless they cross, so
// they cross exactly when each separates the endpoints of the other and
// the meeting point of their lines is coincident with both. The last
// condition rejects the rounding-noise signs of two collinear, disjoint
// edges, whose line meeting point is ill-defined.
bool edges_cross(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                 const Point2D& b2) noexcept {
    if (coincident(a1, b1, b2) || coincident(a2, b1, b2) || coincident(b1, a1, a2) ||
        coincident(b2, a1, a2)) {
        return false;
    }
    const Point2D da = a2 - a1;
    const Point2D db = b2 - b1;
    const double o1 = da.cross(b1 - a1);
    const double o2 = da.cross(b2 - a1);
    const double o3 = db.cross(a1 - b1);
    const double o4 = db.cross(a2 - b1);
    const bool a_splits = (o1 > 0.0 && o2 < 0.0) || (o1 < 0.0 && o2 > 0.0);
    const bool b_splits = (o3 > 0.0 && o4 < 0.0) || (o3 < 0.0 && o4 > 0.0);
    if (!a_splits || !b_splits) {
        return false;
    }
    const double den = da.cross(db);
    const Point2D meet = a1 + da * ((b1 - a1).cross(db) / den);
    return std::isfinite(meet.x) && std::isfinite(meet.y) && coincident(meet, a1, a2) &&
           coincident(meet, b1, b2);
}

// Detects self-intersection in polygon (bow-tie guard)
bool is_self_intersecting(const std::vector<Point2D>& poly) noexcept {
    const std::size_t n = poly.size();
    if (n < 4) return false;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a1 = poly[i];
        const Point2D& a2 = poly[(i + 1) % n];
        for (std::size_t j = i + 2; j < n; ++j) {
            if (i == 0 && j == n - 1) continue; // adjacent
            if (!detail::charge_work()) {
                return false;
            }
            if (edges_cross(a1, a2, poly[j], poly[(j + 1) % n])) {
                return true;
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Point location.

// True when the +x ray from pt crosses segment a-b. The segment is put in
// a canonical order first (lower end first), so a segment and its reverse
// give the same answer: two coincident opposite pieces always cancel.
// Half-open in y: an end exactly at pt.y counts only as the lower end.
bool ray_crosses(const Point2D& pt, Point2D a, Point2D b) noexcept {
    if (b.y < a.y || (!(a.y < b.y) && b.x < a.x)) {
        std::swap(a, b);
    }
    if (!(a.y <= pt.y && pt.y < b.y)) {
        return false;
    }
    // pt strictly left of the upward segment: the ray meets it.
    return (b - a).cross(pt - a) > 0.0;
}

// Ray cast along +x over a closed ring. 1 = inside, -1 = outside.
int ray_inside(const Point2D& pt, const std::vector<Point2D>& poly) noexcept {
    bool inside = false;
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (ray_crosses(pt, poly[i], poly[(i + 1) % n])) {
            inside = !inside;
        }
    }
    return inside ? 1 : -1;
}

// 1 = strictly inside, 0 = coincident with an edge, -1 = outside.
int point_in_poly(const Point2D& pt, const std::vector<Point2D>& poly) noexcept {
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (coincident(pt, poly[i], poly[(i + 1) % n])) {
            return 0;
        }
    }
    return ray_inside(pt, poly);
}

// ---------------------------------------------------------------------------
// Arrangement.

// Indices of pts ordered by x (then y, then index). Used to visit only the
// points whose x lies within GEOMETRIC_EPS of a query.
std::vector<std::size_t> order_by_x(const std::vector<Point2D>& pts) {
    std::vector<std::size_t> order(pts.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (pts[a].x < pts[b].x) return true;
        if (pts[b].x < pts[a].x) return false;
        if (pts[a].y < pts[b].y) return true;
        if (pts[b].y < pts[a].y) return false;
        return a < b;
    });
    return order;
}

// Lexicographic order of points: x first, then y.
bool lex_less(const Point2D& a, const Point2D& b) noexcept {
    if (a.x < b.x) return true;
    if (b.x < a.x) return false;
    return a.y < b.y;
}

// Coincident points become one cluster without chaining. Points marked
// in `first` (when given) are visited before the others; within each
// class points are visited in decreasing lexicographic order of their
// coordinates (larger x first, then larger y). Each point joins the
// nearest representative visited before it that it is coincident with
// (the lexicographically larger one on a distance tie), or else becomes a
// representative itself. A cluster keeps its representative's
// coordinates, so no point is farther than GEOMETRIC_EPS from its
// cluster's coordinates, and two representatives are never coincident.
// The clusters depend only on the coordinates and the marks, not on the
// order of the points (points with equal coordinates and marks are
// interchangeable). Merging transitively would let a chain of points each
// within GEOMETRIC_EPS of the next move a point by more than
// GEOMETRIC_EPS and collapse a region of that width. Returns, for each
// point, the index of its representative.
std::vector<std::size_t> cluster_points(const std::vector<Point2D>& pts,
                                        const std::vector<char>& first) {
    const std::size_t n = pts.size();
    const auto marked = [&](std::size_t i) { return !first.empty() && first[i] != 0; };
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (marked(a) != marked(b)) return marked(a);
        if (lex_less(pts[b], pts[a])) return true;
        if (lex_less(pts[a], pts[b])) return false;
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
            if (!coincident(p, pts[r], pts[r])) {
                continue;
            }
            const double d_sq = (p - pts[r]).length_sq();
            if (best == n || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(pts[best], pts[r]))) {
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

struct Arrangement {
    // One coordinate per node.
    std::vector<Point2D> nodes;
    // End nodes of every edge: subject edges first, then clip edges.
    std::vector<std::size_t> edge_from;
    std::vector<std::size_t> edge_to;
    std::size_t subject_edges = 0;
    // Input position of the two ends of every edge (same order as
    // edge_from / edge_to), before any vertex was moved to its node.
    std::vector<Point2D> input_from;
    std::vector<Point2D> input_to;
    // Nodes on each edge, in order along the edge (ends included).
    std::vector<std::vector<std::size_t>> members;
    // Per vertex node: whether it snapped onto an edge; per input vertex: its
    // input coordinate and assigned vertex node.
    std::vector<char> node_snapped;
    std::vector<Point2D> input_vertex;
    std::vector<std::size_t> node_of_vertex;
};

// The edges of one operand as cluster pairs: edge i runs from the cluster
// of vertex i to the cluster of vertex i+1.
struct RingEdges {
    std::vector<std::size_t> from;
    std::vector<std::size_t> to;
};

RingEdges ring_edges(const std::vector<std::size_t>& node_of, std::size_t first, std::size_t count) {
    RingEdges out;
    for (std::size_t i = 0; i < count; ++i) {
        out.from.push_back(node_of[first + i]);
        out.to.push_back(node_of[first + (i + 1) % count]);
    }
    return out;
}

// Step 2: the point a cluster that belongs to one operand only would move
// to, the nearest point of the nearest edge of the other operand it is
// coincident with (the lexicographically smaller point on a tie). Each
// segment is measured from its lexicographically smaller end, so the
// point does not depend on the edge's direction. A cluster that is
// coincident with no such edge stays.
Point2D snapped_position(const Point2D& p, const std::vector<Point2D>& coords,
                         const RingEdges& other) {
    double best_sq = 0.0;
    bool found = false;
    Point2D best = p;
    for (std::size_t i = 0; i < other.from.size(); ++i) {
        if (other.from[i] == other.to[i]) {
            continue;
        }
        Point2D a = coords[other.from[i]];
        Point2D b = coords[other.to[i]];
        if (lex_less(b, a)) {
            std::swap(a, b);
        }
        if (!coincident(p, a, b)) {
            continue;
        }
        const Point2D foot = closest_on_segment(p, a, b);
        const double d_sq = (p - foot).length_sq();
        if (!found || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(best, foot))) {
            found = true;
            best_sq = d_sq;
            best = foot;
        }
    }
    return best;
}

// Steps 1 and 2: vertex nodes, decided in one pass against the input
// coordinates.
//  - Clusters (cluster_points) of all vertices of both rings.
//  - A cluster that belongs to one operand only and is coincident with an
//    edge of the other operand (edges between cluster coordinates)
//    proposes its nearest point on that edge.
//  - The proposal is taken only when it is within GEOMETRIC_EPS of the
//    input position of every vertex of the cluster, and not coincident
//    with the coordinates or the proposal of any other cluster.
// A node is a cluster at its proposal or at its own coordinates. So every
// input vertex ends within GEOMETRIC_EPS of where it was (the cluster
// bound, or the checked proposal), and no two nodes are coincident
// whichever proposals are taken, without a second merge. Nodes are
// numbered in lexicographic order of their coordinates. Every decision
// depends only on the two rings as point sets with their edges, not on
// where a ring starts, its direction, or (for Union, Intersection and
// Xor) which ring is the subject. A vertex that is "on" an edge thus lies
// on it unless that would move some vertex by more than GEOMETRIC_EPS or
// bring two nodes together; it is then still a member of that edge
// (step 4), and the edge is routed through it. When add_crossings finds
// a phantom crossing of moved pieces whose input edges do not cross and
// that is not near any vertex node, build_arrangement may rebuild with
// affected vertices held in no_snap_vertex or prioritized in prefer_first
// so they keep their input positions.
void build_vertex_nodes(const std::vector<Point2D>& S, const std::vector<Point2D>& C,
                        bool subject_first, Arrangement& arr,
                        const std::vector<char>& no_snap_vertex,
                        const std::vector<char>& prefer_first) {
    const std::size_t n1 = S.size();
    const std::size_t n2 = C.size();
    std::vector<Point2D> cand(S);
    cand.insert(cand.end(), C.begin(), C.end());
    const std::size_t n = cand.size();
    std::vector<char> first;
    if (!prefer_first.empty()) {
        first = prefer_first;
    } else if (subject_first) {
        first.assign(n, 0);
        std::fill(first.begin(), first.begin() + static_cast<std::ptrdiff_t>(n1), char{1});
    }
    const std::vector<std::size_t> rep = cluster_points(cand, first);

    // Dense cluster ids and their coordinates.
    std::vector<std::size_t> cluster_of(n, 0);
    std::vector<std::size_t> id_of_rep(n, n);
    std::vector<Point2D> q;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t r = rep[i];
        if (id_of_rep[r] == n) {
            id_of_rep[r] = q.size();
            q.push_back(cand[r]);
        }
        cluster_of[i] = id_of_rep[r];
    }
    const std::size_t m = q.size();
    std::vector<char> no_snap(m, 0);
    if (!no_snap_vertex.empty()) {
        for (std::size_t i = 0; i < n; ++i) {
            if (no_snap_vertex[i] != 0) {
                no_snap[cluster_of[i]] = 1;
            }
        }
    }
    std::vector<char> in_subject(m, 0);
    std::vector<char> in_clip(m, 0);
    for (std::size_t i = 0; i < n1; ++i) in_subject[cluster_of[i]] = 1;
    for (std::size_t j = 0; j < n2; ++j) in_clip[cluster_of[n1 + j]] = 1;
    const RingEdges s_edges = ring_edges(cluster_of, 0, n1);
    const RingEdges c_edges = ring_edges(cluster_of, n1, n2);

    // Proposals, from the cluster coordinates only.
    std::vector<Point2D> foot(q);
    std::vector<char> proposes(m, 0);
    for (std::size_t k = 0; k < m; ++k) {
        if (no_snap[k] != 0) {
            continue;
        }
        if (in_subject[k] != 0 && in_clip[k] == 0) {
            foot[k] = snapped_position(q[k], q, c_edges);
        } else if (in_clip[k] != 0 && in_subject[k] == 0) {
            foot[k] = snapped_position(q[k], q, s_edges);
        }
        proposes[k] = foot[k].exact_equal(q[k]) ? 0 : 1;
    }
    // A proposal that is farther than GEOMETRIC_EPS from the input
    // position of a vertex of its cluster is not taken.
    std::vector<Point2D> moved(q);
    for (std::size_t k = 0; k < m; ++k) {
        if (proposes[k] != 0) {
            moved[k] = foot[k];
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t k = cluster_of[i];
        if (proposes[k] != 0 && !coincident(foot[k], cand[i], cand[i])) {
            moved[k] = q[k];
        }
    }
    // Clusters whose positions are now coincident are one node at the
    // position of the group's representative (cluster_points again), but
    // only when that position is within GEOMETRIC_EPS of the input
    // position of every vertex of the group. Every cluster of a group
    // that breaks this bound goes back to its own coordinates, and the
    // grouping is repeated. Each round puts back at least one moved
    // cluster (a group of unmoved clusters is a single cluster, and a
    // single moved cluster meets the bound), and when no cluster is moved
    // the groups are the clusters themselves; so the rounds end, and at
    // the end every input vertex is within GEOMETRIC_EPS of its node and
    // no two nodes are coincident.
    std::vector<std::size_t> group(m, 0);
    for (;;) {
        const std::vector<std::size_t> grep =
            cluster_points(moved, subject_first ? in_subject : std::vector<char>{});
        std::vector<char> bad(m, 0);
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t r = grep[cluster_of[i]];
            if (!coincident(moved[r], cand[i], cand[i])) {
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
    // Number the nodes in lexicographic order of their coordinates.
    std::vector<std::size_t> reps;
    for (std::size_t k = 0; k < m; ++k) {
        if (group[k] == k) {
            reps.push_back(k);
        }
    }
    std::sort(reps.begin(), reps.end(),
              [&](std::size_t a, std::size_t b) { return lex_less(moved[a], moved[b]); });
    std::vector<std::size_t> node_of_rep(m, 0);
    arr.nodes.clear();
    arr.node_snapped.clear();
    for (const std::size_t r : reps) {
        node_of_rep[r] = arr.nodes.size();
        if (!detail::charge_work()) {
            arr.nodes.clear();
            arr.node_snapped.clear();
            return;
        }
        arr.nodes.push_back(moved[r]);
        arr.node_snapped.push_back(moved[r].exact_equal(q[r]) ? char{0} : char{1});
    }
    std::vector<std::size_t> node_of(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        node_of[i] = node_of_rep[group[cluster_of[i]]];
    }
    arr.input_vertex = std::move(cand);
    arr.node_of_vertex = node_of;
    arr.subject_edges = n1;
    const RingEdges s_final = ring_edges(node_of, 0, n1);
    const RingEdges c_final = ring_edges(node_of, n1, n2);
    arr.edge_from = s_final.from;
    arr.edge_to = s_final.to;
    arr.edge_from.insert(arr.edge_from.end(), c_final.from.begin(), c_final.from.end());
    arr.edge_to.insert(arr.edge_to.end(), c_final.to.begin(), c_final.to.end());
    arr.input_from.clear();
    arr.input_to.clear();
    for (std::size_t i = 0; i < n1; ++i) {
        arr.input_from.push_back(S[i]);
        arr.input_to.push_back(S[(i + 1) % n1]);
    }
    for (std::size_t j = 0; j < n2; ++j) {
        arr.input_from.push_back(C[j]);
        arr.input_to.push_back(C[(j + 1) % n2]);
    }
    arr.members.assign(n1 + n2, {});
}
bool edge_alive(const Arrangement& arr, std::size_t e) noexcept {
    return arr.edge_from[e] != arr.edge_to[e];
}

bool has_member(const std::vector<std::size_t>& list, std::size_t node) noexcept {
    return std::find(list.begin(), list.end(), node) != list.end();
}

// Step 4 for the nodes first..nodes.size()-1: every node coincident with
// an edge's segment is a member of that edge.
void add_coincident_members(Arrangement& arr, std::size_t first) {
    const std::size_t count = arr.nodes.size() - first;
    std::vector<Point2D> pts(arr.nodes.begin() + static_cast<std::ptrdiff_t>(first),
                             arr.nodes.end());
    const std::vector<std::size_t> order = order_by_x(pts);
    std::vector<double> xs(count);
    for (std::size_t k = 0; k < count; ++k) {
        xs[k] = pts[order[k]].x;
    }
    for (std::size_t e = 0; e < arr.edge_from.size(); ++e) {
        if (!edge_alive(arr, e)) {
            continue;
        }
        const Point2D& a = arr.nodes[arr.edge_from[e]];
        const Point2D& b = arr.nodes[arr.edge_to[e]];
        const double lo = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;
        const double hi = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;
        const double ylo = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;
        const double yhi = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;
        auto it = std::lower_bound(xs.begin(), xs.end(), lo);
        for (; it != xs.end() && !(*it > hi); ++it) {
            const std::size_t k = order[static_cast<std::size_t>(it - xs.begin())];
            const std::size_t node = first + k;
            const Point2D& p = arr.nodes[node];
            if (p.y < ylo || p.y > yhi) {
                continue;
            }
            if (node == arr.edge_from[e] || node == arr.edge_to[e]) {
                continue;
            }
            if (coincident(p, a, b) && !has_member(arr.members[e], node)) {
                arr.members[e].push_back(node);
            }
        }
    }
}

// Rebuild the crossing from the parameter, then replace a drifted
// axis coordinate with the endpoint value: on an axis-parallel edge the
// crossing lies exactly on that edge's fixed coordinate.
Point2D crossing_point(const Point2D& a1, const Point2D& da, double ta,
                       const Point2D& b1, const Point2D& db) noexcept {
    Point2D hit = a1 + da * ta;
    const auto zero = [](double v) noexcept {
        return Point2D{v, 0.0}.exact_equal(Point2D{0.0, 0.0});
    };
    if (zero(da.x)) hit.x = a1.x;
    if (zero(da.y)) hit.y = a1.y;
    if (zero(db.x)) hit.x = b1.x;
    if (zero(db.y)) hit.y = b1.y;
    return hit;
}

// Proper crossing of the open segments a and b: both parameters strictly
// inside (0, 1), computed with exact arithmetic and rounded once to double
// so long edges crossing at shallow angles do not suffer cancellation.
bool proper_crossing(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                     const Point2D& b2, Point2D& hit) noexcept {
    if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&
        detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {
        if (!detail::exact::exact_proper_crossing(a1, a2, b1, b2, hit)) {
            return false;
        }
        return coincident(hit, a1, a2) && coincident(hit, b1, b2);
    }
    const Point2D da = a2 - a1;
    const Point2D db = b2 - b1;
    const double denom = da.cross(db);
    if (!(std::abs(denom) > 0.0)) {
        return false;
    }
    const Point2D dp = b1 - a1;
    const double ta = dp.cross(db) / denom;
    const double tb = dp.cross(da) / denom;
    if (!(ta > 0.0 && ta < 1.0 && tb > 0.0 && tb < 1.0)) {
        return false;
    }
    hit = crossing_point(a1, da, ta, b1, db);
    return coincident(hit, a1, a2) && coincident(hit, b1, b2);
}

// The proper crossing of two segments, computed from a canonical order of
// the four ends (each segment from its lexicographically smaller end, the
// lexicographically smaller segment first), so the rounded point is the
// same whichever operand and direction each segment comes from.
bool canonical_crossing(Point2D a1, Point2D a2, Point2D b1, Point2D b2, Point2D& hit) noexcept {
    if (lex_less(a2, a1)) std::swap(a1, a2);
    if (lex_less(b2, b1)) std::swap(b1, b2);
    if (lex_less(b1, a1) || (!lex_less(a1, b1) && lex_less(b2, a2))) {
        std::swap(a1, b1);
        std::swap(a2, b2);
    }
    return proper_crossing(a1, a2, b1, b2, hit);
}

// The vertex node a crossing at p is, or nodes.size() when there is none.
// An end node of either crossing piece that is coincident with p comes
// first: a point coincident with a piece's end is that end, so a crossing
// never becomes an interior member next to its own piece's end. Otherwise
// any vertex node coincident with p (through their x-order). Nearest
// first; on a distance tie the lower index (nodes are numbered in
// lexicographic order of their coordinates).
std::size_t vertex_node_at(const Arrangement& arr, const Point2D& p,
                           const std::size_t (&piece_ends)[4],
                           const std::vector<std::size_t>& vertex_order,
                           const std::vector<double>& vertex_xs) {
    std::size_t best = arr.nodes.size();
    double best_sq = 0.0;
    const auto consider = [&](std::size_t node) {
        if (!coincident(p, arr.nodes[node], arr.nodes[node])) {
            return;
        }
        const double d_sq = (p - arr.nodes[node]).length_sq();
        if (best == arr.nodes.size() || d_sq < best_sq || (!(best_sq < d_sq) && node < best)) {
            best = node;
            best_sq = d_sq;
        }
    };
    for (const std::size_t node : piece_ends) {
        consider(node);
    }
    if (best != arr.nodes.size()) {
        return best;
    }
    auto it = std::lower_bound(vertex_xs.begin(), vertex_xs.end(), p.x - policy::GEOMETRIC_EPS);
    for (; it != vertex_xs.end() && !(*it > p.x + policy::GEOMETRIC_EPS); ++it) {
        consider(vertex_order[static_cast<std::size_t>(it - vertex_xs.begin())]);
    }
    return best;
}

void add_member(Arrangement& arr, std::size_t e, std::size_t node) {
    if (node != arr.edge_from[e] && node != arr.edge_to[e] && !has_member(arr.members[e], node)) {
        arr.members[e].push_back(node);
    }
}

// Nodes of edge e in order along it: its end nodes first and last, its
// members between them by their parameter along the edge (equal
// parameters keep the lower node index first).
std::vector<std::size_t> edge_chain(const Arrangement& arr, std::size_t e) {
    const Point2D a = arr.nodes[arr.edge_from[e]];
    const Point2D d = arr.nodes[arr.edge_to[e]] - a;
    std::vector<std::pair<double, std::size_t>> keyed;
    keyed.reserve(arr.members[e].size());
    for (const std::size_t node : arr.members[e]) {
        keyed.emplace_back((arr.nodes[node] - a).dot(d), node);
    }
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto& p, const auto& q) {
        if (p.first < q.first) return true;
        if (q.first < p.first) return false;
        return p.second < q.second;
    });
    std::vector<std::size_t> chain;
    chain.reserve(keyed.size() + 2);
    chain.push_back(arr.edge_from[e]);
    for (const auto& item : keyed) {
        chain.push_back(item.second);
    }
    chain.push_back(arr.edge_to[e]);
    return chain;
}

// Step 3: crossings of subject edges with clip edges, computed on the
// routed pieces: each edge is first cut at the vertex nodes that are its
// members (step 4 for vertex nodes), and a subject piece and a clip piece
// that share a node do not cross (straight pieces with a common end meet
// only there). A crossing of the unrouted straight edges next to a member
// node would otherwise be a second node a little more than
// GEOMETRIC_EPS from it, on a stretch that both routed edges already
// share through that node. A crossing coincident with a vertex node is
// that node (vertex_node_at). The other crossings are clustered among
// themselves (cluster_points, by their coordinates only), and each
// cluster is a new node at its representative's coordinates, numbered in
// lexicographic order after the vertex nodes. A crossing is coincident
// with no vertex node, so every new node is more than GEOMETRIC_EPS from
// every vertex node and from every other new node, and the nodes do not
// depend on the order in which the pieces are visited. When allow_rebuild is
// true and two moved pieces cross while their input edges do not and the
// crossing is not near any vertex node, add_crossings records any snapped
// vertices (unsnap_vertices) or clustered-away endpoints (prefer_vertices)
// and returns false so build_arrangement can rebuild without those moves.
bool add_crossings(Arrangement& arr, bool allow_rebuild,
                   std::vector<std::size_t>& unsnap_vertices,
                   std::vector<std::size_t>& prefer_vertices) {
    const std::size_t first_crossing = arr.nodes.size();
    const std::vector<std::size_t> vertex_order = order_by_x(arr.nodes);
    std::vector<double> vertex_xs(vertex_order.size());
    for (std::size_t k = 0; k < vertex_order.size(); ++k) {
        vertex_xs[k] = arr.nodes[vertex_order[k]].x;
    }
    const std::size_t n1 = arr.subject_edges;
    const std::size_t total = arr.edge_from.size();
    std::vector<std::vector<std::size_t>> chains(total);
    for (std::size_t e = 0; e < total; ++e) {
        if (edge_alive(arr, e)) {
            chains[e] = edge_chain(arr, e);
        }
    }
    const auto boxes_apart = [](const Point2D& a1, const Point2D& a2, const Point2D& b1,
                                const Point2D& b2) {
        return std::max(a1.x, a2.x) < std::min(b1.x, b2.x) ||
               std::max(b1.x, b2.x) < std::min(a1.x, a2.x) ||
               std::max(a1.y, a2.y) < std::min(b1.y, b2.y) ||
               std::max(b1.y, b2.y) < std::min(a1.y, a2.y);
    };
    std::vector<Point2D> hits;
    std::vector<std::pair<std::size_t, std::size_t>> hit_edges;
    std::vector<std::pair<std::size_t, std::size_t>> existing_links;
    unsnap_vertices.clear();
    prefer_vertices.clear();
    for (;;) {
        hits.clear();
        hit_edges.clear();
        existing_links.clear();
        std::vector<std::pair<std::size_t, std::size_t>> drop_members;
        for (std::size_t i = 0; i < n1; ++i) {
            if (!edge_alive(arr, i)) {
                continue;
            }
            const Point2D ei_from = arr.nodes[arr.edge_from[i]];
            const Point2D di = arr.nodes[arr.edge_to[i]] - ei_from;
            const std::vector<std::size_t>& ci = chains[i];
            for (std::size_t j = n1; j < total; ++j) {
                if (!edge_alive(arr, j)) {
                    continue;
                }
                if (boxes_apart(ei_from, arr.nodes[arr.edge_to[i]],
                                arr.nodes[arr.edge_from[j]], arr.nodes[arr.edge_to[j]])) {
                    continue;
                }
                const Point2D ej_from = arr.nodes[arr.edge_from[j]];
                const Point2D dj = arr.nodes[arr.edge_to[j]] - ej_from;
                const std::vector<std::size_t>& cj = chains[j];
                for (std::size_t pi = 0; pi + 1 < ci.size(); ++pi) {
                    const std::size_t u = ci[pi];
                    const std::size_t v = ci[pi + 1];
                    for (std::size_t pj = 0; pj + 1 < cj.size(); ++pj) {
                        const std::size_t w = cj[pj];
                        const std::size_t x = cj[pj + 1];
                        if (u == v || w == x || u == w || u == x || v == w || v == x) {
                            continue;
                        }
                        const Point2D a1 = arr.nodes[u];
                        const Point2D a2 = arr.nodes[v];
                        const Point2D b1 = arr.nodes[w];
                        const Point2D b2 = arr.nodes[x];
                        if (boxes_apart(a1, a2, b1, b2)) {
                            continue;
                        }
                        if (!detail::charge_work()) {
                            return false;
                        }
                        Point2D hit{};
                        if (!canonical_crossing(a1, a2, b1, b2, hit)) {
                            continue;
                        }
                        Point2D input_hit{};
                        const bool input_crosses = canonical_crossing(
                            arr.input_from[i], arr.input_to[i],
                            arr.input_from[j], arr.input_to[j], input_hit);
                        if (input_crosses) {
                            const double ih_i = (input_hit - ei_from).dot(di);
                            const double u_i = (a1 - ei_from).dot(di);
                            const double v_i = (a2 - ei_from).dot(di);
                            const double ih_j = (input_hit - ej_from).dot(dj);
                            const double w_j = (b1 - ej_from).dot(dj);
                            const double x_j = (b2 - ej_from).dot(dj);
                            bool off = false;
                            if (ih_i <= u_i && u != arr.edge_from[i] &&
                                !coincident(input_hit, a1, a1)) {
                                drop_members.emplace_back(i, u);
                                off = true;
                            } else if (ih_i >= v_i && v != arr.edge_to[i] &&
                                       !coincident(input_hit, a2, a2)) {
                                drop_members.emplace_back(i, v);
                                off = true;
                            }
                            if (ih_j <= w_j && w != arr.edge_from[j] &&
                                !coincident(input_hit, b1, b1)) {
                                drop_members.emplace_back(j, w);
                                off = true;
                            } else if (ih_j >= x_j && x != arr.edge_to[j] &&
                                       !coincident(input_hit, b2, b2)) {
                                drop_members.emplace_back(j, x);
                                off = true;
                            }
                            if (off) {
                                continue;
                            }
                            hit = input_hit;
                        }
                        const std::size_t ends[4] = {u, v, w, x};
                        const std::size_t node =
                            vertex_node_at(arr, hit, ends, vertex_order, vertex_xs);
                        if (node == arr.nodes.size()) {
                            if (allow_rebuild && !input_crosses) {
                                bool any_marked = false;
                                for (const std::size_t n : ends) {
                                    if (arr.node_snapped[n] != 0) {
                                        for (std::size_t k = 0; k < arr.node_of_vertex.size(); ++k) {
                                            if (arr.node_of_vertex[k] == n) {
                                                unsnap_vertices.push_back(k);
                                            }
                                        }
                                        any_marked = true;
                                    }
                                }
                                if (!any_marked) {
                                    const std::size_t n_sub = arr.subject_edges;
                                    const std::size_t n_clip = arr.edge_from.size() - n_sub;
                                    const std::size_t ep[4] = {
                                        i, (i + 1) % n_sub,
                                        j, n_sub + (j - n_sub + 1) % n_clip};
                                    for (const std::size_t k : ep) {
                                        if (!arr.nodes[arr.node_of_vertex[k]].exact_equal(
                                                arr.input_vertex[k])) {
                                            prefer_vertices.push_back(k);
                                            any_marked = true;
                                        }
                                    }
                                }
                                if (any_marked) {
                                    continue;
                                }
                            }
                            hits.push_back(hit);
                            hit_edges.emplace_back(i, j);
                            continue;
                        }
                        existing_links.emplace_back(i, node);
                        existing_links.emplace_back(j, node);
                    }
                }
            }
        }
        if (!unsnap_vertices.empty() || !prefer_vertices.empty()) {
            return false;
        }
        if (drop_members.empty()) {
            break;
        }
        bool changed = false;
        for (const auto& dm : drop_members) {
            auto& mem = arr.members[dm.first];
            const auto it = std::find(mem.begin(), mem.end(), dm.second);
            if (it != mem.end()) {
                mem.erase(it);
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
        for (std::size_t e = 0; e < total; ++e) {
            if (edge_alive(arr, e)) {
                chains[e] = edge_chain(arr, e);
            }
        }
    }
    for (const auto& link : existing_links) {
        add_member(arr, link.first, link.second);
    }
    const std::vector<std::size_t> rep = cluster_points(hits, {});
    std::vector<std::size_t> reps;
    for (std::size_t h = 0; h < hits.size(); ++h) {
        if (rep[h] == h) {
            reps.push_back(h);
        }
    }
    std::sort(reps.begin(), reps.end(),
              [&](std::size_t a, std::size_t b) { return lex_less(hits[a], hits[b]); });
    std::vector<std::size_t> node_of_rep(hits.size(), 0);
    for (const std::size_t r : reps) {
        node_of_rep[r] = arr.nodes.size();
        if (!detail::charge_work()) {
            return false;
        }
        arr.nodes.push_back(hits[r]);
    }
    for (std::size_t h = 0; h < hits.size(); ++h) {
        const std::size_t node = node_of_rep[rep[h]];
        add_member(arr, hit_edges[h].first, node);
        add_member(arr, hit_edges[h].second, node);
    }
    add_coincident_members(arr, first_crossing);
    return true;
}
// Order each edge's members along the edge and put its end nodes first and
// last. Equal parameters keep the lower node index first.
void order_members(Arrangement& arr) {
    for (std::size_t e = 0; e < arr.edge_from.size(); ++e) {
        if (!edge_alive(arr, e)) {
            arr.members[e].clear();
            continue;
        }
        arr.members[e] = edge_chain(arr, e);
    }
}

Arrangement build_arrangement(const std::vector<Point2D>& S, const std::vector<Point2D>& C,
                              bool subject_first) {
    Arrangement arr;
    std::vector<char> no_snap;
    std::vector<char> prefer_first;
    const std::size_t total_v = S.size() + C.size();
    for (;;) {
        build_vertex_nodes(S, C, subject_first, arr, no_snap, prefer_first);
        if (detail::budget_exceeded()) {
            return arr;
        }
        add_coincident_members(arr, 0);
        std::vector<std::size_t> unsnap_v;
        std::vector<std::size_t> prefer_v;
        if (add_crossings(arr, true, unsnap_v, prefer_v)) {
            break;
        }
        if (detail::budget_exceeded()) {
            return arr;
        }
        if (no_snap.empty()) {
            no_snap.assign(total_v, 0);
        }
        if (prefer_first.empty() && !prefer_v.empty()) {
            prefer_first.assign(total_v, 0);
        }
        bool added = false;
        for (const std::size_t v : unsnap_v) {
            if (v < no_snap.size() && no_snap[v] == 0) {
                no_snap[v] = 1;
                added = true;
            }
        }
        for (const std::size_t v : prefer_v) {
            if (v < prefer_first.size() && prefer_first[v] == 0) {
                prefer_first[v] = 1;
                added = true;
            }
        }
        if (!added) {
            add_crossings(arr, false, unsnap_v, prefer_v);
            break;
        }
    }
    order_members(arr);
    return arr;
}

// ---------------------------------------------------------------------------
// Segments and selection.

struct Piece {
    std::size_t from;
    std::size_t to;
    std::size_t edge;
};

// Consecutive members of every edge of one operand, each tagged with its
// edge. Pieces between equal nodes do not exist.
std::vector<Piece> pieces_of(const Arrangement& arr, std::size_t first_edge,
                             std::size_t last_edge) {
    std::vector<Piece> out;
    for (std::size_t e = first_edge; e < last_edge; ++e) {
        const std::vector<std::size_t>& list = arr.members[e];
        for (std::size_t k = 0; k + 1 < list.size(); ++k) {
            if (list[k] != list[k + 1]) {
                out.push_back(Piece{list[k], list[k + 1], e});
            }
        }
    }
    return out;
}

struct Segment {
    std::size_t lo;
    std::size_t hi;
    // Net count of pieces lo->hi minus hi->lo, per operand.
    int subject_dir = 0;
    int clip_dir = 0;
    // Edges of both operands that have a piece on this segment.
    std::vector<std::size_t> edges;
};

void add_edge_once(std::vector<std::size_t>& edges, std::size_t e) {
    if (std::find(edges.begin(), edges.end(), e) == edges.end()) {
        edges.push_back(e);
    }
}

std::uint64_t segment_key(std::size_t lo, std::size_t hi) noexcept {
    return (static_cast<std::uint64_t>(lo) << 32U) | static_cast<std::uint64_t>(hi);
}

// Group the pieces of both operands by unordered node pair, in the order
// the pairs first appear (subject pieces first).
std::vector<Segment> tally_segments(const std::vector<Piece>& subject,
                                    const std::vector<Piece>& clip) {
    std::vector<Segment> segments;
    std::unordered_map<std::uint64_t, std::size_t> index;
    index.reserve(subject.size() + clip.size());
    const auto add = [&](const Piece& p, bool is_subject) {
        const std::size_t lo = std::min(p.from, p.to);
        const std::size_t hi = std::max(p.from, p.to);
        const std::uint64_t key = segment_key(lo, hi);
        auto it = index.find(key);
        if (it == index.end()) {
            it = index.emplace(key, segments.size()).first;
            segments.push_back(Segment{lo, hi, 0, 0, {}});
        }
        Segment& s = segments[it->second];
        add_edge_once(s.edges, p.edge);
        const int dir = p.from == lo ? 1 : -1;
        if (is_subject) {
            s.subject_dir += dir;
        } else {
            s.clip_dir += dir;
        }
    };
    for (const Piece& p : subject) add(p, true);
    for (const Piece& p : clip) add(p, false);
    return segments;
}

// Winding numbers. Each operand's pieces form closed walks on the nodes.
// The winding number of an operand at a point is the signed count of its
// pieces crossed by a ray from the point: +1 for a piece going up across
// a +x ray. An operand covers a face where its winding number is not 0.
// For an input ring the winding is 0 or 1, but steps 2 and 4 may route a
// ring through nodes within GEOMETRIC_EPS of it in an order that folds it
// over itself (a spike whose tip lies within GEOMETRIC_EPS of two nodes
// of the other operand): a net direction of 2 on one segment, -1 inside
// the fold. Reading the sides from the net direction alone would then
// not be one labelling of the faces, and the selection would not close.

// Pieces of one operand bucketed by the y range they span, in a frame
// where the ray is along +x. The +y ray of a horizontal segment uses the
// frame rotated by -90 degrees, (x, y) -> (y, -x), which keeps winding.
class RayIndex {
public:
    RayIndex(const Arrangement& arr, const std::vector<Piece>& pieces, bool rotated)
        : arr_(arr), pieces_(pieces), rotated_(rotated),
          buckets_(std::min<std::size_t>(pieces.size(), 4096)) {
        if (pieces.empty()) {
            return;
        }
        double lo = 0.0;
        double hi = 0.0;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            for (const std::size_t node : {pieces[k].from, pieces[k].to}) {
                const double y = frame(arr.nodes[node]).y;
                if ((k == 0 && node == pieces[k].from) || y < lo) lo = y;
                if ((k == 0 && node == pieces[k].from) || y > hi) hi = y;
            }
        }
        // One bucket per slot, made empty by the member initializer.
        const std::size_t count = buckets_.size();
        y0_ = lo;
        scale_ = hi > lo ? static_cast<double>(count) / (hi - lo) : 0.0;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            const double ya = frame(arr.nodes[pieces[k].from]).y;
            const double yb = frame(arr.nodes[pieces[k].to]).y;
            const std::size_t b0 = bucket(std::min(ya, yb));
            const std::size_t b1 = bucket(std::max(ya, yb));
            for (std::size_t b = b0; b <= b1; ++b) {
                buckets_[b].push_back(k);
            }
        }
    }

    // Winding number on the +x side (in this frame) of a point on the
    // segment lo-hi; pieces on that segment are not counted.
    int winding(const Point2D& at, std::size_t lo, std::size_t hi) const noexcept {
        if (buckets_.empty()) {
            return 0;
        }
        const Point2D pt = frame(at);
        int w = 0;
        for (const std::size_t k : buckets_[bucket(pt.y)]) {
            const Piece& p = pieces_[k];
            if (std::min(p.from, p.to) == lo && std::max(p.from, p.to) == hi) {
                continue;
            }
            if (!detail::charge_work()) {
                return 0;
            }
            const Point2D a = frame(arr_.nodes[p.from]);
            const Point2D b = frame(arr_.nodes[p.to]);
            if (ray_crosses(pt, a, b)) {
                w += a.y < b.y ? 1 : -1;
            }
        }
        return w;
    }

private:
    Point2D frame(const Point2D& p) const noexcept {
        return rotated_ ? Point2D{p.y, -p.x} : p;
    }
    std::size_t bucket(double y) const noexcept {
        const double f = (y - y0_) * scale_;
        if (!(f > 0.0)) {
            return 0;
        }
        const std::size_t b = static_cast<std::size_t>(f);
        return b < buckets_.size() ? b : buckets_.size() - 1;
    }

    const Arrangement& arr_;
    const std::vector<Piece>& pieces_;
    bool rotated_;
    double y0_ = 0.0;
    double scale_ = 0.0;
    std::vector<std::vector<std::size_t>> buckets_;
};

struct Sides {
    bool left;
    bool right;
};

// Coverage of one operand on the left and right of lo->hi. The ray runs
// across the segment's longer axis: a +x ray when |dy| >= |dx|, else a +y
// ray (the rotated frame). Every segment is longer than GEOMETRIC_EPS, so
// its midpoint lies strictly between its ends along that axis even at
// 1e8 coordinates; a ray nearly parallel to the segment could leave from
// a midpoint rounded onto an end and count the wrong side. The winding
// number w on the side the ray leaves into is counted; the other side is
// w minus or plus the operand's net direction on the segment.
Sides operand_sides(int dir, const Point2D& from, const Point2D& to, std::size_t lo,
                    std::size_t hi, const RayIndex& x_ray, const RayIndex& y_ray) noexcept {
    const Point2D mid = (from + to) * 0.5;
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    // Rise of the segment in the ray's frame: (x, y) -> (y, -x) when rotated.
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const int w = steep ? x_ray.winding(mid, lo, hi) : y_ray.winding(mid, lo, hi);
    // The ray leaves into the left side of a segment that falls in the frame.
    const int left = rise < 0.0 ? w : w + dir;
    const int right = rise < 0.0 ? w - dir : w;
    return Sides{left != 0, right != 0};
}

bool apply_op(PolygonBoolOp op, bool a, bool b) noexcept {
    switch (op) {
    case PolygonBoolOp::Union: return a || b;
    case PolygonBoolOp::Intersection: return a && b;
    case PolygonBoolOp::Difference: return a && !b;
    case PolygonBoolOp::Xor: return a != b;
    }
    return false;
}

// A directed boundary edge of the result and the input edges it lies on.
struct BoundaryEdge {
    std::size_t from;
    std::size_t to;
    std::vector<std::size_t> edges;
};

// Step 6: directed boundary edges of the result, result on the left.
std::vector<BoundaryEdge> select_boundary(const Arrangement& arr,
                                          const std::vector<Piece>& subject,
                                          const std::vector<Piece>& clip, PolygonBoolOp op) {
    std::vector<Segment> segments = tally_segments(subject, clip);
    const RayIndex s_x(arr, subject, false);
    const RayIndex s_y(arr, subject, true);
    const RayIndex c_x(arr, clip, false);
    const RayIndex c_y(arr, clip, true);
    std::vector<BoundaryEdge> out;
    for (Segment& s : segments) {
        const Point2D& from = arr.nodes[s.lo];
        const Point2D& to = arr.nodes[s.hi];
        const Sides a = operand_sides(s.subject_dir, from, to, s.lo, s.hi, s_x, s_y);
        const Sides b = operand_sides(s.clip_dir, from, to, s.lo, s.hi, c_x, c_y);
        const bool left = apply_op(op, a.left, b.left);
        const bool right = apply_op(op, a.right, b.right);
        if (left && !right) {
            out.push_back(BoundaryEdge{s.lo, s.hi, std::move(s.edges)});
        } else if (right && !left) {
            out.push_back(BoundaryEdge{s.hi, s.lo, std::move(s.edges)});
        }
    }
    // In node order, so tracing starts do not depend on edge numbering.
    std::sort(out.begin(), out.end(), [](const BoundaryEdge& a, const BoundaryEdge& b) {
        return a.from < b.from || (a.from == b.from && a.to < b.to);
    });
    return out;
}

// ---------------------------------------------------------------------------
// Loop tracing on node identities.

// Counterclockwise angle in [0, 2*PI) from the reversed incoming edge to an
// outgoing edge. The largest angle keeps the traced face on the left.
double turn_angle(const Point2D& reversed, const Point2D& out) noexcept {
    double ang = math::atan2(reversed.cross(out), reversed.dot(out));
    if (ang < 0.0) {
        ang += 2.0 * PI;
    }
    return ang;
}

// Split a cycle of boundary edges that leaves one node twice: the span
// between the two departures is its own cycle. Repeats until no node
// repeats.
std::vector<std::vector<std::size_t>> split_at_repeated_nodes(
    const std::vector<BoundaryEdge>& edges, std::vector<std::size_t> cycle) {
    std::vector<std::vector<std::size_t>> done;
    std::vector<std::vector<std::size_t>> pending;
    pending.push_back(std::move(cycle));
    while (!pending.empty()) {
        std::vector<std::size_t> cur = std::move(pending.back());
        pending.pop_back();
        std::size_t ia = cur.size();
        std::size_t ib = cur.size();
        std::unordered_map<std::size_t, std::size_t> seen;
        for (std::size_t j = 0; j < cur.size() && ia == cur.size(); ++j) {
            const std::size_t node = edges[cur[j]].from;
            const auto it = seen.find(node);
            if (it != seen.end()) {
                ia = it->second;
                ib = j;
            } else {
                seen.emplace(node, j);
            }
        }
        if (ia == cur.size()) {
            done.push_back(std::move(cur));
            continue;
        }
        std::vector<std::size_t> between(cur.begin() + static_cast<std::ptrdiff_t>(ia),
                                         cur.begin() + static_cast<std::ptrdiff_t>(ib));
        std::vector<std::size_t> rest(cur.begin(), cur.begin() + static_cast<std::ptrdiff_t>(ia));
        rest.insert(rest.end(), cur.begin() + static_cast<std::ptrdiff_t>(ib), cur.end());
        pending.push_back(std::move(between));
        pending.push_back(std::move(rest));
    }
    return done;
}

std::vector<std::size_t> common_edges(const std::vector<std::size_t>& a,
                                      const std::vector<std::size_t>& b) {
    std::vector<std::size_t> out;
    for (const std::size_t e : a) {
        if (std::find(b.begin(), b.end(), e) != b.end()) {
            out.push_back(e);
        }
    }
    return out;
}

// One step of a traced cycle: the node it leaves, and the input edges
// that the boundary edge it leaves along lies on (none for a chord that
// replaced a thin part, see cut_thin_parts).
struct Step {
    std::size_t node;
    const std::vector<std::size_t>* edges;
};

// Node positions of one cycle of boundary edges. A node that the result
// passes once (one outgoing boundary edge), between two boundary edges
// that lie on one common input edge, is a member that splits that edge
// and nothing else: the run of such nodes is the one input edge, so the
// loop keeps only the nodes where the run starts and ends. A run never
// spans two input edges. A run is kept whole when the segment between
// its start and end nodes is itself a boundary edge (blocked_segments,
// sorted keys of unordered node pairs), so that two loops never share a
// segment.
std::vector<std::size_t> loop_nodes(const std::vector<Step>& steps,
                                    const std::vector<std::size_t>& out_degree,
                                    const std::vector<std::uint64_t>& blocked_segments) {
    const std::size_t m = steps.size();
    std::vector<char> passes(m, 0);
    std::size_t start = m;
    for (std::size_t j = 0; j < m; ++j) {
        const Step& in = steps[(j + m - 1) % m];
        const Step& out = steps[j];
        passes[j] = static_cast<char>(out_degree[out.node] == 1 &&
                                      !common_edges(*in.edges, *out.edges).empty());
        if (passes[j] == 0 && start == m) {
            start = j;
        }
    }
    std::vector<std::size_t> nodes;
    nodes.reserve(m);
    if (start == m) {
        for (const Step& st : steps) {
            nodes.push_back(st.node);
        }
        return nodes;
    }
    std::vector<std::size_t> kept_pos;
    kept_pos.reserve(m);
    std::vector<std::size_t> run;
    for (std::size_t step = 0; step < m; ++step) {
        const std::size_t j = (start + step) % m;
        const Step& out = steps[j];
        if (passes[j] != 0) {
            std::vector<std::size_t> shared = common_edges(run, *out.edges);
            if (!shared.empty()) {
                run = std::move(shared);
                continue;
            }
        }
        kept_pos.push_back(step);
        run = *out.edges;
    }
    const std::size_t kcount = kept_pos.size();
    for (std::size_t k = 0; k < kcount; ++k) {
        const std::size_t p1 = kept_pos[k];
        const std::size_t p2 = k + 1 < kcount ? kept_pos[k + 1] : kept_pos[0] + m;
        const std::size_t a = steps[(start + p1) % m].node;
        const std::size_t b = steps[(start + p2) % m].node;
        nodes.push_back(a);
        if (p2 > p1 + 1) {
            const std::uint64_t key = segment_key(std::min(a, b), std::max(a, b));
            if (std::binary_search(blocked_segments.begin(), blocked_segments.end(), key)) {
                for (std::size_t p = p1 + 1; p < p2; ++p) {
                    nodes.push_back(steps[(start + p) % m].node);
                }
            }
        }
    }
    return nodes;
}

// Trace the selected edges into closed cycles of boundary edges. Every
// node of a consistent selection has as many outgoing as incoming edges,
// so each walk returns to its start. A walk that cannot continue is a
// topology failure, reported through all_closed.
std::vector<std::vector<std::size_t>> trace_cycles(const Arrangement& arr,
                                                   const std::vector<BoundaryEdge>& edges,
                                                   bool& all_closed) {
    all_closed = true;
    std::vector<std::vector<std::size_t>> outgoing(arr.nodes.size());
    for (std::size_t k = 0; k < edges.size(); ++k) {
        outgoing[edges[k].from].push_back(k);
    }
    std::vector<char> used(edges.size(), 0);
    std::vector<std::vector<std::size_t>> cycles;
    for (std::size_t start = 0; start < edges.size(); ++start) {
        if (used[start] != 0) {
            continue;
        }
        used[start] = 1;
        std::vector<std::size_t> cycle{start};
        std::size_t prev = edges[start].from;
        std::size_t current = edges[start].to;
        while (current != edges[start].from) {
            const Point2D reversed = arr.nodes[prev] - arr.nodes[current];
            std::size_t best = edges.size();
            double best_ang = 0.0;
            for (const std::size_t k : outgoing[current]) {
                if (used[k] != 0) {
                    continue;
                }
                const double ang = turn_angle(reversed, arr.nodes[edges[k].to] - arr.nodes[current]);
                if (best == edges.size() || ang > best_ang) {
                    best = k;
                    best_ang = ang;
                }
            }
            if (best == edges.size()) {
                all_closed = false;
                return {};
            }
            used[best] = 1;
            cycle.push_back(best);
            prev = current;
            current = edges[best].to;
        }
        for (std::vector<std::size_t>& part : split_at_repeated_nodes(edges, std::move(cycle))) {
            cycles.push_back(std::move(part));
        }
    }
    return cycles;
}

// Consecutive duplicates and a closing duplicate do not count. The
// comparison is the closed GEOMETRIC_EPS test validate() uses for the
// same count, so a loop validate() calls degenerate for fewer than
// three distinct vertices is still dropped.
bool fewer_than_three_distinct(const std::vector<Point2D>& loop) noexcept {
    if (loop.size() < 3) {
        return true;
    }
    const Point2D* last = &loop.front();
    std::size_t count = 1;
    for (std::size_t i = 1; i < loop.size(); ++i) {
        if (!last->nearly_equals(loop[i], policy::GEOMETRIC_EPS)) {
            last = &loop[i];
            ++count;
        }
    }
    if (count > 1 && loop.front().nearly_equals(*last, policy::GEOMETRIC_EPS)) {
        --count;
    }
    return count < 3;
}

// Drop a loop that is thinner than the shared width cut, or that has
// fewer than three distinct vertices. Exactly 2*GEOMETRIC_EPS is thin.
// The extra ulp absorbs the rounding of the stored height. A strip of
// height 3*GEOMETRIC_EPS stays on the thick side at every placement.
bool drop_thin_loop(const std::vector<Point2D>& loop) noexcept {
    if (fewer_than_three_distinct(loop)) {
        return true;
    }
    return detail::thinner_than_width_cut(loop);
}

// The chord a->b may replace a part of a loop when no other vertex of the
// loop that remains is coincident with it and no edge of that loop, other
// than the two that meet the chord's ends, crosses it.
bool chord_is_clear(const std::vector<Point2D>& kept, std::size_t ia, std::size_t ib) noexcept {
    const Point2D& a = kept[ia];
    const Point2D& b = kept[ib];
    const std::size_t n = kept.size();
    for (std::size_t k = 0; k < n; ++k) {
        if (k != ia && k != ib && coincident(kept[k], a, b)) {
            return false;
        }
        const std::size_t k2 = (k + 1) % n;
        if (k == ia || k == ib || k2 == ia || k2 == ib) {
            continue;
        }
        if (edges_cross(a, b, kept[k], kept[k2])) {
            return false;
        }
    }
    return true;
}

// Twice the signed area of a part of a loop, taken relative to its first
// node so that the coordinate magnitude does not enter. The result is on
// the left of every boundary edge, so a positive part encloses result
// and a negative part encloses complement.
double part_twice_area(const std::vector<Point2D>& part) noexcept {
    const Point2D& o = part.front();
    double twice = 0.0;
    for (std::size_t k = 1; k + 1 < part.size(); ++k) {
        const Point2D a = part[k] - o;
        const Point2D b = part[k + 1] - o;
        twice += a.x * b.y - a.y * b.x;
    }
    return twice;
}

// Step 7, first part: thin parts of a loop. Two nodes of one cycle that
// are not neighbours on it and lie no farther apart than the width cut
// (2*GEOMETRIC_EPS plus one ulp, the cut that drops a thin loop) split the
// cycle into two parts, each closed by the chord between the two nodes.
// When exactly one part is itself thin and encloses result (its signed
// area is not negative), it is a needle of the result attached through a
// chord no wider than a thin loop. That part is cut off and the chord
// replaces it, exactly as a thin loop of its own would be dropped. So a
// channel of the result no wider than 2*GEOMETRIC_EPS is never left half
// open: where it ends in a node pair within the cut it is closed,
// whichever operand or step made it. A thin part that encloses
// complement (a slot) is not filled: its other side may be another loop
// of the result, and a gap wider than GEOMETRIC_EPS between two loops is
// kept (close_coincident_gaps closes gaps no wider than GEOMETRIC_EPS).
// A chord that another vertex lies on, or that another edge crosses, is
// not used. Pairs are tried in increasing (first, second) position and
// the search restarts after every cut, so the result does not depend on
// anything but the cycle. The part that is kept keeps the cycle's start
// when it contains it.
void cut_thin_parts(const Arrangement& arr, std::vector<Step>& steps,
                    const std::vector<std::size_t>& no_edges) {
    bool changed = true;
    while (changed && steps.size() > 3) {
        changed = false;
        const std::size_t m = steps.size();
        std::vector<Point2D> pts(m);
        for (std::size_t k = 0; k < m; ++k) {
            pts[k] = arr.nodes[steps[k].node];
        }
        const double cut = 2.0 * policy::GEOMETRIC_EPS + detail::placement_ulp(pts);
        const std::vector<std::size_t> order = order_by_x(pts);
        std::vector<std::pair<std::size_t, std::size_t>> pairs;
        for (std::size_t k = 0; k < m; ++k) {
            const Point2D& p = pts[order[k]];
            for (std::size_t q = k + 1; q < m; ++q) {
                const Point2D& r = pts[order[q]];
                if (r.x - p.x > cut) {
                    break;
                }
                if ((r - p).length_sq() > cut * cut) {
                    continue;
                }
                const std::size_t i = std::min(order[k], order[q]);
                const std::size_t j = std::max(order[k], order[q]);
                if (j == i + 1 || (i == 0 && j == m - 1)) {
                    continue;
                }
                pairs.emplace_back(i, j);
            }
        }
        std::sort(pairs.begin(), pairs.end());
        for (const auto& [i, j] : pairs) {
            std::vector<Point2D> inner(pts.begin() + static_cast<std::ptrdiff_t>(i),
                                       pts.begin() + static_cast<std::ptrdiff_t>(j) + 1);
            std::vector<Point2D> outer(pts.begin(), pts.begin() + static_cast<std::ptrdiff_t>(i) + 1);
            outer.insert(outer.end(), pts.begin() + static_cast<std::ptrdiff_t>(j), pts.end());
            const bool inner_thin = drop_thin_loop(inner);
            const bool outer_thin = drop_thin_loop(outer);
            if (inner_thin == outer_thin) {
                continue;
            }
            // Only a part that encloses result (a needle) is cut. A thin
            // part that encloses complement is a slot, and its far side
            // may be another loop of the result: filling it would lay the
            // chord onto that loop, so a thin gap between two loops stays
            // a gap (eps_boundary_contract).
            if (part_twice_area(inner_thin ? inner : outer) < 0.0) {
                continue;
            }
            if (inner_thin) {
                // Keep 0..i, the chord i->j, then j..m-1.
                if (!chord_is_clear(outer, i, i + 1)) {
                    continue;
                }
                steps[i].edges = &no_edges;
                steps.erase(steps.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                            steps.begin() + static_cast<std::ptrdiff_t>(j));
            } else {
                // Keep i..j, then the chord j->i.
                if (!chord_is_clear(inner, 0, inner.size() - 1)) {
                    continue;
                }
                steps[j].edges = &no_edges;
                std::vector<Step> kept(steps.begin() + static_cast<std::ptrdiff_t>(i),
                                       steps.begin() + static_cast<std::ptrdiff_t>(j) + 1);
                steps.swap(kept);
            }
            changed = true;
            break;
        }
    }
}

// Step 7: loops of node coordinates. Thin parts are cut off first; a
// cycle whose own nodes form a thin loop is dropped, then pass-through
// nodes are removed. A loop of fewer than three nodes or of
// zero area is not a loop.
std::vector<std::vector<Point2D>> trace_loops(const Arrangement& arr,
                                              const std::vector<BoundaryEdge>& edges,
                                              bool& all_closed) {
    const std::vector<std::vector<std::size_t>> cycles = trace_cycles(arr, edges, all_closed);
    std::vector<std::size_t> out_degree(arr.nodes.size(), 0);
    std::vector<std::uint64_t> blocked_segments;
    blocked_segments.reserve(edges.size());
    for (const BoundaryEdge& e : edges) {
        ++out_degree[e.from];
        blocked_segments.push_back(segment_key(std::min(e.from, e.to), std::max(e.from, e.to)));
    }
    std::sort(blocked_segments.begin(), blocked_segments.end());
    blocked_segments.erase(std::unique(blocked_segments.begin(), blocked_segments.end()),
                           blocked_segments.end());
    const std::vector<std::size_t> no_edges;
    std::vector<std::vector<Point2D>> loops;
    for (const std::vector<std::size_t>& cycle : cycles) {
        std::vector<Step> steps;
        steps.reserve(cycle.size());
        for (const std::size_t k : cycle) {
            steps.push_back(Step{edges[k].from, &edges[k].edges});
        }
        // Start at the cycle's lowest node (no node repeats on a cycle), so
        // the thin-part search below sees the same sequence whatever edge
        // began the trace.
        const auto lowest = std::min_element(
            steps.begin(), steps.end(),
            [](const Step& a, const Step& b) { return a.node < b.node; });
        std::rotate(steps.begin(), lowest, steps.end());
        cut_thin_parts(arr, steps, no_edges);
        std::vector<Point2D> raw;
        raw.reserve(steps.size());
        for (const Step& st : steps) {
            raw.push_back(arr.nodes[st.node]);
        }
        if (drop_thin_loop(raw)) {
            continue;
        }
        const std::vector<std::size_t> nodes = loop_nodes(steps, out_degree, blocked_segments);
        if (nodes.size() < 3) {
            continue;
        }
        std::vector<Point2D> loop;
        loop.reserve(nodes.size());
        for (const std::size_t node : nodes) {
            loop.push_back(arr.nodes[node]);
        }
        if (std::abs(Geometry::signed_area(loop)) > 0.0) {
            loops.push_back(std::move(loop));
        }
    }
    return loops;
}

// ---------------------------------------------------------------------------
// Result assembly.

// Returns a clockwise copy of the given loop. Holes are stored
// clockwise (Region convention: outer boundary CCW, holes CW).
std::vector<Point2D> as_clockwise(const std::vector<Point2D>& loop) {
    std::vector<Point2D> out = loop;
    if (Geometry::signed_area(out) > 0.0) {
        std::reverse(out.begin(), out.end());
    }
    return out;
}

// Step 6, second part: complement faces no wider than GEOMETRIC_EPS.
// Routing edges through nodes within GEOMETRIC_EPS can leave a face
// between pieces whose sides are coincident: three nodes pairwise more
// than GEOMETRIC_EPS apart (so none merge) can bound a sliver whose width
// is below GEOMETRIC_EPS, which both operands may then leave uncovered
// although both covered it before the routing. Two places within
// GEOMETRIC_EPS are one place, so a gap no wider than GEOMETRIC_EPS is
// closed, as two shapes exactly GEOMETRIC_EPS apart are one region. The
// faces of the complement are traced with the same turn rule on the
// selected edges reversed (the complement on the left); a face whose
// width (detail::loop_width, plus one ulp of placement) is at most
// GEOMETRIC_EPS has its boundary edges removed from the selection, so
// the result covers it. Every removed edge has the result on its other
// side, so every remaining edge still has the result on its left and the
// selection stays closed. Where the result touches itself at two nodes
// around such a gap, its own trace would split the gap's boundary across
// two loops that each look wide, and removing a node that passes on one
// of them would lay its edge onto the other loop's edge. A gap wider than
// GEOMETRIC_EPS is not touched (a pinched gap of 1.5*GEOMETRIC_EPS between
// two shapes stays, see eps_boundary_contract).
std::vector<BoundaryEdge> close_coincident_gaps(const Arrangement& arr,
                                                std::vector<BoundaryEdge> edges) {
    std::vector<BoundaryEdge> reversed;
    reversed.reserve(edges.size());
    for (const BoundaryEdge& e : edges) {
        reversed.push_back(BoundaryEdge{e.to, e.from, {}});
    }
    bool closed = true;
    const std::vector<std::vector<std::size_t>> faces = trace_cycles(arr, reversed, closed);
    if (!closed) {
        return edges;  // The result's own trace reports the failure.
    }
    std::vector<char> removed(edges.size(), 0);
    bool any = false;
    for (const std::vector<std::size_t>& face : faces) {
        std::vector<Point2D> loop;
        loop.reserve(face.size());
        for (auto it = face.rbegin(); it != face.rend(); ++it) {
            loop.push_back(arr.nodes[edges[*it].from]);
        }
        const double cut = policy::GEOMETRIC_EPS + detail::placement_ulp(loop);
        if (!(detail::loop_width(loop) > cut)) {
            for (const std::size_t k : face) {
                removed[k] = 1;
            }
            any = true;
        }
    }
    if (!any) {
        return edges;
    }
    std::vector<BoundaryEdge> kept;
    kept.reserve(edges.size());
    for (std::size_t k = 0; k < edges.size(); ++k) {
        if (removed[k] == 0) {
            kept.push_back(std::move(edges[k]));
        }
    }
    return kept;
}

// Classify traced loops, drop a thin loop, and nest each hole
// in the smallest outer that strictly contains one of its vertices.
// A vertex on the outer boundary is not a containment witness, so a
// corner touch stays two shapes. Outers are emitted before holes.
// An empty loop list is an empty result with error None.
// Thin means the loop's own width is at most 2*GEOMETRIC_EPS, plus
// one ulp of its largest absolute coordinate. That decision does not
// use the rounded shoelace area.
PolyBoolResult loops_to_result(std::vector<std::vector<Point2D>> loops) {
    loops.erase(std::remove_if(loops.begin(), loops.end(),
                               [](const std::vector<Point2D>& loop) {
                                   return drop_thin_loop(loop);
                               }),
                loops.end());
    if (loops.empty()) {
        return PolyBoolResult{};
    }

    std::vector<std::vector<Point2D>> outer_loops;
    std::vector<std::vector<Point2D>> hole_loops;
    for (auto& loop : loops) {
        if (Geometry::signed_area(loop) > 0.0) {
            outer_loops.push_back(std::move(loop));
        } else {
            hole_loops.push_back(std::move(loop));
        }
    }
    if (outer_loops.empty() && !hole_loops.empty()) {
        PolyBoolResult topo_error;
        topo_error.error = KernelError::BooleanTopologyError;
        return topo_error;
    }

    std::vector<std::vector<std::size_t>> holes_of(outer_loops.size());
    for (std::size_t h = 0; h < hole_loops.size(); ++h) {
        const std::vector<Point2D>& hole = hole_loops[h];
        std::size_t best = outer_loops.size();
        double best_area = 0.0;
        for (std::size_t i = 0; i < outer_loops.size(); ++i) {
            bool inside = false;
            for (const Point2D& v : hole) {
                if (point_in_poly(v, outer_loops[i]) == 1) {
                    inside = true;
                    break;
                }
            }
            if (!inside) continue;
            const double a = std::abs(Geometry::signed_area(outer_loops[i]));
            if (best == outer_loops.size() || a < best_area) {
                best = i;
                best_area = a;
            }
        }
        if (best < outer_loops.size()) {
            holes_of[best].push_back(h);
        } else {
            PolyBoolResult topo_error;
            topo_error.error = KernelError::BooleanTopologyError;
            return topo_error;
        }
    }

    std::vector<PolygonWithHoles> shapes;
    for (std::size_t i = 0; i < outer_loops.size(); ++i) {
        PolygonWithHoles pwh;
        pwh.outer = Polygon2D(outer_loops[i]);
        for (const std::size_t h : holes_of[i]) {
            pwh.holes.push_back(Polygon2D(as_clockwise(hole_loops[h])));
        }
        ensure_winding(pwh);
        shapes.push_back(std::move(pwh));
    }

    PolyBoolResult res;
    for (const auto& l : outer_loops) {
        res.polygons.push_back(l);
    }
    for (const auto& l : hole_loops) {
        res.polygons.push_back(as_clockwise(l));
    }
    res.shapes = std::move(shapes);
    return res;
}

} // namespace

PolyBoolResult polygon_boolean(
    std::span<const Point2D> subject,
    std::span<const Point2D> clip,
    PolygonBoolOp op) noexcept {

    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    PolyBoolResult empty_res;
    auto budget_fail = [&]() {
        PolyBoolResult over;
        over.error = KernelError::WorkBudgetExceeded;
        return over;
    };

    // 1. Input validation: the reason for an empty result is
    // reported through PolyBoolResult::error instead of being swallowed.
    const KernelError subject_err = validate_span(subject);
    if (subject_err != KernelError::None) {
        empty_res.error = subject_err;
        return empty_res;
    }
    const KernelError clip_err = validate_span(clip);
    if (clip_err != KernelError::None) {
        empty_res.error = clip_err;
        return empty_res;
    }

    const auto S = normalize_ccw(subject);
    const auto C = normalize_ccw(clip);

    // 2. Self-intersection guard (bow-tie inputs rejected). Both operands
    // report KernelError::SelfIntersectingPolygon, which distinguishes the
    // rejection from a valid empty result (error == None).
    if (is_self_intersecting(S) || is_self_intersecting(C)) {
        if (detail::budget_exceeded()) {
            return budget_fail();
        }
        empty_res.error = KernelError::SelfIntersectingPolygon;
        return empty_res;
    }
    if (detail::budget_exceeded()) {
        return budget_fail();
    }

    // 3. One arrangement, one selection, one trace (see the file header).
    const Arrangement arr = build_arrangement(S, C, op == PolygonBoolOp::Difference);
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    const std::vector<Piece> s_pieces = pieces_of(arr, 0, arr.subject_edges);
    const std::vector<Piece> c_pieces = pieces_of(arr, arr.subject_edges, arr.edge_from.size());
    const std::vector<BoundaryEdge> selected =
        close_coincident_gaps(arr, select_boundary(arr, s_pieces, c_pieces, op));
    if (detail::budget_exceeded()) {
        return budget_fail();
    }

    // An unclosed walk is a topology failure: reported through the error
    // channel and never swallowed into a partial result.
    bool all_closed = true;
    auto loops = trace_loops(arr, selected, all_closed);
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    if (!all_closed) {
        PolyBoolResult topo_error;
        topo_error.error = KernelError::BooleanTopologyError;
        return topo_error;
    }
    return loops_to_result(std::move(loops));
}

} // namespace nscad::kernel
