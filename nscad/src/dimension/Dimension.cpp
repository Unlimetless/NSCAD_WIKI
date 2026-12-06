// NSCAD 2D CAD Kernel - Dimension helpers (SRP: one file, one
// responsibility - ISO 129-1 dimensioning math + database writers).
// Owns the static Dimension::{calculate, measure_segment, measure_points,
// measure_chain, format_length} helpers. No state, no database
// dependencies in the math paths; measure_* functions are the only
// touchpoints to CadDatabase and they go through the public API.
#include "nscad/dimensions.hpp"
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"
#include "internal/name_checks.hpp"
#include "internal/text_angle.hpp"
#include <array>
#include <cmath>
#include <charconv>
#include <system_error>
#include <algorithm>
#include <initializer_list>
#include <span>
#include <vector>

namespace nscad::kernel {

namespace {
// Shared input validation for the calculate* helpers.
// Non-finite coordinates or scalars are InvalidCoordinates; a coordinate
// outside the policy envelope is CoordinateOutOfRange.
// more holds further input points (the stacked intermediates).
// pts and more are read as one list, so a non-finite value anywhere is
// reported before any coordinate outside the envelope.
KernelError check_dim_input(std::initializer_list<Point2D> pts,
                             std::initializer_list<double> scalars,
                             std::span<const Point2D> more = {}) noexcept {
    const auto finite = [](const Point2D& p) { return std::isfinite(p.x) && std::isfinite(p.y); };
    const auto inside = [](const Point2D& p) {
        return std::abs(p.x) <= policy::MAX_COORDINATE && std::abs(p.y) <= policy::MAX_COORDINATE;
    };
    if (!std::all_of(pts.begin(), pts.end(), finite) || !std::all_of(more.begin(), more.end(), finite)) {
        return KernelError::InvalidCoordinates;
    }
    for (const double s : scalars) {
        if (!std::isfinite(s)) {
            return KernelError::InvalidCoordinates;
        }
    }
    if (!std::all_of(pts.begin(), pts.end(), inside) || !std::all_of(more.begin(), more.end(), inside)) {
        return KernelError::CoordinateOutOfRange;
    }
    return KernelError::None;
}
} // namespace

// Single source of truth for the dimension style field contract:
// allocation-free, noexcept, and shared by the calculate* helpers, the
// explode path and add_dim_style.
KernelError DimStyle::validate() const noexcept {
    // Each length offsets an in-envelope point (the text height
    // spans the text box from its insertion point), so one above
    // MAX_COORDINATE puts that output outside the envelope every input
    // meets. NaN fails both comparisons and infinity the upper one.
    const auto length_ok = [](double v) noexcept { return v >= 0.0 && v <= policy::MAX_COORDINATE; };
    if (!(text_height > 0.0) || !length_ok(text_height) || !length_ok(text_gap) || !length_ok(extension_offset) || !length_ok(extension_overshoot) ||
        !length_ok(tick_size) || !length_ok(tier_spacing)) {
        return KernelError::InvalidDimStyle;
    }
    // One value per field: a precision the text cannot show, or a
    // single-line suffix with a C0 control character or DEL (LF breaks the
    // line, NUL cuts the string), would store one value and show another.
    if (precision > policy::MAX_DIM_PRECISION || detail::has_control_chars(unit_suffix)) {
        return KernelError::InvalidDimStyle;
    }
    return KernelError::None;
}

std::string Dimension::format_auto_text(DimensionType type, double value,
                                          uint8_t precision, const std::string& suffix) {
    const std::string body = format_length(value, precision, suffix);
    if (type == DimensionType::Diameter) return "\u00D8" + body;
    if (type == DimensionType::Radial) return "R" + body;
    return body;
}

std::string Dimension::format_length(double value, uint8_t precision, const std::string& suffix) {
    // Precision clamped to 0..6. The largest finite double printed with a
    // fixed format and 6 decimals is 317 characters (sign, 309 integer digits,
    // point, 6 decimals), so the fixed buffer below can never truncate; the
    // suffix is appended afterwards (no injection surface).
    // to_chars with chars_format::fixed is locale independent: the decimal
    // separator is always '.', never the LC_NUMERIC comma of a locale such
    // as de_DE or tr_TR.
    const int prec = static_cast<int>(precision > policy::MAX_DIM_PRECISION ? policy::MAX_DIM_PRECISION : precision);
    std::array<char, 352> buf{};
    const std::to_chars_result res = std::to_chars(buf.data(), buf.data() + buf.size(),
                                                   value, std::chars_format::fixed, prec);
    if (res.ec != std::errc{}) {
        return std::string();
    }
    std::string out(buf.data(), res.ptr);
    // The text denotes the value rounded to prec decimals. When
    // every printed digit is 0 that value is 0, so a leading '-' would claim
    // a side of zero the shown precision cannot resolve (0.3 - (0.1 + 0.2)
    // is -5.55e-17). A value that rounds to a non-zero magnitude keeps it.
    if (out.front() == '-' && out.find_first_not_of("-0.") == std::string::npos) {
        out.erase(0, 1);
    }
    out += suffix;
    return out;
}

DimensionGeometry Dimension::calculate(const Point2D& start,
                                       const Point2D& end,
                                       double offset_distance,
                                       const DimStyle& style) {
    DimensionGeometry g;
    // Reject a non-finite or out-of-envelope input up front.
    const KernelError input_error = check_dim_input({start, end}, {offset_distance});
    if (input_error != KernelError::None) {
        g.error = input_error;
        return g;
    }
    // The style fields must be usable before any geometry is built.
    if (style.validate() != KernelError::None) {
        g.error = KernelError::InvalidDimStyle;
        return g;
    }
    const double dx = end.x - start.x;
    const double dy = end.y - start.y;
    const double length = std::sqrt(dx * dx + dy * dy);
    g.measured_length = length;
    if (policy::is_zero(length)) {
        // Degenerate geometry: start == end.
        g.error = KernelError::DegenerateDimension;
        return g;
    }

    const Point2D u{dx / length, dy / length};
    const Point2D n{-u.y, u.x};

    const double h = offset_distance;
    const double exo_sign = (h >= 0.0) ? 1.0 : -1.0;
    const double s_exo = style.extension_offset * exo_sign;
    const double s_exe = style.extension_overshoot * exo_sign;

    g.dim_line_start = start + n * h;
    g.dim_line_end = end + n * h;

    // Extension lines
    if (std::abs(h) > style.extension_offset) {
        g.ext1_start = start + n * s_exo;
        g.ext1_end = g.dim_line_start + n * s_exe;
        g.ext2_start = end + n * s_exo;
        g.ext2_end = g.dim_line_end + n * s_exe;
    }

    // 45 degree ticks
    if (style.tick_size > 0.0) {
        const Point2D tick_vec = (u + n) * (style.tick_size * policy::INV_SQRT_2);
        g.tick1_start = g.dim_line_start - tick_vec;
        g.tick1_end = g.dim_line_start + tick_vec;
        g.tick2_start = g.dim_line_end - tick_vec;
        g.tick2_end = g.dim_line_end + tick_vec;
    }

    // Formatted text (via the shared formatter - see format_length)
    g.formatted_text = format_length(length, style.precision, style.unit_suffix);

    // The shared rule: the same angle for either pick order.
    g.text_rotation = detail::readable_text_angle(math::atan2(dy, dx));

    // The text sits on the dimension line. text_gap is the clearance that
    // explode leaves on each side when it splits the line around the text.
    g.text_position = (g.dim_line_start + g.dim_line_end) * 0.5;

    return g;
}

DimensionGeometry Dimension::calculate(const Point2D& p1,
                                       const Point2D& p2,
                                       const Point2D& dim_line_pt,
                                       const DimStyle& style) {
    DimensionGeometry g;
    // Reject a non-finite or out-of-envelope input up front.
    const KernelError input_error = check_dim_input({p1, p2, dim_line_pt}, {});
    if (input_error != KernelError::None) {
        g.error = input_error;
        return g;
    }
    // The style fields must be usable before any geometry is built.
    if (style.validate() != KernelError::None) {
        g.error = KernelError::InvalidDimStyle;
        return g;
    }
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    const double length = std::sqrt(dx * dx + dy * dy);
    if (policy::is_zero(length)) {
        // Degenerate geometry: p1 == p2.
        g.error = KernelError::DegenerateDimension;
        return g;
    }

    const Point2D n{-dy / length, dx / length};
    const double offset = (dim_line_pt.x - p1.x) * n.x + (dim_line_pt.y - p1.y) * n.y;
    return calculate(p1, p2, offset, style);
}

DimensionGeometry Dimension::calculate_radial(const Point2D& center, const Point2D& pt_on_arc,
                                              const DimStyle& style) {
    DimensionGeometry g;
    // Reject a non-finite or out-of-envelope input up front.
    const KernelError input_error = check_dim_input({center, pt_on_arc}, {});
    if (input_error != KernelError::None) {
        g.error = input_error;
        return g;
    }
    // The style fields must be usable before any geometry is built.
    if (style.validate() != KernelError::None) {
        g.error = KernelError::InvalidDimStyle;
        return g;
    }
    const Point2D v = pt_on_arc - center;
    const double radius = v.length();
    g.measured_length = radius;
    if (radius <= policy::GEOMETRIC_EPS) {
        // Degenerate geometry: center == pt_on_arc.
        g.error = KernelError::DegenerateDimension;
        return g;
    }

    const Point2D u = v / radius;
    const Point2D n{-u.y, u.x};

    g.dim_line_start = center;
    g.dim_line_end = pt_on_arc;

    // Tick at arc contact point
    if (style.tick_size > 0.0) {
        const Point2D tick_vec = (u + n) * (style.tick_size * policy::INV_SQRT_2);
        g.tick2_start = pt_on_arc - tick_vec;
        g.tick2_end = pt_on_arc + tick_vec;
    }

    g.formatted_text = "R" + format_length(radius, style.precision, style.unit_suffix);

    // The shared rule: the same angle for either pick order.
    g.text_rotation = detail::readable_text_angle(math::atan2(u.y, u.x));

    const Point2D d_mid = center + u * (radius * 0.5);
    g.text_position = d_mid + n * style.text_gap;

    return g;
}

DimensionGeometry Dimension::calculate_diameter(const Point2D& p1, const Point2D& p2,
                                                const DimStyle& style) {
    DimensionGeometry g;
    // Reject a non-finite or out-of-envelope input up front.
    const KernelError input_error = check_dim_input({p1, p2}, {});
    if (input_error != KernelError::None) {
        g.error = input_error;
        return g;
    }
    // The style fields must be usable before any geometry is built.
    if (style.validate() != KernelError::None) {
        g.error = KernelError::InvalidDimStyle;
        return g;
    }
    const Point2D v = p2 - p1;
    const double diam = v.length();
    g.measured_length = diam;
    if (diam <= policy::GEOMETRIC_EPS) {
        // Degenerate geometry: p1 == p2.
        g.error = KernelError::DegenerateDimension;
        return g;
    }

    const Point2D u = v / diam;
    const Point2D n{-u.y, u.x};

    g.dim_line_start = p1;
    g.dim_line_end = p2;

    if (style.tick_size > 0.0) {
        const Point2D tick_vec = (u + n) * (style.tick_size * policy::INV_SQRT_2);
        g.tick1_start = p1 - tick_vec;
        g.tick1_end = p1 + tick_vec;
        g.tick2_start = p2 - tick_vec;
        g.tick2_end = p2 + tick_vec;
    }

    g.formatted_text = "\u00D8" + format_length(diam, style.precision, style.unit_suffix);

    // The shared rule: the same angle for either pick order.
    g.text_rotation = detail::readable_text_angle(math::atan2(u.y, u.x));

    const Point2D d_mid = (p1 + p2) * 0.5;
    g.text_position = d_mid + n * style.text_gap;

    return g;
}

DimensionGeometry Dimension::calculate_angular(const Point2D& apex, const Point2D& p1, const Point2D& p2,
                                               double offset_radius,
                                               const DimStyle& style) {
    DimensionGeometry g;
    // Reject a non-finite or out-of-envelope input up front.
    const KernelError input_error = check_dim_input({apex, p1, p2}, {offset_radius});
    if (input_error != KernelError::None) {
        g.error = input_error;
        return g;
    }
    // The style fields must be usable before any geometry is built.
    if (style.validate() != KernelError::None) {
        g.error = KernelError::InvalidDimStyle;
        return g;
    }
    const Point2D v1 = p1 - apex;
    const Point2D v2 = p2 - apex;
    const double len1 = v1.length();
    const double len2 = v2.length();
    if (len1 <= policy::GEOMETRIC_EPS || len2 <= policy::GEOMETRIC_EPS || offset_radius <= policy::GEOMETRIC_EPS) {
        // Degenerate geometry: a witness point on the apex, or a
        // zero arc radius.
        g.error = KernelError::DegenerateDimension;
        return g;
    }

    double a1 = math::atan2(v1.y, v1.x);
    double a2 = math::atan2(v2.y, v2.x);
    double span = a2 - a1;
    while (span < 0.0) span += TWO_PI;
    while (span >= TWO_PI) span -= TWO_PI;

    const double deg = span * 180.0 / PI;
    g.measured_length = deg;
    g.formatted_text = format_length(deg, style.precision, "\u00B0");

    double sin_a1 = 0.0;
    double cos_a1 = 0.0;
    math::sincos(a1, sin_a1, cos_a1);
    double sin_a2 = 0.0;
    double cos_a2 = 0.0;
    math::sincos(a2, sin_a2, cos_a2);

    const Point2D arc_start = apex + Point2D{cos_a1, sin_a1} * offset_radius;
    const Point2D arc_end   = apex + Point2D{cos_a2, sin_a2} * offset_radius;
    g.dim_line_start = arc_start;
    g.dim_line_end = arc_end;

    // Extension lines from p1 and p2 towards arc
    g.ext1_start = apex + Point2D{cos_a1, sin_a1} * style.extension_offset;
    g.ext1_end   = apex + Point2D{cos_a1, sin_a1} * (offset_radius + style.extension_overshoot);
    g.ext2_start = apex + Point2D{cos_a2, sin_a2} * style.extension_offset;
    g.ext2_end   = apex + Point2D{cos_a2, sin_a2} * (offset_radius + style.extension_overshoot);

    const double mid_ang = a1 + span * 0.5;
    double sin_mid = 0.0;
    double cos_mid = 0.0;
    math::sincos(mid_ang, sin_mid, cos_mid);
    g.text_position = apex + Point2D{cos_mid, sin_mid} * (offset_radius + style.text_gap);
    g.text_rotation = 0.0;

    return g;
}

DimensionGeometry Dimension::calculate_ordinate(const Point2D& datum, const Point2D& feature,
                                                const Point2D& leader_end, OrdinateAxis axis,
                                                const DimStyle& style) {
    DimensionGeometry g;
    // Reject a non-finite or out-of-envelope input up front.
    const KernelError input_error = check_dim_input({datum, feature, leader_end}, {});
    if (input_error != KernelError::None) {
        g.error = input_error;
        return g;
    }
    // The style fields must be usable before any geometry is built.
    if (style.validate() != KernelError::None) {
        g.error = KernelError::InvalidDimStyle;
        return g;
    }
    const double value = ordinate_value(datum, feature, axis);
    g.measured_length = value;
    if (feature.nearly_equals(leader_end)) {
        // Degenerate geometry: the feature point coincides with the
        // leader end, so no leader can be drawn.
        // A non-finite measured value cannot reach this point: the
        // input check above rejects a non-finite datum, feature or leader end.
        g.error = KernelError::DegenerateDimension;
        return g;
    }

    const Point2D knee = (axis == OrdinateAxis::X)
        ? Point2D{feature.x, leader_end.y}
        : Point2D{leader_end.x, feature.y};
    g.dim_line_start = feature;
    g.dim_line_end = knee;
    g.ext1_start = knee;
    g.ext1_end = leader_end;
    g.formatted_text = format_length(value, style.precision, style.unit_suffix);
    g.text_position = leader_end;
    g.text_rotation = (axis == OrdinateAxis::Y) ? (PI * 0.5) : 0.0;
    return g;
}

namespace {
// The aligned Dimension entity for start..end with geometry g.
// Shared by measure_segment() and the chain builders below.
CadEntity aligned_dimension(const Point2D& start, const Point2D& end,
                            const DimensionGeometry& g, const DimStyle& style,
                            const std::string& layer) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.layer = layer;
    dim.color_rgb = COLOR_BYLAYER;
    dim.line_weight = LINEWEIGHT_BYLAYER;
    dim.line_type = "BYLAYER";
    dim.dim_type() = DimensionType::Aligned;
    dim.dim_p1() = g.dim_line_start;
    dim.dim_p2() = g.dim_line_end;
    dim.origin1() = start;
    dim.origin2() = end;
    dim.text_pt() = g.text_position;
    dim.text_override() = g.formatted_text;
    dim.measured_value() = g.measured_length;
    dim.text_height() = style.text_height;
    dim.rotation_rad() = g.text_rotation;
    // Auto-text contract: exploded/transformed copies regenerate the
    // text from these fields when transformed.
    dim.text_is_auto() = true;
    dim.dim_precision() = style.precision;
    dim.dim_unit_suffix() = style.unit_suffix;
    dim.dim_style_name() = style.name;
    return dim;
}

// Builds the aligned dimension of every segment between
// consecutive points into out, without touching any database. Returns the
// first geometry error (calculate() on each segment, in order), or None.
KernelError build_chain(std::span<const Point2D> points, double offset_distance,
                        const DimStyle& style, const std::string& layer,
                        std::vector<CadEntity>& out) {
    out.reserve(out.size() + points.size() - 1);
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const DimensionGeometry g = Dimension::calculate(points[i], points[i + 1],
                                                         offset_distance, style);
        if (g.error != KernelError::None) {
            return g.error;
        }
        out.push_back(aligned_dimension(points[i], points[i + 1], g, style, layer));
    }
    return KernelError::None;
}

