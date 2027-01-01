// NSCAD 2D CAD Kernel - geometry primitives.
// Single-responsibility header (point/box/analytic/polygon). Also hosts the
// kernel-wide mathematical constants (PI, TWO_PI) and the ResolveBudget state
// (depth and budget limits live in nscad/limits.hpp). KernelError lives in
// nscad/error.hpp and is re-exported here for existing geometry.hpp includes.
#ifndef NSCAD_GEOMETRY_HPP
#define NSCAD_GEOMETRY_HPP

#include "error.hpp"
#include "limits.hpp"
#include "precision.hpp"
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <limits>
#include <span>
#include <string>
#include <utility>
#include <vector>

// Kernel Versioning: the macros are generated from the
// single source of truth (project VERSION in CMakeLists.txt) into the build
// tree at configure time; they are no longer hand-mirrored here. The include
// sits outside every namespace so the generated header stays self-contained.
#include "nscad/version.hpp"

namespace nscad::kernel {

// Mathematical constants (numeric tolerances and coordinate envelope live in nscad/precision.hpp)
inline constexpr double PI = 3.14159265358979323846;
inline constexpr double TWO_PI = 6.28318530717958647692;

struct ResolveBudget {
    std::size_t remaining{policy::DEFAULT_RESOLVE_BUDGET};
    bool overflow{false};
    // Charges `units` (default 1). When fewer than `units`
    // remain, the budget is exhausted (remaining = 0) and overflow is set.
    [[nodiscard]] bool try_consume(std::size_t units = 1) noexcept {
        if (units > remaining) { remaining = 0; overflow = true; return false; }
        remaining -= units;
        return true;
    }
};

// Text alignment enums (DXF group 72/73, ISO 3098).
// Preserves text anchor alignment during rotations and transformations.
// Lives here (not entities.hpp) so attribute.hpp - which cannot
// include entities.hpp (entities.hpp includes attribute.hpp) - can carry
// TextHAlign/TextVAlign fields on AttributeDef without a circular include.
enum class TextHAlign : uint8_t {
    Left     = 0,  // DXF group 72 = 0 (default)
    Center   = 1,  // DXF group 72 = 1
    Right    = 2,  // DXF group 72 = 2
};

enum class TextVAlign : uint8_t {
    Baseline = 0,  // DXF group 73 = 0 (default)
    Bottom   = 1,  // DXF group 73 = 1
    Middle   = 2,  // DXF group 73 = 2
    Top      = 3,  // DXF group 73 = 3
};

// Point2D - column-vector convention. EXACT operator== (strict-weak-ordering);
// use nearly_equals for tolerance-aware comparisons.
struct Point2D {
    double x{0.0};
    double y{0.0};

    constexpr Point2D operator+(const Point2D& o) const noexcept { return {x + o.x, y + o.y}; }
    constexpr Point2D operator-(const Point2D& o) const noexcept { return {x - o.x, y - o.y}; }
    constexpr Point2D operator-()                const noexcept { return {-x, -y}; }
    constexpr Point2D operator*(double s)       const noexcept { return {x * s, y * s}; }
    // +0 and -0 return {+0,+0}. NaN and +/-Inf use IEEE division.
    constexpr Point2D operator/(double s) const noexcept {
        if (is_zero_divisor(s)) { return {0.0, 0.0}; }
        return {x / s, y / s};
    }
    Point2D& operator+=(const Point2D& o) noexcept { x += o.x; y += o.y; return *this; }
    Point2D& operator-=(const Point2D& o) noexcept { x -= o.x; y -= o.y; return *this; }
    Point2D& operator*=(double s) noexcept { x *= s; y *= s; return *this; }
    Point2D& operator/=(double s) noexcept {
        if (is_zero_divisor(s)) { x = 0.0; y = 0.0; return *this; }
        x /= s;
        y /= s;
        return *this;
    }

