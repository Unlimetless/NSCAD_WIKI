// NSCAD 2D CAD Kernel - INTERNAL ASCII case-insensitive utilities.
// Single source of truth for branchless ASCII uppercase conversion
// and case-insensitive string comparison.
//
// Used by:
//   - src/block/BlockApi.cpp (BlockNameLess comparator)
//   - src/tables/StyleTables.cpp (Linetype/TextStyle/DimStyle name tables)
//   - src/hatch/HatchEngine.cpp (PatternTable name lookup)
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_ASCII_UTILS_HPP
#define NSCAD_SRC_INTERNAL_ASCII_UTILS_HPP

#include <cstddef>
#include <string_view>

namespace nscad::kernel::detail {

// Branchless ASCII case-insensitive uppercase transform.
// unsigned char input prevents signed-extension UB on negative bytes.
// Non-ASCII bytes pass through unchanged (deterministic, no locale dependency).
[[nodiscard]] constexpr unsigned char to_ascii_upper(unsigned char c) noexcept {
    return (c >= 'a' && c <= 'z')
        ? static_cast<unsigned char>(c - ('a' - 'A'))
        : c;
}

// Case-insensitive equality for two character sequences.
// Byte-by-byte comparison via to_ascii_upper.
[[nodiscard]] inline bool ascii_equals_ci(
    std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (to_ascii_upper(static_cast<unsigned char>(a[i])) !=
            to_ascii_upper(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] inline std::string to_ascii_upper_string(std::string_view s) {
    std::string res;
    res.reserve(s.size());
    for (char c : s) {
        res.push_back(static_cast<char>(to_ascii_upper(static_cast<unsigned char>(c))));
    }
    return res;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_ASCII_UTILS_HPP
