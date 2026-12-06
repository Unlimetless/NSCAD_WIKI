// NSCAD 2D CAD Kernel - INTERNAL name validation helpers.
//
// One symbol-name rule for the five name tables (layers, blocks,
// linetypes, text styles, dimension styles), used by the API and the loader:
//   - the name is not empty;
//   - it has at most MAX_SYMBOL_NAME (255) bytes;
//   - it has no C0 control character (0x00-0x1F) and no DEL (0x7F);
//   - block names only: none of BLOCK_NAME_PUNCTUATION.
// Bytes 0x80-0xFF (UTF-8 sequences) are allowed. Layer and style names get
// no punctuation rule. The old check refused only \n, \r, \t and NUL, so
// ESC, BEL or DEL could reach the DXF/JSON/PDF exporters.
//
// The old set was a C string literal that ended at its embedded
// NUL, so a NUL byte was never detected. The checks below test each byte.
//
// Used by:
//   - src/database/DatabaseValidation.cpp (layer_record_error: add_layer,
//     load_standard_layers and loaded layers)
//   - src/tables/StyleTables.cpp (linetype / text style / dim style names, font family)
//   - src/block/BlockApi.cpp (valid_block_name)
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_NAME_CHECKS_HPP
#define NSCAD_SRC_INTERNAL_NAME_CHECKS_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace nscad::kernel::detail {

// Longest accepted name, in bytes (the AutoCAD symbol-name limit).
inline constexpr std::size_t MAX_SYMBOL_NAME = 255;

// Characters a block name may not contain (AutoCAD snvalid set).
inline constexpr std::string_view BLOCK_NAME_PUNCTUATION{"<>/\\\":;?*|=`,"};

// Why a name breaks the rule.
enum class NameFault : std::uint8_t { None, Empty, TooLong, ControlChar, Punctuation };

// True for a C0 control character (0x00-0x1F) or DEL (0x7F).
[[nodiscard]] constexpr bool is_control_char(char c) noexcept {
    const unsigned char u = static_cast<unsigned char>(c);
    return u < 0x20 || u == 0x7F;
}

// True when `s` contains a C0 control character or DEL.
[[nodiscard]] constexpr bool has_control_chars(std::string_view s) noexcept {
    for (const char c : s) {
        if (is_control_char(c)) return true;
    }
    return false;
}

// The first rule `name` breaks, or NameFault::None. `forbidden`
// is the extra punctuation set (BLOCK_NAME_PUNCTUATION for blocks).
[[nodiscard]] constexpr NameFault symbol_name_fault(
    std::string_view name, std::string_view forbidden = {}) noexcept {
    if (name.empty()) return NameFault::Empty;
    if (name.size() > MAX_SYMBOL_NAME) return NameFault::TooLong;
    if (has_control_chars(name)) return NameFault::ControlChar;
    if (name.find_first_of(forbidden) != std::string_view::npos) return NameFault::Punctuation;
    return NameFault::None;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_NAME_CHECKS_HPP
