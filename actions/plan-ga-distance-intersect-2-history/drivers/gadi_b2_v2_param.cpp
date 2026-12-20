// Probe of detail::param_on_segment on the batch 2 window inputs.
#include "internal/tolerance.hpp"

#include <cstdio>

using nscad::kernel::detail::param_on_segment;

int main() {
    const double t_1e6_end = 1000000.5 / 1e6;
    const double t_1e8_end = (1.0e8 + 0.5 - (-1.0e8)) / (2.0e8);
    const double t_10km = -0.005 / 10000.0;
    const double t_1m = -5e-7 / 1.0;
    const double t_unit = 0.5;
    const double t_end = 1.0;
    std::printf("param_1e6_miss_end t=%.17g on=%d\n", t_1e6_end, param_on_segment(t_1e6_end, 1e6) ? 1 : 0);
    std::printf("param_1e8_miss_end t=%.17g on=%d\n", t_1e8_end, param_on_segment(t_1e8_end, 2.0e8) ? 1 : 0);
    std::printf("param_10km_5mm t=%.17g on=%d\n", t_10km, param_on_segment(t_10km, 10000.0) ? 1 : 0);
    std::printf("param_1m_half_um t=%.17g on=%d\n", t_1m, param_on_segment(t_1m, 1.0) ? 1 : 0);
    std::printf("param_unit_mid t=%.17g on=%d\n", t_unit, param_on_segment(t_unit, 10.0) ? 1 : 0);
    std::printf("param_endpoint t=%.17g on=%d\n", t_end, param_on_segment(t_end, 2.0) ? 1 : 0);
    std::printf("param_zero_len t=0.5 on=%d\n", param_on_segment(0.5, 0.0) ? 1 : 0);
    return 0;
}