    constexpr double dot(const Point2D& o)   const noexcept { return x * o.x + y * o.y; }
    constexpr double cross(const Point2D& o) const noexcept { return x * o.y - y * o.x; }
    constexpr double length_sq()             const noexcept { return x * x + y * y; }
    // Unscaled sqrt(x*x + y*y). Defined for finite coordinates inside
    // [-MAX_COORDINATE, MAX_COORDINATE]. A coordinate delta whose absolute
    // value exceeds about 1.4e154 (outside that envelope) can overflow the
    // square to +Inf. Tiny non-zero magnitudes below about 1.49e-154, still
    // inside the envelope and far below GEOMETRIC_EPS, can underflow the
    // square to 0. Unscaled arithmetic is accurate across CAD scale
    // [GEOMETRIC_EPS, MAX_COORDINATE].
    double length()                          const noexcept { return std::sqrt(length_sq()); }

    // Named exact_equal for bit-exact identity
    // (suppressing -Wfloat-equal deliberately), nearly_equals for geometric
    // tolerance-aware equality. operator== is replaced by exact_equal to prevent
    // accidental float equality without deliberate intent.
    [[nodiscard]] constexpr bool exact_equal(const Point2D& o) const noexcept {
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
#endif
        return x == o.x && y == o.y;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
    }

    // Axis-aligned (L-infinity) comparison: true iff both coordinates and
    // tolerance are finite, tolerance >= 0, and |x - rhs.x| <= tolerance &&
    // |y - rhs.y| <= tolerance (not Euclidean distance; diagonal separation may
    // reach sqrt(2) * tolerance).
    [[nodiscard]] bool nearly_equals(const Point2D& rhs, double tolerance = policy::GEOMETRIC_EPS) const noexcept;
    // {+0,+0} only for policy::is_zero(length()). A non-finite length returns {NaN,NaN}.
    [[nodiscard]] Point2D normalized()        const noexcept;
    [[nodiscard]] Point2D perpendicular()     const noexcept { return {-y, x}; }
    // Unscaled Euclidean distance. Same envelope precondition as length().
    [[nodiscard]] double distance_to(const Point2D& other) const noexcept;
    [[nodiscard]] double distance_to_sq(const Point2D& other) const noexcept;

private:
    // True only for +0.0 and -0.0. False for NaN and +/-Inf.
    // Ordered compares: NaN fails both sides, so it is not treated as zero.
    // constexpr, and no == on a double (-Wfloat-equal).
    [[nodiscard]] static constexpr bool is_zero_divisor(double s) noexcept {
        return s <= 0.0 && s >= 0.0;
    }
};

/// A 2D vertex with DXF group 42 arc bulge support.
struct Vertex2D {
    Point2D pt{0.0, 0.0};
    double bulge{0.0}; // tan(theta / 4): 0 = line, >0 = CCW arc, <0 = CW arc
};

// Commutative scalar multiplication (s * p).
// Placed at namespace scope so the implicit `this` is on the right operand.
inline constexpr Point2D operator*(double s, const Point2D& p) noexcept {
    return {s * p.x, s * p.y};
}

// Bounds2D - axis-aligned bounding box. Comparisons use policy::GEOMETRIC_EPS
// (1 um geometric tolerance contract; audit C-8).
struct Bounds2D {
    Point2D min_pt{0.0, 0.0};
    Point2D max_pt{0.0, 0.0};
    bool empty{true};

    Bounds2D() noexcept = default;
    /// Box spanning p1 and p2. Any non-finite coordinate yields an empty box (same rule as expand).
    Bounds2D(const Point2D& p1, const Point2D& p2) noexcept;

    [[nodiscard]] bool   is_empty() const noexcept { return empty; }
    [[nodiscard]] double width()    const noexcept { return empty ? 0.0 : max_pt.x - min_pt.x; }
    [[nodiscard]] double height()   const noexcept { return empty ? 0.0 : max_pt.y - min_pt.y; }
    [[nodiscard]] double area()     const noexcept { return empty ? 0.0 : (max_pt.x - min_pt.x) * (max_pt.y - min_pt.y); }
    /// Returns the center of the bounding box.
    /// @note Callers must check !is_empty() first; an empty box returns {0.0, 0.0}.
    [[nodiscard]] Point2D center()  const noexcept {
        return empty ? Point2D{0.0, 0.0} : Point2D{(min_pt.x + max_pt.x) * 0.5, (min_pt.y + max_pt.y) * 0.5};
    }

