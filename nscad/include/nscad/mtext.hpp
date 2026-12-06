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

    // One string per wrapped line. A width of 0 keeps each paragraph intact.
    [[nodiscard]] static std::vector<std::string> wrap(const std::string& text,
                                                        double width, double height);

    // One single-line text per wrapped line, stacked one height apart.
    [[nodiscard]] static std::vector<CadEntity> explode(const CadEntity& mtext);
};

} // namespace nscad::kernel

#endif
