// Reading and writing opaque field records.
// The writer emits "fields" on every entity and every block, sorted by
// unsigned key bytes. The reader requires that order. A file whose array
// would break a count or cost cap is refused before the record vector is
// reserved.
#ifndef NSCAD_INTERNAL_SEMANTIC_PERSISTENCE_HPP
#define NSCAD_INTERNAL_SEMANTIC_PERSISTENCE_HPP

#include "nscad/policy.hpp"
#include "nscad/semantic.hpp"
#include "internal/json_dom.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace nscad::kernel::detail {

inline bool key_before(std::string_view a, std::string_view b) noexcept {
    const auto* const ab = reinterpret_cast<const unsigned char*>(a.data());
    const auto* const bb = reinterpret_cast<const unsigned char*>(b.data());
    return std::lexicographical_compare(ab, ab + a.size(), bb, bb + b.size());
}

inline const char* semantic_kind_name(SemanticKind kind) noexcept {
    switch (kind) {
        case SemanticKind::Int:  return "int";
        case SemanticKind::Real: return "real";
        case SemanticKind::Text: return "text";
        case SemanticKind::Ref:  return "ref";
        case SemanticKind::List: return "list";
    }
    return "int";
}

inline void write_semantic_payload(std::string& out, const SemanticValue& value, const std::string& indent) {
    out.append(indent).append("\"kind\": \"").append(semantic_kind_name(value.kind)).append("\",\n");
    out.append(indent).append("\"").append(semantic_kind_name(value.kind)).append("\": ");
    switch (value.kind) {
        case SemanticKind::Int:
            out.append(std::to_string(value.i));
            break;
        case SemanticKind::Real:
            write_double(out, value.r);
            break;
        case SemanticKind::Text:
            escape_json_string(out, value.text);
            break;
        case SemanticKind::Ref:
            out.append(std::to_string(value.ref));
            break;
        case SemanticKind::List: {
            out.push_back('[');
            if (value.items.empty()) {
                out.push_back(']');
                break;
            }
            out.push_back('\n');
            const std::string item_indent = indent + "  ";
            const std::string body_indent = indent + "    ";
            for (std::size_t i = 0; i < value.items.size(); ++i) {
                out.append(item_indent).append("{\n");
                write_semantic_payload(out, value.items[i], body_indent);
                out.push_back('\n');
                out.append(item_indent).append("}");
                if (i + 1 < value.items.size()) out.push_back(',');
                out.push_back('\n');
            }
            out.append(indent).append("]");
            break;
        }
    }
}

inline void write_semantic_fields(std::string& out, const std::vector<SemanticField>& fields,
                                  const std::string& indent) {
    out.append(",\n").append(indent).append("\"fields\": [");
    if (fields.empty()) {
        out.push_back(']');
        return;
    }
    out.push_back('\n');
    std::vector<std::size_t> order(fields.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return key_before(fields[a].key, fields[b].key);
    });
    const std::string obj_indent = indent + "  ";
    const std::string body_indent = indent + "    ";
    for (std::size_t n = 0; n < order.size(); ++n) {
        const SemanticField& field = fields[order[n]];
        out.append(obj_indent).append("{\n");
        out.append(body_indent).append("\"key\": ");
        escape_json_string(out, field.key);
        out.append(",\n");
        write_semantic_payload(out, field.value, body_indent);
        out.push_back('\n');
        out.append(obj_indent).append("}");
        if (n + 1 < order.size()) out.push_back(',');
        out.push_back('\n');
    }
    out.append(indent).append("]");
}

inline std::size_t count_key(const JsonValue& obj, std::string_view name) noexcept {
    std::size_t n = 0;
    for (const std::string& key : obj.obj_keys) {
        if (key == name) ++n;
    }
    return n;
}

inline bool add_bounded(std::size_t& cost, std::size_t more) noexcept {
    if (more > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - more) return false;
    cost += more;
    return true;
}

inline bool payload_name(std::string_view kind, const char*& name) noexcept {
    if (kind == "int" || kind == "real" || kind == "text" || kind == "ref" || kind == "list") {
        name = kind.data();
        return true;
    }
    name = nullptr;
    return false;
}

