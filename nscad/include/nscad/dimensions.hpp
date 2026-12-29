// NSCAD 2D CAD Kernel - ISO 129-1 dimension engine (declarations only).
// Single-responsibility header: dimension types + factory functions.
// Dimension entity definitions.
#ifndef NSCAD_DIMENSIONS_HPP
#define NSCAD_DIMENSIONS_HPP

#include "entities.hpp"
#include <span>
#include <string>
#include <vector>

namespace nscad::kernel {

// Most decimals a dimension text may show. A 7th decimal is a
// 0.1 um digit, below the 1 um resolution (GEOMETRIC_EPS) under which the
// kernel calls two points the same, so it is not a digit of the geometry.
inline constexpr std::uint8_t MAX_DIM_PRECISION = 6;

// 1/sqrt(2): oblique dimension tick direction.
inline constexpr double INV_SQRT_2 = 0.70710678118654752440;

// Stacked tiers: chain points this close (metres, along the line)
// are one vertex. A distance, not a fraction of the segment: 0.01 of a 10 m
// segment merged two gaps 9 cm apart (D8).
inline constexpr double DIM_CHAIN_MERGE_DIST = 1e-3;

// DimStyle - DIMTXT/DIMGAP/DIMEXO/DIMEXE/DIMTSZ/DIMDLI/DIMDEC equivalent.
// A measure call with a named style adds it when absent, writes
// nothing when the stored style has equal fields and is refused with
// DimStyleConflict when a field differs. Only add_dim_style() changes a
// stored style; an empty name adds no table row.
struct DimStyle {
    std::string name{"STANDARD"};
    double text_height{0.60};
    double text_gap{0.15};
    double extension_offset{0.10};
    double extension_overshoot{0.25};
    // 0 means no ticks: the tick points stay equal (length 0) and
    // explode emits no tick line.
    double tick_size{0.20};
    double tier_spacing{1.50};
    uint8_t precision{2};
    std::string unit_suffix{""};

    // None if usable; InvalidDimStyle if text_height is not finite
    // or <= 0, or text_gap, extension_offset, extension_overshoot, tick_size
    // or tier_spacing is not finite or < 0. The name is not checked here
    // (add_dim_style checks it). Also InvalidDimStyle for one of
    // those six lengths above policy::MAX_COORDINATE, a precision above
    // MAX_DIM_PRECISION (6) or a unit_suffix with a C0 control
    // character or DEL. tick_size 0 is valid and means no ticks. A file
    // with such a style is refused on load (CorruptStyle).
    [[nodiscard]] KernelError validate() const noexcept;
};

// DimensionGeometry - pre-render dimension primitives (ext lines, ticks).
struct DimensionGeometry {
    Point2D dim_line_start{0.0, 0.0}, dim_line_end{0.0, 0.0};
    Point2D ext1_start{0.0, 0.0}, ext1_end{0.0, 0.0};
    Point2D ext2_start{0.0, 0.0}, ext2_end{0.0, 0.0};
    Point2D tick1_start{0.0, 0.0}, tick1_end{0.0, 0.0};
    Point2D tick2_start{0.0, 0.0}, tick2_end{0.0, 0.0};
    Point2D text_position{0.0, 0.0};
    // For an aligned, radial or diameter dimension, in the
    // half-open interval (-PI/2 + ANGLE_EPS, PI/2 + ANGLE_EPS], so both pick
    // orders give the same angle and vertical text is +PI/2.
    double text_rotation{0.0};
    double measured_length{0.0};
    std::string formatted_text{};
    // Reason the geometry could not be produced.
    // None on success; InvalidCoordinates for a non-finite input;
    // CoordinateOutOfRange for |x| or |y| > policy::MAX_COORDINATE;
    // DegenerateDimension for degenerate geometry.
    // InvalidDimStyle for an invalid DimStyle.
    KernelError error{KernelError::None};
};

class CadDatabase;

class Dimension {
public:
    [[nodiscard]] static DimensionGeometry calculate(const Point2D& start, const Point2D& end,
                                                       double offset_distance,
                                                       const DimStyle& style = DimStyle{});
    [[nodiscard]] static DimensionGeometry calculate(const Point2D& p1, const Point2D& p2,
                                                       const Point2D& dim_line_pt,
                                                       const DimStyle& style = DimStyle{});
    [[nodiscard]] static DimensionGeometry calculate_radial(const Point2D& center, const Point2D& pt_on_arc,
                                                              const DimStyle& style = DimStyle{});
    [[nodiscard]] static DimensionGeometry calculate_diameter(const Point2D& p1, const Point2D& p2,
                                                                const DimStyle& style = DimStyle{});
    [[nodiscard]] static DimensionGeometry calculate_angular(const Point2D& apex, const Point2D& p1, const Point2D& p2,
                                                               double offset_radius,
                                                               const DimStyle& style = DimStyle{});
    // Kinked leader. X runs up to the leader's Y then across; Y runs across then up.
    // The text is the feature coordinate measured from the datum.
    [[nodiscard]] static DimensionGeometry calculate_ordinate(const Point2D& datum, const Point2D& feature,
                                                                const Point2D& leader_end, OrdinateAxis axis,
                                                                const DimStyle& style = DimStyle{});

