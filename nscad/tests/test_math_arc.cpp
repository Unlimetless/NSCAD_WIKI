// NSCAD 2D CAD Kernel - Deterministic asin, acos, hypot Unit Tests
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

struct UnaryBitCase {
    std::uint64_t x_bits;
    std::uint64_t out_bits;
};

struct BinaryBitCase {
    std::uint64_t x_bits;
    std::uint64_t y_bits;
    std::uint64_t out_bits;
};

} // namespace

TEST_CASE(MathArc_AsinBitTable) {
    static constexpr UnaryBitCase kCases[] = {
        {UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x3fe0000000000000), UINT64_C(0x3fe0c152382d7366)},
        {UINT64_C(0xbfe0000000000000), UINT64_C(0xbfe0c152382d7366)},
        {UINT64_C(0x3fdfffffffffffff), UINT64_C(0x3fe0c152382d7365)},
        {UINT64_C(0x3fe0000000000001), UINT64_C(0x3fe0c152382d7367)},
        {UINT64_C(0xbfdfffffffffffff), UINT64_C(0xbfe0c152382d7365)},
        {UINT64_C(0xbfe0000000000001), UINT64_C(0xbfe0c152382d7367)},
        {UINT64_C(0x3fef333333333333), UINT64_C(0x3ff58c2b5ce0c3e5)},
        {UINT64_C(0xbfef333333333333), UINT64_C(0xbff58c2b5ce0c3e5)},
        {UINT64_C(0x3fef333300000000), UINT64_C(0x3ff58c2ae9ab49ea)},
        {UINT64_C(0xbfef333300000000), UINT64_C(0xbff58c2ae9ab49ea)},
        {UINT64_C(0x3fef32ffffffffff), UINT64_C(0x3ff58bb82e7aca60)},
        {UINT64_C(0xbfef32ffffffffff), UINT64_C(0xbff58bb82e7aca60)},
        {UINT64_C(0x3fef333333333332), UINT64_C(0x3ff58c2b5ce0c3e3)},
        {UINT64_C(0x3fef333333333334), UINT64_C(0x3ff58c2b5ce0c3e7)},
        {UINT64_C(0xbfef333333333332), UINT64_C(0xbff58c2b5ce0c3e3)},
        {UINT64_C(0xbfef333333333334), UINT64_C(0xbff58c2b5ce0c3e7)},
        {UINT64_C(0x39b4484bfeebc2a0), UINT64_C(0x39b4484bfeebc2a0)},
        {UINT64_C(0xb9b4484bfeebc2a0), UINT64_C(0xb9b4484bfeebc2a0)},
        {UINT64_C(0x3e40000000000000), UINT64_C(0x3e40000000000000)},
        {UINT64_C(0x3e3fffffffffffff), UINT64_C(0x3e3fffffffffffff)},
        {UINT64_C(0x3e40000000000001), UINT64_C(0x3e40000000000001)},
        {UINT64_C(0xbe40000000000000), UINT64_C(0xbe40000000000000)},
        {UINT64_C(0xbe3fffffffffffff), UINT64_C(0xbe3fffffffffffff)},
        {UINT64_C(0xbe40000000000001), UINT64_C(0xbe40000000000001)},
        {UINT64_C(0x3fb999999999999a), UINT64_C(0x3fb9a49276037884)},
        {UINT64_C(0xbfb999999999999a), UINT64_C(0xbfb9a49276037884)},
        {UINT64_C(0x3fe6666666666666), UINT64_C(0x3fe8d00e692afd95)},
        {UINT64_C(0xbfe6666666666666), UINT64_C(0xbfe8d00e692afd95)},
        {UINT64_C(0x3feccccccccccccd), UINT64_C(0x3ff1ea93705fa172)},
        {UINT64_C(0xbfeccccccccccccd), UINT64_C(0xbff1ea93705fa172)},
        {UINT64_C(0x3fefffeb074a771d), UINT64_C(0x3ff90fa9f3695aa5)},
        {UINT64_C(0xbfefffeb074a771d), UINT64_C(0xbff90fa9f3695aa5)},
        {UINT64_C(0x3fefffffffffffff), UINT64_C(0x3ff921fb50442d18)},
        {UINT64_C(0xbfefffffffffffff), UINT64_C(0xbff921fb50442d18)},
        {UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000001)},
        {UINT64_C(0x8000000000000001), UINT64_C(0x8000000000000001)},
    };
    for (const auto& tc : kCases) {
        ASSERT_EQ(bits_of(nm::asin(std::bit_cast<double>(tc.x_bits))), tc.out_bits);
    }
    return true;
}

