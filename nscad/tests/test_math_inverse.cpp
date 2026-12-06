// NSCAD 2D CAD Kernel - Deterministic tan, atan, atan2 Unit Tests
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

struct Atan2BitCase {
    std::uint64_t y_bits;
    std::uint64_t x_bits;
    std::uint64_t out_bits;
};

} // namespace

TEST_CASE(MathInverse_TanBitTable) {
    static constexpr UnaryBitCase kCases[] = {
        {UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x3fe0c152382d7365), UINT64_C(0x3fe279a74590331c)},
        {UINT64_C(0xbfe0c152382d7365), UINT64_C(0xbfe279a74590331c)},
        {UINT64_C(0x3fe921fb54442d18), UINT64_C(0x3fefffffffffffff)},
        {UINT64_C(0xbfe921fb54442d18), UINT64_C(0xbfefffffffffffff)},
        {UINT64_C(0x3ff0c152382d7365), UINT64_C(0x3ffbb67ae8584ca8)},
        {UINT64_C(0xbff0c152382d7365), UINT64_C(0xbffbb67ae8584ca8)},
        {UINT64_C(0x3fe0000000000000), UINT64_C(0x3fe17b4f5bf3474a)},
        {UINT64_C(0xbfe0000000000000), UINT64_C(0xbfe17b4f5bf3474a)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x3ff8eb245cbee3a6)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0xbff8eb245cbee3a6)},
        {UINT64_C(0x3ff8000000000000), UINT64_C(0x402c33ed50b88777)},
        {UINT64_C(0xbff8000000000000), UINT64_C(0xc02c33ed50b88777)},
        {UINT64_C(0x3ff91eb851eb851f), UINT64_C(0x40939f0ff737e7f3)},
        {UINT64_C(0xbff91eb851eb851f), UINT64_C(0xc0939f0ff737e7f3)},
        {UINT64_C(0x4000000000000000), UINT64_C(0xc0017af62e0950f8)},
        {UINT64_C(0xc000000000000000), UINT64_C(0x40017af62e0950f8)},
        {UINT64_C(0x4008000000000000), UINT64_C(0xbfc23ef71254b86f)},
        {UINT64_C(0xc008000000000000), UINT64_C(0x3fc23ef71254b86f)},
        {UINT64_C(0x4024000000000000), UINT64_C(0x3fe4bf5f34be3782)},
        {UINT64_C(0xc024000000000000), UINT64_C(0xbfe4bf5f34be3782)},
        {UINT64_C(0x4059000000000000), UINT64_C(0xbfe2ca74d62b5d38)},
        {UINT64_C(0xc059000000000000), UINT64_C(0x3fe2ca74d62b5d38)},
        {UINT64_C(0x40f86a0000000000), UINT64_C(0xbfa250a9d503313d)},
        {UINT64_C(0xc0f86a0000000000), UINT64_C(0x3fa250a9d503313d)},
        {UINT64_C(0x412e848000000000), UINT64_C(0xbfd7e9768ab734c0)},
        {UINT64_C(0xc12e848000000000), UINT64_C(0x3fd7e9768ab734c0)},
        {UINT64_C(0x4130000000000000), UINT64_C(0x3fd6692e5779206f)},
        {UINT64_C(0xc130000000000000), UINT64_C(0xbfd6692e5779206f)},
        {UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000001)},
        {UINT64_C(0x8000000000000001), UINT64_C(0x8000000000000001)},
        {UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x01a56e1fc2f8f359)},
        {UINT64_C(0x81a56e1fc2f8f359), UINT64_C(0x81a56e1fc2f8f359)},
    };
    for (const auto& tc : kCases) {
        ASSERT_EQ(bits_of(nm::tan(std::bit_cast<double>(tc.x_bits))), tc.out_bits);
    }
    const double over_rad = std::nextafter(1048576.0, 2.0e6);
    ASSERT_TRUE(std::isnan(nm::tan(over_rad)));
    ASSERT_TRUE(std::isnan(nm::tan(-over_rad)));
    ASSERT_TRUE(std::isnan(nm::tan(std::numeric_limits<double>::infinity())));
    ASSERT_TRUE(std::isnan(nm::tan(std::numeric_limits<double>::quiet_NaN())));
    return true;
}

