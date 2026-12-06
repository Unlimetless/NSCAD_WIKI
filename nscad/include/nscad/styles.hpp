// NSCAD 2D CAD Kernel - Linetype and Text Style Table Definitions
// CAD symbol table records for linetypes (.lin patterns) and text styles.
#ifndef NSCAD_STYLES_HPP
#define NSCAD_STYLES_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace nscad::kernel {

/// Linetype definition (AutoCAD .lin compatible dash-space pattern).
/// Positive values = dash length, negative = space/gap length, zero = dot.
struct CadLinetype {
    std::string name{"CONTINUOUS"};
    std::string description{};
    std::vector<double> pattern{}; // empty for continuous
    double pattern_length{0.0};
};

/// Text style definition (AutoCAD STYLE table entry).
struct CadTextStyle {
    std::string name{"STANDARD"};
    std::string font_family{"Arial"};
    double fixed_height{0.0};      // 0.0 indicates not fixed (set per Text entity)
    double width_factor{1.0};      // aspect ratio scale
    double oblique_angle_rad{0.0}; // slant angle in radians
    bool is_vertical{false};
    bool is_backwards{false};
    bool is_upside_down{false};
};

} // namespace nscad::kernel

#endif // NSCAD_STYLES_HPP
