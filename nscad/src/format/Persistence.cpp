// NSCAD 2D CAD Kernel - Persistence & Database Serialization (.nscad / JSON)
// Single-responsibility translation unit: database table dispatch and file I/O.
#include "nscad/persistence.hpp"
#include "nscad/database.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/json_dom.hpp"
#include "internal/persistence_entities.hpp"
#include "internal/attribute_persistence.hpp"
#include "internal/attribute_ids.hpp"
#include "internal/layer_rules.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/semantic_check.hpp"
#include "internal/semantic_persistence.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace nscad::kernel {

namespace detail {

// Shared limit check for the whole document.
//
// The loader and the saver must agree on what an acceptable document is:
// every document save_database writes has to be accepted by load_database.
// This function holds that single definition:
//
//   - the byte size is checked against the size limit,
//   - the document is parsed with the value-count limit, and the nesting
//     depth limit is enforced by the parser itself.
//
// A parse that stops on a limit is a DocumentTooLarge, not a syntax error:
// the document is well formed, just too big. A real syntax error stays
// InvalidJson.
//
// This is the implementation of the test seam declared in
// nscad/persistence.hpp; it lives outside an anonymous namespace on
// purpose so the test binary can link against it.
[[nodiscard]] PersistenceError check_document_limits(std::string_view json,
                                                     std::uint64_t max_bytes,
                                                     std::size_t max_values) {
    if (static_cast<std::uint64_t>(json.size()) > max_bytes) {
        return PersistenceError::DocumentTooLarge;
    }
    JsonParser parser(json, max_values);
    JsonValue root;
    if (!parser.parse(root)) {
        return parser.limit_exceeded() ? PersistenceError::DocumentTooLarge
                                       : PersistenceError::InvalidJson;
    }
    return PersistenceError::None;
}

} // namespace detail

const char* to_string(PersistenceError err) noexcept {
    switch (err) {
        case PersistenceError::None:            return "None";
        case PersistenceError::FileNotFound:    return "FileNotFound";
        case PersistenceError::FileWriteError:  return "FileWriteError";
        case PersistenceError::InvalidJson:     return "InvalidJson";
        case PersistenceError::VersionMismatch: return "VersionMismatch";
        case PersistenceError::CorruptEntity:   return "CorruptEntity";
        case PersistenceError::CorruptLayer:    return "CorruptLayer";
        case PersistenceError::CorruptBlock:    return "CorruptBlock";
        case PersistenceError::TransactionActive: return "TransactionActive";
        case PersistenceError::FileReadError:   return "FileReadError";
        case PersistenceError::DocumentTooLarge: return "DocumentTooLarge";
        case PersistenceError::NonFiniteValue:  return "NonFiniteValue";
        case PersistenceError::CorruptStyle:    return "CorruptStyle";
        case PersistenceError::CorruptConstraint: return "CorruptConstraint";
    }
    return "Unknown";
}

// ============================================================================
// Database Serialization Implementation
// ============================================================================

