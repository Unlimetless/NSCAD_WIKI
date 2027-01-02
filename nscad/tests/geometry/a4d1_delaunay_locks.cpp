// A4d1 lock tests: exact incircle and point-set Delaunay.
#include "test_framework.h"
#include "kernel.h"
#include "internal/exact_incircle.hpp"
#include "internal/exact_orient.hpp"
#include "internal/work_budget.hpp"
#include "nscad/precision.hpp"
#include "nscad/triangulate.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

using namespace nscad::kernel;
namespace exact = nscad::kernel::detail::exact;

namespace {

double q8(double v) {
    return std::round(v * 1.0e8) / 1.0e8;
}

double triangle_area(const Point2D& a, const Point2D& b, const Point2D& c) {
    return 0.5 * std::abs((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x));
}

double mesh_area(const Triangulation& t) {
    double sum = 0.0;
    for (const Triangle& tri : t.triangles) {
        sum += triangle_area(t.vertices[tri.i], t.vertices[tri.j], t.vertices[tri.k]);
    }
    return sum;
}

bool all_ccw_nonzero(const Triangulation& t) {
    for (const Triangle& tri : t.triangles) {
        if (exact::orient_sign_scaled(t.vertices[tri.i], t.vertices[tri.j], t.vertices[tri.k]) <= 0) {
            return false;
        }
        if (!(triangle_area(t.vertices[tri.i], t.vertices[tri.j], t.vertices[tri.k]) > 0.0)) {
            return false;
        }
    }
    return true;
}

bool empty_circles(const Triangulation& t) {
    for (const Triangle& tri : t.triangles) {
        for (std::size_t v = 0; v < t.vertices.size(); ++v) {
            if (v == tri.i || v == tri.j || v == tri.k) {
                continue;
            }
            if (exact::incircle_sign(t.vertices[tri.i], t.vertices[tri.j], t.vertices[tri.k],
                                     t.vertices[v]) > 0) {
                return false;
            }
        }
    }
    return true;
}

bool has_edge(const Triangulation& t, std::uint32_t a, std::uint32_t b) {
    for (const Triangle& tri : t.triangles) {
        const std::uint32_t v[3] = {tri.i, tri.j, tri.k};
        for (int i = 0; i < 3; ++i) {
            const std::uint32_t u = v[i];
            const std::uint32_t w = v[(i + 1) % 3];
            if ((u == a && w == b) || (u == b && w == a)) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace

TEST_CASE(A4d1_IncircleCocircularAndOneUlp) {
    const Point2D a{0.0, 0.0};
    const Point2D b{2.0, 0.0};
    const Point2D c{1.0, 1.0};
    ASSERT_EQ(exact::orient_sign(a, b, c), 1);
    const Point2D on{1.0, -1.0};
    ASSERT_EQ(exact::incircle_sign(a, b, c, on), 0);

    const Point2D inside{1.0, std::nextafter(-1.0, 0.0)};
    const Point2D outside{1.0, std::nextafter(-1.0, -2.0)};
    ASSERT_EQ(exact::incircle_sign(a, b, c, inside), 1);
    ASSERT_EQ(exact::incircle_sign(a, b, c, outside), -1);

    const Point2D center{1.0, 0.0};
    ASSERT_EQ(exact::incircle_sign(a, b, c, center), 1);
    return true;
}

TEST_CASE(A4d1_IncircleEightDigitNearCocircular) {
    const double cx = 1.0e8 - 4.0;
    const double cy = 0.0;
    const Point2D a{cx - 2.0, cy};
    const Point2D b{cx + 2.0, cy};
    const Point2D c{cx, cy + 2.0};
    const Point2D on{cx, cy - 2.0};
    ASSERT_TRUE(a.x >= 1.0e7 && b.x <= policy::MAX_COORDINATE);
    ASSERT_EQ(exact::orient_sign(a, b, c), 1);
    ASSERT_EQ(exact::incircle_sign(a, b, c, on), 0);

    const Point2D inside{cx, std::nextafter(cy - 2.0, cy)};
    const Point2D outside{cx, std::nextafter(cy - 2.0, cy - 3.0)};
    ASSERT_EQ(exact::incircle_sign(a, b, c, inside), 1);
    ASSERT_EQ(exact::incircle_sign(a, b, c, outside), -1);

    const double tiny = std::ldexp(1.0, -300);
    const Point2D ta{0.0, 0.0};
    const Point2D tb{tiny, 0.0};
    const Point2D tc{0.0, tiny};
    const Point2D td{tiny, tiny};
    ASSERT_EQ(exact::incircle_sign(ta, tb, tc, td), 0);
    return true;
}

TEST_CASE(A4d1_SquareHullAreaAndCcw) {
    const Point2D pts[] = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}};
    const Triangulation t = delaunay(pts);
    ASSERT_EQ(t.error, KernelError::None);
    ASSERT_EQ(t.vertices.size(), 4u);
    ASSERT_EQ(t.triangles.size(), 2u);
    ASSERT_TRUE(all_ccw_nonzero(t));
    ASSERT_NEAR(mesh_area(t), 16.0, policy::GEOMETRIC_EPS * 16.0);
    return true;
}

TEST_CASE(A4d1_RejectsCollinearDuplicatesAndEnvelope) {
    const Point2D line[] = {{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}, {3.0, 0.0}};
    const Triangulation col = delaunay(line);
    ASSERT_EQ(col.error, KernelError::DegeneratePolygon);
    ASSERT_TRUE(col.empty());
    ASSERT_TRUE(col.vertices.empty());

    const Point2D dup[] = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {0.0, 0.0}, {1.0, 0.0}};
    const Triangulation d = delaunay(dup);
    ASSERT_EQ(d.error, KernelError::None);
    ASSERT_EQ(d.vertices.size(), 3u);
    ASSERT_EQ(d.triangles.size(), 1u);

    const Point2D nan_pts[] = {{0.0, 0.0}, {1.0, 0.0},
                               {std::numeric_limits<double>::quiet_NaN(), 1.0}};
    ASSERT_EQ(delaunay(nan_pts).error, KernelError::InvalidCoordinates);

    const Point2D far[] = {{0.0, 0.0}, {1.0, 0.0}, {0.0, policy::MAX_COORDINATE + 1.0}};
    ASSERT_EQ(delaunay(far).error, KernelError::CoordinateOutOfRange);

    const Point2D hi[] = {{policy::MAX_COORDINATE, 0.0},
                          {policy::MAX_COORDINATE, 1.0},
                          {policy::MAX_COORDINATE - 1.0, 0.0}};
    const Triangulation env = delaunay(hi);
    ASSERT_EQ(env.error, KernelError::None);
    ASSERT_EQ(env.triangles.size(), 1u);
    return true;
}

TEST_CASE(A4d1_TightBudgetReturns55) {
    const Point2D pts[] = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}};
    detail::WorkBudget tight{0, 1, false};
    Triangulation over;
    {
        detail::BudgetScope scope(tight);
        over = delaunay(pts);
    }
    ASSERT_EQ(over.error, KernelError::WorkBudgetExceeded);
    ASSERT_EQ(static_cast<int>(KernelError::WorkBudgetExceeded), 55);
    ASSERT_TRUE(over.empty());
    ASSERT_TRUE(over.vertices.empty());
    return true;
}

