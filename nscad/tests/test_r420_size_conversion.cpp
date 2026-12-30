// NSCAD 2D CAD Kernel - double -> std::size_t conversion bound
//
// policy::checked_floor_to_size and checked_ceil_to_size
// used to accept every rounded value up to MAX_SAFE_INTEGRAL (2^53) and then
// cast it to std::size_t. On a 32-bit target (wasm32) std::size_t has 32 bits,
// so a value in (SIZE_MAX, 2^53] was converted with undefined behavior. The
// bound is now policy::MAX_SIZE_FROM_DOUBLE = min(MAX_SAFE_INTEGRAL, SIZE_MAX).
//
// These cases hold on every platform: the expected result is derived from
// SIZE_MAX, so a 64-bit build checks the 64-bit contract and a wasm32 build
// checks the 32-bit contract. The last two cases pin the behavior of the two
// callers (Geometry::tessellate_bulge and MText::wrap) for inputs above 2^32.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/checked_cast.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr std::uint64_t TWO_POW_53 = std::uint64_t{1} << 53;
constexpr std::uint64_t TWO_POW_32 = std::uint64_t{1} << 32;
constexpr bool SIZE_IS_32_BIT = static_cast<std::uint64_t>(SIZE_MAX) == std::uint64_t{UINT32_MAX};

// Expected bound as an integer: SIZE_MAX when it is below 2^53, else 2^53.
constexpr std::uint64_t EXPECTED_BOUND =
    static_cast<std::uint64_t>(SIZE_MAX) < TWO_POW_53 ? static_cast<std::uint64_t>(SIZE_MAX) : TWO_POW_53;

constexpr std::size_t SENTINEL = 4242;

// Runs both rounding variants and checks the shared contract: accepted values
// produce `expected`, rejected values leave `out` untouched.
bool floor_gives(double v, bool accept, std::uint64_t expected) {
    std::size_t sz = SENTINEL;
    const bool ok = nscad::kernel::policy::checked_floor_to_size(v, sz);
    if (ok != accept) return false;
    if (accept) return static_cast<std::uint64_t>(sz) == expected;
    return sz == SENTINEL;
}

bool ceil_gives(double v, bool accept, std::uint64_t expected) {
    std::size_t sz = SENTINEL;
    const bool ok = nscad::kernel::policy::checked_ceil_to_size(v, sz);
    if (ok != accept) return false;
    if (accept) return static_cast<std::uint64_t>(sz) == expected;
    return sz == SENTINEL;
}

} // namespace

// The bound is min(MAX_SAFE_INTEGRAL, SIZE_MAX), computed without rounding.
TEST_CASE(SizeBoundIsMinOfSafeIntegralAndSizeMax) {
    ASSERT_EQ(static_cast<std::uint64_t>(policy::MAX_SIZE_FROM_DOUBLE), EXPECTED_BOUND);
    ASSERT_TRUE(policy::MAX_SIZE_FROM_DOUBLE <= policy::MAX_SAFE_INTEGRAL);
    if constexpr (SIZE_IS_32_BIT) {
        ASSERT_EQ(EXPECTED_BOUND, std::uint64_t{4294967295u});
    } else {
        ASSERT_EQ(EXPECTED_BOUND, TWO_POW_53);
    }
    return true;
}

// Platform independent boundary: the bound itself is accepted (out equals the
// bound), the next double above it is rejected by ceil, and the next integral
// double above it is rejected by both variants.
TEST_CASE(SizeBoundIsInclusiveAndNextValueRejected) {
    const double bound = policy::MAX_SIZE_FROM_DOUBLE;
    ASSERT_TRUE(floor_gives(bound, true, EXPECTED_BOUND));
    ASSERT_TRUE(ceil_gives(bound, true, EXPECTED_BOUND));

    const double above = std::nextafter(bound, std::numeric_limits<double>::infinity());
    ASSERT_TRUE(ceil_gives(above, false, 0));
    // floor(above) is the bound again when the bound is far below 2^52
    // (32-bit), and above the bound when the bound is 2^53 (64-bit).
    if constexpr (SIZE_IS_32_BIT) {
        ASSERT_TRUE(floor_gives(above, true, EXPECTED_BOUND));
    } else {
        ASSERT_TRUE(floor_gives(above, false, 0));
    }

    // Smallest integral double above the bound.
    double next_int = std::floor(above);
    if (!(next_int > bound)) next_int = bound + 1.0;
    ASSERT_TRUE(floor_gives(next_int, false, 0));
    ASSERT_TRUE(ceil_gives(next_int, false, 0));
    return true;
}