// No silent loss: JSON has no representation for NaN or
// infinity. The writer counts every non-finite value it meets; if the count
// is not zero the document is discarded and an empty string is returned.
std::string serialize_database(const CadDatabase& db) {
    using namespace detail;
    nonfinite_write_count() = 0;
    std::string out;
    out.reserve(8192);

    out.append("{\n");
    out.append("  \"format\": \"nscad\",\n");
    out.append("  \"version\": \"").append(NSCAD_FORMAT_VERSION).append("\",\n");
    out.append("  \"next_id\": ").append(std::to_string(db.next_id_)).append(",\n");

    // Layers
    out.append("  \"layers\": [\n");
    for (std::size_t i = 0; i < db.layers_.size(); ++i) {
        const auto& lyr = db.layers_[i];
        out.append("    {\n");
        out.append("      \"name\": "); escape_json_string(out, lyr.name); out.append(",\n");
        out.append("      \"color_rgb\": ").append(std::to_string(lyr.color_rgb)).append(",\n");
        out.append("      \"line_weight\": "); write_double(out, lyr.line_weight); out.append(",\n");
        out.append("      \"line_type\": "); escape_json_string(out, lyr.line_type); out.append(",\n");
        out.append("      \"visible\": ").append(lyr.visible ? "true" : "false").append(",\n");
        out.append("      \"locked\": ").append(lyr.locked ? "true" : "false").append(",\n");
        out.append("      \"frozen\": ").append(lyr.frozen ? "true" : "false").append(",\n");
        out.append("      \"plottable\": ").append(lyr.plottable ? "true" : "false").append(",\n");
        out.append("      \"transparency\": "); write_double(out, lyr.transparency); out.append("\n");
        out.append("    }");
        if (i + 1 < db.layers_.size()) out.push_back(',');
        out.push_back('\n');
    }
    out.append("  ],\n");

    // Line types
    out.append("  \"linetypes\": [\n");
    for (std::size_t i = 0; i < db.linetypes_.size(); ++i) {
        const auto& lt = db.linetypes_[i];
        out.append("    {\n");
        out.append("      \"name\": "); escape_json_string(out, lt.name); out.append(",\n");
        out.append("      \"description\": "); escape_json_string(out, lt.description); out.append(",\n");
        out.append("      \"pattern\": [");
        for (std::size_t j = 0; j < lt.pattern.size(); ++j) {
            write_double(out, lt.pattern[j]);
            if (j + 1 < lt.pattern.size()) out.append(", ");
        }
        out.append("]\n");
        out.append("    }");
        if (i + 1 < db.linetypes_.size()) out.push_back(',');
        out.push_back('\n');
    }
    out.append("  ],\n");

    // Text styles
    out.append("  \"text_styles\": [\n");
    for (std::size_t i = 0; i < db.text_styles_.size(); ++i) {
        const auto& ts = db.text_styles_[i];
        out.append("    {\n");
        out.append("      \"name\": "); escape_json_string(out, ts.name); out.append(",\n");
        out.append("      \"font_family\": "); escape_json_string(out, ts.font_family); out.append(",\n");
        out.append("      \"fixed_height\": "); write_double(out, ts.fixed_height); out.append(",\n");
        out.append("      \"width_factor\": "); write_double(out, ts.width_factor); out.append(",\n");
        out.append("      \"oblique_angle_rad\": "); write_double(out, ts.oblique_angle_rad); out.append(",\n");
        out.append("      \"is_vertical\": "); out.append(ts.is_vertical ? "true" : "false").append(",\n");
        out.append("      \"is_backwards\": "); out.append(ts.is_backwards ? "true" : "false").append(",\n");
        out.append("      \"is_upside_down\": "); out.append(ts.is_upside_down ? "true" : "false").append("\n");
        out.append("    }");
        if (i + 1 < db.text_styles_.size()) out.push_back(',');
        out.push_back('\n');
    }
    out.append("  ],\n");

    // Dim styles
    out.append("  \"dim_styles\": [\n");
    for (std::size_t i = 0; i < db.dim_styles_.size(); ++i) {
        const auto& ds = db.dim_styles_[i];
        out.append("    {\n");
        out.append("      \"name\": "); escape_json_string(out, ds.name); out.append(",\n");
        out.append("      \"text_height\": "); write_double(out, ds.text_height); out.append(",\n");
        out.append("      \"text_gap\": "); write_double(out, ds.text_gap); out.append(",\n");
        out.append("      \"extension_offset\": "); write_double(out, ds.extension_offset); out.append(",\n");
        out.append("      \"extension_overshoot\": "); write_double(out, ds.extension_overshoot); out.append(",\n");
        out.append("      \"tick_size\": "); write_double(out, ds.tick_size); out.append(",\n");
        out.append("      \"tier_spacing\": "); write_double(out, ds.tier_spacing); out.append(",\n");
        out.append("      \"precision\": ").append(std::to_string(static_cast<int>(ds.precision))).append(",\n");
        out.append("      \"unit_suffix\": "); escape_json_string(out, ds.unit_suffix); out.append("\n");
        out.append("    }");
        if (i + 1 < db.dim_styles_.size()) out.push_back(',');
        out.push_back('\n');
    }
    out.append("  ],\n");

    // Blocks
    out.append("  \"blocks\": [\n");
    std::size_t block_idx = 0;
    for (const auto& [name, blk] : db.block_table_) {
        out.append("    {\n");
        out.append("      \"name\": "); escape_json_string(out, blk.name); out.append(",\n");
        out.append("      \"description\": "); escape_json_string(out, blk.description); out.append(",\n");
        out.append("      \"base_point\": "); write_point(out, blk.base_point); out.append(",\n");
        out.append("      \"entities\": [\n");
        for (std::size_t j = 0; j < blk.entities.size(); ++j) {
            serialize_entity(out, blk.entities[j], "        ");
            if (j + 1 < blk.entities.size()) out.push_back(',');
            out.push_back('\n');
        }
        out.append("      ]\n");
        // ATTDEF templates (delegation; no-op when none, so a block
        // without definitions does not gain the attributeDefs key).
        // The next id is written on every block, including one whose
        // definitions were all deleted, so a retired id stays retired.
        detail::serialize_attribute_defs(out, blk, "      ");
        out.append(",\n").append("      ").append("\"next_attribute_def_id\": ")
            .append(std::to_string(blk.next_attribute_def_id()));
        detail::write_semantic_fields(out, blk.fields, "      ");
        out.append("\n    }");
        if (++block_idx < db.block_table_.size()) out.push_back(',');
        out.push_back('\n');
    }
    out.append("  ],\n");

    // Entities
    out.append("  \"entities\": [\n");
    for (std::size_t i = 0; i < db.entities_.size(); ++i) {
        serialize_entity(out, db.entities_[i], "    ");
        if (i + 1 < db.entities_.size()) out.push_back(',');
        out.push_back('\n');
    }
    // Constraints; target_point is absent when unset, so a target
    // at the origin stays distinct from no target.
    constexpr char kLf = 0x0A;
    const auto key = [&out](const char* k) { out.append("      ").append(1, '"').append(k).append(1, '"').append(": "); };
    const auto next = [&out] { out.append(1, ',').push_back(kLf); };
    out.append("  ],").push_back(kLf);
    out.append("  ").append(1, '"').append("constraints").append(1, '"').append(": [").push_back(kLf);
    const std::vector<Constraint>& cons = db.constraints_.constraints();
    for (std::size_t i = 0; i < cons.size(); ++i) {
        const Constraint& c = cons[i];
        out.append("    {").push_back(kLf);
        key("kind"); out.append(1, '"').append(to_string(c.kind)).append(1, '"'); next();
        key("entity_a"); out.append(std::to_string(c.entity_a)); next();
        key("entity_b"); out.append(std::to_string(c.entity_b)); next();
        key("anchor_a"); write_point(out, c.anchor_a); next();
        key("anchor_b"); write_point(out, c.anchor_b); next();
        if (c.target_point) { key("target_point"); write_point(out, *c.target_point); next(); }
        key("distance"); write_double(out, c.distance); next();
        key("enabled"); out.append(c.enabled ? "true" : "false").push_back(kLf);
        out.append("    }");
        if (i + 1 < cons.size()) out.push_back(',');
        out.push_back(kLf);
    }
    out.append("  ]\n");

    out.append("}\n");
    if (nonfinite_write_count() != 0) {
        return std::string();
    }
    return out;
}

// ============================================================================
// Database Deserialization Implementation
// ============================================================================

