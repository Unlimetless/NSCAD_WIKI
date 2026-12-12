// NSCAD 2D CAD Kernel - Math Migration Geometry Tests
#include "test_framework.h"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/transform2d.hpp"
#include "internal/angle_reduce.hpp"

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

namespace {

using namespace nscad::kernel;
namespace nm = nscad::kernel::math;
namespace nd = nscad::kernel::detail;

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

double from_bits(std::uint64_t b) {
    return std::bit_cast<double>(b);
}

struct MatrixBitCase {
    double angle_rad;
    std::array<std::uint64_t, 6> expected;
};

} // namespace

TEST_CASE(MathMigrationGeometry_RotationFrozenBits) {
    static const MatrixBitCase kCases[] = {
        {
            Geometry::deg_to_rad(30.0),
            {
                UINT64_C(0x3febb67ae8584cab), UINT64_C(0xbfdfffffffffffff), UINT64_C(0x0000000000000000),
                UINT64_C(0x3fdfffffffffffff), UINT64_C(0x3febb67ae8584cab), UINT64_C(0x0000000000000000),
            }
        },
        {
            Geometry::deg_to_rad(45.0),
            {
                UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0x0000000000000000),
                UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x0000000000000000),
            }
        },
        {
            Geometry::deg_to_rad(90.0),
            {
                UINT64_C(0x3c91a62633145c07), UINT64_C(0xbff0000000000000), UINT64_C(0x0000000000000000),
                UINT64_C(0x3ff0000000000000), UINT64_C(0x3c91a62633145c07), UINT64_C(0x0000000000000000),
            }
        },
        {
            Geometry::deg_to_rad(-135.0),
            {
                UINT64_C(0xbfe6a09e667f3bcc), UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x0000000000000000),
                UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0xbfe6a09e667f3bcc), UINT64_C(0x0000000000000000),
            }
        },
    };

    for (const auto& tc : kCases) {
        const auto m = Transform2D::rotation(tc.angle_rad).matrix3x3();
        for (std::size_t i = 0; i < 6; ++i) {
            ASSERT_EQ(bits_of(m[i]), tc.expected[i]);
        }
    }

    const Point2D pivot{12345678.901, 87654321.123};
    const auto mp = Transform2D::rotation(Geometry::deg_to_rad(45.0), pivot).matrix3x3();
    static constexpr std::uint64_t kPivotExpected[6] = {
        UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0xbfe6a09e667f3bcd), UINT64_C(0x418f477013fc2a67),
        UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x3fe6a09e667f3bcd), UINT64_C(0x417028a1afcc4964),
    };
    for (std::size_t i = 0; i < 6; ++i) {
        ASSERT_EQ(bits_of(mp[i]), kPivotExpected[i]);
    }
    return true;
}

TEST_CASE(MathMigrationGeometry_AngleAndBoundsFrozenBits) {
    const Point2D from{1.0, 2.0};
    const Point2D tos[4] = {{4.0, 6.0}, {-3.0, 5.0}, {-2.0, -7.0}, {5.0, -1.0}};
    static constexpr std::uint64_t kAngleExpected[4] = {
        UINT64_C(0x3fedac670561bb4f),
        UINT64_C(0x4003fc176b7a8560),
        UINT64_C(0xbffe47df3d0dd4d1),
        UINT64_C(0xbfe4978fa3269ee1),
    };
    for (std::size_t i = 0; i < 4; ++i) {
        ASSERT_EQ(bits_of(Geometry::angle(from, tos[i])), kAngleExpected[i]);
    }

    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = {100.5, -200.25};
    arc.radius() = 25.0;
    arc.start_angle() = Geometry::deg_to_rad(30.0);
    arc.end_angle() = Geometry::deg_to_rad(135.0);
    const Bounds2D ab = arc.bounds();
    ASSERT_EQ(bits_of(ab.min_pt.x), UINT64_C(0x4054b4a10ffb2652));
    ASSERT_EQ(bits_of(ab.min_pt.y), UINT64_C(0xc067780000000000));
    ASSERT_EQ(bits_of(ab.max_pt.x), UINT64_C(0x405e89a401613efa));
    ASSERT_EQ(bits_of(ab.max_pt.y), UINT64_C(0xc065e80000000000));

    CadEntity ell;
    ell.become(EntityType::Ellipse);
    ell.center_pt() = {12345678.5, 87654321.25};
    ell.major_axis() = {30.0, 40.0};
    ell.axis_ratio() = 0.5;
    ell.start_angle() = Geometry::deg_to_rad(20.0);
    ell.end_angle() = Geometry::deg_to_rad(210.0);
    const Bounds2D eb = ell.bounds();
    ASSERT_EQ(bits_of(eb.min_pt.x), UINT64_C(0x41678c254e393d50));
    ASSERT_EQ(bits_of(eb.min_pt.y), UINT64_C(0x4194e5fe1a1eb36a));
    ASSERT_EQ(bits_of(eb.max_pt.x), UINT64_C(0x41678c2c7b364739));
    ASSERT_EQ(bits_of(eb.max_pt.y), UINT64_C(0x4194e5ff6fe14c96));
    return true;
}