// Neither value is less than the other: -0 equals +0, and NaN
// cannot occur because validate() refuses it first.
bool same_value(double a, double b) noexcept {
    return !(a < b) && !(b < a);
}

// Every field except the name, which the table lookup has already
// matched without ASCII case. Precision and suffix compare exactly.
bool same_fields(const DimStyle& a, const DimStyle& b) noexcept {
    return same_value(a.text_height, b.text_height) && same_value(a.text_gap, b.text_gap) &&
           same_value(a.extension_offset, b.extension_offset) &&
           same_value(a.extension_overshoot, b.extension_overshoot) &&
           same_value(a.tick_size, b.tick_size) && same_value(a.tier_spacing, b.tier_spacing) &&
           a.precision == b.precision && a.unit_suffix == b.unit_suffix;
}
} // namespace

uint64_t Dimension::measure_segment(CadDatabase& db,
                                    const Point2D& start,
                                    const Point2D& end,
                                    double offset_distance,
                                    const DimStyle& style,
                                    const std::string& layer) {
    // the database is not touched unless the dimension can be built.
    if (style.validate() != KernelError::None) {
        db.last_error_ = KernelError::InvalidDimStyle;
        return 0;
    }

    const DimensionGeometry g = calculate(start, end, offset_distance, style);
    if (g.error != KernelError::None && g.error != KernelError::DegenerateDimension) {
        db.last_error_ = g.error;
        return 0;
    }
    // NOTE: degenerate (zero-length) input flows into insert_all below,
    // whose entity check REJECTS it - returning 0 and recording
    // DegenerateDimension.
    CadEntity dim = aligned_dimension(start, end, g, style, layer);

    // insert_all runs every check, the entity limit and the id
    // space included, before the first write. The style used to be written
    // before add_entity could still refuse, so a refused call changed it.
    std::vector<CadEntity> dims{std::move(dim)};
    const std::vector<uint64_t> ids = insert_all(db, dims, style);
    return ids.empty() ? 0 : ids.front();
}