namespace {

// Index of the first record whose name equals the name argument under
// detail::ascii_equals_ci, or records.size(). ascii_equals_ci is the
// comparison get_layer, get_linetype, get_text_style and get_dim_style
// use, so two records it finds equal are two records one lookup cannot
// tell apart.
template <typename Record>
std::size_t same_name_index(const std::vector<Record>& records, const std::string& name) noexcept {
    std::size_t i = 0;
    while (i < records.size() && !detail::ascii_equals_ci(records[i].name, name)) {
        ++i;
    }
    return i;
}

// The keys serialize_database writes for each kind of object,
// and the older spellings the loader still reads. Rule: a key added to the
// writer goes into its list here, and NSCAD_FORMAT_VERSION is bumped
// (include/nscad/persistence.hpp), because readers of the current version
// refuse the key. A key is never removed from a list while files of a
// version that wrote it are still accepted.
constexpr std::string_view kDocumentKeys[] = {
    "format", "version", "next_id", "layers", "linetypes", "text_styles", "dim_styles", "blocks", "entities",
    "constraints"};
constexpr std::string_view kLayerKeys[] = {
    "name", "color_rgb", "line_weight", "line_type", "visible", "locked", "frozen", "plottable", "transparency"};
constexpr std::string_view kLinetypeKeys[] = {"name", "description", "pattern"};
constexpr std::string_view kTextStyleKeys[] = {
    "name", "font_family", "fixed_height", "width_factor", "oblique_angle_rad",
    "is_vertical", "is_backwards", "is_upside_down"};
constexpr std::string_view kTextStyleLegacyKeys[] = {"height", "oblique_angle"};
constexpr std::string_view kDimStyleKeys[] = {
    "name", "text_height", "text_gap", "extension_offset", "extension_overshoot",
    "tick_size", "tier_spacing", "precision", "unit_suffix", "layer"};
constexpr std::string_view kDimStyleLegacyKeys[] = {"extension_line_offset", "extension_line_extend", "arrow_size"};
constexpr std::string_view kBlockKeys[] = {
    "name", "description", "base_point", "entities", "attributeDefs", "next_attribute_def_id", "fields"};
constexpr std::string_view kConstraintKeys[] = {
    "kind", "entity_a", "entity_b", "anchor_a", "anchor_b", "target_point", "distance", "enabled"};

// One constraint record; kind is required, other absent fields
// keep their defaults.
bool read_constraint(const detail::JsonValue& v, Constraint& c, detail::FieldError& fe) {
    using namespace detail;
    std::string kind;
    if (!v.is_object() || !known_keys(v, kConstraintKeys, {}, fe) || !read_opt(v, "kind", kind, "", fe)) {
        return false;
    }
    unsigned k = 0;
    while (k <= static_cast<unsigned>(ConstraintKind::FixedDistance) &&
           kind != to_string(static_cast<ConstraintKind>(k))) {
        ++k;
    }
    if (k > static_cast<unsigned>(ConstraintKind::FixedDistance)) return fail_field(fe, "kind", "constraint kind");
    c.kind = static_cast<ConstraintKind>(k);
    if (v.has("entity_a") && !v.get("entity_a").get_uint64(c.entity_a)) {
        return fail_field(fe, "entity_a", "unsigned integer");
    }
    if (v.has("entity_b") && !v.get("entity_b").get_uint64(c.entity_b)) {
        return fail_field(fe, "entity_b", "unsigned integer");
    }
    if (v.has("anchor_a") && !parse_point(v.get("anchor_a"), c.anchor_a)) return fail_field(fe, "anchor_a", "point");
    if (v.has("anchor_b") && !parse_point(v.get("anchor_b"), c.anchor_b)) return fail_field(fe, "anchor_b", "point");
    if (v.has("target_point")) {
        Point2D p;
        if (!parse_point(v.get("target_point"), p)) return fail_field(fe, "target_point", "point");
        c.target_point = p;
    }
    return read_opt(v, "distance", c.distance, 0.0, fe) && read_opt(v, "enabled", c.enabled, true, fe);
}

// 0.9.0 and every later accepted version write "fields".
bool format_writes_fields(const std::string& ver) {
    return ver != "0.6.0" && ver != "0.7.0" && ver != "0.8.0";
}

// 0.10.0 and every later accepted version write the ATTDEF high-water.
// Older accepted versions derive it and refuse the key.
bool format_writes_attdef_high_water(const std::string& ver) {
    return format_writes_fields(ver) && ver != "0.9.0";
}

// 0.11.0 and every later accepted version may write hatch curve_loops.
bool format_writes_curve_loops(const std::string& ver) {
    return ver == "0.11.0";
}

// One past the highest attribute definition id, never below 1, and
// MAX_ENTITY_ID + 1 when an id already sits on the cap.
uint64_t attribute_def_id_floor(const CadBlock& blk) noexcept {
    uint64_t floor = 1;
    for (const AttributeDef& def : blk.attribute_defs) {
        if (def.id >= policy::MAX_ENTITY_ID) return policy::MAX_ENTITY_ID + 1;
        const uint64_t past = def.id + 1;
        if (past > floor) floor = past;
    }
    return floor;
}

constexpr const char* kAttdefHighWaterExpected =
    "unsigned integer above every attribute definition id and at most 2^53";

// "Layer 2 field 'name': same name as Layer 0".
std::string duplicate_name_message(const char* table, std::size_t index, std::size_t first) {
    return std::string(table) + " " + std::to_string(index) + " field 'name': same name as " + table + " " +
           std::to_string(first);
}

} // namespace

