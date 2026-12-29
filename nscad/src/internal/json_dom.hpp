// NSCAD 2D CAD Kernel - Internal Lightweight JSON DOM & Parser
// Zero-dependency, exception-free JSON tokenizer, DOM, and value formatting utilities.
#ifndef NSCAD_INTERNAL_JSON_DOM_HPP
#define NSCAD_INTERNAL_JSON_DOM_HPP

#include "nscad/geometry.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include <algorithm>
#include <cerrno>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <ios>
#include <limits>
#include <locale>
#include <span>
#include <sstream>
#include <string>
#include <system_error>
#include <type_traits>
#include <string_view>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {

// ============================================================================
// Lightweight Zero-Dependency JSON DOM
// ============================================================================
enum class JsonType {
    Null,
    Bool,
    Number,
    String,
    Array,
    Object
};

// ============================================================================
// Range-checked number -> integer conversions.
//
// A JSON number is parsed into a double. Converting such a double to an
// integer is undefined behavior when the value is NaN, infinite, fractional
// or outside the range of the destination type. It is also a silent change
// when the integer is not one a double can hold exactly: every integer in
// [-2^53, 2^53] is exact, and the next one is not (2^53+1 is stored as
// 2^53). The helpers reject those values instead of clamping or wrapping
// them. `exact_spelling` is false when the source decimal is not the
// integer the double holds, so a literal that only matches after rounding
// is refused as well.
// ============================================================================

// Characters examined by spelling_matches_safe_int since the caller last
// stored zero. The integer check must stay linear in the length of the literal.
[[nodiscard]] inline std::size_t& spelling_match_steps() noexcept {
    thread_local std::size_t steps = 0;
    return steps;
}

// True when `lit` is a JSON number whose exact decimal value is the integer
// `d` denotes, and that integer lies in [-2^53, 2^53].
[[nodiscard]] inline bool spelling_matches_safe_int(std::string_view lit, double d) noexcept {
    std::size_t& steps = spelling_match_steps();
    if (!std::isfinite(d)) return false;
    if (d < -policy::MAX_SAFE_INTEGRAL || d > policy::MAX_SAFE_INTEGRAL) return false;
    if (std::islessgreater(d, std::trunc(d))) return false;
    const int64_t exact = static_cast<int64_t>(d);

    // One walk. The digits that can change a value in [-2^53, 2^53] are at
    // most 20 long, so they are kept as they are seen. A later zero tail is
    // decided from the last nonzero index, not by reading the mantissa again.
    bool neg = false;
    bool in_exp = false;
    bool exp_neg = false;
    int exp_digits = 0;
    long long exp = 0;
    bool saw_exp = false;
    int n = 0;
    int point = -1;
    bool nonzero = false;
    int first_nz = -1;
    int last_nz = -1;
    char sig[24];
    int sig_n = 0;
    for (const char c : lit) {
        ++steps;
        if (in_exp) {
            if (exp_digits == 0 && (c == '+' || c == '-')) {
                exp_neg = c == '-';
                // A second sign is not a digit; the next iteration rejects it.
                exp_digits = -1;
                continue;
            }
            if (c < '0' || c > '9' || exp_digits >= 9) return false;
            if (exp_digits < 0) exp_digits = 0;
            ++exp_digits;
            exp = exp * 10 + static_cast<long long>(c - '0');
            continue;
        }
        if (c == 'e' || c == 'E') {
            in_exp = true;
            saw_exp = true;
            continue;
        }
        if (c == '-' && n == 0 && point < 0 && !neg) {
            neg = true;
            continue;
        }
        if (c == '.') {
            if (point >= 0) return false;
            point = n;
            continue;
        }
        if (c < '0' || c > '9') return false;
        if (n >= 1000000) return false;
        if (c != '0') {
            nonzero = true;
            last_nz = n;
            if (first_nz < 0) first_nz = n;
        }
        if (first_nz >= 0 && n - first_nz < 21) {
            sig[n - first_nz] = c;
            sig_n = n - first_nz + 1;
        }
        ++n;
    }
    if (saw_exp && exp_digits <= 0) return false;
    if (exp_neg) exp = -exp;
    if (n == 0) return false;
    if (point < 0) point = n;
    if (!nonzero) return exact == 0;

    const long long scale = exp - static_cast<long long>(n - point);
    int end = n;
    if (scale < 0) {
        if (scale < -1000000) return false;
        const int drop = static_cast<int>(-scale);
        if (drop > n) return false;
        end = n - drop;
        // A nonzero digit in the dropped tail is a different integer.
        if (last_nz >= end) return false;
    } else if (scale > 20) {
        return false;
    }
    if (first_nz < 0 || first_nz >= end) return exact == 0;

    const int extra = scale < 0 ? 0 : static_cast<int>(scale);
    const int significant = end - first_nz;
    if (significant > 20 || extra > 20 || significant + extra > 20) return false;
    if (sig_n < significant) return false;
    char got[24];
    int got_n = 0;
    for (int k = 0; k < significant; ++k) got[got_n++] = sig[k];
    for (int z = 0; z < extra; ++z) got[got_n++] = '0';

    const int64_t magnitude = exact < 0 ? -exact : exact;
    char canon[24];
    const std::to_chars_result written = std::to_chars(canon, canon + sizeof(canon), magnitude);
    if (written.ec != std::errc{}) return false;
    const int canon_n = static_cast<int>(written.ptr - canon);
    if (canon_n != got_n) return false;
    for (int k = 0; k < got_n; ++k) {
        if (got[k] != canon[k]) return false;
    }
    if (exact < 0 && !neg) return false;
    if (exact > 0 && neg) return false;
    return true;
}

