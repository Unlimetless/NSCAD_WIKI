// NSCAD 2D CAD Kernel - Deterministic Trig Unit Tests
#include "test_framework.h"
#include "nscad/math.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

namespace {

namespace nm = nscad::kernel::math;

std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

std::uint64_t ulp_distance(double a, double b) {
    std::int64_t ia = std::bit_cast<std::int64_t>(a);
    std::int64_t ib = std::bit_cast<std::int64_t>(b);
    if ((static_cast<std::uint64_t>(ia) & UINT64_C(0x7fffffffffffffff)) == 0 &&
        (static_cast<std::uint64_t>(ib) & UINT64_C(0x7fffffffffffffff)) == 0) {
        return 0;
    }
    if (ia < 0) {
        ia = std::numeric_limits<std::int64_t>::min() - ia;
    }
    if (ib < 0) {
        ib = std::numeric_limits<std::int64_t>::min() - ib;
    }
    const std::int64_t diff = ia - ib;
    return static_cast<std::uint64_t>(diff < 0 ? -diff : diff);
}

struct TrigBitCase {
    std::uint64_t x_bits;
    std::uint64_t sin_bits;
    std::uint64_t cos_bits;
};

struct DegBitCase {
    double deg;
    std::uint64_t sin_bits;
    std::uint64_t cos_bits;
};

} // namespace