    /// \brief Measures aligned distance between start and end, offset perpendicularly by offset_distance.
    /// \return Entity ID of added Dimension on success; 0 on failure (DegenerateDimension if start == end).
    /// \note Guarantee: Database is unchanged on failure.
    /// Every check runs before the first write (through insert_all)
    /// so a refusal adds no entity, no style table entry and no delta.
    /// \param layer Layer of the new dimension(s); checked like add_line
    /// (UnknownLayer, LayerLocked).
    static uint64_t measure_segment(CadDatabase& db, const Point2D& start, const Point2D& end,
                                    double offset_distance,
                                    const DimStyle& style = DimStyle{},
                                    const std::string& layer = "0");

    /// \brief Measures linear distance between p1 and p2 through witness point dim_line_pt.
    /// \return Entity ID of added Dimension on success; 0 on failure.
    /// \note Guarantee: Database is unchanged on failure.
    /// The three points take the input check of calculate(p1, p2
    /// dim_line_pt): InvalidCoordinates for a non-finite value, then
    /// CoordinateOutOfRange for a coordinate outside the envelope.
    /// \param layer Layer of the new dimension(s); checked like add_line
    /// (UnknownLayer, LayerLocked).
    static uint64_t measure_points(CadDatabase& db, const Point2D& p1, const Point2D& p2,
                                    const Point2D& dim_line_pt,
                                    const DimStyle& style = DimStyle{},
                                    const std::string& layer = "0");

    /// \brief Measures diameter chord from p1 to p2 with auto \u00D8 prefix.
    /// \return Entity ID of added Dimension on success; 0 on failure.
    /// \note Guarantee: Database is unchanged on failure.
    /// Every check runs before the first write (through insert_all)
    /// so a refusal adds no entity, no style table entry and no delta.
    /// \param layer Layer of the new dimension(s); checked like add_line
    /// (UnknownLayer, LayerLocked).
    static uint64_t measure_diameter(CadDatabase& db, const Point2D& p1, const Point2D& p2,
                                     const DimStyle& style = DimStyle{},
                                     const std::string& layer = "0");