[[nodiscard]] inline bool json_number_to_int64(double d, bool exact_spelling, int64_t& out) noexcept {
    if (!exact_spelling || !std::isfinite(d)) return false;
    if (std::islessgreater(d, std::trunc(d))) return false;  // fractional value
    // Outside [-2^53, 2^53] a double cannot hold every integer.
    if (d < -policy::MAX_SAFE_INTEGRAL || d > policy::MAX_SAFE_INTEGRAL) return false;
    out = static_cast<int64_t>(d);
    return true;
}

[[nodiscard]] inline bool json_number_to_uint64(double d, bool exact_spelling, uint64_t& out) noexcept {
    if (!exact_spelling || !std::isfinite(d)) return false;
    if (std::islessgreater(d, std::trunc(d))) return false;  // fractional value
    if (d < 0.0) return false;                               // negative
    if (d > policy::MAX_SAFE_INTEGRAL) return false;         // above 2^53
    out = static_cast<uint64_t>(d);
    return true;
}

// Range-checked narrowing from an already validated integer to a narrower
// integer type. Returns false (and leaves `out` untouched) when the value
// does not fit; the caller must reject the record.
template <typename T, typename U>
[[nodiscard]] inline bool checked_int_narrow(U value, T& out) noexcept {
    static_assert(std::is_integral_v<T> && std::is_integral_v<U>, "integer types required");
    static_assert(sizeof(T) <= sizeof(U), "narrowing conversion only");
    if constexpr (std::is_signed_v<U>) {
        if constexpr (std::is_signed_v<T>) {
            if (value < static_cast<U>(std::numeric_limits<T>::min())) return false;
            if (value > static_cast<U>(std::numeric_limits<T>::max())) return false;
        } else {
            if (value < 0) return false;
            using UL = std::make_unsigned_t<U>;
            if (static_cast<UL>(value) > static_cast<UL>(std::numeric_limits<T>::max())) return false;
        }
    } else {
        if (value > static_cast<U>(std::numeric_limits<T>::max())) return false;
    }
    out = static_cast<T>(value);
    return true;
}

struct JsonValue {
    JsonType type{JsonType::Null};
    bool bool_val{false};
    double num_val{0.0};
    // Set for a number whose decimal spelling is an integer in
    // [-2^53, 2^53]. The integer readers refuse every other number, so a
    // literal that rounded into that range is not read back as an integer.
    bool num_exact_int{false};
    std::string str_val{};
    std::vector<JsonValue> arr_val{};
    // Object members are stored as two parallel vectors
    // (keys + values) instead of the previous
    // std::vector<std::pair<std::string, JsonValue>> instantiated inside the
    // still-incomplete JsonValue. vector<T> with the enclosing class as T is
    // the standard C++17 incomplete-type pattern (already used by arr_val
    // above); std::pair<std::string, T> with incomplete T is not (rejected by
    // clang with libstdc++). Invariant: obj_keys.size() == obj_values.size().
    std::vector<std::string> obj_keys{};
    std::vector<JsonValue> obj_values{};

    [[nodiscard]] bool is_null() const noexcept { return type == JsonType::Null; }
    [[nodiscard]] bool is_bool() const noexcept { return type == JsonType::Bool; }
    [[nodiscard]] bool is_number() const noexcept { return type == JsonType::Number; }
    [[nodiscard]] bool is_string() const noexcept { return type == JsonType::String; }
    [[nodiscard]] bool is_array() const noexcept { return type == JsonType::Array; }
    [[nodiscard]] bool is_object() const noexcept { return type == JsonType::Object; }

