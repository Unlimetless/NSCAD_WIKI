#include "nscad/policy.hpp"
#include "nscad/transform2d.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

static uint64_t bits(double v) {
    uint64_t b = 0;
    std::memcpy(&b, &v, 8);
    return b;
}

int main() {
    using nscad::kernel::policy::GEOMETRIC_EPS;
    using nscad::kernel::policy::MIN_LEN_SQ;
    using nscad::kernel::policy::DET_EPS;
    using nscad::kernel::policy::INV_SQRT_2;
    const double g2 = GEOMETRIC_EPS * GEOMETRIC_EPS;
    const double s = std::sqrt(g2);
    std::printf("sqrt(g*g)=%.21g eq_g=%d bits_eq=%d\n", s, (int)(s == GEOMETRIC_EPS),
                (int)(bits(s) == bits(GEOMETRIC_EPS)));
    std::printf("g2_eq_MIN=%d\n", (int)(g2 == MIN_LEN_SQ));
    // length of (g, 0) through the same operations as Point2D
    const double len = std::sqrt(g2 + 0.0);
    const bool zero = std::fabs(len) <= GEOMETRIC_EPS;
    const bool collapsed = g2 < MIN_LEN_SQ;
    std::printf("vec_g len=%.21g is_zero=%d collapsed=%d normalized_returns_zero=%d\n",
                len, (int)zero, (int)collapsed, (int)(zero && !collapsed));

    nscad::kernel::Transform2D t(DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0);
    bool ok = false;
    auto inv = t.inverse(&ok);
    const auto m = inv.matrix3x3();
    std::printf("inv_m00=%.21g bits=%016llx exact_1e12=%d\n", m[0],
                (unsigned long long)bits(m[0]), (int)(m[0] == 1e12));
    std::printf("det_bits=%016llx literal_1e-12_bits=%016llx eq=%d\n",
                (unsigned long long)bits(DET_EPS), (unsigned long long)bits(1e-12),
                (int)(bits(DET_EPS) == bits(1e-12)));

    // Absolute error of stored 1e-14 vs real 1e-14 is not computed here;
    // report ulp.
    const double a = nscad::kernel::policy::ANGLE_ABS;
    const double ulp = std::nextafter(a, 1.0) - a;
    std::printf("ANGLE_ABS ulp=%.21g\n", ulp);

    // INV absolute error bound from the earlier Newton unit count.
    const double unit = std::ldexp(1.0, -61);
    std::printf("inv_unit_2^-61=%.21g err_112=%.21g err_111=%.21g ulp_inv=%.21g\n",
                unit, 112.0 * unit, 111.0 * unit,
                std::nextafter(INV_SQRT_2, 1.0) - INV_SQRT_2);

    const double gap = 1.00000090000000008139 - 1.00000010000000005839;
    std::printf("reprint gap not used\n");
    (void)gap;
    return 0;
}