    void reset() noexcept { min_pt = {0.0, 0.0}; max_pt = {0.0, 0.0}; empty = true; }
    /// @note Non-finite points (NaN/Inf) are ignored.
    void expand(const Point2D& pt) noexcept;
    void expand(const Bounds2D& other) noexcept;

    [[nodiscard]] bool contains(const Point2D& pt) const noexcept;
    [[nodiscard]] bool contains(const Bounds2D& other) const noexcept;
    [[nodiscard]] bool intersects(const Bounds2D& other) const noexcept;
};

// The arc of a polyline segment from p1 to p2 with a DXF bulge
// (group 42): bulge = tan(sweep / 4), positive when the arc runs
// counter-clockwise from p1 to p2, 1 for a semicircle and 0 for a straight
// segment. A positive bulge therefore lies to the right of the direction
// p1 to p2. Geometry::bulge_arc is the one place that computes it.
struct BulgeArc {
    Point2D center{0.0, 0.0};
    double radius{0.0};
    double start_angle{0.0};      // angle of p1 seen from center, in [0, 2 pi)
    double sweep{0.0};            // signed included angle 4 atan(bulge)
    Point2D midpoint{0.0, 0.0};   // the arc point halfway from p1 to p2
};

// What a segment from p1 to p2 with a bulge is. Its sagitta
// s = |bulge| * chord / 2 is the largest distance between the arc and the
// chord, so s <= GEOMETRIC_EPS means the arc and the chord are one curve
// under the same-point distance: Straight. A larger s is an Arc, unless the
// chord itself is at most GEOMETRIC_EPS: then p1 and p2 are one point and
// the arc has no defined position (it turns with the chord direction). That
// case and any non-finite input are Degenerate.
enum class BulgeKind { Straight, Arc, Degenerate };

// Geometry - analytic helpers. Parallelism test is RELATIVE (scale-aware at
// 8-digit grid coordinates; audit 0.2.0).
class Geometry {
public:
    /// Unscaled Euclidean distance, equal to a.distance_to(b).
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// A coordinate delta whose absolute value exceeds about 1.4e154 (outside
    /// that envelope) can overflow dx*dx+dy*dy to +Inf. Tiny non-zero
    /// magnitudes below about 1.49e-154, still inside the envelope and far
    /// below GEOMETRIC_EPS, can underflow the square to 0. Unscaled
    /// arithmetic is accurate across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static double distance(const Point2D& a, const Point2D& b) noexcept;
    /// Closest point on the closed segment [seg_a, seg_b].
    /// Any non-finite coordinate of pt, seg_a, or seg_b returns {NaN, NaN}.
    /// Unscaled dot-product projection. Precondition: finite coordinates
    /// inside [-MAX_COORDINATE, MAX_COORDINATE]. Tiny non-zero segment
    /// lengths below about 1.49e-154, still inside that envelope and far
    /// below GEOMETRIC_EPS, can underflow |v|^2 to 0 and return seg_a.
    /// A zero-length segment returns seg_a. Unscaled arithmetic is accurate
    /// across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static Point2D closest_point_on_segment(const Point2D& pt,
                                                           const Point2D& seg_a,
                                                           const Point2D& seg_b) noexcept;
    /// Euclidean distance from pt to the closed segment [seg_a, seg_b].
    /// Equal to distance(pt, closest_point_on_segment(pt, seg_a, seg_b)).
    /// Any non-finite coordinate of pt, seg_a, or seg_b returns quiet NaN.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// A coordinate delta whose absolute value exceeds about 1.4e154 (outside
    /// that envelope) can overflow the unscaled square to +Inf. Tiny non-zero
    /// magnitudes below about 1.49e-154, still inside the envelope and far
    /// below GEOMETRIC_EPS, can underflow the square to 0. Unscaled
    /// arithmetic is accurate across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static double distance_to_segment(const Point2D& pt,
                                                    const Point2D& seg_a,
                                                    const Point2D& seg_b) noexcept;

    /// Intersection of the infinite lines through (p1, p2) and (p3, p4).
    /// Returns false and leaves out_intersection unchanged for non-finite
    /// input, a parallel or zero-length direction, a non-finite determinant
    /// or parameter, or a non-finite hit. On success writes the hit.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// DBL_MAX-scale coordinates are out of contract: an intermediate
    /// difference or length can overflow, and the call then returns false
    /// without writing out_intersection. Arithmetic is unscaled.
    [[nodiscard]] static bool intersect_lines(const Point2D& p1, const Point2D& p2,
                                               const Point2D& p3, const Point2D& p4,
                                               Point2D& out_intersection) noexcept;
    /// Intersection of the closed segments [p1, p2] and [p3, p4].
    /// Returns false and leaves out_intersection unchanged for non-finite
    /// input, a parallel or zero-length segment, a collinear overlap, a miss
    /// farther than GEOMETRIC_EPS beyond an endpoint, or a non-finite hit.
    /// A crossing within GEOMETRIC_EPS of an endpoint is accepted and the
    /// hit is clamped onto the segment. The window is
    /// detail::param_on_segment on each segment length, and parallelism uses
    /// detail::segment_parallel_tol on both segment lengths. Zero-length segments
    /// are rejected. A non-zero segment shorter than GEOMETRIC_EPS can still
    /// cross. Collinear overlap is reported by segments_overlap.
    /// Precondition: the endpoints of the two segments are finite
    /// coordinates inside [-MAX_COORDINATE, MAX_COORDINATE]. An
    /// out-of-envelope cutter whose crossing lies farther than
    /// GEOMETRIC_EPS beyond an endpoint returns false without writing
    /// out_intersection; any other out-of-envelope input is outside
    /// the precondition.
    /// DBL_MAX-scale coordinates are out of contract: an intermediate
    /// difference or length can overflow, and the call then returns false
    /// without writing out_intersection. Arithmetic is unscaled.
    [[nodiscard]] static bool intersect_segments(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& p3, const Point2D& p4,
                                                 Point2D& out_intersection) noexcept;
    /// True when the closed segments overlap on a common supporting line.
    /// Returns false for any non-finite coordinate, for a length at most
    /// GEOMETRIC_EPS, when any intermediate length, distance, or parameter
    /// is non-finite, when either segment is farther than GEOMETRIC_EPS
    /// from the other supporting line, or when the projected intervals are
    /// disjoint beyond GEOMETRIC_EPS. The relation is symmetric in the two
    /// segments. Interval slack is GEOMETRIC_EPS along each segment (via
    /// detail::param_before_start and detail::param_after_end).
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// DBL_MAX-scale spans are out of contract. Arithmetic is unscaled.
    [[nodiscard]] static bool segments_overlap(const Point2D& p1, const Point2D& p2,
                                               const Point2D& p3, const Point2D& p4) noexcept;

    struct ClipLineResult {
        bool intersects{false};
        Point2D enter{0.0, 0.0};
        Point2D exit{0.0, 0.0};
    };
    /// Returns false (no result) for non-finite input, a box with a non-finite corner, or overflowing output.
    [[nodiscard]] static ClipLineResult clip_line_to_box(const Point2D& p1, const Point2D& p2, const Bounds2D& box) noexcept;
    /// Extends p1 backward by d1 and p2 forward by d2. A finite length at or below
    /// GEOMETRIC_EPS returns {p1, p2}, matching Point2D::normalized() returning {0, 0}.
    /// A non-finite length returns quiet NaN endpoints.
    [[nodiscard]] static std::pair<Point2D, Point2D> extend_segment(const Point2D& p1, const Point2D& p2,
                                                                   double d1, double d2) noexcept;

    /// Direction from 'from' to 'to' in (-pi, pi]. Returns 0 when the points coincide (direction undefined).
    /// A non-finite from or to coordinate returns quiet NaN.
    [[nodiscard]] static double angle(const Point2D& from, const Point2D& to) noexcept;
    /// Returns rad mapped into [0, TWO_PI). A value already in [0, TWO_PI) is unchanged.
    /// A result that rounds to TWO_PI is folded to 0. Non-finite input returns NaN.
    [[nodiscard]] static double normalize_angle(double rad) noexcept;
    [[nodiscard]] static constexpr double deg_to_rad(double d) noexcept { return d * PI / 180.0; }
    [[nodiscard]] static constexpr double rad_to_deg(double r) noexcept { return r * 180.0 / PI; }

    /// Signed shoelace area of pts, positive when counter-clockwise.
    /// Any NaN or Inf vertex returns quiet NaN, including a span shorter than 3.
    /// A finite span shorter than 3 returns 0.
    [[nodiscard]] static double signed_area(std::span<const Point2D> pts) noexcept;

    /// Variable-inset offset of polygon. A span shorter than the vertex count,
    /// n < 3, a non-finite vertex, or any non-finite inset in the full span
    /// returns empty.
    [[nodiscard]] static std::vector<Point2D> offset_polygon_variable(
        const std::vector<Point2D>& polygon,
        std::span<const double> edge_insets) noexcept;

    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_circle(const Point2D& p1, const Point2D& p2,
                                                    const Point2D& center, double radius,
                                                    Point2D& out_i1, Point2D& out_i2,
                                                    int& out_count) noexcept;
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_circle_circle(const Point2D& c1, double r1,
                                                      const Point2D& c2, double r2,
                                                      Point2D& out_i1, Point2D& out_i2,
                                                      int& out_count) noexcept;
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits that lie on the arc.
    /// Arc membership uses radius-scaled detail::arc_angle_tol(radius)
    /// (same-point GEOMETRIC_EPS distance along the arc at both ends).
    /// A zero-radius arc is a single point at center and accepts any finite
    /// start_angle/end_angle; non-finite angles are rejected.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_arc(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& center, double radius,
                                                 double start_angle, double end_angle,
                                                 Point2D& out_i1, Point2D& out_i2,
                                                 int& out_count) noexcept;
    /// CCW arc test with ANGLE_EPS slack. start == end is treated as a full circle; valid database arcs never have that (valid_arc_angles rejects it as DegenerateArc).
    [[nodiscard]] static bool is_angle_on_arc(double angle, double start_angle, double end_angle) noexcept;

    // ----- Polyline Bulge Support -----
    /// The one rule that says whether a segment is an arc (see
    /// BulgeKind). Every bulge consumer asks it; none compares a bulge
    /// against a threshold of its own.
    [[nodiscard]] static BulgeKind bulge_kind(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// bulge_kind(p1, p2, bulge) is BulgeKind::Arc.
    [[nodiscard]] static bool is_arc_bulge(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The one bulge formula (see BulgeArc); every bulge consumer
    /// uses it. Returns false and leaves out unchanged when the segment has
    /// no arc: bulge_kind is not Arc, or the arc is too large to compute.
    [[nodiscard]] static bool bulge_arc(const Point2D& p1, const Point2D& p2, double bulge,
                                        BulgeArc& out) noexcept;
    /// The point halfway along the segment: the arc midpoint, or the chord
    /// midpoint when the finite segment is Straight or short-chord Degenerate
    /// and (p1 + p2) * 0.5 stays finite. A non-finite point or bulge, an
    /// overflowing chord, an Arc whose formula overflows, or a finite Straight
    /// or short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows
    /// returns a quiet NaN point.
    [[nodiscard]] static Point2D bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The length along the segment: the arc length, or the chord length when
    /// the finite segment is Straight or short-chord Degenerate. A non-finite
    /// point or bulge, an overflowing chord, or an Arc whose formula overflows
    /// returns quiet NaN.
    [[nodiscard]] static double bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The signed area between the chord and the arc: positive for a
    /// positive bulge (the arc lies to the right of p1 to p2, outside a
    /// counter-clockwise ring), 0 when the finite segment is Straight or
    /// short-chord Degenerate. A non-finite point or bulge, an overflowing
    /// chord, or an Arc whose formula or computed area overflows returns
    /// quiet NaN.
    [[nodiscard]] static double bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The signed area of the closed ring pts with its bulges, positive when
    /// counter-clockwise. bulges is empty or has one value per point; a
    /// missing value reads as 0. Every vertex is scanned first: any NaN or
    /// Inf coordinate returns quiet NaN, including a span shorter than 2.
    /// Every bulge in the full span is scanned: any NaN or Inf bulge
    /// returns quiet NaN, including entries past the vertex count. A finite
    /// span shorter than 2 returns 0. An overflowing chord, Arc overflow,
    /// or a non-finite accumulated area returns quiet NaN.
    [[nodiscard]] static double bulge_ring_signed_area(std::span<const Point2D> pts,
                                                       std::span<const double> bulges) noexcept;
    /// The vertices of the polyline with every arc segment replaced by its
    /// tessellate_bulge points. A closed result does not repeat the first
    /// point. A missing bulge value reads as 0. Every vertex is scanned
    /// first: any NaN or Inf coordinate returns empty, including a span
    /// shorter than 2. Every bulge in the full span is scanned: any NaN or
    /// Inf bulge returns empty, including entries past the vertex count.
    /// max_chord_error must be finite and positive. An overflowing chord,
    /// Arc overflow, or a failed tessellate_bulge segment returns empty.
    /// A finite Straight or finite short-chord Degenerate polyline keeps
    /// its finite vertices.
    [[nodiscard]] static std::vector<Point2D> tessellate_polyline(std::span<const Point2D> pts,
                                                                  std::span<const double> bulges,
                                                                  bool closed,
                                                                  double max_chord_error = policy::TESSELLATION_CHORD_ERROR);
    /// Returns false (no result) for non-finite input or overflowing output.
    /// The end angle is normalized to [0, 2 pi).
    [[nodiscard]] static bool bulge_to_arc(const Point2D& p1, const Point2D& p2, double bulge,
                                           Point2D& out_center, double& out_radius,
                                           double& out_start_angle, double& out_end_angle) noexcept;
    /// Returns the bounding box of the bulge segment from p1 to p2.
    /// A valid Arc returns the arc box. A finite Straight or finite short-chord
    /// Degenerate returns the finite chord box. Non-finite p1, p2 or bulge, an
    /// overflowing chord, or Arc overflow returns an empty Bounds2D.
    [[nodiscard]] static Bounds2D arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// Returns the points along the bulge arc from p1 to p2. The first point is
    /// exactly p1 and the last is exactly p2.
    /// Invalid input (non-finite p1, p2, bulge or max_chord_error, or
    /// max_chord_error <= 0), an overflowing chord, or an Arc whose formula
    /// overflows returns empty. A finite Straight or finite short-chord
    /// Degenerate segment with finite max_chord_error > 0 returns the
    /// chord {p1, p2}.
    /// The step count is clamped to [2, 256]. Below that cap, max_chord_error
    /// is the sagitta bound. At the 256 cap, max_chord_error is not guaranteed.
    [[nodiscard]] static std::vector<Point2D> tessellate_bulge(const Point2D& p1, const Point2D& p2,
                                                              double bulge,
                                                              double max_chord_error = policy::TESSELLATION_CHORD_ERROR) noexcept;

    // ----- Ellipse -----
    /// Parametric point P(t) = center + major_axis * cos(t) + minor_vec * sin(t),
    /// with minor_vec = {-major_axis.y * axis_ratio, major_axis.x * axis_ratio}.
    /// Caller angles, including |t| > 2^20, are evaluated by detail::sincos_reduced.
    /// Non-finite input, a major-axis length at most GEOMETRIC_EPS, or an
    /// axis_ratio outside (0, 1] returns a quiet NaN point.
    [[nodiscard]] static Point2D ellipse_point(const Point2D& center, const Point2D& major_axis,
                                               double axis_ratio, double t) noexcept;
    /// Axis-aligned box of the ellipse or elliptical arc. Matches the live
    /// CadEntity ellipse box: a finite center with major-axis length at most
    /// GEOMETRIC_EPS is the one-point box at center. A full ellipse is
    /// span <= ANGLE_EPS or span >= TWO_PI - ANGLE_EPS after normalize_angle.
    /// An axis_ratio outside (0, 1], or non-finite or overflowing input,
    /// returns an empty box.
    [[nodiscard]] static Bounds2D ellipse_bounds(const Point2D& center, const Point2D& major_axis,
                                                 double axis_ratio, double start_angle,
                                                 double end_angle) noexcept;
    /// Closest point on the full ellipse or elliptical arc. Defaults
    /// start_angle = 0, end_angle = 0 are a full ellipse. On a partial arc
    /// the result is the minimum-distance candidate among the on-arc
    /// full-ellipse closest point, the arc endpoints, and the on-arc
    /// stationary points of the squared-distance function.
    /// Non-finite or degenerate input returns a quiet NaN point.
    [[nodiscard]] static Point2D closest_point_on_ellipse(const Point2D& pt, const Point2D& center,
                                                          const Point2D& major_axis, double axis_ratio,
                                                          double start_angle = 0.0,
                                                          double end_angle = 0.0) noexcept;
    /// Points along the ellipse or elliptical arc. Defaults start_angle = 0,
    /// end_angle = 0 are a full ellipse. Non-finite input, a degenerate
    /// ellipse, a non-finite max_chord_error, or max_chord_error <= 0 returns
    /// empty. A partial arc uses step count [2, 256] and steps + 1 points;
    /// the first point is the start and the last is the end. A full ellipse
    /// uses [4, 256] points, includes the four axis ends, and does not repeat
    /// the first point. Below the cap, max_chord_error is the sagitta bound.
    /// At the cap, max_chord_error is not guaranteed.
    [[nodiscard]] static std::vector<Point2D> tessellate_ellipse(
        const Point2D& center, const Point2D& major_axis, double axis_ratio,
        double start_angle = 0.0, double end_angle = 0.0,
        double max_chord_error = policy::TESSELLATION_CHORD_ERROR) noexcept;
    /// Hits of the infinite line through p1 and p2 with the ellipse or
    /// elliptical arc. Returns false (no result) for non-finite input,
    /// overflowing output, a degenerate line (detail::is_degenerate_length_sq),
    /// or a degenerate ellipse. Failure leaves out_i1 and out_i2 unchanged
    /// and sets out_count to 0. On success writes the hit or hits in the
    /// order of p1 to p2. Two hits within GEOMETRIC_EPS are one point. A
    /// miss whose supporting ellipse point lies within GEOMETRIC_EPS of the
    /// line is one hit. A partial-arc hit is accepted when it lies on the
    /// arc or within GEOMETRIC_EPS of an endpoint.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_ellipse(const Point2D& p1, const Point2D& p2,
                                                     const Point2D& center, const Point2D& major_axis,
                                                     double axis_ratio, double start_angle,
                                                     double end_angle, Point2D& out_i1, Point2D& out_i2,
                                                     int& out_count) noexcept;
    /// Hits of a circle with an ellipse or elliptical arc. ellipse_start =
    /// ellipse_end = 0 is a full ellipse. Returns false (no result) for
    /// non-finite input, a negative radius, a degenerate ellipse, overflowing
    /// output, coincident curves, or a miss farther than GEOMETRIC_EPS.
    /// Failure leaves out_hits unchanged and sets out_count to 0. On success
    /// writes 1 to 4 hits in increasing circle angle. Two hits within
    /// GEOMETRIC_EPS are one point. A miss whose curves lie within
    /// GEOMETRIC_EPS is one hit. A zero radius is the centre point. A
    /// partial-arc hit is accepted when it lies on the arc or within
    /// GEOMETRIC_EPS of an endpoint. Inputs may alias out_hits; outputs are
    /// written only after a successful local solve.
    [[nodiscard]] static bool intersect_circle_ellipse(
        const Point2D& circle_center, double radius, const Point2D& ellipse_center,
        const Point2D& major_axis, double axis_ratio, double ellipse_start, double ellipse_end,
        Point2D (&out_hits)[4], int& out_count) noexcept;
    /// Hits of a circular arc with an ellipse or elliptical arc. Arc
    /// membership uses radius-scaled detail::arc_angle_tol(radius). A
    /// zero-radius arc is the centre point and accepts any finite
    /// arc_start/arc_end; non-finite arc angles are rejected. The remaining
    /// contract matches intersect_circle_ellipse. Hits are ordered by
    /// increasing arc angle.
    [[nodiscard]] static bool intersect_arc_ellipse(
        const Point2D& arc_center, double radius, double arc_start, double arc_end,
        const Point2D& ellipse_center, const Point2D& major_axis, double axis_ratio,
        double ellipse_start, double ellipse_end, Point2D (&out_hits)[4],
        int& out_count) noexcept;
    /// Hits of two ellipses or elliptical arcs. start = end = 0 is a full
    /// ellipse. Returns false for non-finite input, a degenerate ellipse,
    /// overflowing output, coincident curves, or a miss farther than
    /// GEOMETRIC_EPS. Failure leaves out_hits unchanged and sets out_count
    /// to 0. On success writes 1 to 4 hits in increasing parameter of the
    /// first ellipse. Two hits within GEOMETRIC_EPS are one point. A miss
    /// whose curves lie within GEOMETRIC_EPS is one hit. Inputs may alias
    /// out_hits; outputs are written only after a successful local solve.
    [[nodiscard]] static bool intersect_ellipse_ellipse(
        const Point2D& c1, const Point2D& major1, double ratio1, double start1, double end1,
        const Point2D& c2, const Point2D& major2, double ratio2, double start2, double end2,
        Point2D (&out_hits)[4], int& out_count) noexcept;
};