TEST_CASE(A4d1_FixedSeedEightDigitCloud) {
    std::uint64_t state = 0xA4D10001ULL;
    auto next = [&]() {
        state = state * 6364136223846793005ULL + 1ULL;
        return state;
    };
    std::vector<Point2D> pts;
    pts.reserve(64);
    for (int i = 0; i < 64; ++i) {
        const double x = q8(1.0e7 + static_cast<double>(next() % 4000000000000001ULL) / 1.0e8);
        const double y = q8(1.0e7 + static_cast<double>(next() % 4000000000000001ULL) / 1.0e8);
        ASSERT_TRUE(x >= 1.0e7 && x <= 5.0e7);
        ASSERT_TRUE(y >= 1.0e7 && y <= 5.0e7);
        pts.push_back({x, y});
    }
    const Triangulation a = delaunay(pts);
    const Triangulation b = delaunay(pts);
    ASSERT_EQ(a.error, KernelError::None);
    ASSERT_EQ(b.error, KernelError::None);
    ASSERT_TRUE(all_ccw_nonzero(a));
    ASSERT_EQ(a.vertices.size(), b.vertices.size());
    ASSERT_EQ(a.triangles.size(), b.triangles.size());
    for (std::size_t i = 0; i < a.triangles.size(); ++i) {
        ASSERT_EQ(a.triangles[i].i, b.triangles[i].i);
        ASSERT_EQ(a.triangles[i].j, b.triangles[i].j);
        ASSERT_EQ(a.triangles[i].k, b.triangles[i].k);
        for (std::size_t v = 0; v < a.vertices.size(); ++v) {
            if (v == a.triangles[i].i || v == a.triangles[i].j || v == a.triangles[i].k) {
                continue;
            }
            ASSERT_TRUE(exact::incircle_sign(a.vertices[a.triangles[i].i], a.vertices[a.triangles[i].j],
                                             a.vertices[a.triangles[i].k], a.vertices[v]) <= 0);
        }
    }
    return true;
}