TEST_CASE(MathInverse_AtanBitTable) {
    static constexpr UnaryBitCase kCases[] = {
        {UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x3fdc000000000000), UINT64_C(0x3fda64eec3cc23fd)},
        {UINT64_C(0x3fdbffffffffffff), UINT64_C(0x3fda64eec3cc23fc)},
        {UINT64_C(0x3fdc000000000001), UINT64_C(0x3fda64eec3cc23fe)},
        {UINT64_C(0xbfdc000000000000), UINT64_C(0xbfda64eec3cc23fd)},
        {UINT64_C(0xbfdbffffffffffff), UINT64_C(0xbfda64eec3cc23fc)},
        {UINT64_C(0xbfdc000000000001), UINT64_C(0xbfda64eec3cc23fe)},
        {UINT64_C(0x3fe6000000000000), UINT64_C(0x3fe345f01cce37bb)},
        {UINT64_C(0x3fe5ffffffffffff), UINT64_C(0x3fe345f01cce37ba)},
        {UINT64_C(0x3fe6000000000001), UINT64_C(0x3fe345f01cce37bc)},
        {UINT64_C(0xbfe6000000000000), UINT64_C(0xbfe345f01cce37bb)},
        {UINT64_C(0xbfe5ffffffffffff), UINT64_C(0xbfe345f01cce37ba)},
        {UINT64_C(0xbfe6000000000001), UINT64_C(0xbfe345f01cce37bc)},
        {UINT64_C(0x3ff3000000000000), UINT64_C(0x3febde70ed439fe7)},
        {UINT64_C(0x3ff2ffffffffffff), UINT64_C(0x3febde70ed439fe6)},
        {UINT64_C(0x3ff3000000000001), UINT64_C(0x3febde70ed439fe8)},
        {UINT64_C(0xbff3000000000000), UINT64_C(0xbfebde70ed439fe7)},
        {UINT64_C(0xbff2ffffffffffff), UINT64_C(0xbfebde70ed439fe6)},
        {UINT64_C(0xbff3000000000001), UINT64_C(0xbfebde70ed439fe8)},
        {UINT64_C(0x4003800000000000), UINT64_C(0x3ff2e75728833a54)},
        {UINT64_C(0x40037fffffffffff), UINT64_C(0x3ff2e75728833a54)},
        {UINT64_C(0x4003800000000001), UINT64_C(0x3ff2e75728833a54)},
        {UINT64_C(0xc003800000000000), UINT64_C(0xbff2e75728833a54)},
        {UINT64_C(0xc0037fffffffffff), UINT64_C(0xbff2e75728833a54)},
        {UINT64_C(0xc003800000000001), UINT64_C(0xbff2e75728833a54)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x3fe921fb54442d18)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0xbfe921fb54442d18)},
        {UINT64_C(0x39b4484bfeebc2a0), UINT64_C(0x39b4484bfeebc2a0)},
        {UINT64_C(0xb9b4484bfeebc2a0), UINT64_C(0xb9b4484bfeebc2a0)},
        {UINT64_C(0x46293e5939a08cea), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xc6293e5939a08cea), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x4410000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xc410000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0xbff921fb54442d18)},
    };
    for (const auto& tc : kCases) {
        ASSERT_EQ(bits_of(nm::atan(std::bit_cast<double>(tc.x_bits))), tc.out_bits);
    }
    ASSERT_TRUE(std::isnan(nm::atan(std::numeric_limits<double>::quiet_NaN())));
    return true;
}

