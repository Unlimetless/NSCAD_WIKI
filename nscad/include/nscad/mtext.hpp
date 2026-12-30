// NSCAD 2D CAD Kernel - multiline text.
// The kernel wraps on the width box and on newline characters.
// Inline fractions, bold, and color are not part of this record.
#ifndef NSCAD_MTEXT_HPP
#define NSCAD_MTEXT_HPP

#include "entities.hpp"
#include <string>
#include <vector>

namespace nscad::kernel {

class MText {
public:
    static constexpr double DEFAULT_TEXT_HEIGHT = 0.60;
    // Monospace glyph width estimate (per height, per byte).
    static constexpr double TEXT_WIDTH_FACTOR   = 0.6;

    // One string per wrapped line (preserving empty paragraphs on \n/\r\n/\r).
    // A width <= policy::GEOMETRIC_EPS (including 0) keeps each paragraph
    // intact. For wider boxes, any paragraph that fits within
    // width + policy::GEOMETRIC_EPS stays unwrapped without converting the
    // byte count; a paragraph that exceeds the box computes max_bytes lazily
    // via checked_floor_to_size (clamped >= 1). Non-finite or negative width,
    // non-finite or non-positive height, or a lazy conversion overflow fails
    // closed and returns an empty vector.
    [[nodiscard]] static std::vector<std::string> wrap(const std::string& text,
                                                        double width, double height);

    // One single-line text per wrapped line, stacked one height apart.
    [[nodiscard]] static std::vector<CadEntity> explode(const CadEntity& mtext);
};

} // namespace nscad::kernel

#endif
