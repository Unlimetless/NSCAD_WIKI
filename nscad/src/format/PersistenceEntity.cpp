// NSCAD 2D CAD Kernel - Entity Persistence Implementation (FAZ 4.4 / CLEAN C.1)
// Specialized translation unit: serialization and deserialization of all 9 CAD entity types.
#include "internal/persistence_entities.hpp"
#include "nscad/leader.hpp"
#include "nscad/mtext.hpp"
#include "internal/attribute_persistence.hpp"
#include "internal/semantic_persistence.hpp"
#include <span>
#include <string_view>

namespace nscad::kernel::detail {

namespace {

const char* entity_type_to_string(EntityType type) noexcept {
    switch (type) {
        case EntityType::Line:      return "Line";
        case EntityType::Polyline:  return "Polyline";
        case EntityType::Arc:       return "Arc";
        case EntityType::Circle:    return "Circle";
        case EntityType::Text:      return "Text";
        case EntityType::Dimension: return "Dimension";
        case EntityType::Ellipse:   return "Ellipse";
        case EntityType::Insert:    return "Insert";
        case EntityType::Hatch:     return "Hatch";
        case EntityType::Leader:    return "Leader";
        case EntityType::MText:     return "MText";
    }
    return "Unknown";
}

bool string_to_entity_type(std::string_view s, EntityType& out) noexcept {
    if (s == "Line" || s == "0")      { out = EntityType::Line; return true; }
    if (s == "Polyline" || s == "1")  { out = EntityType::Polyline; return true; }
    if (s == "Arc" || s == "2")       { out = EntityType::Arc; return true; }
    if (s == "Circle" || s == "3")    { out = EntityType::Circle; return true; }
    if (s == "Text" || s == "4")      { out = EntityType::Text; return true; }
    if (s == "Dimension" || s == "5") { out = EntityType::Dimension; return true; }
    if (s == "Ellipse" || s == "6")   { out = EntityType::Ellipse; return true; }
    if (s == "Insert" || s == "7")    { out = EntityType::Insert; return true; }
    if (s == "Hatch" || s == "8")     { out = EntityType::Hatch; return true; }
    if (s == "Leader" || s == "9")    { out = EntityType::Leader; return true; }
    if (s == "MText" || s == "10")    { out = EntityType::MText; return true; }
    return false;
}

// The keys serialize_entity writes: kEntityKeys for every entity
// and, per type, the keys of its case (optional ones included: bulges,
// text_pt, the ordinate keys, tips). The rule of kDocumentKeys in
// src/format/Persistence.cpp applies: a key added to the writer goes into its list
// here, and NSCAD_FORMAT_VERSION is bumped.
constexpr std::string_view kEntityKeys[] = {
    "id", "type", "layer", "color_rgb", "line_weight", "line_type", "fields"};
constexpr std::string_view kLineKeys[] = {"start_pt", "end_pt"};
constexpr std::string_view kPolylineKeys[] = {"closed", "fill", "points", "bulges"};
constexpr std::string_view kArcKeys[] = {"center", "radius", "start_angle", "end_angle"};
constexpr std::string_view kCircleKeys[] = {"center", "radius"};
constexpr std::string_view kEllipseKeys[] = {"center", "major_axis", "axis_ratio", "start_angle", "end_angle"};
constexpr std::string_view kTextKeys[] = {"insert", "text", "height", "rotation", "halign", "valign"};
constexpr std::string_view kInsertKeys[] = {"block_name", "insert", "scale", "rotation", "attributeValues"};
constexpr std::string_view kDimensionKeys[] = {
    "origin1", "origin2", "dim_p1", "dim_p2", "text_pt", "has_custom_rotation", "text_override",
    "measured_value", "text_is_auto", "dim_type", "ordinate_axis", "ordinate_datum", "precision",
    "unit_suffix", "dim_style_name", "text_height", "rotation_rad"};
constexpr std::string_view kMTextKeys[] = {"insert", "text", "height", "width", "rotation", "halign", "valign"};
constexpr std::string_view kLeaderKeys[] = {"text", "height", "arrow_size", "points", "tips"};
// The last two are the older spellings of angle_rad and scale, still read.
constexpr std::string_view kHatchKeys[] = {
    "pattern_id", "angle_rad", "scale", "rule", "flags", "boundary_ids", "boundary_loops",
    "curve_loops", "pattern_angle", "pattern_scale"};
constexpr std::string_view kHatchLoopKeys[] = {"outer", "holes"};
constexpr std::string_view kHatchCurveLoopKeys[] = {"outer", "outer_bulges", "holes", "hole_bulges"};

std::span<const std::string_view> type_keys(EntityType type) noexcept {
    switch (type) {
        case EntityType::Line:      return kLineKeys;
        case EntityType::Polyline:  return kPolylineKeys;
        case EntityType::Arc:       return kArcKeys;
        case EntityType::Circle:    return kCircleKeys;
        case EntityType::Text:      return kTextKeys;
        case EntityType::Dimension: return kDimensionKeys;
        case EntityType::Ellipse:   return kEllipseKeys;
        case EntityType::Insert:    return kInsertKeys;
        case EntityType::Hatch:     return kHatchKeys;
        case EntityType::Leader:    return kLeaderKeys;
        case EntityType::MText:     return kMTextKeys;
    }
    return {};
}

int halign_to_int(TextHAlign h) noexcept { return static_cast<int>(h); }
int valign_to_int(TextVAlign v) noexcept { return static_cast<int>(v); }

// Reads an optional enum field as its raw byte; an absent key
// gives the fallback, a value that is not a uint8 integer fails. Range is
// left to entity_error(), the rule of the API, so an unknown value is
// refused. Text alignments used to load as Left or Baseline and an ordinate
// axis other than 0 as Y.
// A failure names the key in err.
template <typename Enum>
bool read_enum(const JsonValue& val, const char* key, Enum fallback, Enum& out,
               FieldError& err) noexcept {
    uint8_t raw = static_cast<uint8_t>(fallback);
    if (val.has(key) && !val.get(key).get_uint8(raw)) {
        return fail_field(err, key, "integer in 0..255");
    }
    out = static_cast<Enum>(raw);
    return true;
}

} // anonymous namespace

void serialize_entity(std::string& out, const CadEntity& ent, const std::string& indent) {
    out.append(indent).append("{\n");
    const std::string in2 = indent + "  ";

    out.append(in2).append("\"id\": ").append(std::to_string(ent.id)).append(",\n");
    out.append(in2).append("\"type\": ");
    escape_json_string(out, entity_type_to_string(ent.type()));
    out.append(",\n");
    out.append(in2).append("\"layer\": ");
    escape_json_string(out, ent.layer);
    out.append(",\n");
    out.append(in2).append("\"color_rgb\": ").append(std::to_string(ent.color_rgb)).append(",\n");
    out.append(in2).append("\"line_weight\": ");
    write_double(out, ent.line_weight);
    out.append(",\n");
    out.append(in2).append("\"line_type\": ");
    escape_json_string(out, ent.line_type);

    switch (ent.type()) {
        case EntityType::Line: {
            out.append(",\n").append(in2).append("\"start_pt\": ");
            write_point(out, ent.start_pt());
            out.append(",\n").append(in2).append("\"end_pt\": ");
            write_point(out, ent.end_pt());
            break;
        }

        case EntityType::Polyline: {
            out.append(",\n").append(in2).append("\"closed\": ").append(ent.is_closed() ? "true" : "false");
            out.append(",\n").append(in2).append("\"fill\": ").append(ent.fill() ? "true" : "false");
            out.append(",\n").append(in2).append("\"points\": [\n");
            for (std::size_t i = 0; i < ent.points().size(); ++i) {
                out.append(in2).append("  ");
                write_point(out, ent.points()[i]);
                if (i + 1 < ent.points().size()) out.push_back(',');
                out.push_back('\n');
            }
            out.append(in2).append("]");
            if (!ent.bulges().empty()) {
                out.append(",\n").append(in2).append("\"bulges\": [");
                for (std::size_t i = 0; i < ent.bulges().size(); ++i) {
                    write_double(out, ent.bulges()[i]);
                    if (i + 1 < ent.bulges().size()) out.append(", ");
                }
                out.push_back(']');
            }
            break;
        }

        case EntityType::Arc: {
            out.append(",\n").append(in2).append("\"center\": ");
            write_point(out, ent.center_pt());
            out.append(",\n").append(in2).append("\"radius\": ");
            write_double(out, ent.radius());
            out.append(",\n").append(in2).append("\"start_angle\": ");
            write_double(out, ent.start_angle());
            out.append(",\n").append(in2).append("\"end_angle\": ");
            write_double(out, ent.end_angle());
            break;
        }

        case EntityType::Circle: {
            out.append(",\n").append(in2).append("\"center\": ");
            write_point(out, ent.center_pt());
            out.append(",\n").append(in2).append("\"radius\": ");
            write_double(out, ent.radius());
            break;
        }

        case EntityType::Ellipse: {
            out.append(",\n").append(in2).append("\"center\": ");
            write_point(out, ent.center_pt());
            out.append(",\n").append(in2).append("\"major_axis\": ");
            write_point(out, ent.major_axis());
            out.append(",\n").append(in2).append("\"axis_ratio\": ");
            write_double(out, ent.axis_ratio());
            out.append(",\n").append(in2).append("\"start_angle\": ");
            write_double(out, ent.start_angle());
            out.append(",\n").append(in2).append("\"end_angle\": ");
            write_double(out, ent.end_angle());
            break;
        }

        case EntityType::Text: {
            out.append(",\n").append(in2).append("\"insert\": ");
            write_point(out, ent.insert_pt());
            out.append(",\n").append(in2).append("\"text\": ");
            escape_json_string(out, ent.text_value());
            out.append(",\n").append(in2).append("\"height\": ");
            write_double(out, ent.text_height());
            out.append(",\n").append(in2).append("\"rotation\": ");
            write_double(out, ent.rotation_rad());
            out.append(",\n").append(in2).append("\"halign\": ").append(std::to_string(halign_to_int(ent.text_halign())));
            out.append(",\n").append(in2).append("\"valign\": ").append(std::to_string(valign_to_int(ent.text_valign())));
            break;
        }

        case EntityType::Insert: {
            out.append(",\n").append(in2).append("\"block_name\": ");
            escape_json_string(out, ent.block_name());
            out.append(",\n").append(in2).append("\"insert\": ");
            write_point(out, ent.insert_pt());
            out.append(",\n").append(in2).append("\"scale\": ");
            write_point(out, ent.scale());
            out.append(",\n").append(in2).append("\"rotation\": ");
            write_double(out, ent.rotation_rad());
            // ATTRIB instances (delegation; no-op when none, so
            // legacy output stays byte-identical).
            serialize_attr_values(out, ent, in2);
            break;
        }

        case EntityType::Dimension: {
            out.append(",\n").append(in2).append("\"origin1\": ");
            write_point(out, ent.origin1());
            out.append(",\n").append(in2).append("\"origin2\": ");
            write_point(out, ent.origin2());
            out.append(",\n").append(in2).append("\"dim_p1\": ");
            write_point(out, ent.dim_p1());
            out.append(",\n").append(in2).append("\"dim_p2\": ");
            write_point(out, ent.dim_p2());
            if (const auto& placed = ent.text_pt()) {
                out.append(",\n").append(in2).append("\"text_pt\": ");
                write_point(out, *placed);
            }
            out.append(",\n").append(in2).append("\"has_custom_rotation\": ").append(ent.has_custom_text_rotation() ? "true" : "false");
            out.append(",\n").append(in2).append("\"text_override\": ");
            escape_json_string(out, ent.text_override());
            out.append(",\n").append(in2).append("\"measured_value\": ");
            write_double(out, ent.measured_value());
            out.append(",\n").append(in2).append("\"text_is_auto\": ").append(ent.text_is_auto() ? "true" : "false");
            out.append(",\n").append(in2).append("\"dim_type\": ").append(std::to_string(static_cast<int>(ent.dim_type())));
            if (ent.dim_type() == DimensionType::Ordinate) {
                out.append(",\n").append(in2).append("\"ordinate_axis\": ").append(std::to_string(static_cast<int>(ent.ordinate_axis())));
                out.append(",\n").append(in2).append("\"ordinate_datum\": ");
                write_point(out, ent.ordinate_datum());
            }
            out.append(",\n").append(in2).append("\"precision\": ").append(std::to_string(static_cast<int>(ent.dim_precision())));
            out.append(",\n").append(in2).append("\"unit_suffix\": ");
            escape_json_string(out, ent.dim_unit_suffix());
            out.append(",\n").append(in2).append("\"dim_style_name\": ");
            escape_json_string(out, ent.dim_style_name());
            out.append(",\n").append(in2).append("\"text_height\": ");
            write_double(out, ent.text_height());
            out.append(",\n").append(in2).append("\"rotation_rad\": ");
            write_double(out, ent.rotation_rad());
            break;
        }

        case EntityType::MText: {
            out.append(",\n").append(in2).append("\"insert\": ");
            write_point(out, ent.insert_pt());
            out.append(",\n").append(in2).append("\"text\": ");
            escape_json_string(out, ent.text_value());
            out.append(",\n").append(in2).append("\"height\": ");
            write_double(out, ent.text_height());
            out.append(",\n").append(in2).append("\"width\": ");
            write_double(out, ent.mtext_width());
            out.append(",\n").append(in2).append("\"rotation\": ");
            write_double(out, ent.rotation_rad());
            out.append(",\n").append(in2).append("\"halign\": ").append(std::to_string(halign_to_int(ent.text_halign())));
            out.append(",\n").append(in2).append("\"valign\": ").append(std::to_string(valign_to_int(ent.text_valign())));
            break;
        }

        case EntityType::Leader: {
            out.append(",\n").append(in2).append("\"text\": ");
            escape_json_string(out, ent.text_value());
            out.append(",\n").append(in2).append("\"height\": ");
            write_double(out, ent.text_height());
            out.append(",\n").append(in2).append("\"arrow_size\": ");
            write_double(out, ent.arrow_size());
            out.append(",\n").append(in2).append("\"points\": [\n");
            for (std::size_t i = 0; i < ent.points().size(); ++i) {
                out.append(in2).append("  ");
                write_point(out, ent.points()[i]);
                if (i + 1 < ent.points().size()) out.push_back(',');
                out.push_back('\n');
            }
            out.append(in2).append("]");
            if (!ent.leader_tips().empty()) {
                out.append(",\n").append(in2).append("\"tips\": [\n");
                for (std::size_t i = 0; i < ent.leader_tips().size(); ++i) {
                    out.append(in2).append("  ");
                    write_point(out, ent.leader_tips()[i]);
                    if (i + 1 < ent.leader_tips().size()) out.push_back(',');
                    out.push_back('\n');
                }
                out.append(in2).append("]");
            }
            break;
        }

        case EntityType::Hatch: {
            out.append(",\n").append(in2).append("\"pattern_id\": ");
            escape_json_string(out, ent.hatch().pattern_id);
            out.append(",\n").append(in2).append("\"angle_rad\": ");
            write_double(out, ent.hatch().angle_rad);
            out.append(",\n").append(in2).append("\"scale\": ");
            write_double(out, ent.hatch().scale);
            out.append(",\n").append(in2).append("\"rule\": ").append(std::to_string(static_cast<int>(ent.hatch().rule)));
            out.append(",\n").append(in2).append("\"flags\": ").append(std::to_string(ent.hatch().flags));

            out.append(",\n").append(in2).append("\"boundary_ids\": [");
            for (std::size_t i = 0; i < ent.hatch().boundary_ids.size(); ++i) {
                out.append(std::to_string(ent.hatch().boundary_ids[i]));
                if (i + 1 < ent.hatch().boundary_ids.size()) out.append(", ");
            }
            out.append("]");

            out.append(",\n").append(in2).append("\"boundary_loops\": [\n");
            for (std::size_t i = 0; i < ent.hatch().boundary_loops.size(); ++i) {
                const auto& poly = ent.hatch().boundary_loops[i];
                out.append(in2).append("  {\n");
                out.append(in2).append("    \"outer\": [");
                for (std::size_t j = 0; j < poly.outer.vertices.size(); ++j) {
                    write_point(out, poly.outer.vertices[j]);
                    if (j + 1 < poly.outer.vertices.size()) out.append(", ");
                }
                out.append("],\n");

                out.append(in2).append("    \"holes\": [\n");
                for (std::size_t j = 0; j < poly.holes.size(); ++j) {
                    out.append(in2).append("      [");
                    for (std::size_t k = 0; k < poly.holes[j].vertices.size(); ++k) {
                        write_point(out, poly.holes[j].vertices[k]);
                        if (k + 1 < poly.holes[j].vertices.size()) out.append(", ");
                    }
                    out.append("]");
                    if (j + 1 < poly.holes.size()) out.push_back(',');
                    out.push_back('\n');
                }
                out.append(in2).append("    ]\n");
                out.append(in2).append("  }");
                if (i + 1 < ent.hatch().boundary_loops.size()) out.push_back(',');
                out.push_back('\n');
            }
            out.append(in2).append("]");
            if (!ent.hatch().curve_loops.empty()) {
                out.append(",\n").append(in2).append("\"curve_loops\": [\n");
                for (std::size_t i = 0; i < ent.hatch().curve_loops.size(); ++i) {
                    const CurveRegion& shape = ent.hatch().curve_loops[i];
                    out.append(in2).append("  {\n");
                    out.append(in2).append("    \"outer\": [");
                    for (std::size_t j = 0; j < shape.outer.vertices.size(); ++j) {
                        write_point(out, shape.outer.vertices[j]);
                        if (j + 1 < shape.outer.vertices.size()) out.append(", ");
                    }
                    out.append("],\n");
                    out.append(in2).append("    \"outer_bulges\": [");
                    for (std::size_t j = 0; j < shape.outer.bulges.size(); ++j) {
                        write_double(out, shape.outer.bulges[j]);
                        if (j + 1 < shape.outer.bulges.size()) out.append(", ");
                    }
                    out.append("],\n");
                    out.append(in2).append("    \"holes\": [\n");
                    for (std::size_t j = 0; j < shape.holes.size(); ++j) {
                        out.append(in2).append("      [");
                        for (std::size_t k = 0; k < shape.holes[j].vertices.size(); ++k) {
                            write_point(out, shape.holes[j].vertices[k]);
                            if (k + 1 < shape.holes[j].vertices.size()) out.append(", ");
                        }
                        out.append("]");
                        if (j + 1 < shape.holes.size()) out.push_back(',');
                        out.push_back('\n');
                    }
                    out.append(in2).append("    ],\n");
                    out.append(in2).append("    \"hole_bulges\": [\n");
                    for (std::size_t j = 0; j < shape.holes.size(); ++j) {
                        out.append(in2).append("      [");
                        for (std::size_t k = 0; k < shape.holes[j].bulges.size(); ++k) {
                            write_double(out, shape.holes[j].bulges[k]);
                            if (k + 1 < shape.holes[j].bulges.size()) out.append(", ");
                        }
                        out.append("]");
                        if (j + 1 < shape.holes.size()) out.push_back(',');
                        out.push_back('\n');
                    }
                    out.append(in2).append("    ]\n");
                    out.append(in2).append("  }");
                    if (i + 1 < ent.hatch().curve_loops.size()) out.push_back(',');
                    out.push_back('\n');
                }
                out.append(in2).append("]");
            }
            break;
        }
    }

    // Every current file carries the record array, including an empty one.
    write_semantic_fields(out, ent.fields, in2);
    out.push_back('\n');
    out.append(indent).append("}");
}

bool deserialize_entity(const JsonValue& val, CadEntity& ent, FieldError& err, bool allow_curve_loops) {
    // A record that is not an object leaves err.key null: the record itself
    // is invalid, not one of its fields.
    if (!val.is_object()) return false;

    // Every failure below names its key in err, and every optional
    // scalar is read with read_opt: absent gives the default written here, a
    // present value of another JSON type, null included, fails.
    const auto point = [&val, &err](const char* key, Point2D& out) {
        return parse_point(val.get(key), out) || fail_field(err, key, "point");
    };
    const auto points = [&val, &err](const char* key, std::vector<Point2D>& out) {
        return parse_point_array(val.get(key), out) || fail_field(err, key, "array of points");
    };

    // Range-checked integer fields: an id / color that is
    // negative, fractional, NaN/inf or too large is a corrupt entity record
    // (previously an undefined narrowing cast).
    if (val.has("id") && !val.get("id").get_uint64(ent.id)) {
        return fail_field(err, "id", "unsigned integer");
    }
    std::string type_str;
    if (!read_opt(val, "type", type_str, "", err)) return false;
    EntityType parsed_type = EntityType::Line;
    if (!string_to_entity_type(type_str, parsed_type)) {
        return fail_field(err, "type", "entity type name");
    }
    ent.become(parsed_type);
    // A key the writer never writes for this type is refused, a
    // key of another type included: a Line with a radius was not written
    // by the kernel.
    if (!known_keys(val, kEntityKeys, type_keys(ent.type()), err)) return false;
    if (!read_opt(val, "layer", ent.layer, "0", err)) return false;
    {
        uint32_t color = COLOR_BYLAYER;
        if (val.has("color_rgb") && !val.get("color_rgb").get_uint32(color)) {
            return fail_field(err, "color_rgb", "integer in 0..4294967295");
        }
        ent.color_rgb = color;
    }
    if (!read_opt(val, "line_weight", ent.line_weight, LINEWEIGHT_BYLAYER, err) ||
        !read_opt(val, "line_type", ent.line_type, "BYLAYER", err)) {
        return false;
    }

    switch (ent.type()) {
        case EntityType::Line: {
            if (!point("start_pt", ent.start_pt()) || !point("end_pt", ent.end_pt())) return false;
            break;
        }

        case EntityType::Polyline: {
            if (!points("points", ent.points())) return false;
            // Absent: no arcs. Present: an array of numbers; a bad
            // element or "x" used to leave fewer bulges or none, so arcs
            // loaded as straight segments.
            if (val.has("bulges") && !parse_double_array(val.get("bulges"), ent.bulges())) {
                return fail_field(err, "bulges", "array of numbers");
            }
            if (!read_opt(val, "closed", ent.is_closed(), false, err) ||
                !read_opt(val, "fill", ent.fill(), false, err)) {
                return false;
            }
            break;
        }

        case EntityType::Arc: {
            if (!point("center", ent.center_pt()) ||
                !read_opt(val, "radius", ent.radius(), 0.0, err) ||
                !read_opt(val, "start_angle", ent.start_angle(), 0.0, err) ||
                !read_opt(val, "end_angle", ent.end_angle(), 0.0, err)) {
                return false;
            }
            break;
        }

        case EntityType::Circle: {
            if (!point("center", ent.center_pt()) ||
                !read_opt(val, "radius", ent.radius(), 0.0, err)) {
                return false;
            }
            break;
        }

        case EntityType::Ellipse: {
            if (!point("center", ent.center_pt()) || !point("major_axis", ent.major_axis()) ||
                !read_opt(val, "axis_ratio", ent.axis_ratio(), 1.0, err) ||
                !read_opt(val, "start_angle", ent.start_angle(), 0.0, err) ||
                !read_opt(val, "end_angle", ent.end_angle(), 0.0, err)) {
                return false;
            }
            break;
        }

        case EntityType::Text: {
            if (!point("insert", ent.insert_pt()) ||
                !read_opt(val, "text", ent.text_value(), "", err) ||
                !read_opt(val, "height", ent.text_height(), 1.0, err) ||
                !read_opt(val, "rotation", ent.rotation_rad(), 0.0, err) ||
                !read_enum(val, "halign", TextHAlign::Left, ent.text_halign(), err) ||
                !read_enum(val, "valign", TextVAlign::Baseline, ent.text_valign(), err)) {
                return false;
            }
            break;
        }

        case EntityType::Insert: {
            if (!read_opt(val, "block_name", ent.block_name(), "", err) ||
                !point("insert", ent.insert_pt())) {
                return false;
            }
            // Absent: (1, 1). Present: a point; "x" used to become
            // (1, 1).
            ent.scale() = Point2D{1.0, 1.0};
            if (val.has("scale") && !point("scale", ent.scale())) return false;
            if (!read_opt(val, "rotation", ent.rotation_rad(), 0.0, err)) return false;
            // ATTRIB instances (no-op for legacy files).
            // err names the attribute value and its field.
            if (!deserialize_attr_values(val, ent, err)) return false;
            break;
        }

        case EntityType::Dimension: {
            if (!point("origin1", ent.origin1()) || !point("origin2", ent.origin2()) ||
                !point("dim_p1", ent.dim_p1()) || !point("dim_p2", ent.dim_p2())) {
                return false;
            }
            // Absent: automatic placement. Present: a point; a bad
            // one used to be dropped, which moved the text.
            if (val.has("text_pt")) {
                Point2D tp;
                if (!point("text_pt", tp)) return false;
                ent.text_pt() = tp;
            }
            if (!read_opt(val, "has_custom_rotation", ent.has_custom_text_rotation(), false, err) ||
                !read_opt(val, "text_override", ent.text_override(), "", err) ||
                !read_opt(val, "measured_value", ent.measured_value(), 0.0, err) ||
                !read_opt(val, "text_is_auto", ent.text_is_auto(), false, err)) {
                return false;
            }
            // Range-checked enum narrowing.
            if (!read_enum(val, "dim_type", DimensionType::Aligned, ent.dim_type(), err) ||
                !read_enum(val, "ordinate_axis", OrdinateAxis::Y, ent.ordinate_axis(), err)) {
                return false;
            }
            if (val.has("ordinate_datum") && !point("ordinate_datum", ent.ordinate_datum())) {
                return false;
            }
            // Range-checked precision (0..255).
            {
                uint8_t precision = 2;
                if (val.has("precision") && !val.get("precision").get_uint8(precision)) {
                    return fail_field(err, "precision", "integer in 0..255");
                }
                ent.dim_precision() = precision;
            }
            if (!read_opt(val, "unit_suffix", ent.dim_unit_suffix(), "", err) ||
                !read_opt(val, "dim_style_name", ent.dim_style_name(), "", err) ||
                !read_opt(val, "text_height", ent.text_height(), 0.0, err) ||
                !read_opt(val, "rotation_rad", ent.rotation_rad(), 0.0, err)) {
                return false;
            }
            break;
        }

        case EntityType::MText: {
            if (!point("insert", ent.insert_pt()) ||
                !read_opt(val, "text", ent.text_value(), "", err) ||
                !read_opt(val, "height", ent.text_height(), MText::DEFAULT_TEXT_HEIGHT, err) ||
                !read_opt(val, "width", ent.mtext_width(), 0.0, err) ||
                !read_opt(val, "rotation", ent.rotation_rad(), 0.0, err) ||
                !read_enum(val, "halign", TextHAlign::Left, ent.text_halign(), err) ||
                !read_enum(val, "valign", TextVAlign::Top, ent.text_valign(), err)) {
                return false;
            }
            break;
        }

        case EntityType::Leader: {
            if (!points("points", ent.points())) return false;
            if (val.has("tips") && !points("tips", ent.leader_tips())) return false;
            if (!read_opt(val, "text", ent.text_value(), "", err) ||
                !read_opt(val, "height", ent.text_height(), Leader::DEFAULT_TEXT_HEIGHT, err) ||
                !read_opt(val, "arrow_size", ent.arrow_size(), Leader::DEFAULT_ARROW_SIZE, err)) {
                return false;
            }
            break;
        }

        case EntityType::Hatch: {
            // pattern_angle and pattern_scale are the older spellings: read
            // first, then angle_rad and scale override them when present.
            if (!read_opt(val, "pattern_id", ent.hatch().pattern_id, "SOLID", err) ||
                !read_opt(val, "pattern_angle", ent.hatch().angle_rad, 0.0, err) ||
                !read_opt(val, "angle_rad", ent.hatch().angle_rad, ent.hatch().angle_rad, err) ||
                !read_opt(val, "pattern_scale", ent.hatch().scale, 1.0, err) ||
                !read_opt(val, "scale", ent.hatch().scale, ent.hatch().scale, err)) {
                return false;
            }
            // Range-checked hatch rule / flags / boundary ids.
            if (!read_enum(val, "rule", HatchRule::EvenOdd, ent.hatch().rule, err)) {
                return false;
            }
            {
                uint32_t flags = HATCH_SOLID;
                if (val.has("flags") && !val.get("flags").get_uint32(flags)) {
                    return fail_field(err, "flags", "integer in 0..4294967295");
                }
                ent.hatch().flags = static_cast<HatchFlags>(flags);
            }
            if (!parse_uint64_array(val.get("boundary_ids"), ent.hatch().boundary_ids)) {
                return fail_field(err, "boundary_ids", "array of unsigned integers");
            }

            // boundary_loops, when present, is an array of loop
            // objects; each has an outer array of points and, when present,
            // holes as an array of point arrays. A bad outer used to load
            // empty and a bad hole was dropped, which changed the filled
            // area. err names the loop index and the field.
            const JsonValue* loops_val = val.find("boundary_loops");
            if (loops_val != nullptr && !loops_val->is_array()) {
                return fail_field(err, "boundary_loops", "array");
            }
            if (loops_val != nullptr) {
                std::size_t loop_index = 0;
                for (const auto& lv : loops_val->arr_value()) {
                    err.sub = "boundary loop";
                    err.sub_index = loop_index++;
                    if (!lv.is_object() || !known_keys(lv, kHatchLoopKeys, {}, err)) return false;
                    PolygonWithHoles poly;
                    if (!parse_point_array(lv.get("outer"), poly.outer.vertices)) {
                        return fail_field(err, "outer", "array of points");
                    }
                    const JsonValue* holes_val = lv.find("holes");
                    if (holes_val != nullptr && !holes_val->is_array()) {
                        return fail_field(err, "holes", "array");
                    }
                    if (holes_val != nullptr) {
                        for (const auto& hv : holes_val->arr_value()) {
                            Polygon2D hole;
                            if (!parse_point_array(hv, hole.vertices)) {
                                return fail_field(err, "holes", "array of point arrays");
                            }
                            poly.holes.push_back(std::move(hole));
                        }
                    }
                    ent.hatch().boundary_loops.push_back(std::move(poly));
                }
                err.sub = nullptr;
            }

            const JsonValue* curves_val = val.find("curve_loops");
            if (curves_val != nullptr) {
                if (!allow_curve_loops) {
                    err.key = "curve_loops";
                    err.unknown_key = true;
                    return false;
                }
                if (!curves_val->is_array()) {
                    return fail_field(err, "curve_loops", "array");
                }
                std::size_t loop_index = 0;
                for (const auto& lv : curves_val->arr_value()) {
                    err.sub = "curve loop";
                    err.sub_index = loop_index++;
                    if (!lv.is_object() || !known_keys(lv, kHatchCurveLoopKeys, {}, err)) return false;
                    CurveRegion shape;
                    if (!parse_point_array(lv.get("outer"), shape.outer.vertices)) {
                        return fail_field(err, "outer", "array of points");
                    }
                    if (lv.has("outer_bulges") && !parse_double_array(lv.get("outer_bulges"), shape.outer.bulges)) {
                        return fail_field(err, "outer_bulges", "array of numbers");
                    }
                    const JsonValue* holes_val = lv.find("holes");
                    if (holes_val != nullptr && !holes_val->is_array()) {
                        return fail_field(err, "holes", "array");
                    }
                    const JsonValue* hole_bulges_val = lv.find("hole_bulges");
                    if (hole_bulges_val != nullptr && !hole_bulges_val->is_array()) {
                        return fail_field(err, "hole_bulges", "array");
                    }
                    if (holes_val != nullptr) {
                        std::size_t hole_index = 0;
                        for (const auto& hv : holes_val->arr_value()) {
                            BulgeRing hole;
                            if (!parse_point_array(hv, hole.vertices)) {
                                return fail_field(err, "holes", "array of point arrays");
                            }
                            if (hole_bulges_val != nullptr) {
                                if (hole_index >= hole_bulges_val->arr_value().size() ||
                                    !parse_double_array(hole_bulges_val->arr_value()[hole_index], hole.bulges)) {
                                    return fail_field(err, "hole_bulges", "array of number arrays");
                                }
                            }
                            shape.holes.push_back(std::move(hole));
                            ++hole_index;
                        }
                    }
                    if (hole_bulges_val != nullptr &&
                        hole_bulges_val->arr_value().size() != shape.holes.size()) {
                        return fail_field(err, "hole_bulges", "one bulge array per hole");
                    }
                    ent.hatch().curve_loops.push_back(std::move(shape));
                }
                err.sub = nullptr;
            }
            break;
        }
    }

    return true;
}

} // namespace nscad::kernel::detail