TEST_CASE(MathTrig_BitTable) {
    static constexpr TrigBitCase kCases[] = {
        {UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x3ff0000000000000)}, // +0.0
        {UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000000), UINT64_C(0x3ff0000000000000)}, // -0.0
        {UINT64_C(0x3fe0c152382d7365), UINT64_C(0x3fdfffffffffffff), UINT64_C(0x3febb67ae8584cab)}, // +pi/6
        {UINT64_C(0xbfe0c152382d7365), UINT64_C(0xbfdfffffffffffff), UINT64_C(0x3febb67ae8584cab)}, // -pi/6
        {UINT64_C(0x3fe921fb54442d18), UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd)}, // +pi/4
        {UINT64_C(0xbfe921fb54442d18), UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd)}, // -pi/4
        {UINT64_C(0x3ff0c152382d7365), UINT64_C(0x3febb67ae8584caa), UINT64_C(0x3fe0000000000001)}, // +pi/3
        {UINT64_C(0xbff0c152382d7365), UINT64_C(0xbfebb67ae8584caa), UINT64_C(0x3fe0000000000001)}, // -pi/3
        {UINT64_C(0x3ff921fb54442d18), UINT64_C(0x3ff0000000000000), UINT64_C(0x3c91a62633145c07)}, // +pi/2
        {UINT64_C(0xbff921fb54442d18), UINT64_C(0xbff0000000000000), UINT64_C(0x3c91a62633145c07)}, // -pi/2
        {UINT64_C(0x400921fb54442d18), UINT64_C(0x3ca1a62633145c07), UINT64_C(0xbff0000000000000)}, // +pi
        {UINT64_C(0xc00921fb54442d18), UINT64_C(0xbca1a62633145c07), UINT64_C(0xbff0000000000000)}, // -pi
        {UINT64_C(0x4012d97c7f3321d2), UINT64_C(0xbff0000000000000), UINT64_C(0xbcaa79394c9e8a0a)}, // +3pi/2
        {UINT64_C(0xc012d97c7f3321d2), UINT64_C(0x3ff0000000000000), UINT64_C(0xbcaa79394c9e8a0a)}, // -3pi/2
        {UINT64_C(0x401921fb54442d18), UINT64_C(0xbcb1a62633145c07), UINT64_C(0x3ff0000000000000)}, // +2pi
        {UINT64_C(0xc01921fb54442d18), UINT64_C(0x3cb1a62633145c07), UINT64_C(0x3ff0000000000000)}, // -2pi
        {UINT64_C(0x3fe0000000000000), UINT64_C(0x3fdeaee8744b05f0), UINT64_C(0x3fec1528065b7d50)}, // +0.5
        {UINT64_C(0xbfe0000000000000), UINT64_C(0xbfdeaee8744b05f0), UINT64_C(0x3fec1528065b7d50)}, // -0.5
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x3feaed548f090cee), UINT64_C(0x3fe14a280fb5068c)}, // +1.0
        {UINT64_C(0xbff0000000000000), UINT64_C(0xbfeaed548f090cee), UINT64_C(0x3fe14a280fb5068c)}, // -1.0
        {UINT64_C(0x4000000000000000), UINT64_C(0x3fed18f6ead1b446), UINT64_C(0xbfdaa22657537205)}, // +2.0
        {UINT64_C(0xc000000000000000), UINT64_C(0xbfed18f6ead1b446), UINT64_C(0xbfdaa22657537205)}, // -2.0
        {UINT64_C(0x4024000000000000), UINT64_C(0xbfe1689ef5f34f52), UINT64_C(0xbfead9ac890c6b1f)}, // +10.0
        {UINT64_C(0xc024000000000000), UINT64_C(0x3fe1689ef5f34f52), UINT64_C(0xbfead9ac890c6b1f)}, // -10.0
        {UINT64_C(0x4059000000000000), UINT64_C(0xbfe03425b78c4db8), UINT64_C(0x3feb981dbf665fdf)}, // +100.0
        {UINT64_C(0xc059000000000000), UINT64_C(0x3fe03425b78c4db8), UINT64_C(0x3feb981dbf665fdf)}, // -100.0
        {UINT64_C(0x408f400000000000), UINT64_C(0x3fea75cc150a206b), UINT64_C(0x3fe1ff026793f1bc)}, // +1000.0
        {UINT64_C(0xc08f400000000000), UINT64_C(0xbfea75cc150a206b), UINT64_C(0x3fe1ff026793f1bc)}, // -1000.0
        {UINT64_C(0x40c81cd6c8b43958), UINT64_C(0xbfe687d5890974a5), UINT64_C(0x3fe6b94c3bbe24b8)}, // +12345.678
        {UINT64_C(0xc0c81cd6c8b43958), UINT64_C(0x3fe687d5890974a5), UINT64_C(0x3fe6b94c3bbe24b8)}, // -12345.678
        {UINT64_C(0x40f86a0000000000), UINT64_C(0x3fa24daa9c527e96), UINT64_C(0xbfeffac3841b3da7)}, // +1e5
        {UINT64_C(0xc0f86a0000000000), UINT64_C(0xbfa24daa9c527e96), UINT64_C(0xbfeffac3841b3da7)}, // -1e5
        {UINT64_C(0x412e848000000000), UINT64_C(0xbfd6664b2568d867), UINT64_C(0x3fedf9df9906d32c)}, // +1e6
        {UINT64_C(0xc12e848000000000), UINT64_C(0x3fd6664b2568d867), UINT64_C(0x3fedf9df9906d32c)}, // -1e6
        {UINT64_C(0x4130000000000000), UINT64_C(0x3fd526ccb2fc8656), UINT64_C(0x3fee33ada92fe2ae)}, // +2^20
        {UINT64_C(0xc130000000000000), UINT64_C(0xbfd526ccb2fc8656), UINT64_C(0x3fee33ada92fe2ae)}, // -2^20
        {UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000001), UINT64_C(0x3ff0000000000000)}, // +denorm_min
        {UINT64_C(0x8000000000000001), UINT64_C(0x8000000000000001), UINT64_C(0x3ff0000000000000)}, // -denorm_min
        {UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x3ff0000000000000)}, // +1e-300
        {UINT64_C(0x81a56e1fc2f8f359), UINT64_C(0x81a56e1fc2f8f359), UINT64_C(0x3ff0000000000000)}, // -1e-300
        {UINT64_C(0x3fd0000000000000), UINT64_C(0x3fcfaaeed4f31577), UINT64_C(0x3fef01549f7deea1)}, // +0.25
        {UINT64_C(0xbfd0000000000000), UINT64_C(0xbfcfaaeed4f31577), UINT64_C(0x3fef01549f7deea1)}, // -0.25
        {UINT64_C(0x3fe8000000000000), UINT64_C(0x3fe5cffc16bf8f0d), UINT64_C(0x3fe769fec655211f)}, // +0.75
        {UINT64_C(0xbfe8000000000000), UINT64_C(0xbfe5cffc16bf8f0d), UINT64_C(0x3fe769fec655211f)}, // -0.75
    };

    for (const auto& tc : kCases) {
        const double x = std::bit_cast<double>(tc.x_bits);
        double s = 0.0;
        double c = 0.0;
        nm::sincos(x, s, c);
        ASSERT_EQ(bits_of(nm::sin(x)), tc.sin_bits);
        ASSERT_EQ(bits_of(nm::cos(x)), tc.cos_bits);
        ASSERT_EQ(bits_of(s), tc.sin_bits);
        ASSERT_EQ(bits_of(c), tc.cos_bits);
    }
    return true;
}