PersistenceResult deserialize_database(CadDatabase& db, std::string_view json) {
    using namespace detail;

    // A load must never run on top of an open transaction:
    // the transaction deltas would outlive the document they belong to and
    // a later undo would destroy the freshly loaded document. Reject the
    // call before touching anything, the open document stays unchanged.
    if (db.in_transaction()) {
        db.last_error_ = KernelError::TransactionActive;
        return PersistenceResult{false, PersistenceError::TransactionActive,
            "Cannot load while a transaction is open"};
    }

    // A rejected document is also reported through
    // last_error() (PersistenceFailed; the PersistenceResult has the detail).
    // The guard covers every early return below; success clears the flag.
    struct FailureGuard {
        KernelError& err;
        bool failed;
        ~FailureGuard() { if (failed) err = KernelError::PersistenceFailed; }
    } failure_guard{db.last_error_, true};

    // Reject an oversized document before parsing it. The
    // limit is a policy constant, so the same bound applies to load() and
    // deserialize(). The open document is left unchanged.
    if (static_cast<std::uint64_t>(json.size()) > policy::MAX_DOCUMENT_BYTES) {
        return PersistenceResult{false, PersistenceError::DocumentTooLarge, "Document exceeds size limit"};
    }

    // The document is parsed exactly once. A parse that
    // stops on a limit guard (value count or nesting depth) is a limit
    // problem, not a syntax error, so the two cases are told apart with the
    // parser flag instead of parsing the document a second time.
    JsonParser parser(json);
    JsonValue root;
    if (!parser.parse(root)) {
        if (parser.limit_exceeded()) {
            return PersistenceResult{false, PersistenceError::DocumentTooLarge,
                "Document exceeds value or depth limit"};
        }
        return PersistenceResult{false, PersistenceError::InvalidJson, "Malformed JSON syntax"};
    }
    if (!root.is_object()) {
        return PersistenceResult{false, PersistenceError::InvalidJson, "Malformed JSON syntax"};
    }

    if (root.get("format").as_string("") != "nscad") {
        return PersistenceResult{false, PersistenceError::InvalidJson, "Missing or invalid 'format' field (expected 'nscad')"};
    }

    // Only known schemas are accepted. Unknown versions are
    // still rejected instead of silently best-effort loaded.
    // The accepted list (0.6.0 files must keep opening).
    const std::string ver = root.get("version").as_string("");
    if (std::find(std::begin(NSCAD_FORMAT_VERSIONS_ACCEPTED), std::end(NSCAD_FORMAT_VERSIONS_ACCEPTED), ver) ==
        std::end(NSCAD_FORMAT_VERSIONS_ACCEPTED)) {
        return PersistenceResult{false, PersistenceError::VersionMismatch,
            "Unsupported persistence schema version"};
    }

    // The key set belongs to the version, so it is checked after
    // the version: a file of another version is a VersionMismatch first.
    {
        FieldError fe;
        if (!known_keys(root, kDocumentKeys, {}, fe)) {
            return PersistenceResult{false, PersistenceError::InvalidJson,
                std::string("Document has an unknown key '") + fe.key + "'"};
        }
        // 0.6.0 and 0.7.0 never wrote this key. 0.8.0 and later did.
        if (root.has("constraints") && (ver == "0.6.0" || ver == "0.7.0")) {
            return PersistenceResult{false, PersistenceError::InvalidJson,
                "Document has an unknown key 'constraints'"};
        }
    }

    // Build the new document in a fresh database. The open
    // document `db` is only replaced after every record parsed successfully,
    // so any error below leaves it byte-identical.
    CadDatabase tmp;

    // A section that is present must be an array; null or any
    // other type refuses the file. A section of another type used to be
    // ignored, so "entities": {} loaded an empty drawing and "linetypes":
    // "x" lost every user linetype. An absent section, like an empty array,
    // keeps the tables of a new document.
    struct Section {
        const char* key;
        PersistenceError error;
    };
    static constexpr Section kSections[] = {
        {"layers", PersistenceError::CorruptLayer},
        {"linetypes", PersistenceError::CorruptStyle},
        {"text_styles", PersistenceError::CorruptStyle},
        {"dim_styles", PersistenceError::CorruptStyle},
        {"blocks", PersistenceError::CorruptBlock},
        {"entities", PersistenceError::CorruptEntity},
        {"constraints", PersistenceError::CorruptConstraint},
    };
    for (const Section& s : kSections) {
        const JsonValue* section = root.find(s.key);
        if (section != nullptr && !section->is_array()) {
            return PersistenceResult{false, s.error,
                std::string("Section '") + s.key + "': expected array"};
        }
    }

    // 1. Layers
    const auto& layers_val = root.get("layers");
    if (layers_val.is_array()) {
        std::vector<CadLayer> new_layers;
        std::size_t layer_index = 0;
        for (const auto& lv : layers_val.arr_value()) {
            const std::size_t index = layer_index++;
            // A field of another JSON type, null included, refuses
            // the file with the layer index and the field; an absent field
            // keeps its default. "locked": "yes" used to load as unlocked.
            // So does a record that is not an object, and an empty
            // or absent name is refused by layer_record_error below; both
            // records used to be skipped, so the layer was lost.
            FieldError fe;
            CadLayer lyr;
            // And so does a key the writer never writes.
            if (!lv.is_object() || !known_keys(lv, kLayerKeys, {}, fe) ||
                !read_opt(lv, "name", lyr.name, "", fe)) {
                return PersistenceResult{false, PersistenceError::CorruptLayer,
                    field_error_message("Layer", index, fe)};
            }
            // Range-checked: a color that does not fit in
            // uint32 (negative, fractional, > 2^32-1, NaN/inf) is a corrupt
            // layer record, not a silently truncated color.
            {
                uint32_t color = 0xFFFFFFu;
                if (lv.has("color_rgb") && !lv.get("color_rgb").get_uint32(color)) {
                    return PersistenceResult{false, PersistenceError::CorruptLayer,
                        "Layer color_rgb is not a valid uint32 value"};
                }
                lyr.color_rgb = color;
            }
            if (!read_opt(lv, "line_weight", lyr.line_weight, 0.25, fe) ||
                !read_opt(lv, "line_type", lyr.line_type, "CONTINUOUS", fe) ||
                !read_opt(lv, "visible", lyr.visible, true, fe) ||
                !read_opt(lv, "locked", lyr.locked, false, fe) ||
                !read_opt(lv, "frozen", lyr.frozen, false, fe) ||
                !read_opt(lv, "plottable", lyr.plottable, true, fe) ||
                !read_opt(lv, "transparency", lyr.transparency, 0.0, fe)) {
                return PersistenceResult{false, PersistenceError::CorruptLayer,
                    field_error_message("Layer", index, fe)};
            }
            // Every layer the kernel holds has a transparency in
            // [0, 1] (add_layer and set_layer_transparency clamp the request),
            // so a saved file can only hold such a value: one outside [0, 1]
            // or not finite proves the file is damaged. It is refused here,
            // before layer_record_error, whose clamp is for API requests
            // only; 5 used to load as 1 and -0.5 as 0. 0 and 1 are legal.
            if (!(lyr.transparency >= 0.0 && lyr.transparency <= 1.0)) {
                return PersistenceResult{false, PersistenceError::CorruptLayer,
                    field_error_message("Layer", index, FieldError{"transparency", "number in [0, 1]"})};
            }
            // Same rule as add_layer()
            // (src/internal/layer_rules.hpp): a bad name, a color above
            // 0xFFFFFF, a line weight outside [0, 2.11] mm or an empty,
            // BYLAYER or BYBLOCK line type refuses the file with the layer
            // index and the field (no repair).
            const char* field = "";
            if (detail::layer_record_error(lyr, &field) != KernelError::None) {
                return PersistenceResult{false, PersistenceError::CorruptLayer,
                    "Layer " + std::to_string(index) + " has an invalid " + field};
            }
            // A name is looked up without ASCII case, so two records
            // with names equal under that comparison make the lookup return
            // whichever comes first: the result would depend on record order,
            // which a file gives no meaning. The API cannot create this state
            // (add_layer and every add_* call replace the record of an equal
            // name), so such a file is damaged and is refused with both
            // indexes. It used to load both layers. The same rule applies to
            // linetypes, text styles, dim styles and blocks below.
            const std::size_t first_layer = same_name_index(new_layers, lyr.name);
            if (first_layer < new_layers.size()) {
                return PersistenceResult{false, PersistenceError::CorruptLayer,
                    duplicate_name_message("Layer", index, first_layer)};
            }
            new_layers.push_back(std::move(lyr));
        }
        if (!new_layers.empty()) {
            tmp.layers_ = std::move(new_layers);
        }
    }

    // A refused style record is CorruptStyle (it used to be
    // CorruptLayer). The message names the table and the record index
    // (counted from 0 over the whole array) and ends with the error text of
    // the add_* call that refused it.
    const auto corrupt_style = [&tmp](const char* table, std::size_t index) {
        return PersistenceResult{false, PersistenceError::CorruptStyle,
            std::string(table) + " " + std::to_string(index) + " is invalid: " +
                to_string(tmp.last_error())};
    };
    // A style field of another JSON type, null included, is
    // CorruptStyle with the table, the record index and the field. For a
    // renamed key both spellings are read (the older first, the newer wins)
    // and each must have the right type when present.
    const auto style_field = [](const char* table, std::size_t index, const FieldError& fe) {
        return PersistenceResult{false, PersistenceError::CorruptStyle,
            field_error_message(table, index, fe)};
    };

    // 2. Line types
    const auto& linetypes_val = root.get("linetypes");
    if (linetypes_val.is_array() && !linetypes_val.arr_value().empty()) {
        tmp.linetypes_.clear();
        std::size_t lt_index = 0;
        for (const auto& ltv : linetypes_val.arr_value()) {
            const std::size_t index = lt_index++;
            CadLinetype lt;
            FieldError fe;
            // A record that is not an object is refused here and an
            // empty or absent name by add_linetype; both used to be skipped.
            // And a key the writer never writes.
            if (!ltv.is_object() || !known_keys(ltv, kLinetypeKeys, {}, fe) ||
                !read_opt(ltv, "name", lt.name, "", fe) ||
                !read_opt(ltv, "description", lt.description, "", fe)) {
                return style_field("Linetype", index, fe);
            }
            // An absent pattern is a continuous line. A present one
            // must be an array of numbers: a bad element used to cut the
            // pattern short and "x" turned a dashed line continuous.
            if (ltv.has("pattern") && !parse_double_array(ltv.get("pattern"), lt.pattern)) {
                return style_field("Linetype", index, FieldError{"pattern", "array of numbers"});
            }
            // Unique names (see the layer loop). The table was
            // cleared above and each earlier record was appended, so a
            // position in it is a record index. The later record used to
            // replace the earlier one.
            const std::size_t first_linetype = same_name_index(tmp.linetypes_, lt.name);
            if (first_linetype < tmp.linetypes_.size()) {
                return PersistenceResult{false, PersistenceError::CorruptStyle,
                    duplicate_name_message("Linetype", index, first_linetype)};
            }
            // a rejected record is corrupt, never silently dropped
            if (!tmp.add_linetype(std::move(lt))) {
                return corrupt_style("Linetype", index);
            }
        }
    }

    // 3. Text styles
    const auto& text_styles_val = root.get("text_styles");
    if (text_styles_val.is_array() && !text_styles_val.arr_value().empty()) {
        tmp.text_styles_.clear();
        std::size_t ts_index = 0;
        for (const auto& tsv : text_styles_val.arr_value()) {
            const std::size_t index = ts_index++;
            CadTextStyle ts;
            FieldError fe;
            // Not an object: refused here; empty or absent name:
            // refused by add_text_style. Both used to be skipped.
            // And a key the writer never writes.
            if (!tsv.is_object() || !known_keys(tsv, kTextStyleKeys, kTextStyleLegacyKeys, fe) ||
                !read_opt(tsv, "name", ts.name, "", fe) ||
                !read_opt(tsv, "font_family", ts.font_family, "Arial", fe) ||
                !read_opt(tsv, "height", ts.fixed_height, 0.0, fe) ||
                !read_opt(tsv, "fixed_height", ts.fixed_height, ts.fixed_height, fe) ||
                !read_opt(tsv, "width_factor", ts.width_factor, 1.0, fe) ||
                !read_opt(tsv, "oblique_angle", ts.oblique_angle_rad, 0.0, fe) ||
                !read_opt(tsv, "oblique_angle_rad", ts.oblique_angle_rad, ts.oblique_angle_rad, fe) ||
                !read_opt(tsv, "is_vertical", ts.is_vertical, false, fe) ||
                !read_opt(tsv, "is_backwards", ts.is_backwards, false, fe) ||
                !read_opt(tsv, "is_upside_down", ts.is_upside_down, false, fe)) {
                return style_field("Text style", index, fe);
            }
            // Unique names, as for linetypes.
            const std::size_t first_text_style = same_name_index(tmp.text_styles_, ts.name);
            if (first_text_style < tmp.text_styles_.size()) {
                return PersistenceResult{false, PersistenceError::CorruptStyle,
                    duplicate_name_message("Text style", index, first_text_style)};
            }
            // a rejected record is corrupt, never silently dropped
            if (!tmp.add_text_style(std::move(ts))) {
                return corrupt_style("Text style", index);
            }
        }
    }

    // 4. Dim styles
    const auto& dim_styles_val = root.get("dim_styles");
    if (dim_styles_val.is_array() && !dim_styles_val.arr_value().empty()) {
        tmp.dim_styles_.clear();
        std::size_t ds_index = 0;
        for (const auto& dsv : dim_styles_val.arr_value()) {
            const std::size_t index = ds_index++;
            DimStyle ds;
            FieldError fe;
            // Not an object: refused here; empty or absent name:
            // refused by add_dim_style. Both used to be skipped.
            // And a key the writer never writes.
            if (!dsv.is_object() || !known_keys(dsv, kDimStyleKeys, kDimStyleLegacyKeys, fe) ||
                !read_opt(dsv, "name", ds.name, "", fe) ||
                !read_opt(dsv, "text_height", ds.text_height, 0.60, fe) ||
                !read_opt(dsv, "text_gap", ds.text_gap, 0.15, fe) ||
                !read_opt(dsv, "extension_line_offset", ds.extension_offset, 0.10, fe) ||
                !read_opt(dsv, "extension_offset", ds.extension_offset, ds.extension_offset, fe) ||
                !read_opt(dsv, "extension_line_extend", ds.extension_overshoot, 0.25, fe) ||
                !read_opt(dsv, "extension_overshoot", ds.extension_overshoot, ds.extension_overshoot, fe) ||
                !read_opt(dsv, "arrow_size", ds.tick_size, 0.20, fe) ||
                !read_opt(dsv, "tick_size", ds.tick_size, ds.tick_size, fe) ||
                !read_opt(dsv, "tier_spacing", ds.tier_spacing, 1.50, fe) ||
                !read_opt(dsv, "unit_suffix", ds.unit_suffix, "", fe)) {
                return style_field("Dim style", index, fe);
            }
            // "layer" was a dim style field in older files; it is read and
            // dropped, so a file of that shape still loads.
            std::string legacy_layer;
            if (!read_opt(dsv, "layer", legacy_layer, "0", fe)) {
                return style_field("Dim style", index, fe);
            }
            // Range-checked: a precision outside 0..255 is a
            // corrupt dim style record.
            {
                uint8_t precision = 2;
                if (dsv.has("precision") && !dsv.get("precision").get_uint8(precision)) {
                    return PersistenceResult{false, PersistenceError::CorruptStyle,
                        "Dim style " + std::to_string(index) +
                            " has an invalid precision (not a uint8 value)"};
                }
                ds.precision = precision;
            }
            // Unique names, as for linetypes.
            const std::size_t first_dim_style = same_name_index(tmp.dim_styles_, ds.name);
            if (first_dim_style < tmp.dim_styles_.size()) {
                return PersistenceResult{false, PersistenceError::CorruptStyle,
                    duplicate_name_message("Dim style", index, first_dim_style)};
            }
            // a rejected dim style is a corrupt record, never silently dropped
            if (!tmp.add_dim_style(std::move(ds))) {
                return corrupt_style("Dim style", index);
            }
        }
    }

    // Built-in defaults come from one place (ensure_defaults),
    // so a loaded document has the same minimal tables as a new one.
    tmp.ensure_defaults();

    // 5. Blocks
    const auto& blocks_val = root.get("blocks");
    if (blocks_val.is_array()) {
        // A block or ATTDEF field of another JSON type, null
        // included, is CorruptBlock with the block index (counted from 0
        // over the whole array) and the field.
        const auto block_field = [](std::size_t index, const FieldError& fe) {
            return PersistenceResult{false, PersistenceError::CorruptBlock,
                field_error_message("Block", index, fe)};
        };
        // Record index of each block name so far, ordered by
        // BlockNameLess, the comparator of the block table that get_block
        // searches. A later record with an equal name used to replace the
        // earlier one in that table, so its ATTDEFs were lost.
        std::map<std::string, std::size_t, BlockNameLess> block_records;
        std::size_t block_index = 0;
        for (const auto& bv : blocks_val.arr_value()) {
            const std::size_t index = block_index++;
            CadBlock blk;
            FieldError fe;
            // A key the writer never writes is refused.
            if (!bv.is_object() || !known_keys(bv, kBlockKeys, {}, fe) ||
                !read_opt(bv, "name", blk.name, "", fe)) {
                return block_field(index, fe);
            }
            // Same rules as add_block; a corrupt block
            // rejects the whole document instead of being dropped or loaded unchecked.
            if (!tmp.valid_block_name(blk.name)) {
                return PersistenceResult{false, PersistenceError::CorruptBlock,
                    "Invalid block name"};
            }
            const auto earlier = block_records.find(blk.name);
            if (earlier != block_records.end()) {
                return PersistenceResult{false, PersistenceError::CorruptBlock,
                    duplicate_name_message("Block", index, earlier->second)};
            }
            block_records.emplace(blk.name, index);
            if (!read_opt(bv, "description", blk.description, "", fe)) {
                return block_field(index, fe);
            }
            // An absent base point is the origin and absent entities
            // an empty block. A present base point must be a point (it used
            // to become the origin) and present entities an array (the
            // block used to load empty).
            if (bv.has("base_point") && !parse_point(bv.get("base_point"), blk.base_point)) {
                return block_field(index, FieldError{"base_point", "point"});
            }
            if (!tmp.valid_point(blk.base_point)) {
                return PersistenceResult{false, PersistenceError::CorruptBlock,
                    "Invalid block base point"};
            }
            const auto& bents = bv.get("entities");
            if (bv.has("entities") && !bents.is_array()) {
                return block_field(index, FieldError{"entities", "array"});
            }
            if (bents.is_array()) {
                // "Block 0 entity 3 field 'layer': expected string".
                const std::string record = "Block " + std::to_string(index) + " entity";
                std::size_t entity_index = 0;
                for (const auto& bev : bents.arr_value()) {
                    const std::size_t entity = entity_index++;
                    CadEntity bent;
                    FieldError bfe;
                    if (!deserialize_entity(bev, bent, bfe, format_writes_curve_loops(ver))) {
                        return PersistenceResult{false, PersistenceError::CorruptBlock,
                            field_error_message(record, entity, bfe)};
                    }
                    if (!detail::read_semantic_fields(bev, bent.fields, bfe, format_writes_fields(ver))) {
                        return PersistenceResult{false, PersistenceError::CorruptBlock,
                            field_error_message(record, entity, bfe)};
                    }
                    if (bent.type() == EntityType::Hatch &&
                        detail::prepare_hatch_curve_view(bent.hatch()) != KernelError::None) {
                        return PersistenceResult{false, PersistenceError::CorruptBlock,
                            "Block entity failed validation"};
                    }
                    // false: a nested Insert is checked after all blocks
                    // are read (below).
                    if (!tmp.valid_entity(bent, false)) {
                        return PersistenceResult{false, PersistenceError::CorruptBlock,
                            "Block entity failed validation"};
                    }
                    // The layers are read first, as add_block needs.
                    if (!tmp.has_layer(bent.layer)) {
                        return PersistenceResult{false, PersistenceError::CorruptBlock,
                            "Block entity references an undefined layer"};
                    }
                    blk.entities.push_back(std::move(bent));
                }
            }
            // ATTDEF templates (no-op for legacy files without the
            // key). ATTDEF ids obey the entity id cap.
            // They must also be integers, non-zero and
            // unique in the block (the add_block rule); id 0 and repeated ids
            // used to load as given and a non-integer id dropped the record.
            // And the add_block ATTDEF content rule: an empty tag,
            // a NaN or negative height or an unknown alignment used to be
            // dropped or repaired silently, and a long tag or an unknown
            // flag bit was loaded as given.
            // Every failure names the definition and the field.
            if (!detail::deserialize_attribute_defs(bv, blk, fe)) {
                return block_field(index, fe);
            }
            const KernelError attdef_error = detail::attribute_def_error(blk);
            if (attdef_error == KernelError::InvalidAttributeDefId) {
                return PersistenceResult{false, PersistenceError::CorruptBlock,
                    "Attribute definition id invalid (not an integer, 0, repeated or above 2^53-1)"};
            }
            if (attdef_error != KernelError::None) {
                return PersistenceResult{false, PersistenceError::CorruptBlock,
                    "Attribute definition invalid (tag, flags, height, alignment or NUL)"};
            }
            // The high-water is one past every id this block has issued.
            // A missing key on 0.10.0 would let the next add reissue a
            // deleted id, so it is corrupt. An older file has no key; the
            // floor (one past the ids it still holds) is the best record
            // that file can carry. A stored value below that floor is
            // CorruptBlock, the same class of refusal as a next_id that
            // does not exceed every entity id.
            const uint64_t floor = attribute_def_id_floor(blk);
            const bool hwm_version = format_writes_attdef_high_water(ver);
            if (bv.has("next_attribute_def_id")) {
                if (!hwm_version) {
                    fe.key = "next_attribute_def_id";
                    fe.unknown_key = true;
                    return block_field(index, fe);
                }
                uint64_t saved_hwm = 0;
                if (!bv.get("next_attribute_def_id").get_uint64(saved_hwm) || saved_hwm < floor ||
                    saved_hwm > policy::MAX_ENTITY_ID + 1) {
                    return block_field(index, FieldError{"next_attribute_def_id", kAttdefHighWaterExpected});
                }
                blk.restore_attribute_def_high_water(saved_hwm);
            } else if (hwm_version) {
                return block_field(index, FieldError{"next_attribute_def_id", kAttdefHighWaterExpected});
            } else {
                blk.restore_attribute_def_high_water(floor);
            }
            if (!detail::read_semantic_fields(bv, blk.fields, fe, format_writes_fields(ver))) {
                return block_field(index, fe);
            }
            if (detail::semantic_fields_error(blk.fields) != KernelError::None) {
                return PersistenceResult{false, PersistenceError::CorruptBlock,
                    "Block fields failed validation"};
            }
            tmp.block_table_[blk.name] = std::move(blk);
        }
        // Invariant B once every block is read, so the file
        // order (case-insensitive name order) does not matter.
        const KernelError graph_error = detail::block_table_error(tmp.block_table_);
        if (graph_error == KernelError::UnknownBlock) {
            return PersistenceResult{false, PersistenceError::CorruptBlock,
                "Block nests an undefined block"};
        }
        if (graph_error != KernelError::None) {
            return PersistenceResult{false, PersistenceError::CorruptBlock,
                "Block contains itself through nested inserts"};
        }
        // Invariant A for nested values (model ones: valid_entity).
        const auto find = [&tmp](const std::string& n) { return tmp.get_block(n); };
        for (const auto& [bname, blk] : tmp.block_table_) {
            for (const CadEntity& sub : blk.entities) {
                if (detail::orphan_value(sub, find)) {
                    return PersistenceResult{false, PersistenceError::CorruptBlock,
                        "Block attribute value names no definition of its block"};
                }
            }
        }
    }

    // 6. Entities
    const auto& entities_val = root.get("entities");
    uint64_t max_id = 0;
    if (entities_val.is_array()) {
        tmp.entities_.clear();
        tmp.id_index_.clear();
        // The message names the entity index (counted from 0 over
        // the whole array) and the field: "Entity 2 field 'height':
        // expected number".
        std::size_t entity_index = 0;
        for (const auto& ev : entities_val.arr_value()) {
            const std::size_t index = entity_index++;
            CadEntity ent;
            FieldError fe;
            if (!deserialize_entity(ev, ent, fe, format_writes_curve_loops(ver))) {
                return PersistenceResult{false, PersistenceError::CorruptEntity,
                    field_error_message("Entity", index, fe)};
            }
            if (!detail::read_semantic_fields(ev, ent.fields, fe, format_writes_fields(ver))) {
                return PersistenceResult{false, PersistenceError::CorruptEntity,
                    field_error_message("Entity", index, fe)};
            }
            if (ent.type() == EntityType::Hatch &&
                detail::prepare_hatch_curve_view(ent.hatch()) != KernelError::None) {
                return PersistenceResult{false, PersistenceError::CorruptEntity,
                    "Entity failed validation"};
            }
            // Entity id 0 is reserved: silently dropping the
            // record made the load look successful while losing data.
            if (ent.id == 0) {
                return PersistenceResult{false, PersistenceError::CorruptEntity, "Entity ID 0 is reserved"};
            }
            // A loaded entity passes the same checks as an
            // API add: the id must fit the entity id space, the layer must
            // exist and the geometry must be valid. Locked layers are
            // accepted on load (a lock is an editing state, not a data
            // error); layers and blocks are already loaded at this point.
            if (ent.id > policy::MAX_ENTITY_ID) {
                return PersistenceResult{false, PersistenceError::CorruptEntity, "Entity ID out of range"};
            }
            if (tmp.get_layer(ent.layer) == nullptr) {
                return PersistenceResult{false, PersistenceError::CorruptEntity, "Entity references an undefined layer"};
            }
            if (!tmp.valid_entity(ent, true)) {
                return PersistenceResult{false, PersistenceError::CorruptEntity, "Entity failed validation"};
            }
            if (tmp.id_index_.find(ent.id) != tmp.id_index_.end()) {
                return PersistenceResult{false, PersistenceError::CorruptEntity, "Duplicate entity ID detected in persistence file"};
            }
            if (ent.id > max_id) {
                max_id = ent.id;
            }
            tmp.id_index_.emplace(ent.id, tmp.entities_.size());
            tmp.entities_.push_back(std::move(ent));
        }
    }
    // The boundary rule of an API add, checked
    // once every entity is read, so a hatch may come before its boundaries.
    for (std::size_t i = 0; i < tmp.entities_.size(); ++i) {
        if (detail::boundary_ids_error(tmp, tmp.entities_[i]) != KernelError::None) {
            return PersistenceResult{false, PersistenceError::CorruptEntity,
                "Entity " + std::to_string(i) + " field 'boundary_ids': not live distinct closed polylines"};
        }
        // Loops that are not f of the boundaries, as on an add.
        if (detail::settle_loops(tmp.entities_[i], [&tmp](uint64_t id) { return tmp.get_entity(id); }) !=
            KernelError::None) {
            return PersistenceResult{false, PersistenceError::CorruptEntity,
                "Entity " + std::to_string(i) + " field 'boundary_loops': not the loops of its boundaries"};
        }
    }

    // 7. Constraints, after the entities: each one passes the
    // checks of add_constraint (a file must not hold a constraint that
    // blocks every solve). A missing key means no constraints.
    const auto& cons_val = root.get("constraints");
    if (cons_val.is_array()) {
        if (cons_val.arr_value().size() > policy::MAX_CONSTRAINTS) {
            return PersistenceResult{false, PersistenceError::CorruptConstraint, "Too many constraints"};
        }
        std::size_t cons_index = 0;
        for (const auto& cv : cons_val.arr_value()) {
            const std::size_t index = cons_index++;
            Constraint c;
            FieldError fe;
            if (!read_constraint(cv, c, fe)) {
                return PersistenceResult{false, PersistenceError::CorruptConstraint,
                    field_error_message("Constraint", index, fe)};
            }
            ConstraintSolver probe;
            if (!probe.add(c) || detail::constraint_error(c, [&tmp](uint64_t id) { return tmp.get_entity(id); }) !=
                                     KernelError::None) {
                return PersistenceResult{false, PersistenceError::CorruptConstraint,
                    "Constraint " + std::to_string(index) + ": refused by add_constraint"};
            }
            tmp.constraints_.constraints().push_back(c);
        }
    }

    // Range-checked: a next_id that is negative,
    // fractional or beyond uint64 is a corrupt document.
    // next_id is read with or without an entities array
    // and must lie in [max entity id + 1, MAX_ENTITY_ID + 1]; the upper bound
    // (2^53) is the saved "id space exhausted" state. A missing next_id
    // means max entity id + 1.
    uint64_t saved_next_id = max_id + 1;
    if (root.has("next_id") && !root.get("next_id").get_uint64(saved_next_id)) {
        return PersistenceResult{false, PersistenceError::CorruptEntity,
            "next_id is not a valid uint64 value"};
    }
    if (saved_next_id <= max_id || saved_next_id > policy::MAX_ENTITY_ID + 1) {
        return PersistenceResult{false, PersistenceError::CorruptEntity,
            "next_id out of range (must exceed every entity id and be at most 2^53)"};
    }
    tmp.next_id_ = saved_next_id;

    // The document is swapped in only now: every record
    // parsed successfully, so the open document is replaced atomically.
    // The resolve budget is a caller-owned policy setting and is carried
    // over from the previous document. So is the transaction
    // serial, so a TransactionGuard of the previous document can never
    // mistake a transaction of the loaded one for its own.
    const std::size_t budget = db.resolve_budget_;
    const uint64_t serial = db.transaction_serial_;
    db = std::move(tmp);
    db.resolve_budget_ = budget;
    db.transaction_serial_ = serial;
    db.bounds_dirty_ = true;
    db.spatial_index_dirty_ = true;
    db.layer_index_dirty_ = true;
    ++db.block_epoch_;
    db.last_error_ = KernelError::None;
    failure_guard.failed = false;

    return PersistenceResult{true, PersistenceError::None, ""};
}