std::vector<uint64_t> Dimension::insert_all(CadDatabase& db, std::vector<CadEntity>& dims,
                                            const DimStyle& style) {
    std::vector<uint64_t> ids;
    // The checks add_entity() runs for each dimension, plus the
    // style check, in the order measure_segment() used; i is the number of
    // dimensions this call inserts before dims[i], so the entity limit and
    // the id space count them too. This is the only write path of
    // every measure_* call. A stored style of the same name must
    // have every field equal; otherwise the call is refused, because writing
    // it would change every older dimension that names it.
    const DimStyle* stored = style.name.empty() ? nullptr : db.get_dim_style(style.name);
    for (std::size_t i = 0; i < dims.size(); ++i) {
        KernelError err = db.entity_error(dims[i], true);
        if (err == KernelError::None) err = db.layer_error(dims[i].layer);
        if (err == KernelError::None && !style.name.empty()) err = db.dim_style_error(style);
        if (err == KernelError::None && stored != nullptr && !same_fields(*stored, style)) {
            err = KernelError::DimStyleConflict;
        }
        if (err == KernelError::None) err = db.register_error(dims[i], i);
        if (err != KernelError::None) {
            db.last_error_ = err;
            return ids;
        }
    }
    // Every check passed, so none of the writes below can be refused.
    // An equal stored style is not written (no delta, no rename).
    ids.reserve(dims.size());
    if (!style.name.empty() && stored == nullptr) {
        (void)db.add_dim_style(style);
    }
    for (CadEntity& dim : dims) {
        ids.push_back(db.add_entity(std::move(dim)));
    }
    return ids;
}

