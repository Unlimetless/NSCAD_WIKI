// Probe term_from_double on non-finite inputs. Isolated so a trap
// does not discard the main measurements. Not an oracle.
#include "internal/exact_crossing.hpp"

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

static std::uint64_t bits_of(double x) {
    std::uint64_t u = 0;
    std::memcpy(&u, &x, sizeof u);
    return u;
}

static void probe(const char* name, double x) {
    std::feclearexcept(FE_ALL_EXCEPT);
    const nscad::kernel::detail::exact::ExactTerm t =
        nscad::kernel::detail::exact::term_from_double(x);
    const int flags = std::fetestexcept(FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW);
    std::printf("%s_nlimbs=%llu\n", name, static_cast<unsigned long long>(t.mag.limbs.size()));
    std::printf("%s_neg=%d\n", name, t.mag.neg ? 1 : 0);
    std::printf("%s_pow2=%d\n", name, t.pow2);
    for (std::size_t i = 0; i < t.mag.limbs.size(); ++i) {
        std::printf("%s_limb%llu=%u\n", name, static_cast<unsigned long long>(i), t.mag.limbs[i]);
    }
    std::printf("%s_flags=%d\n", name, flags);
    std::printf("%s_in_bits=%llu\n", name, static_cast<unsigned long long>(bits_of(x)));
}

int main() {
    volatile double nan_v = std::numeric_limits<double>::quiet_NaN();
    volatile double inf_v = std::numeric_limits<double>::infinity();
    volatile double ninf_v = -std::numeric_limits<double>::infinity();
    probe("nan", nan_v);
    probe("inf", inf_v);
    probe("ninf", ninf_v);
    return 0;
}