// 32-bit relevant values around 2^32.
TEST_CASE(SizeConversionAround2Pow32) {
    // 2^32 - 1 fits std::size_t everywhere (it is SIZE_MAX on 32-bit).
    ASSERT_TRUE(floor_gives(4294967295.0, true, 4294967295u));
    ASSERT_TRUE(ceil_gives(4294967295.0, true, 4294967295u));
    ASSERT_TRUE(floor_gives(4294967295.75, true, 4294967295u));
    ASSERT_TRUE(ceil_gives(4294967294.25, true, 4294967295u));

    // 2^32, values that round up to 2^32, 5e9 and the old bound 2^53 do not
    // fit a 32-bit std::size_t: rejected there, accepted on 64-bit.
    const bool wide = !SIZE_IS_32_BIT;
    ASSERT_TRUE(floor_gives(4294967296.0, wide, TWO_POW_32));
    ASSERT_TRUE(ceil_gives(4294967296.0, wide, TWO_POW_32));
    ASSERT_TRUE(ceil_gives(4294967295.5, wide, TWO_POW_32));
    ASSERT_TRUE(floor_gives(5e9, wide, 5000000000u));
    ASSERT_TRUE(ceil_gives(5e9, wide, 5000000000u));
    ASSERT_TRUE(floor_gives(9007199254740992.0, wide, TWO_POW_53));
    ASSERT_TRUE(ceil_gives(9007199254740992.0, wide, TWO_POW_53));
    return true;
}

// Caller audit, MText::wrap: when every paragraph fits within
// width + policy::GEOMETRIC_EPS, wrapping bypasses checked_floor_to_size so
// widths above 2^32 characters (5e9, 1e15, 2^53) and 1e300 stay unwrapped
// on every platform (32-bit and 64-bit alike) without UB.
TEST_CASE(MTextWrapWidthAbove2Pow32IsUnboundedOnEveryPlatform) {
    const double height = 1.0;
    const double char_w = height * MText::TEXT_WIDTH_FACTOR;
    const std::string text = "hello world, this is a wrapped paragraph\nsecond";

    // Control: a narrow width wraps.
    const auto narrow = MText::wrap(text, 10.0 * char_w, height);
    ASSERT_TRUE(narrow.size() > 2);

    for (const double chars : {4294967296.0, 5e9, 1e15, 9007199254740992.0}) {
        const auto lines = MText::wrap(text, chars * char_w, height);
        ASSERT_EQ(lines.size(), std::size_t{2});
        ASSERT_EQ(lines[0], std::string{"hello world, this is a wrapped paragraph"});
        ASSERT_EQ(lines[1], std::string{"second"});
    }

    // Extreme finite width where every paragraph fits stays unwrapped on every platform.
    const auto huge = MText::wrap(text, 1e300, height);
    ASSERT_EQ(huge.size(), std::size_t{2});
    ASSERT_EQ(huge[0], std::string{"hello world, this is a wrapped paragraph"});
    ASSERT_EQ(huge[1], std::string{"second"});
    return true;
}

// Caller audit, Geometry::tessellate_bulge: the step count is
// ceil(|sweep| / dtheta), then clamped to [2, 256]. Extreme radii and
// tolerances must stay inside that cap (at most 257 points).
TEST_CASE(TessellateBulgeStepCountStaysCapped) {
    const double bulges[] = {1e-6, 0.5, 1.0, 1e3, 1e15, -1e15};
    const double chords[] = {1e-3, 1.0, 1e6, 1e7};
    const double tolerances[] = {1e-300, 1e-12, 1e-3, 1.0};
    for (const double b : bulges) {
        for (const double c : chords) {
            for (const double tol : tolerances) {
                const auto pts = Geometry::tessellate_bulge({0.0, 0.0}, {c, 0.0}, b, tol);
                ASSERT_TRUE(pts.size() >= 2);
                ASSERT_TRUE(pts.size() <= 257);
            }
        }
    }
    // The finest case hits the cap exactly: near full circle, small step.
    const auto fine = Geometry::tessellate_bulge({0.0, 0.0}, {1.0, 0.0}, 1e6, 1e-9);
    ASSERT_EQ(fine.size(), std::size_t{257});
    return true;
}