TEST_CASE(MathTrig_IdentitiesAndPythagoreanSweep) {
    // Exact zero and sign identities
    ASSERT_EQ(bits_of(nm::sin(0.0)), UINT64_C(0x0000000000000000));
    ASSERT_EQ(bits_of(nm::sin(-0.0)), UINT64_C(0x8000000000000000));
    ASSERT_EQ(bits_of(nm::cos(0.0)), UINT64_C(0x3ff0000000000000));
    ASSERT_EQ(bits_of(nm::cos(-0.0)), UINT64_C(0x3ff0000000000000));

    // Deterministic sweep of 10000 inputs in [-2^20, 2^20]
    constexpr int kSteps = 10000;
    constexpr double kMax = 1048576.0;
    for (int i = 0; i < kSteps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(kSteps - 1);
        const double x = -kMax + 2.0 * kMax * t;

        const double s_pos = nm::sin(x);
        const double c_pos = nm::cos(x);
        const double s_neg = nm::sin(-x);
        const double c_neg = nm::cos(-x);
        double sc_s = 0.0;
        double sc_c = 0.0;
        nm::sincos(x, sc_s, sc_c);

        ASSERT_EQ(bits_of(s_neg), bits_of(-s_pos));
        ASSERT_EQ(bits_of(c_neg), bits_of(c_pos));
        ASSERT_EQ(bits_of(sc_s), bits_of(s_pos));
        ASSERT_EQ(bits_of(sc_c), bits_of(c_pos));

        const double norm = s_pos * s_pos + c_pos * c_pos;
        ASSERT_TRUE(ulp_distance(norm, 1.0) <= 2U);
    }
    return true;
}

TEST_CASE(MathTrig_AccuracySweep200k) {
    constexpr int kSteps = 200000;
    std::uint64_t max_ulp = 0;
    for (int i = 0; i < kSteps; ++i) {
        const double x = -100.0 + (200.0 * static_cast<double>(i)) / static_cast<double>(kSteps - 1);
        const std::uint64_t us = ulp_distance(nm::sin(x), std::sin(x));
        const std::uint64_t uc = ulp_distance(nm::cos(x), std::cos(x));
        if (us > max_ulp) {
            max_ulp = us;
        }
        if (uc > max_ulp) {
            max_ulp = uc;
        }
    }
    // Reference is the platform libm, which may itself be up to 1 ulp
    // off on some platforms; measured max on macOS is 1 ulp.
    ASSERT_TRUE(max_ulp <= 2U);
    return true;
}

TEST_CASE(MathTrig_NanAndRangeRules) {
    const double over_rad = std::nextafter(1048576.0, 2.0e6);
    const double over_deg = std::nextafter(1.0e9, 2.0e9);
    const double inf = std::numeric_limits<double>::infinity();
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    const double bad_rad[] = {over_rad, -over_rad, inf, -inf, qnan};
    for (double x : bad_rad) {
        ASSERT_TRUE(std::isnan(nm::sin(x)));
        ASSERT_TRUE(std::isnan(nm::cos(x)));
        double s = 0.0;
        double c = 0.0;
        nm::sincos(x, s, c);
        ASSERT_TRUE(std::isnan(s));
        ASSERT_TRUE(std::isnan(c));
    }

    const double bad_deg[] = {over_deg, -over_deg, inf, -inf, qnan};
    for (double d : bad_deg) {
        ASSERT_TRUE(std::isnan(nm::sin_deg(d)));
        ASSERT_TRUE(std::isnan(nm::cos_deg(d)));
        double s = 0.0;
        double c = 0.0;
        nm::sincos_deg(d, s, c);
        ASSERT_TRUE(std::isnan(s));
        ASSERT_TRUE(std::isnan(c));
    }
    return true;
}