TEST_CASE(MathMigrationGeometry_RangeGuard) {
    const double boundary = 1048576.0;
    const Transform2D at_bound = Transform2D::rotation(boundary);
    ASSERT_EQ(bits_of(at_bound.m00()), bits_of(nm::cos(boundary)));
    ASSERT_EQ(bits_of(at_bound.m10()), bits_of(nm::sin(boundary)));
    ASSERT_EQ(bits_of(at_bound.m01()), bits_of(-nm::sin(boundary)));
    ASSERT_EQ(bits_of(at_bound.m11()), bits_of(nm::cos(boundary)));

    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const Transform2D r_nan = Transform2D::rotation(qnan);
    const Transform2D r_inf = Transform2D::rotation(pinf);
    ASSERT_TRUE(std::isnan(r_nan.m00()) && std::isnan(r_nan.m01()) &&
                std::isnan(r_nan.m10()) && std::isnan(r_nan.m11()));
    ASSERT_EQ(bits_of(r_nan.m02()), UINT64_C(0x0000000000000000));
    ASSERT_EQ(bits_of(r_nan.m12()), UINT64_C(0x0000000000000000));
    ASSERT_TRUE(std::isnan(r_inf.m00()) && std::isnan(r_inf.m01()) &&
                std::isnan(r_inf.m10()) && std::isnan(r_inf.m11()));
    ASSERT_EQ(bits_of(r_inf.m02()), UINT64_C(0x0000000000000000));
    ASSERT_EQ(bits_of(r_inf.m12()), UINT64_C(0x0000000000000000));
    return true;
}

TEST_CASE(MathMigrationGeometry_ReduceLargeAngle) {
    ASSERT_EQ(bits_of(nd::reduce_large_angle(0.0)), UINT64_C(0x0000000000000000));
    ASSERT_EQ(bits_of(nd::reduce_large_angle(-0.0)), UINT64_C(0x8000000000000000));

    const double bound = 1048576.0;
    ASSERT_EQ(bits_of(nd::reduce_large_angle(bound)), bits_of(bound));

    ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::quiet_NaN())));
    ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::infinity())));
    ASSERT_TRUE(std::isnan(nd::reduce_large_angle(-std::numeric_limits<double>::infinity())));
    return true;
}

TEST_CASE(MathMigrationGeometry_LargeAngleTruth) {
    constexpr std::uint64_t kSign = UINT64_C(0x8000000000000000);
    constexpr std::uint64_t kCos1e7 = UINT64_C(0xbfed085be7a8f4a1);
    constexpr std::uint64_t kSin1e7 = UINT64_C(0x3fdaea414a8a3352);
    constexpr std::uint64_t kCos1e8 = UINT64_C(0xbfd741b388a8c029);
    constexpr std::uint64_t kSin1e8 = UINT64_C(0x3fedcffca623a20b);

    struct LargeAngleRow {
        double angle;
        std::uint64_t cos_b;
        std::uint64_t sin_b;
    };
    static constexpr LargeAngleRow kLargeRows[] = {
        {1.0e7, kCos1e7, kSin1e7},
        {-1.0e7, kCos1e7, kSin1e7 ^ kSign},
        {1.0e8, kCos1e8, kSin1e8},
        {-1.0e8, kCos1e8, kSin1e8 ^ kSign},
    };
    for (const auto& row : kLargeRows) {
        const auto m = Transform2D::rotation(row.angle).matrix3x3();
        const double cos_ref = from_bits(row.cos_b);
        const double sin_ref = from_bits(row.sin_b);
        ASSERT_TRUE(ulp_distance(m[0], cos_ref) <= 1U);
        ASSERT_TRUE(ulp_distance(m[3], sin_ref) <= 1U);
        ASSERT_EQ(bits_of(m[4]), bits_of(m[0]));
        ASSERT_EQ(bits_of(m[1]), bits_of(-m[3]));
        ASSERT_EQ(bits_of(m[2]), UINT64_C(0x0000000000000000));
        ASSERT_EQ(bits_of(m[5]), UINT64_C(0x0000000000000000));
    }

    {
        const auto m8 = Transform2D::rotation(1.0e8).matrix3x3();
        const double cos_1e8 = from_bits(kCos1e8);
        const double sin_1e8 = from_bits(kSin1e8);
        const double dx = (m8[0] - cos_1e8) * 1.0e8;
        const double dy = (m8[3] - sin_1e8) * 1.0e8;
        ASSERT_TRUE(dx * dx + dy * dy < 1e-6);
    }

    constexpr std::uint64_t kSinJustOver = UINT64_C(0x3fd526ccb338edb1);
    constexpr std::uint64_t kCosJustOver = UINT64_C(0x3fee33ada9254f48);
    const double just_over = std::nextafter(1048576.0, std::numeric_limits<double>::infinity());
    double sr = 0.0;
    double cr = 0.0;
    nd::sincos_reduced(just_over, sr, cr);
    ASSERT_TRUE(ulp_distance(sr, from_bits(kSinJustOver)) <= 1U);
    ASSERT_TRUE(ulp_distance(cr, from_bits(kCosJustOver)) <= 1U);
    ASSERT_TRUE(std::isnan(nm::sin(just_over)));
    const double folded = nd::reduce_large_angle(just_over);
    ASSERT_TRUE(std::isfinite(folded));
    ASSERT_TRUE(std::abs(folded) <= PI + 1e-9);
    return true;
}