PersistenceResult save_database(const CadDatabase& db, const std::string& filepath) {
    // Serialize first: a document with a NaN or an infinity
    // has no JSON representation and must never reach the file. Opening the
    // ofstream only after the check keeps the old file when serialization
    // fails.
    const std::string json = serialize_database(db);
    if (json.empty()) {
        return PersistenceResult{false, PersistenceError::NonFiniteValue,
            "Document contains a non-finite value; file not written: " + filepath};
    }
    // Same check as load, so save never writes a file load rejects.
    // The document is refused before any file is opened, so the previous
    // content of the target file is kept.
    const PersistenceError lim = detail::check_document_limits(json,
        policy::MAX_DOCUMENT_BYTES, policy::MAX_JSON_VALUES);
    if (lim == PersistenceError::InvalidJson) {
        // The serializer emitted malformed JSON: that is a writer bug, not a
        // limit problem, so it is reported as InvalidJson.
        return PersistenceResult{false, PersistenceError::InvalidJson,
            "Serializer produced invalid JSON; file not written: " + filepath};
    }
    if (lim != PersistenceError::None) {
        return PersistenceResult{false, PersistenceError::DocumentTooLarge,
            "Document exceeds load limits; file not written: " + filepath};
    }
    // Binary mode: identical bytes on every platform.
    // Atomic replace: write a temporary file, then rename it over the target,
    // so the target is always either the complete old or the complete new file.
    const std::string tmp_path = filepath + ".tmp";
    {
        std::ofstream out(tmp_path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            return PersistenceResult{false, PersistenceError::FileWriteError, "Cannot open file for writing: " + tmp_path};
        }
        out.write(json.data(), static_cast<std::streamsize>(json.size()));
        out.flush();
        const bool write_failed = out.fail();
        out.close();
        if (write_failed || out.fail()) {
            std::error_code rm_ec;
            std::filesystem::remove(tmp_path, rm_ec);
            return PersistenceResult{false, PersistenceError::FileWriteError, "Failed to write complete data to file: " + tmp_path};
        }
    }
    std::error_code ec;
    std::filesystem::rename(tmp_path, filepath, ec);
    if (ec) {
        std::error_code rm_ec;
        std::filesystem::remove(tmp_path, rm_ec);
        return PersistenceResult{false, PersistenceError::FileWriteError, "Cannot replace file: " + filepath};
    }
    return PersistenceResult{true, PersistenceError::None, ""};
}