    /// \brief Measures datum-relative ordinate coordinate with kinked leader line.
    /// \return Entity ID of added Dimension on success; 0 on failure.
    /// \note Guarantee: Database is unchanged on failure.
    /// Every check runs before the first write (through insert_all)
    /// so a refusal adds no entity, no style table entry and no delta.
    /// \param layer Layer of the new dimension(s); checked like add_line
    /// (UnknownLayer, LayerLocked).
    static uint64_t measure_ordinate(CadDatabase& db, const Point2D& datum, const Point2D& feature,
                                     const Point2D& leader_end, OrdinateAxis axis,
                                     const DimStyle& style = DimStyle{},
                                     const std::string& layer = "0");
    // Rebuilds auto text. Diameter keeps the diameter sign (U+00D8) prefix,
    // radial keeps R.
    [[nodiscard]] static std::string format_auto_text(DimensionType type, double value,
                                                       uint8_t precision,
                                                       const std::string& suffix);
    /// \brief Measures a chain of aligned segments between consecutive points.
    /// \return IDs of all added dimensions; empty on failure.
    /// \note Guarantee: all-or-nothing. On failure no dimension is added and
    /// last_error() names the cause (DegenerateDimension for fewer than two
    /// points or a zero-length segment).
    /// \note Every dimension is built and checked before the first
    /// write, so a refusal (e.g. EntityLimitExceeded or LayerLocked) changes
    /// nothing: no entity, no next id, no style table entry and, inside an
    /// open transaction, no delta.
    /// \param layer Layer of the new dimension(s); checked like add_line
    /// (UnknownLayer, LayerLocked).
    static std::vector<uint64_t> measure_chain(CadDatabase& db,
                                                std::span<const Point2D> ordered_points,
                                                double offset_distance,
                                                const DimStyle& style = DimStyle{},
                                                const std::string& layer = "0");

    /// \brief Measures a stacked tier dimension: inner chain plus outer tier.
    /// \return IDs of all added dimensions; empty on failure.
    /// \note Guarantee: all-or-nothing. On failure no dimension is added and
    /// last_error() names the cause (DegenerateDimension for fewer than two
    /// points or a zero-length segment).
    /// \note All-or-nothing like measure_chain(), for the inner
    /// chain and the outer tier together.
    /// Every intermediate point takes the same input check as start
    /// and end (InvalidCoordinates, then CoordinateOutOfRange).
    /// The inner chain partitions start.end: its first dimension
    /// starts at start, its last ends at end (both copied as given) and
    /// consecutive ones share a vertex. Points whose gaps along the line are
    /// at most DIM_CHAIN_MERGE_DIST (1 mm) are one vertex at the
    /// first of them; a group that holds start or end is that endpoint.
    /// When no interior vertex is left, one plain dimension is added.
    /// An intermediate point more than policy::GEOMETRIC_EPS (1 um) from
    /// the segment, beyond the span or off the line, refuses the call with
    /// DimPointNotOnLine; a closer one is projected onto the line.
    /// \param layer Layer of the new dimension(s); checked like add_line
    /// (UnknownLayer, LayerLocked).
    static std::vector<uint64_t> measure_stacked_tiers(CadDatabase& db, const Point2D& start,
                                                      const Point2D& end,
                                                      std::span<const Point2D> intermediate_points,
                                                      double base_offset,
                                                      const DimStyle& style = DimStyle{},
                                                      const std::string& layer = "0");

    // Shared formatter (also used to regenerate AUTO dimension text
    // after block transforms). A value that rounds to zero at the
    // precision prints without a sign: -0.0, -0.004 and -5.55e-17 give
    // "0.00" at precision 2; -0.005 still gives "-0.01".
    [[nodiscard]] static std::string format_length(double value, uint8_t precision,
                                                     const std::string& suffix);

    // Explodes a Dimension into its display primitives: the dimension line,
    // two extension lines, two oblique ticks, and one text. An aligned
    // dimension line is split around the centered text. Every primitive
    // inherits layer, color, and lineweight, and has id = 0.
    [[nodiscard]] static std::vector<CadEntity> explode(const CadEntity& dim,
                                                        const DimStyle& style = DimStyle{});

private:
    // Inserts every dimension in dims, in order, or none. All of
    // them are checked first exactly as measure_segment() would insert them
    // one after the other; the first failing check is stored in
    // last_error() and an empty vector is returned. Only then is the style
    // added (when it has a name) and are the dimensions inserted.
    // Every measure_* call writes through here, a single
    // dimension included. The style is added only when no style of
    // that name is stored; a stored one with equal fields is left alone, and
    // one with any other field value refuses the call (DimStyleConflict).
    static std::vector<uint64_t> insert_all(CadDatabase& db, std::vector<CadEntity>& dims,
                                            const DimStyle& style);
};

} // namespace nscad::kernel

#endif // NSCAD_DIMENSIONS_HPP