    [[nodiscard]] bool as_bool(bool def = false) const noexcept {
        return is_bool() ? bool_val : def;
    }
    [[nodiscard]] double as_double(double def = 0.0) const noexcept {
        return is_number() ? num_val : def;
    }
    // A JSON number is a double; casting it to an integer
    // is UB for NaN, infinity, fractional and out-of-range values. The
    // accessors below are range-checked: an unrepresentable number yields
    // the caller-supplied default instead of an undefined result. Use the
    // checked variants (get_int64 / get_uint64) when the caller must be
    // able to REJECT the record.
    [[nodiscard]] int64_t as_int64(int64_t def = 0) const noexcept {
        int64_t out = 0;
        return (is_number() && json_number_to_int64(num_val, num_exact_int, out)) ? out : def;
    }
    [[nodiscard]] uint64_t as_uint64(uint64_t def = 0) const noexcept {
        uint64_t out = 0;
        return (is_number() && json_number_to_uint64(num_val, num_exact_int, out)) ? out : def;
    }
    // Checked variants: return false when the value is not a number or is
    // not an exact integer in [-2^53, 2^53] (and, for uint64, not negative).
    [[nodiscard]] bool get_int64(int64_t& out) const noexcept {
        return is_number() && json_number_to_int64(num_val, num_exact_int, out);
    }
    [[nodiscard]] bool get_uint64(uint64_t& out) const noexcept {
        return is_number() && json_number_to_uint64(num_val, num_exact_int, out);
    }
    // Checked variants for narrower destination types: the value must be a
    // number AND representable in the destination type. Used by the
    // persistence layer for uint32 color / uint8 precision style fields.
    [[nodiscard]] bool get_uint32(uint32_t& out) const noexcept {
        uint64_t v = 0;
        if (!get_uint64(v)) return false;
        return checked_int_narrow<uint32_t>(v, out);
    }
    [[nodiscard]] bool get_uint8(uint8_t& out) const noexcept {
        uint64_t v = 0;
        if (!get_uint64(v)) return false;
        return checked_int_narrow<uint8_t>(v, out);
    }
    [[nodiscard]] bool get_int32(int32_t& out) const noexcept {
        int64_t v = 0;
        if (!get_int64(v)) return false;
        return checked_int_narrow<int32_t>(v, out);
    }
    // Returns the string value BY
    // VALUE. The former const-reference return could hand back a reference
    // to the caller's temporary default argument - a real dangling hazard
    // that GCC flags as -Wdangling-pointer at the gate-test call site, and
    // which would break the -Werror gate. Not noexcept: it returns
    // a copy. noexcept does not mean allocation-free in this kernel; an
    // allocation failure is fatal either way (database.hpp).
    [[nodiscard]] std::string as_string(std::string_view def = "") const {
        return is_string() ? str_val : std::string(def);
    }
    [[nodiscard]] const std::vector<JsonValue>& as_array() const noexcept {
        static const std::vector<JsonValue> empty_arr{};
        return is_array() ? arr_val : empty_arr;
    }
    [[nodiscard]] const std::vector<JsonValue>& arr_value() const noexcept {
        return arr_val;
    }

    [[nodiscard]] const JsonValue* find(std::string_view key) const noexcept {
        if (!is_object()) return nullptr;
        for (std::size_t i = 0; i < obj_keys.size(); ++i) {
            if (obj_keys[i] == key) return &obj_values[i];
        }
        return nullptr;
    }

    [[nodiscard]] const JsonValue& get(std::string_view key) const noexcept {
        static const JsonValue null_val{};
        const auto* ptr = find(key);
        return ptr ? *ptr : null_val;
    }

    [[nodiscard]] bool has(std::string_view key) const noexcept {
        return find(key) != nullptr;
    }
};