PersistenceResult load_database(CadDatabase& db, const std::string& filepath) {
    // An open transaction is refused before the path is opened, the
    // same rule as deserialize_database. A missing path is then not
    // reported as not found, and the document stays as it is.
    // CadDatabase::load maps this result onto last_error().
    if (db.in_transaction()) {
        return PersistenceResult{false, PersistenceError::TransactionActive,
            "Cannot load while a transaction is open"};
    }
    std::ifstream in(filepath, std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        return PersistenceResult{false, PersistenceError::FileNotFound, "File not found: " + filepath};
    }
    in.seekg(0, std::ios::end);
    // Checked file size: tellg() fails with -1 on some
    // streams, and the 64-bit position must be range-checked before it is
    // narrowed to size_t (a 32-bit size_t would wrap modulo 2^32 and the
    // following read would overflow the heap buffer).
    const std::streamoff end_pos = in.tellg();
    std::size_t size = 0;
    if (end_pos < 0) {
        return PersistenceResult{false, PersistenceError::FileReadError,
            "Cannot determine file size: " + filepath};
    }
    if (!policy::checked_stream_size(static_cast<long long>(end_pos), policy::MAX_DOCUMENT_BYTES, size)) {
        return PersistenceResult{false, PersistenceError::DocumentTooLarge,
            "File exceeds size limit: " + filepath};
    }
    in.seekg(0, std::ios::beg);

    std::string content;
    if (size > 0) {
        content.resize(size);
        in.read(content.data(), static_cast<std::streamsize>(size));
        if (!in || static_cast<std::size_t>(in.gcount()) != size) {
            return PersistenceResult{false, PersistenceError::FileReadError,
                "Read failed: " + filepath};
        }
    }
    return deserialize_database(db, content);
}

