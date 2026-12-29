// NSCAD 2D CAD Kernel - 2D R-Tree Spatial Index
// Hierarchical spatial bounding box index for O(log N) point and box queries.
#ifndef NSCAD_SPATIAL_INDEX_HPP
#define NSCAD_SPATIAL_INDEX_HPP

#include "geometry.hpp"
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace nscad::kernel {

/// 2D R-Tree Spatial Index using Guttman's quadratic split algorithm.
/// Optimized for CAD entity bounding boxes (AABB).
class SpatialIndex {
public:
    static constexpr std::size_t MAX_CHILDREN = 16;
    static constexpr std::size_t MIN_CHILDREN = 4;
    // R-tree bounding-box enlargement tie-breaker tolerance (m^2).
    static constexpr double AREA_EPS = 1e-5;

    SpatialIndex() noexcept;
    ~SpatialIndex();

    SpatialIndex(SpatialIndex&&) noexcept;
    SpatialIndex& operator=(SpatialIndex&&) noexcept;

    SpatialIndex(const SpatialIndex&) = delete;
    SpatialIndex& operator=(const SpatialIndex&) = delete;

    /// Inserts an entity with its bounding box into the spatial index.
    ///
    /// The index rejects empty boxes and ids that are already indexed, so an
    /// entity id can never appear twice in the tree.
    /// @return true if the entity was inserted, false if the box was empty or
    ///         the id was already indexed (in which case nothing changes).
    bool insert(uint64_t entity_id, const Bounds2D& bounds);

    /// Removes an entity by ID from the spatial index.
    /// @return true if entity was found and removed.
    bool remove(uint64_t entity_id);

    /// Clears all entries from the index.
    void clear() noexcept;

    /// Verifies structural invariants of the tree (used by tests).
    /// @return true if the tree is structurally consistent.
    [[nodiscard]] bool check_invariants() const;

    /// Returns the number of indexed entities.
    [[nodiscard]] std::size_t size() const noexcept { return count_; }

    /// Returns true if the index has no entities.
    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }

    /// Returns the bounding box enclosing all indexed entities.
    [[nodiscard]] Bounds2D bounds() const noexcept;

    // ----- Spatial Queries -----

    /// Finds all entities whose bounding box contains `pt`
    /// (expanded by `tolerance`). Returns an empty list for a non-finite or
    /// negative `tolerance`.
    [[nodiscard]] std::vector<uint64_t> query_point(const Point2D& pt, double tolerance = 0.0) const;

    /// Finds all entities whose bounding box is FULLY inside `box`
    /// (AutoCAD blue box select).
    [[nodiscard]] std::vector<uint64_t> query_window(const Bounds2D& box) const;

    /// Finds all entities whose bounding box INTERSECTS `box`
    /// (AutoCAD green crossing select).
    [[nodiscard]] std::vector<uint64_t> query_crossing(const Bounds2D& box) const;

    struct Node; // Opaque node structure implemented in src/selection/SpatialIndex.cpp

private:
    std::unique_ptr<Node> root_;
    std::size_t count_{0};
    /// id -> indexed bounds; mirrors the tree content. count_ == boxes_.size().
    std::unordered_map<uint64_t, Bounds2D> boxes_;
};

} // namespace nscad::kernel

#endif // NSCAD_SPATIAL_INDEX_HPP