TEST_CASE(MathInverse_Atan2BitTable) {
    static constexpr Atan2BitCase kCases[] = {
        {UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x0000000000000000), UINT64_C(0x8000000000000000), UINT64_C(0x400921fb54442d18)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000000), UINT64_C(0xc00921fb54442d18)},
        {UINT64_C(0x0000000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x0000000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0x400921fb54442d18)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0xc00921fb54442d18)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0x0000000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x8000000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0x8000000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x3fe921fb54442d18)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0x4002d97c7f3321d2)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0xbfe921fb54442d18)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0xc002d97c7f3321d2)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0x400921fb54442d18)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0xc00921fb54442d18)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x0000000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0x7ff0000000000000), UINT64_C(0x8000000000000000), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0x0000000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0xfff0000000000000), UINT64_C(0x8000000000000000), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x0000000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x8000000000000000), UINT64_C(0x7ff0000000000000), UINT64_C(0x8000000000000000)},
        {UINT64_C(0x0000000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0x400921fb54442d18)},
        {UINT64_C(0x8000000000000000), UINT64_C(0xfff0000000000000), UINT64_C(0xc00921fb54442d18)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0x3fe921fb54442d18)},
        {UINT64_C(0x3ff0000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0x4002d97c7f3321d2)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0xc002d97c7f3321d2)},
        {UINT64_C(0xbff0000000000000), UINT64_C(0x3ff0000000000000), UINT64_C(0xbfe921fb54442d18)},
        {UINT64_C(0x7e37e43c8800759c), UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x3ff921fb54442d18)},
        {UINT64_C(0xfe37e43c8800759c), UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0xbff921fb54442d18)},
        {UINT64_C(0x01a56e1fc2f8f359), UINT64_C(0x7e37e43c8800759c), UINT64_C(0x0000000000000000)},
        {UINT64_C(0x81a56e1fc2f8f359), UINT64_C(0xfe37e43c8800759c), UINT64_C(0xc00921fb54442d18)},
        {UINT64_C(0x4008000000000000), UINT64_C(0x4010000000000000), UINT64_C(0x3fe4978fa3269ee1)},
        {UINT64_C(0xc008000000000000), UINT64_C(0x4010000000000000), UINT64_C(0xbfe4978fa3269ee1)},
        {UINT64_C(0x4008000000000000), UINT64_C(0xc010000000000000), UINT64_C(0x4003fc176b7a8560)},
        {UINT64_C(0xc008000000000000), UINT64_C(0xc010000000000000), UINT64_C(0xc003fc176b7a8560)},
    };
    for (const auto& tc : kCases) {
        const double y = std::bit_cast<double>(tc.y_bits);
        const double x = std::bit_cast<double>(tc.x_bits);
        ASSERT_EQ(bits_of(nm::atan2(y, x)), tc.out_bits);
    }
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_TRUE(std::isnan(nm::atan2(qnan, 1.0)));
    ASSERT_TRUE(std::isnan(nm::atan2(1.0, qnan)));
    ASSERT_TRUE(std::isnan(nm::atan2(qnan, qnan)));
    return true;
}

TEST_CASE(MathInverse_Identities) {
    constexpr int kSteps = 2000;
    for (int i = 0; i < kSteps; ++i) {
        const double x = -100.0 + (200.0 * static_cast<double>(i)) / static_cast<double>(kSteps - 1);
        ASSERT_EQ(bits_of(nm::tan(-x)), bits_of(-nm::tan(x)));
        ASSERT_EQ(bits_of(nm::atan(-x)), bits_of(-nm::atan(x)));
        ASSERT_EQ(bits_of(nm::atan2(x, 1.0)), bits_of(nm::atan(x)));
        ASSERT_EQ(bits_of(nm::atan2(-x, 2.5)), bits_of(-nm::atan2(x, 2.5)));
    }
    return true;
}

TEST_CASE(MathInverse_AccuracySweeps) {
    std::uint64_t max_tan = 0;
    for (int i = 0; i < 200000; ++i) {
        const double x = -1.5 + (3.0 * static_cast<double>(i)) / 199999.0;
        const std::uint64_t u = ulp_distance(nm::tan(x), std::tan(x));
        if (u > max_tan) {
            max_tan = u;
        }
    }
    // Reference is the platform libm; on macOS ARM64 std::tan is 3 ulp off
    // at +/-1.0415377076885384 where nm::tan matches the exact value to 0 ulp.
    ASSERT_TRUE(max_tan <= 3U);

    std::uint64_t max_atan = 0;
    for (int i = 0; i < 200000; ++i) {
        const double x = -100.0 + (200.0 * static_cast<double>(i)) / 199999.0;
        const std::uint64_t u = ulp_distance(nm::atan(x), std::atan(x));
        if (u > max_atan) {
            max_atan = u;
        }
    }
    // Reference is the platform libm, which may itself be up to 1 ulp
    // off on some platforms; measured max on macOS is 1 ulp.
    ASSERT_TRUE(max_atan <= 2U);

    std::uint64_t max_atan2 = 0;
    for (int iy = 0; iy < 400; ++iy) {
        const double y = -10.0 + (20.0 * static_cast<double>(iy)) / 399.0;
        for (int ix = 0; ix < 400; ++ix) {
            const double x = -10.0 + (20.0 * static_cast<double>(ix)) / 399.0;
            const std::uint64_t u = ulp_distance(nm::atan2(y, x), std::atan2(y, x));
            if (u > max_atan2) {
                max_atan2 = u;
            }
        }
    }
    // Reference is the platform libm, which may itself be up to 1 ulp
    // off on some platforms; measured max on macOS is 1 ulp.
    ASSERT_TRUE(max_atan2 <= 2U);
    return true;
}