TEST_CASE(MathArc_AcosBitTable) {
    static constexpr UnaryBitCase kCases[] = {
        {UINT64_C(0x0000000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0x400921fb54442d18)},
        {UINT64_C(0x3fe0000000000000), UINT64_C(0x3ff0c152382d7366)},
        {UINT64_C(0xbfe0000000000000), UINT64_C(0x4000c152382d7366)},
        {UINT64_C(0x3fdfffffffffffff), UINT64_C(0x3ff0c152382d7366)},
        {UINT64_C(0x3fe0000000000001), UINT64_C(0x3ff0c152382d7365)},
        {UINT64_C(0xbfdfffffffffffff), UINT64_C(0x4000c152382d7365)},
        {UINT64_C(0xbfe0000000000001), UINT64_C(0x4000c152382d7366)},
        {UINT64_C(0x3fef333333333333), UINT64_C(0x3fccae7fbb1b499a)},
        {UINT64_C(0xbfef333333333333), UINT64_C(0x400757135892787f)},
        {UINT64_C(0x3fef333333333332), UINT64_C(0x3fccae7fbb1b49ac)},
        {UINT64_C(0x3fef333333333334), UINT64_C(0x3fccae7fbb1b4988)},
        {UINT64_C(0xbfef333333333332), UINT64_C(0x400757135892787e)},
        {UINT64_C(0xbfef333333333334), UINT64_C(0x4007571358927880)},
        {UINT64_C(0x39b4484bfeebc2a0), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xb9b4484bfeebc2a0), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbc90000000000000), UINT64_C(0x3ff921fb54442d19)},
        {UINT64_C(0x3c90000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbc70000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x3c70000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x3c60000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbc60000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x3c600000ffffffff), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbc600000ffffffff), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x3c60000100000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbc60000100000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x3e40000000000000), UINT64_C(0x3ff921fb52442d18)},
        {UINT64_C(0x3e3fffffffffffff), UINT64_C(0x3ff921fb52442d18)},
        {UINT64_C(0x3e40000000000001), UINT64_C(0x3ff921fb52442d18)},
        {UINT64_C(0xbe40000000000000), UINT64_C(0x3ff921fb56442d18)},
        {UINT64_C(0xbe3fffffffffffff), UINT64_C(0x3ff921fb56442d18)},
        {UINT64_C(0xbe40000000000001), UINT64_C(0x3ff921fb56442d18)},
        {UINT64_C(0x3fb999999999999a), UINT64_C(0x3ff787b22ce3f590)},
        {UINT64_C(0xbfb999999999999a), UINT64_C(0x3ffabc447ba464a1)},
        {UINT64_C(0x3fe6666666666666), UINT64_C(0x3fe973e83f5d5c9b)},
        {UINT64_C(0xbfe6666666666666), UINT64_C(0x4002c501446cd5f2)},
        {UINT64_C(0x3feccccccccccccd), UINT64_C(0x3fdcdd9f8f922e98)},
        {UINT64_C(0xbfeccccccccccccd), UINT64_C(0x400586476251e745)},
        {UINT64_C(0x3fefffeb074a771d), UINT64_C(0x3f725160dad27316)},
        {UINT64_C(0xbfefffeb074a771d), UINT64_C(0x400918d2a3d6c3df)},
        {UINT64_C(0x3fefffffffffffff), UINT64_C(0x3e50000000000000)},
        {UINT64_C(0xbfefffffffffffff), UINT64_C(0x400921fb52442d18)},
        {UINT64_C(0x0000000000000001), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x8000000000000001), UINT64_C(0x3ff921fb54442d18)},
    };
    for (const auto& tc : kCases) {
        ASSERT_EQ(bits_of(nm::acos(std::bit_cast<double>(tc.x_bits))), tc.out_bits);
    }
    return true;
}

TEST_CASE(MathArc_HypotBitTable) {
    static constexpr BinaryBitCase kCases[] = {
        {UINT64_C(0x4008000000000000), UINT64_C(0x4010000000000000), UINT64_C(0x4014000000000000)},
        {UINT64_C(0x4014000000000000), UINT64_C(0x4028000000000000), UINT64_C(0x402a000000000000)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0x3ff6a09e667f3bcd)},
        {UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x0000000000000000), UINT64_C(0x8000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x4045400000000000), UINT64_C(0x0000000000000000), UINT64_C(0x4045400000000000)},
        {UINT64_C(0xc045400000000000), UINT64_C(0x0000000000000000), UINT64_C(0x4045400000000000)},
        {UINT64_C(0x0000000000000000), UINT64_C(0xc045400000000000), UINT64_C(0x4045400000000000)},
        {UINT64_C(0x7e37e43c8800759c), UINT64_C(0x7e37e43c8800759c), UINT64_C(0x7e40e4d50f99b211)},
        {UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x01ae4e8d12762225)},
        {UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000001)},
        {UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000001)},
        {UINT64_C(0x7fefffffffffffff), UINT64_C(0x7fefffffffffffff), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0x7fefffffffffffff), UINT64_C(0x3ff0000000000000), UINT64_C(0x7fefffffffffffff)},
        {UINT64_C(0x7fefffffffffffff), UINT64_C(0x7fdfffffffffffff), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0x6974e718d7d7625a), UINT64_C(0x16687e92154ef7ac), UINT64_C(0x6974e718d7d7625a)},
        {UINT64_C(0x16687e92154ef7ac), UINT64_C(0x6974e718d7d7625a), UINT64_C(0x6974e718d7d7625a)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x7ff8000000000000), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0x7ff8000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0x7ff0000000000000)},
        {UINT64_C(0x41678c29dcd4fdf4), UINT64_C(0x4194e5fec47df3b6), UINT64_C(0x41951acca69a2c4b)},
        {UINT64_C(0x3f50624dd2f1a9fc), UINT64_C(0x41978c29e0666666), UINT64_C(0x41978c29e0666666)},
        {UINT64_C(0xc1678c29dcd4fdf4), UINT64_C(0xc194e5fec47df3b6), UINT64_C(0x41951acca69a2c4b)},
        {UINT64_C(0x41978c29e0666666), UINT64_C(0xbf50624dd2f1a9fc), UINT64_C(0x41978c29e0666666)},
        {UINT64_C(0x000012688b70e62b), UINT64_C(0x000024d116e1cc56), UINT64_C(0x0000292991fdae04)},
        {UINT64_C(0x7fe1ccf385ebc8a0), UINT64_C(0x7fac7b1f3cac7433), UINT64_C(0x7fe1e3ade934a14b)},
    };
    for (const auto& tc : kCases) {
        const double x = std::bit_cast<double>(tc.x_bits);
        const double y = std::bit_cast<double>(tc.y_bits);
        ASSERT_EQ(bits_of(nm::hypot(x, y)), tc.out_bits);
    }
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_TRUE(std::isnan(nm::hypot(qnan, 1.0)));
    ASSERT_TRUE(std::isnan(nm::hypot(1.0, qnan)));
    ASSERT_TRUE(std::isnan(nm::hypot(qnan, qnan)));
    return true;
}

