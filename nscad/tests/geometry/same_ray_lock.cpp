// NSCAD 2D CAD Kernel - same_ray identity lock.
// ccw_delta(x, x) is 0, so a ray compared with itself is the same ray.
#include "internal/hole_validation.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include "test_framework.h"

using namespace nscad::kernel;

TEST_CASE(SameRay_IdenticalRayIsSame) {
    const Point2D east{1.0, 0.0};
    const Point2D north{0.0, 1.0};
    const Point2D diag{-3.0, 4.0};
    ASSERT_TRUE(internal::same_ray(east, east));
    ASSERT_TRUE(internal::same_ray(north, north));
    ASSERT_TRUE(internal::same_ray(diag, diag));
    ASSERT_FALSE(internal::same_ray(east, Point2D{-1.0, 0.0}));
    ASSERT_FALSE(internal::same_ray(east, north));
    ASSERT_TRUE(internal::same_ray(east, Point2D{1.0, 1.0e-10}));
    ASSERT_FALSE(internal::same_ray(east, Point2D{1.0, 1.0e-8}));
    return true;
}