uint64_t Dimension::measure_points(CadDatabase& db,
                                   const Point2D& p1,
                                   const Point2D& p2,
                                   const Point2D& dim_line_pt,
                                   const DimStyle& style,
                                   const std::string& layer) {
    // measure_points(p1, p2, q) is calculate(p1, p2, q) plus an
    // insert, so it takes the same input check on the same three points,
    // before the offset is derived from dim_line_pt. Before, dim_line_pt was
    // never range-checked and 1e308 inputs overflowed into a NaN offset.
    if (const KernelError err = check_dim_input({p1, p2, dim_line_pt}, {}); err != KernelError::None) {
        db.last_error_ = err;
        return 0;
    }
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    const double length = std::sqrt(dx * dx + dy * dy);
    if (policy::is_zero(length)) {
        // Degenerate: route through measure_segment so the database records
        // the rejection reason (KernelError::DegenerateDimension).
        return measure_segment(db, p1, p2, 0.0, style, layer);
    }

    const Point2D n{-dy / length, dx / length};
    const double offset = (dim_line_pt.x - p1.x) * n.x + (dim_line_pt.y - p1.y) * n.y;
    return measure_segment(db, p1, p2, offset, style, layer);
}

uint64_t Dimension::measure_diameter(CadDatabase& db,
                                     const Point2D& p1,
                                     const Point2D& p2,
                                     const DimStyle& style,
                                     const std::string& layer) {
    // the database is not touched unless the dimension can be built.
    if (style.validate() != KernelError::None) {
        db.last_error_ = KernelError::InvalidDimStyle;
        return 0;
    }

    const DimensionGeometry g = calculate_diameter(p1, p2, style);
    if (g.error != KernelError::None && g.error != KernelError::DegenerateDimension) {
        db.last_error_ = g.error;
        return 0;
    }

    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.layer = layer;
    dim.color_rgb = COLOR_BYLAYER;
    dim.line_weight = LINEWEIGHT_BYLAYER;
    dim.line_type = "BYLAYER";
    dim.dim_type() = DimensionType::Diameter;
    dim.dim_p1() = g.dim_line_start;
    dim.dim_p2() = g.dim_line_end;
    dim.origin1() = p1;
    dim.origin2() = p2;
    dim.text_pt() = g.text_position;
    dim.text_override() = g.formatted_text;
    dim.measured_value() = g.measured_length;
    dim.text_height() = style.text_height;
    dim.rotation_rad() = g.text_rotation;
    dim.text_is_auto() = true;
    dim.dim_precision() = style.precision;
    dim.dim_unit_suffix() = style.unit_suffix;
    dim.dim_style_name() = style.name;

    // insert_all runs every check, the entity limit and the id
    // space included, before the first write. The style used to be written
    // before add_entity could still refuse, so a refused call changed it.
    std::vector<CadEntity> dims{std::move(dim)};
    const std::vector<uint64_t> ids = insert_all(db, dims, style);
    return ids.empty() ? 0 : ids.front();
}

