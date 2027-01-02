// NSCAD 2D CAD Kernel - Hatch & Pattern Fill Data Model
// Defines hatch patterns, pattern line families, boundary loop structures, and hatch kernel.
#ifndef NSCAD_HATCH_HPP
#define NSCAD_HATCH_HPP

#include "geometry.hpp"
#include "limits.hpp"
#include "polygon_boolean.hpp"
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace nscad::kernel {

class CadDatabase;

/// Winding rule used to resolve nested boundary islands and holes.
enum class HatchRule : uint8_t {
    EvenOdd = 0,     // Classical Jordan even-odd rule: alternate fill / hole
    NonZeroWinding   // Non-zero winding orientation rule
};

/// Hatch behavioral flags.
using HatchFlags = uint32_t;
inline constexpr HatchFlags HATCH_NONE        = 0;
inline constexpr HatchFlags HATCH_SOLID       = 1 << 0; // Solid region fill
inline constexpr HatchFlags HATCH_ASSOCIATIVE = 1 << 1; // Associative to database boundary entity IDs
inline constexpr HatchFlags HATCH_DOUBLE      = 1 << 2; // Crosshatch / double resolution

/// Pattern classification according to CAD standard.
enum class HatchPatternType : uint8_t {
    Solid = 0,
    Predefined,
    UserDefined
};

/// A single parallel family of lines within a hatch pattern.
struct HatchLine {
    double angle_rad{0.0};              // Line orientation in RADIANS
    Point2D origin{0.0, 0.0};           // Origin base point for line family
    Point2D offset{0.0, 1.0};           // offset.x = shift along line, offset.y = line spacing
    std::vector<double> dash_pattern;   // Dash pattern: >0 dash, <0 space, 0 dot; empty = continuous
};

/// Definition of a hatch pattern composed of one or more line families.
struct HatchPattern {
    std::string name;
    HatchPatternType type{HatchPatternType::Predefined};
    std::vector<HatchLine> lines;
};

/// Kernel data structure for a hatch entity.
/// Carries baked geometry (boundary_loops) for non-associative & block persistence,
/// plus optional boundary_ids for database association tracking.
struct HatchKernel {
    // Names a PatternTable entry (case-insensitive); an add,
    // update or block refuses any other (UnknownPattern), a load is
    // CorruptEntity.
    std::string pattern_id{"SOLID"};
    // Both fill rules are applied by compute_hatch_fill; under NonZeroWinding
    // the holes must run opposite to their outer loop to stay empty.
    HatchRule rule{HatchRule::EvenOdd};
    HatchFlags flags{HATCH_SOLID};
    double scale{1.0};
    double angle_rad{0.0};

    // Always present -- baked topological geometry (outer loop + interior holes/islands)
    // Every loop is simple and has at most
    // policy::MAX_SIMPLE_CHECK_VERTICES vertices; zero-length edges (a
    // repeated vertex, a closing duplicate) are ignored and kept as stored.
    std::vector<PolygonWithHoles> boundary_loops;

    // Optional exact line+arc loops (CurveRegion lives in region.hpp).
    // Empty on a straight hatch, so the stored record and the .nscad
    // writer stay bit-identical to a chord hatch. When non-empty, this
    // is the lossless source and boundary_loops is its tessellation view.
    std::vector<CurveRegion> curve_loops;

    // Optional -- present iff associative (boundary tracked in DB, empty if baked/non-associative)
    // In model space each id names a live entity.
    // That entity is a closed polyline (3 or more vertices); no id repeats.
    std::vector<uint64_t> boundary_ids;

    [[nodiscard]] bool is_solid() const noexcept {
        return (flags & HATCH_SOLID) != 0 || pattern_id == "SOLID";
    }

    [[nodiscard]] bool is_associative() const noexcept {
        return (flags & HATCH_ASSOCIATIVE) != 0 && !boundary_ids.empty();
    }
};

/// The built-in hatch patterns: SOLID, ANSI31, ANSI32, ANSI37 and GRID.
// Read only, through instance(). There is no public constructor and no
// way to register a pattern: every add, edit and load checks instance(),
// so the built-ins above are the whole table.
class PatternTable {
public:
    [[nodiscard]] static const PatternTable& instance() noexcept;

    [[nodiscard]] bool has(const std::string& name) const noexcept;
    [[nodiscard]] const HatchPattern* get(const std::string& name) const noexcept;

private:
    PatternTable();
    void init_builtin_patterns();

    std::map<std::string, HatchPattern> patterns_;
};

/// A linear segment produced by pattern line clipping.
struct HatchSegment {
    Point2D p1{0.0, 0.0};
    Point2D p2{0.0, 0.0};
};

/// Output of analytical hatch fill calculation.
struct HatchResult {
    std::vector<HatchSegment> segments;
    Bounds2D extent;
    bool is_solid{false};
    // Solid fill description. When is_solid is true, a renderer
    // fills exactly fill_loops (outer and hole loops, in boundary order,
    // each already validated) using rule. Both are empty/default when
    // is_solid is false or when error != KernelError::None.
    HatchRule rule{HatchRule::EvenOdd};
    std::vector<Polygon2D> fill_loops;
    // Reporting channel for clipped or dropped pattern
    // lines. A pattern line is *clipped* when its scanline count exceeded
    // the per-pattern-line scanline cap (the denial-of-service guard): the
    // emitted geometry stops early and the excess scanlines are not drawn.
    // A pattern line is *dropped* when its scanline index cannot be
    // represented as an exactly representable integer, so no geometry is
    // produced for it at all. Neither case may pass unnoticed.
    //   truncated             : true when either counter above is greater
    //                          than zero.
    //   clipped_pattern_lines : number of pattern lines that hit the cap.
    //   dropped_pattern_lines : number of pattern lines that were dropped
    //                          because their scanline index was not
    //                          representable.
    bool truncated{false};
    std::size_t clipped_pattern_lines{0};
    std::size_t dropped_pattern_lines{0};
    // True when the whole-hatch segment cap
    // (policy::MAX_HATCH_SEGMENTS) or work cap
    // (policy::MAX_HATCH_EDGE_TESTS) stopped the fill early; truncated is
    // then also true.
    bool output_capped{false};
    // Reason channel: why the result is empty.
    //   None                 - the input was valid; an empty fill is a
    //                          legitimate geometric outcome.
    //   InvalidCoordinates   - a NaN/Inf boundary vertex.
    //   DegeneratePolygon    - no boundary loop at all, or a boundary loop
    //                          with fewer than 3 distinct vertices / zero area.
    //   UnknownPattern       - the requested pattern id is not in the table.
    //   InvalidHatchScale    - the hatch scale is not finite or <= 0.
    KernelError error{KernelError::None};
};

/// Analytically computes the hatch fill lines and bounding extent for a HatchKernel.
[[nodiscard]] HatchResult compute_hatch_fill(const HatchKernel& hk) noexcept;

} // namespace nscad::kernel

#endif // NSCAD_HATCH_HPP