// A field object or a list item. A list item has no "key".
inline bool scan_semantic_value(const JsonValue& obj, FieldError& err, bool item) {
    if (!obj.is_object()) return fail_field(err, item ? "list" : "fields", "object");
    static constexpr std::string_view kPayloads[] = {"int", "real", "text", "ref", "list"};
    for (const std::string& key : obj.obj_keys) {
        const bool payload = std::find(std::begin(kPayloads), std::end(kPayloads), key) != std::end(kPayloads);
        const bool allowed = payload || key == "kind" || (!item && key == "key");
        if (!allowed || count_key(obj, key) != 1) {
            err.key = key.c_str();
            err.expected = nullptr;
            err.unknown_key = !allowed;
            if (allowed) return fail_field(err, key.c_str(), "once");
            return false;
        }
    }
    if (!item) {
        if (count_key(obj, "key") != 1 || !obj.get("key").is_string()) {
            return fail_field(err, "key", "string");
        }
    }
    if (count_key(obj, "kind") != 1 || !obj.get("kind").is_string()) {
        return fail_field(err, "kind", "int, real, text, ref or list");
    }
    const std::string& kind = obj.get("kind").str_val;
    const char* name = nullptr;
    if (!payload_name(kind, name)) return fail_field(err, "kind", "int, real, text, ref or list");
    if (item && kind == "list") return fail_field(err, "kind", "scalar kind");
    std::size_t payloads = 0;
    for (const std::string_view payload : kPayloads) {
        payloads += count_key(obj, payload);
    }
    if (payloads != 1 || count_key(obj, name) != 1) return fail_field(err, name, "one value");
    const JsonValue& raw = obj.get(name);
    if (kind == "int") {
        std::int64_t unused = 0;
        if (!raw.get_int64(unused)) return fail_field(err, "int", "integer");
    } else if (kind == "real") {
        if (!raw.is_number()) return fail_field(err, "real", "number");
    } else if (kind == "text") {
        if (!raw.is_string()) return fail_field(err, "text", "string");
    } else if (kind == "ref") {
        std::uint64_t unused = 0;
        if (!raw.get_uint64(unused)) return fail_field(err, "ref", "unsigned integer");
    } else {
        if (!raw.is_array()) return fail_field(err, "list", "array");
        if (raw.arr_value().size() > policy::MAX_SEMANTIC_LIST_ITEMS) {
            return fail_field(err, "list", "at most 256 items");
        }
        for (const JsonValue& child : raw.arr_value()) {
            if (!scan_semantic_value(child, err, true)) return false;
        }
    }
    return true;
}

inline bool read_semantic_value(const JsonValue& obj, SemanticValue& value) {
    const std::string& kind = obj.get("kind").str_val;
    if (kind == "int") {
        value.kind = SemanticKind::Int;
        return obj.get("int").get_int64(value.i);
    }
    if (kind == "real") {
        value.kind = SemanticKind::Real;
        value.r = obj.get("real").as_double();
        return obj.get("real").is_number();
    }
    if (kind == "text") {
        value.kind = SemanticKind::Text;
        value.text = obj.get("text").str_val;
        return true;
    }
    if (kind == "ref") {
        value.kind = SemanticKind::Ref;
        return obj.get("ref").get_uint64(value.ref);
    }
    value.kind = SemanticKind::List;
    value.items.reserve(obj.get("list").arr_value().size());
    for (const JsonValue& child : obj.get("list").arr_value()) {
        SemanticValue item;
        if (!read_semantic_value(child, item)) return false;
        value.items.push_back(std::move(item));
    }
    return true;
}

// required: the current format, where a missing key is corrupt.
// Otherwise a present key is an unknown key and a missing key is an empty record.
inline bool read_semantic_fields(const JsonValue& owner, std::vector<SemanticField>& fields, FieldError& err,
                                 bool required) {
    const JsonValue* arr = owner.find("fields");
    if (arr == nullptr) {
        if (required) return fail_field(err, "fields", "array");
        return true;
    }
    if (!required) {
        err.key = "fields";
        err.unknown_key = true;
        return false;
    }
    if (!arr->is_array()) return fail_field(err, "fields", "array");
    const std::vector<JsonValue>& items = arr->arr_value();
    if (items.size() > policy::MAX_SEMANTIC_FIELDS) return fail_field(err, "fields", "at most 64 fields");

    std::size_t cost = 0;
    std::string_view previous;
    bool have_previous = false;
    for (std::size_t i = 0; i < items.size(); ++i) {
        err.sub = "field";
        err.sub_index = i;
        if (!scan_semantic_value(items[i], err, false)) return false;
        const std::string_view key = items[i].get("key").str_val;
        if (have_previous && !key_before(previous, key)) {
            return fail_field(err, "key", key == previous ? "unique key" : "keys in byte order");
        }
        previous = key;
        have_previous = true;
        if (key.size() > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 16 + key.size())) {
            return fail_field(err, "fields", "at most 8192 bytes");
        }
        if (items[i].get("kind").str_val == "list") {
            if (!add_bounded(cost, 8)) return fail_field(err, "fields", "at most 8192 bytes");
            for (const JsonValue& child : items[i].get("list").arr_value()) {
                const std::size_t child_text =
                    child.get("kind").str_val == "text" ? child.get("text").str_val.size() : 0;
                if (child_text > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 40 + child_text)) {
                    return fail_field(err, "fields", "at most 8192 bytes");
                }
            }
        } else {
            const std::size_t text_bytes =
                items[i].get("kind").str_val == "text" ? items[i].get("text").str_val.size() : 0;
            if (text_bytes > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 40 + text_bytes)) {
                return fail_field(err, "fields", "at most 8192 bytes");
            }
        }
    }
    err.sub = nullptr;

    std::vector<SemanticField> built;
    built.reserve(items.size());
    for (const JsonValue& item : items) {
        SemanticField field;
        field.key = item.get("key").str_val;
        if (!read_semantic_value(item, field.value)) return fail_field(err, "fields", "value");
        built.push_back(std::move(field));
    }
    fields = std::move(built);
    return true;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_SEMANTIC_PERSISTENCE_HPP
