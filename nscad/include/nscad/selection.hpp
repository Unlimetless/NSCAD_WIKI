// NSCAD 2D CAD Kernel - Selection Set
// Defines an ordered, duplicate-free set of CAD entity IDs with spatial/layer filtering.
#ifndef NSCAD_SELECTION_HPP
#define NSCAD_SELECTION_HPP

#include "geometry.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace nscad::kernel {

class CadDatabase;

/// An ordered, duplicate-free container of entity IDs representing a CAD selection set.
///
/// Membership lookup, insertion and removal are O(1) average. The insertion
/// order of the ids is preserved. Removal leaves a tombstone (0) in place and
/// the id vector is compacted lazily when ids() is called.
///
/// SelectionSet, like CadDatabase, is not safe for concurrent use.
class SelectionSet {
public:
    SelectionSet() = default;

    /// Adds an entity ID. Returns true if added, false if already present or 0.
    bool add(uint64_t id);

    /// Removes an entity ID. Returns true if removed, false if not found.
    bool remove(uint64_t id);

    /// Toggles entity membership (adds if absent, removes if present).
    void toggle(uint64_t id);

    /// Clears all selected entity IDs.
    void clear() noexcept;

    /// Checks if an entity ID is selected.
    [[nodiscard]] bool contains(uint64_t id) const noexcept;

    /// Returns the number of selected entities.
    [[nodiscard]] std::size_t size() const noexcept { return pos_.size(); }

    /// Returns true if the selection set is empty.
    [[nodiscard]] bool empty() const noexcept { return pos_.empty(); }

    /// Accesses the ordered list of selected entity IDs.
    [[nodiscard]] const std::vector<uint64_t>& ids() const;

    // ----- Bulk Selection Queries (with selectable_only filtering) -----

    /// Selects all entities in the database.
    void select_all(const CadDatabase& db, bool selectable_only = true);

    /// Selects entities strictly inside the given box.
    void select_window(const CadDatabase& db, const Bounds2D& box, bool selectable_only = true);

    /// Selects entities intersecting or inside the given crossing box.
    void select_crossing(const CadDatabase& db, const Bounds2D& box, bool selectable_only = true);

    /// Selects entities residing on the specified layer (case-insensitive).
    void select_by_layer(const CadDatabase& db, const std::string& layer, bool selectable_only = true);

    /// Computes the union bounding box of all selected entities.
    [[nodiscard]] Bounds2D bounds(const CadDatabase& db) const noexcept;

private:
    /// Removes tombstone entries and rebuilds the id -> index map.
    void compact() const;

    // Mutable for the lazy compaction performed by ids().
    mutable std::vector<uint64_t> ids_;
    mutable std::unordered_map<uint64_t, std::size_t> pos_;
    mutable std::size_t tombstones_{0};
};

} // namespace nscad::kernel

#endif // NSCAD_SELECTION_HPP