TEST_CASE(MathTrig_DegreeHelpers) {
    static constexpr DegBitCase kDegCases[] = {
        {0.0, UINT64_C(0x0000000000000000), UINT64_C(0x3ff0000000000000)},
        {30.0, UINT64_C(0x3fdfffffffffffff), UINT64_C(0x3febb67ae8584cab)},
        {45.0, UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd)},
        {60.0, UINT64_C(0x3febb67ae8584cab), UINT64_C(0x3fdfffffffffffff)},
        {90.0, UINT64_C(0x3ff0000000000000), UINT64_C(0x0000000000000000)},
        {120.0, UINT64_C(0x3febb67ae8584cab), UINT64_C(0xbfdfffffffffffff)},
        {135.0, UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0xbfe6a09e667f3bcd)},
        {150.0, UINT64_C(0x3fdfffffffffffff), UINT64_C(0xbfebb67ae8584cab)},
        {180.0, UINT64_C(0x0000000000000000), UINT64_C(0xbff0000000000000)},
        {210.0, UINT64_C(0xbfdfffffffffffff), UINT64_C(0xbfebb67ae8584cab)},
        {225.0, UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0xbfe6a09e667f3bcd)},
        {270.0, UINT64_C(0xbff0000000000000), UINT64_C(0x0000000000000000)},
        {315.0, UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd)},
        {360.0, UINT64_C(0x0000000000000000), UINT64_C(0x3ff0000000000000)},
        {720.0, UINT64_C(0x0000000000000000), UINT64_C(0x3ff0000000000000)},
        {-45.0, UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd)},
        {-90.0, UINT64_C(0xbff0000000000000), UINT64_C(0x0000000000000000)},
        {-180.0, UINT64_C(0x0000000000000000), UINT64_C(0xbff0000000000000)},
        {1.0e9, UINT64_C(0xbfef838b8c811c17), UINT64_C(0x3fc63a1a7e0b7389)},
    };

    for (const auto& tc : kDegCases) {
        double s = 0.0;
        double c = 0.0;
        nm::sincos_deg(tc.deg, s, c);
        ASSERT_EQ(bits_of(nm::sin_deg(tc.deg)), tc.sin_bits);
        ASSERT_EQ(bits_of(nm::cos_deg(tc.deg)), tc.cos_bits);
        ASSERT_EQ(bits_of(s), tc.sin_bits);
        ASSERT_EQ(bits_of(c), tc.cos_bits);
    }

    ASSERT_EQ(bits_of(nm::sin_deg(-0.0)), UINT64_C(0x8000000000000000));
    ASSERT_EQ(bits_of(nm::sin_deg(45.0)), bits_of(nm::cos_deg(45.0)));
    ASSERT_EQ(bits_of(nm::sin_deg(30.0)), bits_of(nm::cos_deg(60.0)));
    ASSERT_EQ(bits_of(nm::cos_deg(90.0)), UINT64_C(0x0000000000000000));
    ASSERT_EQ(bits_of(nm::sin_deg(180.0)), UINT64_C(0x0000000000000000));
    ASSERT_EQ(bits_of(nm::cos_deg(180.0)), UINT64_C(0xbff0000000000000));
    return true;
}

TEST_CASE(MathTrig_OracleSweepToMaxRad) {
    constexpr std::uint64_t kSign = UINT64_C(0x8000000000000000);
    struct Row {
        double x;
        std::uint64_t sin_b;
        std::uint64_t cos_b;
    };
    static constexpr Row kRows[] = {
        {1000.0, UINT64_C(0x3fea75cc150a206b), UINT64_C(0x3fe1ff026793f1bb)},
        {10000.0, UINT64_C(0xbfd38f2fa75d9289), UINT64_C(0xbfee780e88ec4409)},
        {65536.0, UINT64_C(0x3fe62566735b8513), UINT64_C(0xbfe719453109288b)},
        {500000.0, UINT64_C(0x3fc6c32c3d5d59f3), UINT64_C(0xbfef7d6d81d1c85d)},
        {524288.0, UINT64_C(0x3fc57481ec90fde3), UINT64_C(0x3fef8c1986ca67fa)},
        {1000000.0, UINT64_C(0xbfd6664b2568d867), UINT64_C(0x3fedf9df9906d32c)},
        {1048576.0, UINT64_C(0x3fd526ccb2fc8656), UINT64_C(0x3fee33ada92fe2ae)},
    };
    for (const auto& row : kRows) {
        const double cos_ref = std::bit_cast<double>(row.cos_b);
        const double sin_ref = std::bit_cast<double>(row.sin_b);
        ASSERT_TRUE(ulp_distance(nm::sin(row.x), sin_ref) <= 1U);
        ASSERT_TRUE(ulp_distance(nm::cos(row.x), cos_ref) <= 1U);
        double sc_s = 0.0;
        double sc_c = 0.0;
        nm::sincos(row.x, sc_s, sc_c);
        ASSERT_EQ(bits_of(sc_s), bits_of(nm::sin(row.x)));
        ASSERT_EQ(bits_of(sc_c), bits_of(nm::cos(row.x)));

        const double x_neg = -row.x;
        const double sin_neg_ref = std::bit_cast<double>(row.sin_b ^ kSign);
        ASSERT_TRUE(ulp_distance(nm::sin(x_neg), sin_neg_ref) <= 1U);
        ASSERT_TRUE(ulp_distance(nm::cos(x_neg), cos_ref) <= 1U);
    }
    return true;
}

TEST_CASE(MathTrig_LibmSweepToMaxRad) {
    constexpr int kSteps = 100001;
    constexpr double kMax = 1048576.0;
    std::uint64_t max_ulp = 0;
    for (int i = 0; i < kSteps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(kSteps - 1);
        const double x = -kMax + (2.0 * kMax * t);
        const std::uint64_t us = ulp_distance(nm::sin(x), std::sin(x));
        const std::uint64_t uc = ulp_distance(nm::cos(x), std::cos(x));
        if (us > max_ulp) {
            max_ulp = us;
        }
        if (uc > max_ulp) {
            max_ulp = uc;
        }
    }
    // Reference is the platform libm, which may itself be up to 1 ulp
    // off on some platforms; measured max on macOS is 1 ulp.
    ASSERT_TRUE(max_ulp <= 2U);
    return true;
}