// ============================================================================
// CadDatabase Member Methods Implementation
// ============================================================================

namespace {

// The one rule for the last_error() of the four member functions:
// None on success, TransactionActive when an open transaction refused the
// call, PersistenceFailed on any other failure (the PersistenceResult of
// the free functions carries the reason). save() and serialize() only read
// the document, so like every other read they leave last_error() alone
// when they succeed: a host may save or snapshot between an edit and the
// check of its error.
KernelError persistence_code(const PersistenceResult& res) noexcept {
    if (res.ok) return KernelError::None;
    if (res.error == PersistenceError::TransactionActive) return KernelError::TransactionActive;
    return KernelError::PersistenceFailed;
}

} // namespace

bool CadDatabase::save(const std::string& filepath) const {
    auto res = save_database(*this, filepath);
    if (!res.ok) last_error_ = persistence_code(res);
    return res.ok;
}

bool CadDatabase::load(const std::string& filepath) {
    auto res = load_database(*this, filepath);
    // File errors (missing, unreadable, too large) stop
    // before deserialize_database, so they are reported here.
    last_error_ = persistence_code(res);
    return res.ok;
}

std::string CadDatabase::serialize() const {
    std::string out = serialize_database(*this);
    // An empty string is the failure (a value that cannot be written).
    if (out.empty()) last_error_ = KernelError::PersistenceFailed;
    return out;
}

bool CadDatabase::deserialize(std::string_view json) {
    auto res = deserialize_database(*this, json);
    last_error_ = persistence_code(res);
    return res.ok;
}

} // namespace nscad::kernel