uint64_t Dimension::measure_ordinate(CadDatabase& db,
                                     const Point2D& datum,
                                     const Point2D& feature,
                                     const Point2D& leader_end,
                                     OrdinateAxis axis,
                                     const DimStyle& style,
                                     const std::string& layer) {
    // the database is not touched unless the dimension can be built.
    if (style.validate() != KernelError::None) {
        db.last_error_ = KernelError::InvalidDimStyle;
        return 0;
    }

    const DimensionGeometry g = calculate_ordinate(datum, feature, leader_end, axis, style);
    if (g.error != KernelError::None && g.error != KernelError::DegenerateDimension) {
        db.last_error_ = g.error;
        return 0;
    }

    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.layer = layer;
    dim.color_rgb = COLOR_BYLAYER;
    dim.line_weight = LINEWEIGHT_BYLAYER;
    dim.line_type = "BYLAYER";
    dim.dim_type() = DimensionType::Ordinate;
    dim.ordinate_axis() = axis;
    dim.ordinate_datum() = datum;
    dim.origin1() = feature;
    dim.origin2() = leader_end;
    dim.dim_p1() = feature;
    dim.dim_p2() = feature.nearly_equals(leader_end) ? feature : leader_end;
    dim.text_pt() = g.text_position;
    dim.text_override() = g.formatted_text;
    dim.measured_value() = g.measured_length;
    dim.text_height() = style.text_height;
    dim.rotation_rad() = g.text_rotation;
    dim.text_is_auto() = true;
    dim.dim_precision() = style.precision;
    dim.dim_unit_suffix() = style.unit_suffix;
    dim.dim_style_name() = style.name;

    // insert_all runs every check, the entity limit and the id
    // space included, before the first write. The style used to be written
    // before add_entity could still refuse, so a refused call changed it.
    std::vector<CadEntity> dims{std::move(dim)};
    const std::vector<uint64_t> ids = insert_all(db, dims, style);
    return ids.empty() ? 0 : ids.front();
}

