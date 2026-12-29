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

    // One string per wrapped line. A width of 0 keeps each paragraph intact.
    // Non-finite or negative width, non-finite or non-positive height, or a
    // byte-count conversion overflow (checked_floor_to_size failure) fails
    // closed and returns an empty vector.
    [[nodiscard]] static std::vector<std::string> wrap(const std::string& text,
                                                        double width, double height);

    // One single-line text per wrapped line, stacked one height apart.
    [[nodiscard]] static std::vector<CadEntity> explode(const CadEntity& mtext);
};

} // namespace nscad::kernel

#endif
