#ifndef NSCAD_SRC_INTERNAL_PARTIAL_BULGE_HPP
#define NSCAD_SRC_INTERNAL_PARTIAL_BULGE_HPP

#include "nscad/math.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::detail {

// |sweep| > 2^22 makes (f1-f0)*sweep/4 exceed the tan domain when
// |f1-f0| == 1. 2^22 itself yields exactly 2^20, which tan accepts.
[[nodiscard]] inline double quarter_sweep_bulge(double sweep, double f0, double f1) noexcept {
    if (std::abs(sweep) > 4194304.0) {
        return std::bit_cast<double>(UINT64_C(0x7ff8000000000000));
    }
    return math::tan((f1 - f0) * sweep * 0.25);
}

} // namespace nscad::kernel::detail

#endif