std::vector<uint64_t> Dimension::measure_chain(CadDatabase& db,
                                              std::span<const Point2D> ordered_points,
                                              double offset_distance,
                                              const DimStyle& style,
                                              const std::string& layer) {
    // The error channel is reset on entry; a rejection records WHY.
    db.last_error_ = KernelError::None;
    std::vector<uint64_t> ids;

    if (ordered_points.size() < 2) {
        db.last_error_ = KernelError::DegenerateDimension;
        return ids;
    }
    if (style.validate() != KernelError::None) {
        db.last_error_ = KernelError::InvalidDimStyle;
        return ids;
    }

    // Pre-pass without any database access: every segment must be
    // buildable before a single dimension is written. Then all of
    // them are checked and only then inserted (no remove-on-failure).
    std::vector<CadEntity> dims;
    if (const KernelError err = build_chain(ordered_points, offset_distance, style, layer, dims);
        err != KernelError::None) {
        db.last_error_ = err;
        return ids;
    }
    return insert_all(db, dims, style);
}

std::vector<uint64_t> Dimension::measure_stacked_tiers(CadDatabase& db,
                                                      const Point2D& start,
                                                      const Point2D& end,
                                                      std::span<const Point2D> intermediate_points,
                                                      double base_offset,
                                                      const DimStyle& style,
                                                      const std::string& layer) {
    // The error channel is reset on entry; a rejection records WHY.
    db.last_error_ = KernelError::None;
    std::vector<uint64_t> ids;

    // A non-finite input is rejected with the same reason the
    // calculate* helpers use (see check_dim_input). The
    // intermediate points are input coordinates like start and end, so the
    // envelope applies to them too; one outside it was dropped as outside
    // the span before.
    const KernelError input_error =
        check_dim_input({start, end}, {base_offset}, intermediate_points);
    if (input_error != KernelError::None) {
        db.last_error_ = input_error;
        return ids;
    }
    if (style.validate() != KernelError::None) {
        db.last_error_ = KernelError::InvalidDimStyle;
        return ids;
    }

    const double dx = end.x - start.x;
    const double dy = end.y - start.y;
    const double length = std::sqrt(dx * dx + dy * dy);
    if (policy::is_zero(length)) {
        db.last_error_ = KernelError::DegenerateDimension;
        return ids;
    }

    const Point2D u{dx / length, dy / length};

    // Every intermediate point must lie on the segment start..end
    // up to DIST (GEOMETRIC_EPS, Euclidean). A point beyond the span cannot
    // split it and a point off the line is not a point of the segment, so
    // dropping or projecting it drew something other than the input (D10).
    // The check runs before the first write.
    for (const auto& pt : intermediate_points) {
        const double wx = pt.x - start.x;
        const double wy = pt.y - start.y;
        const double a = wx * u.x + wy * u.y;
        double dist = std::fabs(wx * u.y - wy * u.x);
        if (a < 0.0) {
            dist = math::hypot(wx, wy);
        } else if (a > length) {
            dist = math::hypot(pt.x - end.x, pt.y - end.y);
        }
        if (dist > policy::GEOMETRIC_EPS) {
            db.last_error_ = KernelError::DimPointNotOnLine;
            return ids;
        }
    }

    // The inner chain must partition [start, end]: consecutive
    // dimensions share a vertex, the first starts at start and the last ends
    // at end, so the parts add up to the whole. The old filter worked on
    // fractions of the length, could merge end away (mids 5 and 9.95 on
    // 0..10 left 9.95..10 undimensioned) and rebuilt end as start + u * L,
    // which is not end in floating point. Positions are now metres along
    // the line, so 1 mm means the same on every segment (D8). Points whose
    // consecutive gaps are at most DIM_CHAIN_MERGE_DIST form one vertex
    // (transitive, as D7) placed at the first of them; a group holding
    // start or end is that endpoint, which is copied as given.
    std::vector<double> along;
    along.push_back(0.0);
    along.push_back(length);
    for (const auto& pt : intermediate_points) {
        along.push_back((pt.x - start.x) * u.x + (pt.y - start.y) * u.y);
    }
    std::stable_sort(along.begin(), along.end());

    // Every position is within DIST, so within the merge distance, of
    // [0, length]: the first group holds start and the last holds end.
    const double merge = policy::DIM_CHAIN_MERGE_DIST;
    std::size_t last_group = along.size() - 1;
    while (last_group > 0 && along[last_group] - along[last_group - 1] <= merge) {
        --last_group;
    }
    std::vector<Point2D> chain_pts;
    chain_pts.push_back(start);
    for (std::size_t i = 1; i < last_group; ++i) {
        if (along[i] - along[i - 1] > merge) {
            chain_pts.push_back(start + u * along[i]);
        }
    }
    chain_pts.push_back(end);

    if (chain_pts.size() > 2) {
        const double s = (base_offset >= 0.0) ? 1.0 : -1.0;
        const double outer_offset = base_offset + style.tier_spacing * s;

        // Pre-check the outer segment before anything is written.
        const DimensionGeometry outer_geometry = calculate(start, end, outer_offset, style);
        if (outer_geometry.error != KernelError::None) {
            db.last_error_ = outer_geometry.error;
            return ids;
        }

        // Build the inner chain and the outer tier, then insert
        // all of them or none (no remove-on-failure).
        std::vector<CadEntity> dims;
        if (const KernelError err = build_chain(chain_pts, base_offset, style, layer, dims);
            err != KernelError::None) {
            db.last_error_ = err;
            return ids;
        }
        dims.push_back(aligned_dimension(start, end, outer_geometry, style, layer));
        ids = insert_all(db, dims, style);
    } else {
        const uint64_t id = measure_segment(db, start, end, base_offset, style, layer);
        if (id == 0) {
            return ids;
        }
        ids.push_back(id);
    }
    return ids;
}