TEST_CASE(A4d1_DirectedWalkCloudStaysInBudget) {
    std::uint64_t state = 0xA4D15000ULL;
    auto next = [&]() {
        state = state * 6364136223846793005ULL + 1ULL;
        return state;
    };
    std::vector<Point2D> pts;
    pts.reserve(2500);
    for (int i = 0; i < 2500; ++i) {
        const double x = q8(1.0e7 + static_cast<double>(next() % 4000000000000001ULL) / 1.0e8);
        const double y = q8(1.0e7 + static_cast<double>(next() % 4000000000000001ULL) / 1.0e8);
        pts.push_back({x, y});
    }
    const Triangulation t = delaunay(pts);
    ASSERT_EQ(t.error, KernelError::None);
    ASSERT_TRUE(t.vertices.size() >= 3u);
    ASSERT_FALSE(t.triangles.empty());
    ASSERT_TRUE(all_ccw_nonzero(t));
    return true;
}

TEST_CASE(A4d1_MixedScaleEnvelopeAndTinyOrient) {
    const Point2D mixed[] = {{0.0, 0.0}, {1.0e8, 0.0}, {0.0, 1.0e8}, {1.0e-80, 1.0e-80}};
    const Triangulation t = delaunay(mixed);
    ASSERT_EQ(t.error, KernelError::None);
    ASSERT_EQ(t.vertices.size(), 4u);
    ASSERT_EQ(t.triangles.size(), 3u);
    ASSERT_TRUE(all_ccw_nonzero(t));
    ASSERT_TRUE(empty_circles(t));

    const Point2D a{0.0, 0.0};
    const Point2D b{1.0, 0.0};
    const Point2D c{0.0, 1.0e-130};
    ASSERT_EQ(exact::orient_sign_scaled(a, b, c), 1);
    ASSERT_EQ(exact::orient_sign_scaled(a, c, b), -1);
    return true;
}

TEST_CASE(A4d1_MixedScaleIllegalDiagonalRejected) {
    const Point2D p0{0.0, 0.0};
    const Point2D d{std::ldexp(1.0, -600), std::ldexp(1.0, -300)};
    const Point2D p2{0.5, -0.5};
    const Point2D p1{1.0, 0.0};
    ASSERT_EQ(exact::orient_sign_scaled(p0, p2, p1), 1);
    ASSERT_EQ(exact::incircle_sign(p0, p2, p1, d), -1);

    const Point2D pts[] = {p0, p1, p2, d};
    const Triangulation t = delaunay(pts);
    ASSERT_EQ(t.error, KernelError::None);
    ASSERT_EQ(t.vertices.size(), 4u);
    ASSERT_EQ(t.triangles.size(), 2u);
    ASSERT_TRUE(all_ccw_nonzero(t));
    ASSERT_TRUE(empty_circles(t));

    std::uint32_t i0 = 4;
    std::uint32_t i1 = 4;
    std::uint32_t id = 4;
    std::uint32_t i2 = 4;
    for (std::uint32_t i = 0; i < 4; ++i) {
        if (exact::same_point(t.vertices[i], p0)) {
            i0 = i;
        } else if (exact::same_point(t.vertices[i], p1)) {
            i1 = i;
        } else if (exact::same_point(t.vertices[i], d)) {
            id = i;
        } else if (exact::same_point(t.vertices[i], p2)) {
            i2 = i;
        }
    }
    ASSERT_TRUE(i0 < 4 && i1 < 4 && id < 4 && i2 < 4);
    ASSERT_TRUE(has_edge(t, i0, i1));
    ASSERT_FALSE(has_edge(t, id, i2));
    return true;
}

TEST_CASE(A4d1_TenByTenGridEmptyCircle) {
    std::vector<Point2D> pts;
    pts.reserve(100);
    for (int y = 0; y < 10; ++y) {
        for (int x = 0; x < 10; ++x) {
            pts.push_back({static_cast<double>(x), static_cast<double>(y)});
        }
    }
    const Triangulation t = delaunay(pts);
    ASSERT_EQ(t.error, KernelError::None);
    ASSERT_EQ(t.vertices.size(), 100u);
    ASSERT_EQ(t.triangles.size(), 162u);
    ASSERT_TRUE(all_ccw_nonzero(t));
    ASSERT_TRUE(empty_circles(t));
    return true;
}

TEST_CASE(A4d1_SixtyFourCocircularPoints) {
    std::vector<Point2D> pts;
    pts.reserve(64);
    for (int i = 0; i < 64; ++i) {
        const double ang = (2.0 * PI * static_cast<double>(i)) / 64.0;
        pts.push_back({std::cos(ang), std::sin(ang)});
    }
    const Triangulation t = delaunay(pts);
    ASSERT_EQ(t.error, KernelError::None);
    ASSERT_EQ(t.vertices.size(), 64u);
    ASSERT_EQ(t.triangles.size(), 62u);
    ASSERT_TRUE(all_ccw_nonzero(t));
    ASSERT_TRUE(empty_circles(t));
    return true;
}
