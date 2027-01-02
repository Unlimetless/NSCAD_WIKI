// NSCAD 2D CAD Kernel - Multi-Ring Polygon Offset
// Every simple ring of the parallel curve of a Polygon2D.
#ifndef NSCAD_OFFSET_RINGS_HPP
#define NSCAD_OFFSET_RINGS_HPP

#include "geometry.hpp"
#include "region.hpp"
#include <vector>

namespace nscad::kernel {

/// Every simple ring of the parallel curve. When offset() returns a
/// ring, the list is that ring, bit-identical to offset(). When
/// offset() is empty, the rings are the region P minus the edge pieces
/// (inset) or P union the edge pieces (outset), evaluated as one
/// arrangement of P and every piece. P is the source with consecutive
/// vertices within GEOMETRIC_EPS merged; the construction is defined
/// only when P is simple (is_simple). A valid source whose P is not
/// simple, for example one with an edge one to three GEOMETRIC_EPS long
/// that folds back so that its neighbours cross, has no construction
/// result: when offset() is empty for it, the list is empty too. The
/// piece of edge i is its strip
/// (a, b, b+shift, a+shift) with the Y8 corner region at its end vertex
/// attached where that vertex is on the convex side of the offset: the
/// region bounded by the vertex, the two shifted endpoints and the
/// join, which is the shifted-line intersection M while |M-V| is at
/// most L = miter_limit*|distance|, otherwise the square cut at
/// distance L. A piece narrower than 2*GEOMETRIC_EPS (an edge shorter
/// than that) is joined to the piece of its neighbour across a vertex
/// on the convex side (the previous edge when its start vertex is
/// convex, else the next edge), so its corner region is applied; one
/// that is concave at both ends lies where both neighbouring strips
/// overlap it and is not applied.
/// There is no post-pass that moves, snaps or drops geometry; only
/// vertices exactly on the segment between their neighbours are
/// removed.
///
/// Each returned ring is simple, valid, oriented with the source, and
/// the rings have disjoint interiors. Clearance contract: a ring that
/// offset() returns keeps its clearance as documented there; every
/// ring of the construction is at least |distance| - GEOMETRIC_EPS
/// from the source, and may come closer than |distance| by at most
/// GEOMETRIC_EPS (the kernel's equality tolerance), because the
/// boolean resolves nodes within GEOMETRIC_EPS as one node. Where the region
/// narrows to a GEOMETRIC_EPS wide channel the stored doubles decide
/// whether it is one ring or two, and two rings may share a vertex.
/// The total area agrees with the exact region within GEOMETRIC_EPS
/// times the perimeter.
///
/// Every list the construction builds is checked, exactly or with a
/// provably conservative bound, against the original source (not the
/// merged copy P) before it is returned: each ring is simple, at least
/// |distance| - GEOMETRIC_EPS from every source edge, on the offset
/// side of the source, and the rings have disjoint interiors. A list
/// that fails any check is not returned: the list is empty (a
/// rejected case), never a list that breaks this contract. An inset
/// hole is a construction defect and the list is empty. An outset hole
/// cannot be represented by this list, so the list is empty rather
/// than dropping the hole. An arrangement error or an invalid piece
/// empties the whole list; a partial set is not a result. offset_entity
/// then sets DegeneratePolyline, or WorkBudgetExceeded when the
/// topology work budget is exhausted.
/// If err is not null, every return writes *err: None on success or a
/// valid empty result, the validate() code on invalid input,
/// InvalidCoordinates for a non-finite distance or miter_limit,
/// InvalidTolerance for miter_limit < 1, SelfIntersectingPolygon when
/// the construction ring is not simple, BooleanTopologyError when the
/// construction or the output check fails, WorkBudgetExceeded when
/// policy::MAX_TOPOLOGY_WORK is hit. The first ring owns the lowest
/// source edge of the counter-clockwise copy, and the piece of that
/// edge nearest vertex 0; the rest follow by source edge.
[[nodiscard]] std::vector<Polygon2D> offset_rings(const Polygon2D& polygon, double distance,
                                                 double miter_limit = 4.0,
                                                 KernelError* err = nullptr);

/// Parallel curve of a closed line+arc ring. All-chord input takes
/// offset_rings(Polygon2D) and stays bit-identical to that path. A
/// circular arc of radius r becomes radius r - distance when the
/// counter-clockwise copy is offset along its left normal (positive
/// distance insets). An arc whose offset radius is not positive is
/// dropped and the neighbouring edges join in the shared arrangement.
/// The list is empty only when the whole ring vanishes, the input is
/// invalid, or a check fails. If err is not null, every return writes
/// *err with the same codes as offset_rings(Polygon2D).
[[nodiscard]] std::vector<BulgeRing> offset_rings(const BulgeRing& ring, double distance,
                                                 double miter_limit = 4.0,
                                                 KernelError* err = nullptr);

} // namespace nscad::kernel

#endif // NSCAD_OFFSET_RINGS_HPP