std::vector<CadEntity> Dimension::explode(const CadEntity& dim, const DimStyle& style) {
    if (dim.type() != EntityType::Dimension) {
        return {};
    }
    // An invalid style cannot produce display primitives.
    if (style.validate() != KernelError::None) {
        return {};
    }

    DimStyle effective_style = style;
    if (dim.text_height() > 0.0) {
        effective_style.text_height = dim.text_height();
    }
    // dim_precision is uint8_t, so the former
    // `dim.dim_precision() >= 0` guard was tautological (always true) and was
    // flagged by -Wtautological-unsigned-zero-compare. Removing the dead
    // guard preserves behavior exactly; a later dimension change will introduce real "unset"
    // semantics via std::optional so a dimension can fall back to its
    // style's precision.
    effective_style.precision = static_cast<uint8_t>(dim.dim_precision());
    if (!dim.dim_unit_suffix().empty()) {
        effective_style.unit_suffix = dim.dim_unit_suffix();
    }

    // Determine reference points: origin1/origin2 are witness endpoints.
    // If dim_p1 differs from origin1, it defines the dimension line; otherwise use text_pt.
    DimensionGeometry g;
    if (dim.dim_type() == DimensionType::Ordinate) {
        g = calculate_ordinate(dim.ordinate_datum(), dim.origin1(), dim.origin2(), dim.ordinate_axis(), effective_style);
    } else if (dim.dim_type() == DimensionType::Diameter) {
        g = calculate_diameter(dim.dim_p1(), dim.dim_p2(), effective_style);
    } else if (dim.dim_type() == DimensionType::Radial) {
        g = calculate_radial(dim.origin1(), dim.origin2(), effective_style);
    } else if (!dim.dim_p1().nearly_equals(dim.origin1())) {
        g = calculate(dim.origin1(), dim.origin2(), dim.dim_p1(), effective_style);
    } else {
        const Point2D ref_pt = dim.text_pt().value_or((dim.origin1() + dim.origin2()) * 0.5);
        g = calculate(dim.origin1(), dim.origin2(), ref_pt, effective_style);
    }

    const bool ordinate_leader =
        g.dim_line_start.distance_to(g.dim_line_end) > policy::GEOMETRIC_EPS ||
        g.ext1_start.distance_to(g.ext1_end) > policy::GEOMETRIC_EPS;
    if (dim.dim_type() == DimensionType::Ordinate) {
        if (!ordinate_leader) return {};
    } else if (policy::is_zero(g.measured_length)) {
        return {};
    }

    std::vector<CadEntity> out;
    out.reserve(6);

    // Common prototype for generated linear primitives
    CadEntity proto;
    proto.id = 0;
    proto.become(EntityType::Line);
    proto.layer = dim.layer;
    proto.color_rgb = dim.color_rgb;
    proto.line_weight = dim.line_weight;
    proto.line_type = dim.line_type;

    // 1. Dimension line. Aligned text is centered on the line, so the line
    // opens around the estimated text width plus text_gap on each side.
    if (dim.dim_type() != DimensionType::Aligned) {
        CadEntity dline = proto;
        dline.start_pt() = g.dim_line_start;
        dline.end_pt() = g.dim_line_end;
        out.push_back(dline);
    } else {
        const std::string label = !dim.text_override().empty() ? dim.text_override() : g.formatted_text;
        const double height = (dim.text_height() > 0.0) ? dim.text_height() : effective_style.text_height;
        const double estimated = static_cast<double>(label.size()) * height * policy::TEXT_WIDTH_FACTOR;
        const double clearance = std::isfinite(effective_style.text_gap) ? std::max(0.0, effective_style.text_gap) : 0.0;
        const double half = estimated * 0.5 + clearance;
        const Point2D a = g.dim_line_start;
        const Point2D b = g.dim_line_end;
        const double span = a.distance_to(b);
        if (span <= policy::GEOMETRIC_EPS || half * 2.0 >= span) {
            CadEntity dline = proto;
            dline.start_pt() = a;
            dline.end_pt() = b;
            out.push_back(dline);
        } else {
            const Point2D u{(b.x - a.x) / span, (b.y - a.y) / span};
            const Point2D anchor = dim.text_pt().value_or(g.text_position);
            double along = (anchor.x - a.x) * u.x + (anchor.y - a.y) * u.y;
            double open0 = along - half;
            double open1 = along + half;
            if (open0 < 0.0) {
                open1 -= open0;
                open0 = 0.0;
            }
            if (open1 > span) {
                open0 -= open1 - span;
                open1 = span;
            }
            if (open0 < 0.0) open0 = 0.0;
            auto push_segment = [&](double from, double to) {
                if (to - from <= policy::GEOMETRIC_EPS) return;
                CadEntity segment = proto;
                segment.start_pt() = a + u * from;
                segment.end_pt() = a + u * to;
                out.push_back(segment);
            };
            push_segment(0.0, open0);
            push_segment(open1, span);
        }
    }

    // 2. Extension line 1
    if (g.ext1_start.distance_to(g.ext1_end) > policy::GEOMETRIC_EPS) {
        CadEntity ext1 = proto;
        ext1.start_pt() = g.ext1_start;
        ext1.end_pt() = g.ext1_end;
        out.push_back(ext1);
    }

    // 3. Extension line 2
    if (g.ext2_start.distance_to(g.ext2_end) > policy::GEOMETRIC_EPS) {
        CadEntity ext2 = proto;
        ext2.start_pt() = g.ext2_start;
        ext2.end_pt() = g.ext2_end;
        out.push_back(ext2);
    }

    // 4. Dimension tick 1
    if (g.tick1_start.distance_to(g.tick1_end) > policy::GEOMETRIC_EPS) {
        CadEntity t1 = proto;
        t1.start_pt() = g.tick1_start;
        t1.end_pt() = g.tick1_end;
        out.push_back(t1);
    }

    // 5. Dimension tick 2
    if (g.tick2_start.distance_to(g.tick2_end) > policy::GEOMETRIC_EPS) {
        CadEntity t2 = proto;
        t2.start_pt() = g.tick2_start;
        t2.end_pt() = g.tick2_end;
        out.push_back(t2);
    }

    // 6. Dimension text
    CadEntity txt;
    txt.id = 0;
    txt.become(EntityType::Text);
    txt.layer = dim.layer;
    txt.color_rgb = dim.color_rgb;
    txt.line_weight = dim.line_weight;
    txt.insert_pt() = dim.text_pt().value_or(g.text_position);
    txt.text_value() = !dim.text_override().empty() ? dim.text_override() : g.formatted_text;
    txt.text_height() = (dim.text_height() > 0.0) ? dim.text_height() : effective_style.text_height;
    txt.rotation_rad() = dim.has_custom_text_rotation() ? dim.rotation_rad() : g.text_rotation;
    txt.text_halign() = TextHAlign::Center;
    txt.text_valign() = TextVAlign::Middle;
    out.push_back(txt);

    return out;
}

} // namespace nscad::kernel
