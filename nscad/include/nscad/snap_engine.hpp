// NSCAD 2D CAD Kernel - Object Snap (O-SNAP) Engine
// Geometric snapping for Endpoint, Midpoint, Center, Intersection, Perpendicular, and Nearest.
#ifndef NSCAD_SNAP_ENGINE_HPP
#define NSCAD_SNAP_ENGINE_HPP

#include "geometry.hpp"
#include "entities.hpp"
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace nscad::kernel {

class CadDatabase;

enum class SnapMode : uint8_t {
    None = 0,
    Endpoint,
    Midpoint,
    Center,
    Intersection,
    Perpendicular,
    Nearest,
    Grip,
    Tangent
};

using SnapFlags = uint32_t;
inline constexpr SnapFlags SNAP_NONE          = 0;
inline constexpr SnapFlags SNAP_ENDPOINT      = 1 << 0;
inline constexpr SnapFlags SNAP_MIDPOINT      = 1 << 1;
inline constexpr SnapFlags SNAP_CENTER        = 1 << 2;
inline constexpr SnapFlags SNAP_INTERSECTION  = 1 << 3;
inline constexpr SnapFlags SNAP_PERPENDICULAR = 1 << 4;
inline constexpr SnapFlags SNAP_NEAREST       = 1 << 5;
inline constexpr SnapFlags SNAP_ALL           = 0x3F;
inline constexpr SnapFlags SNAP_GRIP          = 1 << 6;
inline constexpr SnapFlags SNAP_TANGENT       = 1u << 7;

/// Query whether an EntityType natively supports a specific SnapMode.
[[nodiscard]] inline constexpr bool snap_supports(EntityType type, SnapMode mode) noexcept {
    if (mode == SnapMode::Grip) {
        return true;
    }
    switch (type) {
        case EntityType::Line:
        case EntityType::Polyline:
            return mode == SnapMode::Endpoint ||
                   mode == SnapMode::Midpoint ||
                   mode == SnapMode::Perpendicular ||
                   mode == SnapMode::Nearest;
        case EntityType::Arc:
            return mode == SnapMode::Endpoint ||
                   mode == SnapMode::Midpoint ||
                   mode == SnapMode::Center ||
                   mode == SnapMode::Nearest ||
                   mode == SnapMode::Tangent;
        case EntityType::Circle:
            return mode == SnapMode::Center ||
                   mode == SnapMode::Nearest ||
                   mode == SnapMode::Tangent;
        case EntityType::Ellipse:
            // Type-only query: a full ellipse still reports Endpoint and
            // Midpoint here. SnapEngine::snap drops those two modes at
            // runtime when the stored span is a full ellipse.
            return mode == SnapMode::Endpoint ||
                   mode == SnapMode::Midpoint ||
                   mode == SnapMode::Center ||
                   mode == SnapMode::Nearest;
        default:
            return false;
    }
}

struct SnapResult {
    bool snapped{false};
    Point2D point{0.0, 0.0};
    SnapMode mode{SnapMode::None};
    uint64_t entity_id{0};
    double distance{0.0};
    // Reason why the snap did not produce a point.
    // KernelError::InvalidCoordinates when the cursor is not finite.
    // KernelError::None when the input was valid, including when the
    // intersection pair cap stops the search early.
    KernelError error{KernelError::None};
    // True when policy::MAX_SNAP_PAIR_TESTS stopped the intersection
    // pair loop before every near pair was tested. point, mode,
    // entity_id and distance are the best candidate found before the
    // stop. error stays None. A scan that finishes on the cap, with no
    // pair left untested, leaves this false.
    bool truncated{false};
    // Intersection pair tests this call performed. Zero when
    // intersection snap is off or the cursor is not finite. At most
    // policy::MAX_SNAP_PAIR_TESTS.
    std::size_t pair_tests{0};
};

class SnapEngine {
public:
    // The tolerance is sanitized exactly like set_tolerance(): a
    // value that is not finite or not positive becomes 0.0 (NaN-safe).
    explicit SnapEngine(SnapFlags active_flags = SNAP_ALL, double tolerance = 10.0) noexcept
        : flags_{active_flags},
          tolerance_{(std::isfinite(tolerance) && tolerance > 0.0) ? tolerance : 0.0} {}

    [[nodiscard]] static constexpr bool supports(EntityType type, SnapMode mode) noexcept {
        return snap_supports(type, mode);
    }

    void set_active_modes(SnapFlags flags) noexcept { flags_ = flags; }
    [[nodiscard]] SnapFlags active_modes() const noexcept { return flags_; }

    // Same sanitization rule as the constructor (NaN-safe).
    void set_tolerance(double tol) noexcept {
        tolerance_ = (std::isfinite(tol) && tol > 0.0) ? tol : 0.0;
    }
    [[nodiscard]] double tolerance() const noexcept { return tolerance_; }

    /// Snaps cursor to pre-filtered entity candidates. Returns the closest valid snap point.
    /// Intersection pairs are ordered by squared distance from the cursor to
    /// each entity's conservative box (then by entity id) and stop at
    /// policy::MAX_SNAP_PAIR_TESTS. SnapResult::truncated reports that cut.
    [[nodiscard]] SnapResult snap(
        const Point2D& cursor,
        std::span<const CadEntity* const> candidates) const noexcept;

    /// Convenience overload: queries the database spatial index around cursor and snaps.
    /// The pair order, the cap and SnapResult::truncated are the same as the span overload.
    [[nodiscard]] SnapResult snap(
        const Point2D& cursor,
        const CadDatabase& db) const;

private:
    SnapFlags flags_{SNAP_ALL};
    double tolerance_{10.0};
};

/// Lock the cursor to the nearer axis through base. Equal |dx| and |dy| stays horizontal.
[[nodiscard]] Point2D snap_ortho(const Point2D& base, const Point2D& cursor) noexcept;

/// Lock the cursor direction to the nearest multiple of increment (radians). Distance is kept.
/// A non-positive increment leaves the cursor where it is.
[[nodiscard]] Point2D snap_polar(const Point2D& base, const Point2D& cursor, double increment) noexcept;

/// Lock the cursor to the nearest multiple of spacing, measured from origin.
/// A non-positive spacing leaves the cursor where it is.
[[nodiscard]] Point2D snap_grid(const Point2D& cursor, double spacing,
                                const Point2D& origin = Point2D{0.0, 0.0}) noexcept;

/// Tangent from `from` onto a circle or arc. The cursor only chooses the object and which of the two points.
/// A non-finite or negative tolerance returns an unsnapped SnapResult.
[[nodiscard]] SnapResult snap_tangent(const Point2D& from,
                                      const Point2D& cursor,
                                      const CadEntity& entity,
                                      double tolerance) noexcept;

} // namespace nscad::kernel

#endif // NSCAD_SNAP_ENGINE_HPP