TEST_CASE(MathArc_OutOfDomainAndIdentities) {
    const double over = std::nextafter(1.0, 2.0);
    const double inf = std::numeric_limits<double>::infinity();
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double bad[] = {over, -over, inf, -inf, qnan};
    for (double x : bad) {
        ASSERT_TRUE(std::isnan(nm::asin(x)));
        ASSERT_TRUE(std::isnan(nm::acos(x)));
    }

    for (int i = 0; i < 2000; ++i) {
        const double x = -1.0 + (2.0 * static_cast<double>(i)) / 1999.0;
        ASSERT_EQ(bits_of(nm::asin(-x)), bits_of(-nm::asin(x)));
        ASSERT_EQ(bits_of(nm::hypot(x, 0.0)), bits_of(std::fabs(x)));
    }

    for (int iy = 0; iy < 40; ++iy) {
        const double y = -10.0 + (20.0 * static_cast<double>(iy)) / 39.0;
        for (int ix = 0; ix < 40; ++ix) {
            const double x = -10.0 + (20.0 * static_cast<double>(ix)) / 39.0;
            const std::uint64_t h = bits_of(nm::hypot(x, y));
            ASSERT_EQ(bits_of(nm::hypot(y, x)), h);
            ASSERT_EQ(bits_of(nm::hypot(-x, y)), h);
            ASSERT_EQ(bits_of(nm::hypot(x, -y)), h);
            ASSERT_EQ(bits_of(nm::hypot(-x, -y)), h);
        }
    }
    return true;
}

TEST_CASE(MathArc_AccuracySweeps) {
    std::uint64_t max_asin = 0;
    std::uint64_t max_acos = 0;
    for (int i = 0; i < 200000; ++i) {
        const double x = -1.0 + (2.0 * static_cast<double>(i)) / 199999.0;
        const std::uint64_t ua = ulp_distance(nm::asin(x), std::asin(x));
        const std::uint64_t uc = ulp_distance(nm::acos(x), std::acos(x));
        if (ua > max_asin) {
            max_asin = ua;
        }
        if (uc > max_acos) {
            max_acos = uc;
        }
    }
    // Reference is the platform libm, which may itself be up to 1 ulp
    // off on some platforms; measured max on macOS is 1 ulp.
    ASSERT_TRUE(max_asin <= 2U);
    ASSERT_TRUE(max_acos <= 2U);

    std::uint64_t max_hypot_big = 0;
    std::uint64_t max_hypot_small = 0;
    for (int iy = 0; iy < 400; ++iy) {
        const double y_big = -1.0e8 + (2.0e8 * static_cast<double>(iy)) / 399.0;
        const double y_sm = -10.0 + (20.0 * static_cast<double>(iy)) / 399.0;
        for (int ix = 0; ix < 400; ++ix) {
            const double x_big = -1.0e8 + (2.0e8 * static_cast<double>(ix)) / 399.0;
            const double x_sm = -10.0 + (20.0 * static_cast<double>(ix)) / 399.0;
            const std::uint64_t ub = ulp_distance(nm::hypot(x_big, y_big), std::hypot(x_big, y_big));
            const std::uint64_t us = ulp_distance(nm::hypot(x_sm, y_sm), std::hypot(x_sm, y_sm));
            if (ub > max_hypot_big) {
                max_hypot_big = ub;
            }
            if (us > max_hypot_small) {
                max_hypot_small = us;
            }
        }
    }
    // Reference is the platform libm, which may itself be up to 1 ulp
    // off on some platforms; measured max on macOS is 1 ulp.
    ASSERT_TRUE(max_hypot_big <= 2U);
    ASSERT_TRUE(max_hypot_small <= 2U);
    return true;
}
