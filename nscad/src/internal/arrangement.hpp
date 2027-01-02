// NSCAD 2D CAD Kernel - INTERNAL N-ring planar arrangement.
// One owner of clustering, snap, crossings, winding, tracing, thin-part
// cuts, and loop nesting. Material selection stays in the public shells.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/region.hpp"

#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel::arrangement {

enum class Kind { Boolean, Region, Offset };

struct Policy {
    Kind kind = Kind::Region;
    bool subject_first = false;
    bool keep_near_crossings = false;
    bool split_first_cluster = false;
    bool no_snap_onto_first = false;
    bool stay_parallel = false;
    bool axis_straighten = false;
    bool skip_zero_edges = false;
    bool second_edge_snap = false;
};

struct Graph {
    std::vector<Point2D> nodes;
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    std::vector<std::vector<Point2D>> arranged;
    KernelError error{KernelError::None};
};

struct Half {
    std::size_t from = 0;
    std::size_t to = 0;
    std::size_t twin = 0;
    std::size_t next = 0;
    bool used = false;
};

// Builds one arrangement of the given rings. Opens a nested-or-local
// BudgetScope. On budget overflow, error is WorkBudgetExceeded and the
// graph is empty.
[[nodiscard]] Graph build(const std::vector<std::vector<Point2D>>& rings, const Policy& policy);

// Line+Arc arrangement. All-straight input takes build() and stays
// bit-identical to the chord graph. Arc edges stay arcs; there is no
// tessellation patch.
struct CurveGraph {
    std::vector<Point2D> nodes;
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    std::vector<double> bulges;
    std::vector<BulgeRing> arranged;
    KernelError error{KernelError::None};
};

[[nodiscard]] bool rings_are_straight(const std::vector<BulgeRing>& rings) noexcept;

[[nodiscard]] CurveGraph build_curves(const std::vector<BulgeRing>& rings, const Policy& policy);

[[nodiscard]] bool split_ring_xy_monotone(const BulgeRing& in, BulgeRing& out);

[[nodiscard]] Bounds2D monotone_arc_bounds(const Point2D& a, const Point2D& b,
                                           double bulge) noexcept;

[[nodiscard]] double curve_edge_heading(const Point2D& from, const Point2D& to,
                                        double bulge) noexcept;

[[nodiscard]] double curve_edge_curvature(const Point2D& from, const Point2D& to,
                                          double bulge) noexcept;

[[nodiscard]] bool ray_crosses_curve(const Point2D& pt, const Point2D& a, const Point2D& b,
                                     double bulge) noexcept;

[[nodiscard]] int curve_pair_hits(const Point2D& a1, const Point2D& a2, double bulge_a,
                                  const Point2D& b1, const Point2D& b2, double bulge_b,
                                  Point2D& hit1, Point2D& hit2) noexcept;

[[nodiscard]] int winding_on_curve_ray(const Point2D& pt, const BulgeRing& ring) noexcept;

[[nodiscard]] bool ray_crosses(const Point2D& pt, Point2D a, Point2D b) noexcept;

[[nodiscard]] int winding_on_ray(const Point2D& pt, const std::vector<Point2D>& ring, bool rotated,
                                 const Point2D& skip_from, const Point2D& skip_to) noexcept;

[[nodiscard]] int ring_dir_on_segment(const std::vector<Point2D>& ring, const Point2D& from,
                                      const Point2D& to) noexcept;

struct Sides {
    bool left = false;
    bool right = false;
};

[[nodiscard]] Sides ring_sides(const std::vector<Point2D>& ring, const Point2D& from,
                               const Point2D& to) noexcept;

[[nodiscard]] bool ring_contains(const std::vector<Point2D>& ring, const Point2D& p) noexcept;

class RingSideIndex {
public:
    RingSideIndex() = default;
    explicit RingSideIndex(const std::vector<Point2D>& ring);
    [[nodiscard]] Sides sides(const Point2D& from, const Point2D& to) const noexcept;
    [[nodiscard]] int dir_on_segment(const Point2D& from, const Point2D& to) const noexcept;
    [[nodiscard]] int winding_at(const Point2D& p) const noexcept;

private:
    std::vector<Point2D> ring_;
    double y0_ = 0.0;
    double ry0_ = 0.0;
    double y_scale_ = 0.0;
    double ry_scale_ = 0.0;
    std::vector<std::vector<std::size_t>> y_buckets_;
    std::vector<std::vector<std::size_t>> ry_buckets_;
};

[[nodiscard]] bool build_halves(const Graph& g, std::vector<Half>& halves);

// Walks every face of the arrangement. A positive-area face is material
// when `material(ctx, sample)` is true for an interior sample. A half is
// kept when its left face is material and its right face is not.
using FaceSampleMaterial = bool (*)(void* ctx, const Point2D& sample);

[[nodiscard]] bool build_curve_halves(const CurveGraph& g, std::vector<Half>& halves,
                                      std::vector<double>& half_bulge);

[[nodiscard]] bool classify_curve_faces(const CurveGraph& g, const std::vector<Half>& halves,
                                        const std::vector<double>& half_bulge,
                                        FaceSampleMaterial material, void* ctx,
                                        std::vector<char>& keep);

[[nodiscard]] bool trace_curve_loops(const CurveGraph& g, const std::vector<Half>& halves,
                                     const std::vector<double>& half_bulge,
                                     const std::vector<char>& keep, std::vector<BulgeRing>& loops,
                                     KernelError& error);

struct CurveBoolResult {
    std::vector<BulgeRing> loops;
    KernelError error{KernelError::None};
};

[[nodiscard]] CurveBoolResult curve_boolean_arranged(const BulgeRing& subject, const BulgeRing& clip,
                                                     PolygonBoolOp op);

[[nodiscard]] bool classify_faces(const Graph& g, const std::vector<Half>& halves,
                                  FaceSampleMaterial material, void* ctx,
                                  std::vector<char>& keep);

[[nodiscard]] bool trace_selected_loops(const Graph& g, const std::vector<Half>& halves,
                                        const std::vector<char>& keep,
                                        std::vector<std::vector<Point2D>>& loops,
                                        KernelError& error);

void split_repeated_nodes(std::vector<std::size_t> cycle,
                          std::vector<std::vector<std::size_t>>& out);

[[nodiscard]] std::vector<Region> nest_loops(std::vector<std::vector<Point2D>> loops,
                                             KernelError& error);

void cut_thin_parts(std::vector<Point2D>& loop);

// Two-ring boolean: arrangement, selection, gap close, and trace.
[[nodiscard]] PolyBoolResult polygon_boolean_arranged(const std::vector<Point2D>& subject,
                                                      const std::vector<Point2D>& clip,
                                                      PolygonBoolOp op);

[[nodiscard]] bool ring_self_intersects(const std::vector<Point2D>& poly) noexcept;

[[nodiscard]] bool segments_apart(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                                  const Point2D& b2) noexcept;

[[nodiscard]] bool proper_crossing(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                                   const Point2D& b2, Point2D& hit) noexcept;

}  // namespace nscad::kernel::arrangement