// Polygon2D - vertex-based polygon. Translation-invariant area/centroid for
// large-magnitude coordinate precision. offset and offset_edges return an
// empty polygon (no error code) for a non-finite distance, a non-finite
// miter limit, or a miter limit below 1. A limit of 1 is accepted; the
// default is 4. An invalid polygon has documented safe results:
// contains_point and is_simple return false; offset, offset_edges and slice
// return empty; area, perimeter and signed_area return 0 and centroid
// returns {0,0} for a non-finite vertex or fewer than 3 vertices.
// offset and offset_edges: see nscad/polygon_offset.hpp; offset_rings: see
// nscad/offset_rings.hpp; slice: see nscad/polygon_slice.hpp.
class Polygon2D {
public:
    std::vector<Point2D> vertices;

    Polygon2D() = default;
    Polygon2D(std::initializer_list<Point2D> list) : vertices(list) {}
    Polygon2D(std::vector<Point2D> v) : vertices(std::move(v)) {}

    [[nodiscard]] std::size_t  size() const noexcept { return vertices.size(); }
    [[nodiscard]] bool         empty() const noexcept { return vertices.empty(); }
    // Precondition: i < size(). Unchecked, like
    // std::vector::operator[]; an index out of range is undefined behaviour.
    [[nodiscard]] const Point2D& operator[](std::size_t i) const noexcept { return vertices[i]; }
    Point2D& operator[](std::size_t i) noexcept { return vertices[i]; }
    void add_vertex(const Point2D& p) { vertices.push_back(p); }

