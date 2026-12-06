// NSCAD 2D CAD Kernel - Closed-Form 2D Geometric Constraints
// Defines analytical constraints: Coincident, Horizontal, Vertical, Parallel, Perpendicular, FixedDistance.
#ifndef NSCAD_CONSTRAINT_HPP
#define NSCAD_CONSTRAINT_HPP

#include "geometry.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace nscad::kernel {

class CadDatabase;

/// Classification of geometric constraints supported by closed-form solver.
enum class ConstraintKind : uint8_t {
    Coincident = 0,   // p1 = p2 (snap to point / target)
    Horizontal,       // points / line aligned horizontally (equal y)
    Vertical,         // points / line aligned vertically (equal x)
    Parallel,         // two lines / directions have matching slope
    Perpendicular,    // two lines / directions are orthogonal (dot = 0)
    FixedDistance     // distance between points / line length equals target
};

[[nodiscard]] constexpr const char* to_string(ConstraintKind kind) noexcept {
    switch (kind) {
        case ConstraintKind::Coincident:    return "Coincident";
        case ConstraintKind::Horizontal:    return "Horizontal";
        case ConstraintKind::Vertical:      return "Vertical";
        case ConstraintKind::Parallel:      return "Parallel";
        case ConstraintKind::Perpendicular: return "Perpendicular";
        case ConstraintKind::FixedDistance: return "FixedDistance";
        default:                            return "Unknown";
    }
}

/// Anchor role for constraint attachment.
enum class ConstraintAnchor : uint8_t {
    Point = 0,        // Endpoint, center, or discrete coordinate
    Edge,             // Segment, chord, or boundary line
    Face              // Enclosed region, circle, or polygon
};

/// Representation of a single 2D geometric constraint.
struct Constraint {
    ConstraintKind kind{ConstraintKind::Coincident};
    uint64_t entity_a{0};
    uint64_t entity_b{0};             // 0 if single-entity/self-point constraint
    Point2D anchor_a{0.0, 0.0};       // Point for Point anchor, sample for Edge/Face
    Point2D anchor_b{0.0, 0.0};
    // Target position for Coincident/Point. Unset means "no explicit target"
    // (falls back to anchor_a/anchor_b depending on solve path) - world-origin
    // targets are therefore representable and distinct from "unset".
    std::optional<Point2D> target_point{};
    double distance{0.0};             // Target dimension for FixedDistance
    bool enabled{true};
};

/// Analytical closed-form 2D constraint solver.
class ConstraintSolver {
public:
    /// Default constructor. The solver holds no pointer to any database:
    /// the target database is always supplied at solve time.
    ConstraintSolver() = default;

    /// Adds a constraint to the solver. Returns true if valid.
    /// Returns false and stores nothing for a negative or non-finite distance,
    /// or a non-finite anchor or target point. Also for an
    /// unknown kind.
    bool add(Constraint c);

    /// Removes a constraint by zero-based index. Returns true if removed.
    bool remove(std::size_t index);

    /// Solves and applies all enabled constraints in standalone mode.
    ///
    /// All-or-nothing: on false the stored constraints are unchanged.
    ///
    /// This overload is the independent point-anchor solver: it only
    /// updates the anchors stored inside the registered constraints and
    /// never touches any CadDatabase. To solve against a database use
    /// `db.solve_constraints()` or `solver.solve(db)`.
    [[nodiscard]] bool solve();

    /// Solves and applies all enabled constraints targeting the specified database.
    ///
    /// All-or-nothing: every change goes through update_entity (validation,
    /// layer lock, transaction delta). On failure the document and the stored
    /// constraints are unchanged and db.last_error() names the cause
    /// (UnknownEntity, InvalidConstraint, or the update_entity/valid_entity error).
    [[nodiscard]] bool solve(CadDatabase& db);

    /// Clears all registered constraints.
    void clear() noexcept { constraints_.clear(); }

    /// Returns the number of constraints.
    [[nodiscard]] std::size_t size() const noexcept { return constraints_.size(); }

    /// Returns true if there are no registered constraints.
    [[nodiscard]] bool empty() const noexcept { return constraints_.empty(); }

    /// Read-only access to registered constraints.
    [[nodiscard]] const std::vector<Constraint>& constraints() const noexcept { return constraints_; }

    /// Mutable access to registered constraints.
    [[nodiscard]] std::vector<Constraint>& constraints() noexcept { return constraints_; }

private:
    std::vector<Constraint> constraints_;
};

} // namespace nscad::kernel

#endif // NSCAD_CONSTRAINT_HPP
