// NSCAD 2D CAD Kernel - Attribute Persistence Implementation
// ATTDEF templates ride on block records ("attributeDefs"), ATTRIB instances
// ride on Insert records ("attributeValues"). Reader is forward-compatible:
// legacy files without these keys deserialize unchanged.
#include "internal/attribute_persistence.hpp"
#include "nscad/entities.hpp"
#include <string_view>

namespace nscad::kernel::detail {

namespace {

// Raw alignment read: an absent key is the default, a value that
// is not an integer in 0..255 fails. The value is not clamped, so an
// undefined alignment reaches detail::attribute_def_error and is refused
// (it used to load as Left or Baseline). Same rule as read_enum in
// src/format/PersistenceEntity.cpp (TU-local there). A failure names the key.
template <typename Enum>
bool read_alignment(const JsonValue& val, const char* key, Enum& out, FieldError& err) noexcept {
    uint8_t raw = 0;
    if (val.has(key) && !val.get(key).get_uint8(raw)) {
        return fail_field(err, key, "integer in 0..255");
    }
    out = static_cast<Enum>(raw);
    return true;
}

// The keys serialize_attribute_defs and serialize_attr_values
// write. The rule of kDocumentKeys in src/format/Persistence.cpp applies.
constexpr std::string_view kAttributeDefKeys[] = {
    "id", "tag", "prompt", "default_value", "flags", "height", "halign", "valign"};
constexpr std::string_view kAttributeValueKeys[] = {"tagDefId", "value", "textPoint"};

} // anonymous namespace

void serialize_attribute_defs(std::string& out, const CadBlock& block,
                              const std::string& in2) {
    if (block.attribute_defs.empty()) {
        return; // Legacy byte-identical output for attribute-less blocks.
    }
    out.append(",\n").append(in2).append("\"attributeDefs\": [\n");
    for (std::size_t i = 0; i < block.attribute_defs.size(); ++i) {
        const auto& def = block.attribute_defs[i];
        out.append(in2).append("  {\n");
        out.append(in2).append("    \"id\": ").append(std::to_string(def.id)).append(",\n");
        out.append(in2).append("    \"tag\": ");
        escape_json_string(out, def.tag);
        out.append(",\n").append(in2).append("    \"prompt\": ");
        escape_json_string(out, def.prompt);
        out.append(",\n").append(in2).append("    \"default_value\": ");
        escape_json_string(out, def.default_value);
        out.append(",\n").append(in2).append("    \"flags\": ")
            .append(std::to_string(def.flags));
        // Text metrics (DXF ATTDEF group 40 / 72 / 74). Key names
        // match the Text entity record ("height"/"halign"/"valign").
        out.append(",\n").append(in2).append("    \"height\": ");
        write_double(out, def.text_height);
        out.append(",\n").append(in2).append("    \"halign\": ")
            .append(std::to_string(static_cast<int>(def.text_halign)));
        out.append(",\n").append(in2).append("    \"valign\": ")
            .append(std::to_string(static_cast<int>(def.text_valign)));
        out.append("\n");
        out.append(in2).append("  }");
        if (i + 1 < block.attribute_defs.size()) {
            out.push_back(',');
        }
        out.push_back('\n');
    }
    out.append(in2).append("]");
}

void serialize_attr_values(std::string& out, const CadEntity& ent,
                           const std::string& in2) {
    if (ent.attribute_values().empty()) {
        return; // Legacy byte-identical output for attribute-less inserts.
    }
    out.append(",\n").append(in2).append("\"attributeValues\": [\n");
    for (std::size_t i = 0; i < ent.attribute_values().size(); ++i) {
        const auto& av = ent.attribute_values()[i];
        out.append(in2).append("  {\n");
        out.append(in2).append("    \"tagDefId\": ").append(std::to_string(av.tag_def_id)).append(",\n");
        out.append(in2).append("    \"value\": ");
        escape_json_string(out, av.value);
        out.append(",\n").append(in2).append("    \"textPoint\": ");
        write_point(out, av.text_point);
        out.append("\n");
        out.append(in2).append("  }");
        if (i + 1 < ent.attribute_values().size()) {
            out.push_back(',');
        }
        out.push_back('\n');
    }
    out.append(in2).append("]");
}

bool deserialize_attribute_defs(const JsonValue& block_val, CadBlock& block, FieldError& err) {
    // Absent: a legacy file without attribute definitions. Present
    // with another type, null included, fails: "x" used to lose every
    // definition and leave the inserts with orphan values.
    const JsonValue* defs = block_val.find("attributeDefs");
    if (defs == nullptr) {
        return true;
    }
    if (!defs->is_array()) {
        return fail_field(err, "attributeDefs", "array");
    }
    const JsonValue& defs_val = *defs;
    std::size_t def_index = 0;
    for (const auto& dv : defs_val.arr_value()) {
        err.sub = "attribute definition";
        err.sub_index = def_index++;
        // A record that is not an object, has an empty tag or a
        // bad flags value fails the load instead of being dropped (the
        // definition used to vanish on reload). The tag is checked by
        // detail::attribute_def_error. Every failure names the
        // field; a record that is not an object leaves err.key null.
        if (!dv.is_object() || !known_keys(dv, kAttributeDefKeys, {}, err)) {
            return false;
        }
        AttributeDef def;
        // A tag, prompt or default value of another JSON type, null
        // included, fails with the field. A tag 5 used to become "" and was
        // refused as an empty tag, for the wrong reason.
        if (!read_opt(dv, "tag", def.tag, "", err) ||
            !read_opt(dv, "prompt", def.prompt, "", err) ||
            !read_opt(dv, "default_value", def.default_value, "", err)) {
            return false;
        }
        // Range-checked integer fields: an out-of-range
        // flags / id value is a corrupt ATTDEF record, not a truncated one.
        {
            uint32_t flags = 0;
            if (dv.has("flags") && !dv.get("flags").get_uint32(flags)) {
                return fail_field(err, "flags", "integer in 0..4294967295");
            }
            def.flags = flags;
        }
        // Text metrics - additive keys. Legacy files without those keys
        // deserialize to 0 / Left / Baseline.
        // Read as stored: a negative height used to become 0 and
        // an unknown alignment Left or Baseline; detail::attribute_def_error
        // now refuses them.
        // A height of another JSON type fails: "x" used to become
        // 0, the legal "not given".
        if (!read_opt(dv, "height", def.text_height, 0.0, err)) {
            return false;
        }
        if (!read_alignment(dv, "halign", def.text_halign, err) ||
            !read_alignment(dv, "valign", def.text_valign, err)) {
            return false;
        }
        if (dv.has("id") && !dv.get("id").get_uint64(def.id)) {
            return fail_field(err, "id", "unsigned integer");
        }
        block.attribute_defs.push_back(std::move(def));
    }
    err.sub = nullptr;
    // The block reader restores next_attribute_def_id after the id
    // table is checked. This function only fills attribute_defs.
    return true;
}

bool deserialize_attr_values(const JsonValue& ent_val, CadEntity& ent, FieldError& err) {
    // Absent: a legacy file without attribute values. Present with
    // another type, null included, fails: "x" used to lose every value.
    const JsonValue* vals = ent_val.find("attributeValues");
    if (vals == nullptr) {
        return true;
    }
    if (!vals->is_array()) {
        return fail_field(err, "attributeValues", "array");
    }
    std::size_t value_index = 0;
    for (const auto& vv : vals->arr_value()) {
        err.sub = "attribute value";
        err.sub_index = value_index++;
        // A record that is not an object (err.key stays null) or
        // has a bad tagDefId fails; both used to be skipped, so the value
        // was lost.
        if (!vv.is_object() || !known_keys(vv, kAttributeValueKeys, {}, err)) {
            return false;
        }
        AttributeValue av;
        if (vv.has("tagDefId") && !vv.get("tagDefId").get_uint64(av.tag_def_id)) {
            return fail_field(err, "tagDefId", "unsigned integer");
        }
        // A value of another JSON type, null included, fails with
        // the field; 5 and null used to load as "".
        if (!read_opt(vv, "value", av.value, "", err)) {
            return false;
        }
        // Absent: {0, 0}. Present: a point; "x" used to become
        // {0, 0}.
        Point2D tp{0.0, 0.0};
        if (vv.has("textPoint") && !parse_point(vv.get("textPoint"), tp)) {
            return fail_field(err, "textPoint", "point");
        }
        av.text_point = tp;
        ent.attribute_values().push_back(std::move(av));
    }
    err.sub = nullptr;
    return true;
}

} // namespace nscad::kernel::detail