    [[nodiscard]] double signed_area() const noexcept;
    [[nodiscard]] double area()         const noexcept;
    [[nodiscard]] bool   is_ccw()       const noexcept;
    void ensure_ccw() noexcept;

    [[nodiscard]] Point2D centroid()    const noexcept;
    [[nodiscard]] double perimeter()    const noexcept;
    [[nodiscard]] bool   contains_point(const Point2D& pt) const noexcept;
    [[nodiscard]] Bounds2D bounds()     const noexcept;
    [[nodiscard]] bool   is_simple()    const noexcept;
    // An edge is zero-length when its two vertices (the last
    // vertex and the first for the closing edge) lie within
    // policy::MIN_LEN_SQ (squared distance). Such an edge is a single point
    // that is already an end of the edges next to it, so it adds no point to
    // the boundary of the loop: dropping the vertex before it leaves the
    // boundary, and so whether the loop is simple, unchanged. The vertices
    // are not changed. vertex_count_without_zero_length_edges is the number
    // of vertices left after that drop (0 when every edge is zero-length);
    // is_simple_ignoring_zero_length_edges is is_simple of the loop left
    // after it, without copying the vertices.
    [[nodiscard]] std::size_t vertex_count_without_zero_length_edges() const noexcept;
    [[nodiscard]] bool   is_simple_ignoring_zero_length_edges() const noexcept;

    /// None if usable; InvalidCoordinates (NaN/Inf vertex)
    /// CoordinateOutOfRange (|x| or |y| > MAX_COORDINATE), DegeneratePolygon
    /// (fewer than 3 distinct vertices after dropping consecutive duplicates
    /// and a closing duplicate, or a width at most 2*GEOMETRIC_EPS plus one
    /// ulp of the largest absolute coordinate). Width is the minimum, over
    /// the edges, of the maximum perpendicular distance from that edge's
    /// line to a vertex.
    [[nodiscard]] KernelError validate() const noexcept;
};

} // namespace nscad::kernel

#endif // NSCAD_GEOMETRY_HPP
