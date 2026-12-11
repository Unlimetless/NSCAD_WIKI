#include "kernel.h"

#include <cstdio>

int main() {
    constexpr double g = nscad::kernel::policy::GEOMETRIC_EPS;
    const bool eq = nscad::kernel::policy::nearly_equal(g, g);
    const bool z = nscad::kernel::policy::is_zero(0.0);
    std::printf("UMBRELLA ge=%a nearly_equal=%d is_zero=%d\n", g, eq ? 1 : 0, z ? 1 : 0);
    return (eq && z) ? 0 : 1;
}
