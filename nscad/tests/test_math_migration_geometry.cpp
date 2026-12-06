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
        {
            1.0e7,
            {
                UINT64_C(0xbfed085be7bf7ca3), UINT64_C(0xbfdaea414a28fc0b), UINT64_C(0x0000000000000000),
                UINT64_C(0x3fdaea414a28fc0b), UINT64_C(0xbfed085be7bf7ca3), UINT64_C(0x0000000000000000),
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
    const Transform2D large = Transform2D::rotation(1.0e7);
    const Transform2D reduced = Transform2D::rotation(std::fmod(1.0e7, TWO_PI));
    const auto lm = large.matrix3x3();
    const auto rm = reduced.matrix3x3();
    for (std::size_t i = 0; i < 6; ++i) {
        ASSERT_TRUE(std::isfinite(lm[i]));
        ASSERT_EQ(bits_of(lm[i]), bits_of(rm[i]));
    }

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

    const double just_over = std::nextafter(bound, std::numeric_limits<double>::infinity());
    ASSERT_EQ(bits_of(nd::reduce_large_angle(just_over)), bits_of(std::fmod(just_over, TWO_PI)));

    const double neg_big = -1.0e9;
    ASSERT_EQ(bits_of(nd::reduce_large_angle(neg_big)), bits_of(std::fmod(neg_big, TWO_PI)));

    ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::quiet_NaN())));
    ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::infinity())));
    ASSERT_TRUE(std::isnan(nd::reduce_large_angle(-std::numeric_limits<double>::infinity())));
    return true;
}