// Appends a Unicode code point (BMP) as UTF-8 (lone surrogates
// are rejected by the caller - strict parse error, no substitution).
inline void append_utf8(JsonValue& val, std::uint32_t cp) {
    if (cp < 0x80u) {
        val.str_val.push_back(static_cast<char>(cp));
    } else if (cp < 0x800u) {
        val.str_val.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        val.str_val.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else {
        val.str_val.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        val.str_val.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        val.str_val.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}
class JsonParser {
public:
    explicit JsonParser(std::string_view input, std::size_t max_values = policy::MAX_JSON_VALUES)
        : src_(input), pos_(0), max_values_(max_values) {
        // The number stream must not depend on the global
        // C locale: the classic locale always uses '.' as decimal separator.
        // Imbued once here, in the constructor.
        num_stream_.imbue(std::locale::classic());
    }

    bool parse(JsonValue& out) {
        skip_whitespace();
        if (pos_ >= src_.size()) return false;
        if (!parse_value(out)) return false;
        skip_whitespace();
        return pos_ == src_.size();
    }

    // Effective value-count limit of this parser.
    [[nodiscard]] std::size_t max_values() const noexcept { return max_values_; }

    // True when the parse failed because a policy limit
    // (value count or nesting depth) was exceeded, not because the document
    // was malformed. Without this flag the caller cannot tell a too large
    // but well-formed document from a syntax error.
    [[nodiscard]] bool limit_exceeded() const noexcept { return limit_exceeded_; }

private:
    std::string_view src_;
    std::size_t pos_{0};
    // Maximum number of JSON values accepted by this
    // parser. Defaults to policy::MAX_JSON_VALUES; tests may pass a smaller
    // limit to exercise the guard cheaply.
    std::size_t max_values_;
    // Current nesting level of objects/arrays.
    std::size_t depth_{0};
    // Number of JSON values parsed so far (scalars and
    // containers). Object keys are not counted: they are not parsed via
    // parse_value.
    std::size_t values_{0};
    // Set when a limit guard (value count or nesting
    // depth) stopped the parse. Stays false for a genuine syntax error.
    bool limit_exceeded_{false};
    // Reused stream for number conversion, imbued with the
    // classic locale in the constructor. Reusing it keeps large documents
    // from paying a stream construction per number.
    std::istringstream num_stream_;

    void skip_whitespace() noexcept {
        while (pos_ < src_.size()) {
            char c = src_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    [[nodiscard]] char peek() const noexcept {
        return pos_ < src_.size() ? src_[pos_] : '\0';
    }

    char get() noexcept {
        return pos_ < src_.size() ? src_[pos_++] : '\0';
    }

    bool parse_value(JsonValue& val) {
        // Value-count guard: every parsed value costs
        // ~120 bytes of DOM memory, so a huge document must be rejected
        // before it can blow up the parser memory.
        // The guard reports WHY the parse stopped: a
        // value-count overflow is a limit problem, not a syntax error.
        if (++values_ > max_values_) {
            limit_exceeded_ = true;
            return false;
        }
        skip_whitespace();
        char c = peek();
        if (c == '{') return parse_object(val);
        if (c == '[') return parse_array(val);
        if (c == '"') return parse_string(val);
        if (c == 't' || c == 'f') return parse_bool(val);
        if (c == 'n') return parse_null(val);
        if (c == '-' || (c >= '0' && c <= '9')) return parse_number(val);
        return false;
    }

    // Depth guard wrappers: the nesting level is checked
    // BEFORE anything is consumed, and restored on every exit path (the
    // body functions have multiple return points).
    bool parse_object(JsonValue& val) {
        // A depth overflow is reported as a limit
        // problem, not as malformed JSON.
        if (depth_ >= policy::MAX_JSON_DEPTH) {
            limit_exceeded_ = true;
            return false;
        }
        ++depth_;
        const bool ok = parse_object_body(val);
        --depth_;
        return ok;
    }

    bool parse_array(JsonValue& val) {
        // A depth overflow is reported as a limit
        // problem, not as malformed JSON.
        if (depth_ >= policy::MAX_JSON_DEPTH) {
            limit_exceeded_ = true;
            return false;
        }
        ++depth_;
        const bool ok = parse_array_body(val);
        --depth_;
        return ok;
    }

    bool parse_object_body(JsonValue& val) {
        if (get() != '{') return false;
        val.type = JsonType::Object;
        val.obj_keys.clear();
        val.obj_values.clear();
        skip_whitespace();
        if (peek() == '}') {
            get();
            return true;
        }
        while (true) {
            skip_whitespace();
            if (peek() != '"') return false;
            JsonValue key_val;
            if (!parse_string(key_val)) return false;
            skip_whitespace();
            if (get() != ':') return false;
            skip_whitespace();
            JsonValue member_val;
            if (!parse_value(member_val)) return false;
            val.obj_keys.push_back(std::move(key_val.str_val));
            val.obj_values.push_back(std::move(member_val));
            skip_whitespace();
            char next = peek();
            if (next == '}') {
                get();
                // Duplicate object keys are rejected.
                if (!keys_unique(val.obj_keys)) return false;
                return true;
            } else if (next == ',') {
                get();
            } else {
                return false;
            }
        }
    }

    // Duplicate keys are rejected. Sort-based check: O(n log n),
    // so huge hostile objects cannot cause quadratic time.
    static bool keys_unique(const std::vector<std::string>& keys) {
        if (keys.size() < 2) return true;
        std::vector<const std::string*> p;
        p.reserve(keys.size());
        for (const auto& k : keys) p.push_back(&k);
        std::sort(p.begin(), p.end(), [](const std::string* a, const std::string* b) { return *a < *b; });
        for (std::size_t i = 1; i < p.size(); ++i) if (*p[i] == *p[i - 1]) return false;
        return true;
    }

    bool parse_array_body(JsonValue& val) {
        if (get() != '[') return false;
        val.type = JsonType::Array;
        val.arr_val.clear();
        skip_whitespace();
        if (peek() == ']') {
            get();
            return true;
        }
        while (true) {
            skip_whitespace();
            JsonValue elem;
            if (!parse_value(elem)) return false;
            val.arr_val.push_back(std::move(elem));
            skip_whitespace();
            char next = peek();
            if (next == ']') {
                get();
                return true;
            } else if (next == ',') {
                get();
            } else {
                return false;
            }
        }
    }

    bool parse_string(JsonValue& val) {
        if (get() != '"') return false;
        val.type = JsonType::String;
        val.str_val.clear();
        while (pos_ < src_.size()) {
            char c = get();
            if (c == '"') {
                return true;
            } else if (c == '\\') {
                if (pos_ >= src_.size()) return false;
                char esc = get();
                switch (esc) {
                    case '"':  val.str_val.push_back('"'); break;
                    case '\\': val.str_val.push_back('\\'); break;
                    case '/':  val.str_val.push_back('/'); break;
                    case 'b':  val.str_val.push_back('\b'); break;
                    case 'f':  val.str_val.push_back('\f'); break;
                    case 'n':  val.str_val.push_back('\n'); break;
                    case 'r':  val.str_val.push_back('\r'); break;
                    case 't':  val.str_val.push_back('\t'); break;
                    case 'u': {
                        // Decode \uXXXX to UTF-8 (BMP). The old
                        // silent '?' substitution corrupted round-trips
                        // (the writer emits \uXXXX for control characters).
                        // Non-hex digits and lone surrogates: parse error.
                        if (pos_ + 4 > src_.size()) return false;
                        std::uint32_t cp = 0;
                        for (int k = 0; k < 4; ++k) {
                            const char h = src_[pos_++];
                            cp <<= 4;
                            if (h >= '0' && h <= '9') {
                                cp |= static_cast<std::uint32_t>(h - '0');
                            } else if (h >= 'a' && h <= 'f') {
                                cp |= static_cast<std::uint32_t>(h - 'a' + 10);
                            } else if (h >= 'A' && h <= 'F') {
                                cp |= static_cast<std::uint32_t>(h - 'A' + 10);
                            } else {
                                return false;
                            }
                        }
                        if (cp >= 0xD800u && cp <= 0xDFFFu) {
                            return false;
                        }
                        append_utf8(val, cp);
                        break;
                    }
                    default:
                        val.str_val.push_back(esc);
                        break;
                }
            } else {
                val.str_val.push_back(c);
            }
        }
        return false;
    }

    bool parse_number(JsonValue& val) {
        std::size_t start = pos_;
        if (peek() == '-') get();
        if (!std::isdigit(static_cast<unsigned char>(peek()))) return false;
        while (std::isdigit(static_cast<unsigned char>(peek()))) get();
        if (peek() == '.') {
            get();
            if (!std::isdigit(static_cast<unsigned char>(peek()))) return false;
            while (std::isdigit(static_cast<unsigned char>(peek()))) get();
        }
        if (peek() == 'e' || peek() == 'E') {
            get();
            if (peek() == '+' || peek() == '-') get();
            if (!std::isdigit(static_cast<unsigned char>(peek()))) return false;
            while (std::isdigit(static_cast<unsigned char>(peek()))) get();
        }
        // Floating-point std::from_chars is missing in
        // libc++ 19 (CI libc++ and msan jobs). A stream imbued with the
        // classic locale is standard, locale independent and correctly
        // rounded; the stream is reused so large documents do not pay a
        // construction per number. Overflow/underflow is still decided by
        // decimal magnitude because libraries disagree on fail() for
        // subnormal results.
        const char* const first = src_.data() + start;
        const char* const last = src_.data() + pos_;
        double d = 0.0;
        num_stream_.clear();
        num_stream_.str(std::string(first, last));
        num_stream_ >> d;
        const bool consumed = num_stream_.eof() ||
                              num_stream_.peek() == std::char_traits<char>::eof();
        if (!consumed) return false;
        if (num_stream_.fail() || !std::isfinite(d)) {
            // decide underflow vs overflow by decimal
            // magnitude, not by the shape of the literal ("0.5e400" is
            // overflow).
            //
            // The magnitude of the literal is exp + lead, where `lead` is the
            // decimal position of the first significant digit and `exp` is the
            // written exponent. A positive magnitude means the value is far
            // above the double range (overflow, rejected); a negative one
            // means it is far below it (underflow, accepted as a signed zero).
            const bool negative = (first != last && *first == '-');
            const char* p = first;
            if (p != last && *p == '-') ++p;
            const char* const int_begin = p;
            while (p != last && *p >= '0' && *p <= '9') ++p;
            const std::size_t int_digits = static_cast<std::size_t>(p - int_begin);
            // Fraction part (optional).
            const char* frac_begin = nullptr;
            std::size_t frac_digits = 0;
            if (p != last && *p == '.') {
                ++p;
                frac_begin = p;
                while (p != last && *p >= '0' && *p <= '9') ++p;
                frac_digits = static_cast<std::size_t>(p - frac_begin);
            }
            // `lead`: number of integer digits from the first non-zero integer
            // digit, or the negated count of fraction zeros before the first
            // non-zero fraction digit.
            long long lead = 0;
            bool int_has_nonzero = false;
            for (std::size_t i = 0; i < int_digits; ++i) {
                if (int_begin[i] != '0') {
                    lead = static_cast<long long>(int_digits - i);
                    int_has_nonzero = true;
                    break;
                }
            }
            if (!int_has_nonzero && frac_begin != nullptr) {
                long long zeros = 0;
                bool frac_has_nonzero = false;
                for (std::size_t i = 0; i < frac_digits; ++i) {
                    if (frac_begin[i] != '0') {
                        frac_has_nonzero = true;
                        break;
                    }
                    ++zeros;
                }
                lead = frac_has_nonzero ? -zeros : 0;
            }
            // Exponent: parsed as a saturating integer (no overflow UB).
            long long exp = 0;
            if (p != last && (*p == 'e' || *p == 'E')) {
                ++p;
                bool exp_negative = false;
                if (p != last && (*p == '+' || *p == '-')) {
                    exp_negative = (*p == '-');
                    ++p;
                }
                constexpr long long kExpLimit = 100000;
                while (p != last && *p >= '0' && *p <= '9') {
                    if (exp < kExpLimit) {
                        exp = exp * 10 + static_cast<long long>(*p - '0');
                        if (exp > kExpLimit) exp = kExpLimit;
                    }
                    ++p;
                }
                if (exp_negative) exp = -exp;
            }
            const long long magnitude = exp + lead;
            if (magnitude > 0) return false;  // overflow: reject the document
            // Underflow: the value is far below the double range. Keep a
            // subnormal result as it is, otherwise use a signed zero.
            if (!std::isfinite(d)) d = 0.0;
            if (std::fpclassify(d) == FP_ZERO) d = negative ? -0.0 : 0.0;  // -Wfloat-equal safe
        }
        // A literal that overflows to infinity (for example
        // "1e400") is a malformed document, not a valid number. Underflow to
        // zero or to a subnormal value stays accepted.
        if (!std::isfinite(d)) return false;
        val.type = JsonType::Number;
        val.num_val = d;
        val.num_exact_int = spelling_matches_safe_int(std::string_view(first, last), d);
        return true;
    }

    bool parse_bool(JsonValue& val) {
        if (src_.substr(pos_, 4) == "true") {
            pos_ += 4;
            val.type = JsonType::Bool;
            val.bool_val = true;
            return true;
        }
        if (src_.substr(pos_, 5) == "false") {
            pos_ += 5;
            val.type = JsonType::Bool;
            val.bool_val = false;
            return true;
        }
        return false;
    }

    bool parse_null(JsonValue& val) {
        if (src_.substr(pos_, 4) == "null") {
            pos_ += 4;
            val.type = JsonType::Null;
            return true;
        }
        return false;
    }
};

// ============================================================================
// Formatting Helpers
// ============================================================================
inline void escape_json_string(std::string& out, std::string_view str) {
    out.push_back('"');
    for (char c : str) {
        switch (c) {
            case '"':  out.append("\\\""); break;
            case '\\': out.append("\\\\"); break;
            case '\b': out.append("\\b"); break;
            case '\f': out.append("\\f"); break;
            case '\n': out.append("\\n"); break;
            case '\r': out.append("\\r"); break;
            case '\t': out.append("\\t"); break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    static constexpr char kHex[] = "0123456789abcdef";
                    const unsigned char uc = static_cast<unsigned char>(c);
                    out.append("\\u00");
                    out.push_back(kHex[(static_cast<unsigned>(uc) >> 4U) & 0x0FU]);
                    out.push_back(kHex[uc & 0x0FU]);
                } else {
                    out.push_back(c);
                }
                break;
        }
    }
    out.push_back('"');
}

// ============================================================================
// Non-finite write counter.
//
// JSON has no representation for NaN or infinity. The writer used to emit
// "0.0" for such values, which silently changed the geometry of the drawing.
// Every occurrence is counted here, so the serializer can refuse to produce a
// document instead of writing a document that lies about the model.
// ============================================================================
inline std::size_t& nonfinite_write_count() noexcept {
    thread_local std::size_t count = 0;
    return count;
}

inline void write_double(std::string& out, double v) {
    // no silent loss: non-finite values are counted so
    // serialize can fail; tiny values are kept bit for bit.
    if (!std::isfinite(v)) {
        ++nonfinite_write_count();
        out.append("0.0");
        return;
    }
    char buf[64];
    // shortest round-trip form: parse(write(v)) == v bit for
    // bit, independent of locale.
    const std::to_chars_result res = std::to_chars(buf, buf + sizeof(buf), v);
    if (res.ec != std::errc{}) {
        // Unreachable for finite doubles (64 bytes always fit), but if it
        // ever happens the value cannot be represented: count it as well so
        // the caller discards the document instead of storing a false zero.
        ++nonfinite_write_count();
        out.append("0.0");
        return;
    }
    const std::string_view sv(buf, static_cast<std::size_t>(res.ptr - buf));
    out.append(sv);
    if (sv.find('.') == std::string_view::npos && sv.find('e') == std::string_view::npos && sv.find('E') == std::string_view::npos) {
        out.append(".0");
    }
}

inline void write_point(std::string& out, const Point2D& p) {
    out.push_back('[');
    write_double(out, p.x);
    out.append(", ");
    write_double(out, p.y);
    out.push_back(']');
}

// ============================================================================
// Strict optional scalar fields on load.
//
// as_double, as_string and as_bool return the default for a value of any
// other JSON type, so the loader read "locked": "yes" as unlocked and
// "visible": "no" as visible, and the loaded document could no longer be
// told apart from one that stored the default. The loader reads its scalar
// fields with read_opt instead:
//
//   - an absent key gives the documented default (older writers that lacked
//     the field meant exactly that, so legacy files keep loading);
//   - a present key of the expected JSON type gives its value;
//   - a present key of any other JSON type, null included, fails. The writer
//     never emits null, so a null was not written by the kernel; reading it
//     as absent would be a second, undocumented spelling of absent.
//
// FieldError keeps the first field that failed. The load message names the
// table, the record index and the key, for example
// "Layer 2 field 'locked': expected boolean". Keys are unique per object
// so the three identify exactly one JSON value. sub and sub_index
// name a nested record, for example attribute definition 0 of a block.
// unknown_key marks a key the writer never writes; key then points
// into the parsed document, which outlives the message.
// ============================================================================
struct FieldError {
    const char* key{nullptr};
    const char* expected{nullptr};
    const char* sub{nullptr};
    std::size_t sub_index{0};
    bool unknown_key{false};
};

// Records the failed key and the expected JSON type; always returns false.
[[nodiscard]] inline bool fail_field(FieldError& err, const char* key, const char* expected) noexcept {
    err.key = key;
    err.expected = expected;
    return false;
}

[[nodiscard]] inline bool read_opt(const JsonValue& obj, const char* key, double& out,
                                   double def, FieldError& err) noexcept {
    out = def;
    const JsonValue* v = obj.find(key);
    if (v == nullptr) return true;
    if (!v->is_number()) return fail_field(err, key, "number");
    out = v->num_val;
    return true;
}

[[nodiscard]] inline bool read_opt(const JsonValue& obj, const char* key, bool& out,
                                   bool def, FieldError& err) noexcept {
    out = def;
    const JsonValue* v = obj.find(key);
    if (v == nullptr) return true;
    if (!v->is_bool()) return fail_field(err, key, "boolean");
    out = v->bool_val;
    return true;
}

// Not noexcept: it copies the string (see as_string).
[[nodiscard]] inline bool read_opt(const JsonValue& obj, const char* key, std::string& out,
                                   std::string_view def, FieldError& err) {
    out.assign(def);
    const JsonValue* v = obj.find(key);
    if (v == nullptr) return true;
    if (!v->is_string()) return fail_field(err, key, "string");
    out = v->str_val;
    return true;
}

// Every key of obj must be in the keys or the legacy list; the first
// other key fails with err.unknown_key set. The lists hold exactly the keys
// the writer writes for this kind of object and the older spellings the
// loader still reads, so a key outside them was not written by any kernel
// whose files this loader accepts: it is a typo or damage, and loading the
// file without it would drop that value in silence.
[[nodiscard]] inline bool known_keys(const JsonValue& obj, std::span<const std::string_view> keys,
                                     std::span<const std::string_view> legacy, FieldError& err) noexcept {
    for (const std::string& key : obj.obj_keys) {
        if (std::find(keys.begin(), keys.end(), key) == keys.end() &&
            std::find(legacy.begin(), legacy.end(), key) == legacy.end()) {
            err.key = key.c_str();
            err.expected = nullptr;
            err.unknown_key = true;
            return false;
        }
    }
    return true;
}

// "Layer 2 field 'locked': expected boolean", or with a nested record
// "Block 0 attribute definition 1 field 'tag': expected string". Without a
// recorded key the record itself is not an object: "Layer 3 is not an
// object". An unknown key: "Layer 2 has an unknown key
// 'lokced'".
[[nodiscard]] inline std::string field_error_message(std::string_view record, std::size_t index,
                                                     const FieldError& err) {
    std::string msg(record);
    msg.append(" ").append(std::to_string(index));
    if (err.sub != nullptr) {
        msg.append(" ").append(err.sub).append(" ").append(std::to_string(err.sub_index));
    }
    if (err.unknown_key && err.key != nullptr) {
        return msg.append(" has an unknown key '").append(err.key).append("'");
    }
    if (err.key == nullptr || err.expected == nullptr) {
        return msg.append(" is not an object");
    }
    msg.append(" field '").append(err.key).append("': expected ").append(err.expected);
    return msg;
}

// A point is an array of exactly two numbers. A Point2D has two
// coordinates and the writer emits two, so an element that is not a number
// (it used to become 0) or a third element (it used to be dropped) fails.
inline bool parse_point(const JsonValue& j, Point2D& pt) noexcept {
    if (!j.is_array() || j.arr_value().size() != 2) return false;
    const JsonValue& x = j.arr_value()[0];
    const JsonValue& y = j.arr_value()[1];
    if (!x.is_number() || !y.is_number()) return false;
    pt.x = x.num_val;
    pt.y = y.num_val;
    return std::isfinite(pt.x) && std::isfinite(pt.y);
}

inline bool parse_point_array(const JsonValue& j, std::vector<Point2D>& pts) {
    if (!j.is_array()) return false;
    pts.clear();
    pts.reserve(j.arr_value().size());
    for (const auto& elem : j.arr_value()) {
        Point2D p;
        if (!parse_point(elem, p)) return false;
        pts.push_back(p);
    }
    return true;
}

inline bool parse_double_array(const JsonValue& j, std::vector<double>& arr) {
    if (!j.is_array()) return false;
    arr.clear();
    arr.reserve(j.arr_value().size());
    for (const auto& elem : j.arr_value()) {
        if (!elem.is_number()) return false;
        arr.push_back(elem.as_double());
    }
    return true;
}

inline bool parse_uint64_array(const JsonValue& j, std::vector<uint64_t>& arr) {
    if (!j.is_array()) return false;
    // The array is filled atomically: an invalid entry
    // leaves the caller's vector untouched (no partially filled result).
    std::vector<uint64_t> tmp;
    tmp.reserve(j.arr_value().size());
    for (const auto& elem : j.arr_value()) {
        uint64_t v = 0;
        // Reject NaN / infinity / fractional / negative / out-of-range
        // entries instead of casting them blindly.
        if (!elem.get_uint64(v)) return false;
        tmp.push_back(v);
    }
    arr = std::move(tmp);
    return true;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_JSON_DOM_HPP
