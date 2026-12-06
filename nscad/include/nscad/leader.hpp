// NSCAD 2D CAD Kernel - leader (arrow, landing, note).
#ifndef NSCAD_LEADER_HPP
#define NSCAD_LEADER_HPP

#include "entities.hpp"
#include <vector>

namespace nscad::kernel {

class Leader {
public:
    static constexpr double DEFAULT_ARROW_SIZE = 0.20;
    static constexpr double DEFAULT_TEXT_HEIGHT = 0.60;

    // Lines for the path and each extra arrow, a filled arrowhead at every tip,
    // and the note at the landing end. Arrow width is one third of arrow_size.
    [[nodiscard]] static std::vector<CadEntity> explode(const CadEntity& leader);
};

} // namespace nscad::kernel

#endif
