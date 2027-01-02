#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/offset_rings.hpp"
#include "internal/offset_construction.hpp"
#include "internal/work_budget.hpp"
#include <cstring>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

using namespace nscad::kernel;

namespace {

// Printed reference coordinates are 7 decimals. This covers that rounding.
constexpr double kCoord = 5e-8;

double segment_gap(const Point2D& a, const Point2D& b, const Point2D& c, const Point2D& d) {
    const Point2D ab = b - a;
    const Point2D cd = d - c;
    const double den = ab.cross(cd);
    const double scale = ab.length() * cd.length();
    if (scale > 0.0 && std::abs(den) > 1e-12 * scale) {
        const Point2D ac = c - a;
        const double t = ac.cross(cd) / den;
        const double u = ac.cross(ab) / den;
        if (t > 0.0 && t < 1.0 && u > 0.0 && u < 1.0) {
            return 0.0;
        }
    }
    double gap = Geometry::distance_to_segment(a, c, d);
    gap = std::min(gap, Geometry::distance_to_segment(b, c, d));
    gap = std::min(gap, Geometry::distance_to_segment(c, a, b));
    gap = std::min(gap, Geometry::distance_to_segment(d, a, b));
    return gap;
}

// Smallest distance from any result vertex or edge to the source boundary.
double min_clearance(const Polygon2D& out, const Polygon2D& src) {
    const std::size_t n = out.size();
    const std::size_t s = src.size();
    if (n == 0 || s == 0) {
        return 0.0;
    }
    double gap = std::numeric_limits<double>::max();
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = out[i];
        const Point2D& b = out[(i + 1) % n];
        for (std::size_t j = 0; j < s; ++j) {
            gap = std::min(gap, segment_gap(a, b, src[j], src[(j + 1) % s]));
        }
    }
    return gap;
}

bool clearance_holds(const Polygon2D& out, const Polygon2D& src, double distance,
                      double slack = 1e-9) {
    const double need = std::abs(distance) - slack;
    const double got = min_clearance(out, src);
    if (!(got >= need)) {
        std::cerr << "  clearance " << got << " is below " << need << "\n";
        return false;
    }
    return true;
}

// CCW ring, and the reversed ring, against the same vertex list.
bool expect_offset(const std::vector<Point2D>& ring, double distance, double limit,
                   const std::vector<Point2D>& expect) {
    const Polygon2D ccw_in(ring);
    ASSERT_TRUE(ccw_in.is_ccw());
    const Polygon2D ccw = offset(ccw_in, distance, limit);
    ASSERT_EQ(ccw.size(), expect.size());
    ASSERT_TRUE(ccw.is_ccw());
    for (std::size_t i = 0; i < expect.size(); ++i) {
        ASSERT_NEAR(ccw[i].x, expect[i].x, kCoord);
        ASSERT_NEAR(ccw[i].y, expect[i].y, kCoord);
    }
    ASSERT_TRUE(clearance_holds(ccw, ccw_in, distance));

    Polygon2D cw_in = ccw_in;
    std::reverse(cw_in.vertices.begin(), cw_in.vertices.end());
    ASSERT_FALSE(cw_in.is_ccw());
    const Polygon2D cw = offset(cw_in, distance, limit);
    ASSERT_EQ(cw.size(), expect.size());
    ASSERT_FALSE(cw.is_ccw());
    for (std::size_t i = 0; i < expect.size(); ++i) {
        const Point2D& want = expect[expect.size() - 1 - i];
        ASSERT_NEAR(cw[i].x, want.x, kCoord);
        ASSERT_NEAR(cw[i].y, want.y, kCoord);
    }
    ASSERT_TRUE(clearance_holds(cw, cw_in, distance));
    return true;
}

// Isosceles, apex at the origin, apex angle deg, base at x = 100.
std::vector<Point2D> apex_spike(double deg) {
    const double h = 100.0 * std::tan(deg * PI / 360.0);
    return {{0.0, 0.0}, {100.0, -h}, {100.0, h}};
}

bool rings_match(const Polygon2D& a, const Polygon2D& b, double tol) {
    if (a.size() != b.size()) {
        return false;
    }
    if (a.empty()) {
        return true;
    }
    const std::size_t n = a.size();
    for (std::size_t start = 0; start < n; ++start) {
        bool match = true;
        for (std::size_t i = 0; i < n; ++i) {
            if (a[i].distance_to(b[(i + start) % n]) > tol) {
                match = false;
                break;
            }
        }
        if (match) {
            return true;
        }
    }
    return false;
}

Polygon2D shifted(const std::vector<Point2D>& ring, double off) {
    Polygon2D out;
    out.vertices.reserve(ring.size());
    for (const Point2D& v : ring) {
        out.add_vertex({v.x + off, v.y + off});
    }
    return out;
}

// Both windings, at the origin and translated by 9.9e7. The origin result
// is the reference shape; at 9.9e7 the clearance slack is a few ulps.
bool expect_stable(const std::vector<Point2D>& ring, double distance, double limit,
                   const Polygon2D& origin_ccw) {
    const double far = 9.9e7;
    const Polygon2D origin(ring);
    Polygon2D cw_ring = origin;
    std::reverse(cw_ring.vertices.begin(), cw_ring.vertices.end());
    const Polygon2D cw = offset(cw_ring, distance, limit);
    if (cw.size() != origin_ccw.size() || cw.is_ccw()) {
        std::cerr << "  winding size " << cw.size() << " ccw " << cw.is_ccw() << "\n";
        return false;
    }
    Polygon2D cw_as_ccw = cw;
    std::reverse(cw_as_ccw.vertices.begin(), cw_as_ccw.vertices.end());
    if (!rings_match(origin_ccw, cw_as_ccw, kCoord)) {
        std::cerr << "  reversed ring does not match\n";
        return false;
    }
    if (!clearance_holds(cw, cw_ring, distance)) {
        return false;
    }

    const Polygon2D far_ccw = offset(shifted(ring, far), distance, limit);
    const Polygon2D far_ref = shifted(origin_ccw.vertices, far);
    if (!rings_match(far_ccw, far_ref, 1e-6) || far_ccw.is_ccw() != origin_ccw.is_ccw()) {
        std::cerr << "  translated ring n=" << far_ccw.size() << "\n";
        return false;
    }
    if (!clearance_holds(far_ccw, shifted(ring, far), distance, 5e-8)) {
        return false;
    }
    Polygon2D far_cw_ring = shifted(ring, far);
    std::reverse(far_cw_ring.vertices.begin(), far_cw_ring.vertices.end());
    const Polygon2D far_cw = offset(far_cw_ring, distance, limit);
    Polygon2D far_cw_as_ccw = far_cw;
    std::reverse(far_cw_as_ccw.vertices.begin(), far_cw_as_ccw.vertices.end());
    if (!rings_match(far_cw_as_ccw, far_ref, 1e-6) || far_cw.is_ccw()) {
        std::cerr << "  translated winding n=" << far_cw.size() << "\n";
        return false;
    }
    return clearance_holds(far_cw, far_cw_ring, distance, 5e-8);
}

std::vector<Point2D> rot_ortho(std::mt19937_64& g, int kind) {
    std::uniform_real_distribution<double> U(0.5, 10.0);
    const double a = U(g);
    const double b = U(g);
    const double c = U(g);
    const double e = U(g);
    if (kind == 0) {
        const double w = a + 1.0;
        const double h = b + 1.0;
        const double tw = std::min(c, w * 0.9);
        const double th = std::min(e, h * 0.9);
        return {{0.0, 0.0}, {w, 0.0}, {w, th}, {tw, th}, {tw, h}, {0.0, h}};
    }
    if (kind == 1) {
        const double w = a + 3.0;
        const double h = b + 2.0;
        const double left = std::min(c, w * 0.4);
        const double right = std::min(e, w * 0.4);
        const double base = std::min(U(g), h * 0.8);
        return {{0.0, 0.0}, {w, 0.0}, {w, h}, {w - right, h},
                {w - right, base}, {left, base}, {left, h}, {0.0, h}};
    }
    const double w = a + 3.0;
    const double h = b + 2.0;
    const double sw = std::min(c, w * 0.8);
    const double top = std::min(e, h * 0.8);
    const double x0 = (w - sw) / 2.0;
    return {{x0, 0.0}, {x0 + sw, 0.0}, {x0 + sw, h - top}, {w, h - top},
            {w, h}, {0.0, h}, {0.0, h - top}, {x0, h - top}};
}

std::vector<Point2D> rnd_poly(std::mt19937_64& g, bool convex) {
    std::uniform_int_distribution<int> N(3, 12);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    const int count = N(g);
    std::vector<double> ang(static_cast<std::size_t>(count));
    for (double& x : ang) {
        x = U(g) * 2.0 * PI;
    }
    std::sort(ang.begin(), ang.end());
    std::vector<Point2D> poly;
    poly.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const double r = convex ? 10.0 : 3.0 + 7.0 * U(g);
        const double a = ang[static_cast<std::size_t>(i)];
        poly.push_back({r * std::cos(a), r * std::sin(a)});
    }
    return poly;
}

// Seed 20261112, the same shapes as the offset probe. Empty is a collapse
// that did not stay a simple ring. A non-empty result keeps clearance.
bool random_clearance(double limit, int count, double translate, double slack) {
    std::mt19937_64 g(20261112);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    for (int i = 0; i < count; ++i) {
        const int kind = i % 5;
        std::vector<Point2D> verts = kind < 3 ? rot_ortho(g, kind) : rnd_poly(g, kind == 3);
        Polygon2D src(verts);
        if (src.validate() != KernelError::None || !src.is_simple() ||
            std::abs(src.signed_area()) < 1e-3) {
            (void)U(g);
            continue;
        }
        if (U(g) < 0.5) {
            std::reverse(verts.begin(), verts.end());
        }
        const double d = (U(g) < 0.5 ? 1.0 : -1.0) * (0.01 + 0.6 * U(g));
        if (i % 5 != 0) {
            (void)U(g);
        }
        if (std::fpclassify(translate) != FP_ZERO) {
            for (Point2D& v : verts) {
                v.x += translate;
                v.y += translate;
            }
        }
        src = Polygon2D(verts);
        const Polygon2D out = offset(src, d, limit);
        if (out.empty()) {
            continue;
        }
        const double got = min_clearance(out, src);
        const double need = std::abs(d) - slack;
        if (!(got >= need) || src.is_ccw() != out.is_ccw()) {
            std::cerr << "  rand#" << i << " kind=" << kind << " d=" << d
                      << " lim=" << limit << " n=" << out.size()
                      << " clear=" << got << " need=" << need << "\n";
            return false;
        }
    }
    return true;
}

// Both windings, at the origin and at 9.9e7. Non-empty, simple, clearance.
bool expect_kept_ring(std::vector<Point2D> local, double distance, double limit) {
    for (int place = 0; place < 2; ++place) {
        const double off = place == 0 ? 0.0 : 9.9e7;
        const double slack = place == 0 ? 1e-9 : 5e-8;
        for (int wind = 0; wind < 2; ++wind) {
            std::vector<Point2D> verts = local;
            if (wind == 1) {
                std::reverse(verts.begin(), verts.end());
            }
            if (place == 1) {
                for (Point2D& v : verts) {
                    v.x += off;
                    v.y += off;
                }
            }
            const Polygon2D src(verts);
            const bool ccw = src.is_ccw();
            const Polygon2D out = offset(src, distance, limit);
            if (out.empty() || !out.is_simple() || out.is_ccw() != ccw) {
                std::cerr << "  kept ring n=" << out.size() << " d=" << distance
                          << " lim=" << limit << " place=" << place
                          << " wind=" << wind << "\n";
                return false;
            }
            if (!clearance_holds(out, src, distance, slack)) {
                return false;
            }
        }
    }
    return true;
}

bool listed_case(int index, const int* ids, int count) {
    for (int k = 0; k < count; ++k) {
        if (ids[k] == index) {
            return true;
        }
    }
    return false;
}

// The 31 limit-1 ids and the limit-4 id from the false-empty sweep,
// seed 20261112. Each ring, both windings, at the origin and at 9.9e7.
bool false_empty_regression() {
    const int at_limit_1[] = {
        9, 184, 494, 544, 634, 744, 1079, 1209, 1419, 1504, 1859, 1879,
        2119, 2234, 2299, 2509, 2604, 3074, 3214, 3234, 3359, 3614, 3634,
        3659, 3909};
    const int at_limit_4[] = {3554};
    const int n1 = static_cast<int>(sizeof(at_limit_1) / sizeof(at_limit_1[0]));
    const int n4 = static_cast<int>(sizeof(at_limit_4) / sizeof(at_limit_4[0]));
    std::mt19937_64 g(20261112);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    int found = 0;
    for (int i = 0; i < 3910; ++i) {
        const int kind = i % 5;
        std::vector<Point2D> verts = kind < 3 ? rot_ortho(g, kind) : rnd_poly(g, kind == 3);
        const Polygon2D src(verts);
        if (src.validate() != KernelError::None || !src.is_simple() ||
            std::abs(src.signed_area()) < 1e-3) {
            (void)U(g);
            continue;
        }
        if (U(g) < 0.5) {
            std::reverse(verts.begin(), verts.end());
        }
        const double d = (U(g) < 0.5 ? 1.0 : -1.0) * (0.01 + 0.6 * U(g));
        if (i % 5 != 0) {
            (void)U(g);
        }
        const bool lim1 = listed_case(i, at_limit_1, n1);
        const bool lim4 = listed_case(i, at_limit_4, n4);
        if (!lim1 && !lim4) {
            continue;
        }
        ++found;
        if (lim1 && !expect_kept_ring(verts, d, 1.0)) {
            std::cerr << "  false-empty rand#" << i << " lim=1 d=" << d << "\n";
            return false;
        }
        if (lim4 && !expect_kept_ring(verts, d, 4.0)) {
            std::cerr << "  false-empty rand#" << i << " lim=4 d=" << d << "\n";
            return false;
        }
    }
    if (found != n1 + n4) {
        std::cerr << "  false-empty found " << found << " of " << (n1 + n4) << "\n";
        return false;
    }
    return true;
}

// 100 by 40 ring with a triangular bite of opening deg down to (50, 10).
std::vector<Point2D> apex_notch(double deg) {
    const double h = 30.0 * std::tan(deg * PI / 360.0);
    return {{0.0, 0.0}, {100.0, 0.0}, {100.0, 40.0},
            {50.0 + h, 40.0}, {50.0, 10.0}, {50.0 - h, 40.0}, {0.0, 40.0}};
}

} // namespace

TEST_CASE(Polygon_OffsetUniform) {
    // 20 x 30 Rectangle (CCW)
    Polygon2D rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};
    ASSERT_NEAR(rect.area(), 600.0, 1e-9);

    // Uniform 2.0 offset inward
    Polygon2D offset_rect = offset(rect, 2.0);

    ASSERT_EQ(offset_rect.size(), std::size_t{4});
    ASSERT_TRUE(offset_rect.is_ccw());

    // Expected vertices: (2, 2), (18, 2), (18, 28), (2, 28)
    ASSERT_NEAR(offset_rect[0].x, 2.0, 1e-9);
    ASSERT_NEAR(offset_rect[0].y, 2.0, 1e-9);
    ASSERT_NEAR(offset_rect[1].x, 18.0, 1e-9);
    ASSERT_NEAR(offset_rect[1].y, 2.0, 1e-9);
    ASSERT_NEAR(offset_rect[2].x, 18.0, 1e-9);
    ASSERT_NEAR(offset_rect[2].y, 28.0, 1e-9);
    ASSERT_NEAR(offset_rect[3].x, 2.0, 1e-9);
    ASSERT_NEAR(offset_rect[3].y, 28.0, 1e-9);

    // Expected area: 16 * 26 = 416
    ASSERT_NEAR(offset_rect.area(), 416.0, 1e-9);

    return true;
}

TEST_CASE(Polygon_OffsetPerEdge) {
    // 20 x 30 Plot (CCW)
    Polygon2D plot{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};

    double offsets[4] = {5.0, 3.0, 3.0, 3.0};
    Polygon2D buildable = offset_edges(plot, offsets);

    ASSERT_EQ(buildable.size(), std::size_t{4});
    ASSERT_TRUE(buildable.is_ccw());

    // Expected vertices:
    // v0: x = 3.0, y = 5.0
    // v1: x = 17.0, y = 5.0
    // v2: x = 17.0, y = 27.0
    // v3: x = 3.0, y = 27.0
    ASSERT_NEAR(buildable[0].x, 3.0, 1e-9);
    ASSERT_NEAR(buildable[0].y, 5.0, 1e-9);
    ASSERT_NEAR(buildable[1].x, 17.0, 1e-9);
    ASSERT_NEAR(buildable[1].y, 5.0, 1e-9);
    ASSERT_NEAR(buildable[2].x, 17.0, 1e-9);
    ASSERT_NEAR(buildable[2].y, 27.0, 1e-9);
    ASSERT_NEAR(buildable[3].x, 3.0, 1e-9);
    ASSERT_NEAR(buildable[3].y, 27.0, 1e-9);

    // Width = 14, Height = 22 -> Area = 308
    ASSERT_NEAR(buildable.area(), 308.0, 1e-9);

    return true;
}

TEST_CASE(Polygon_OffsetOutwardNegative) {
    // 20 x 30 rectangle, OUTWARD (negative) offset of 2.0 -> 24 x 34
    Polygon2D rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};
    Polygon2D bigger = offset(rect, -2.0);

    ASSERT_EQ(bigger.size(), std::size_t{4});
    ASSERT_TRUE(bigger.is_ccw());
    ASSERT_NEAR(bigger.area(), 24.0 * 34.0, 1e-9);
    ASSERT_NEAR(bigger[0].x, -2.0, 1e-9);
    ASSERT_NEAR(bigger[0].y, -2.0, 1e-9);
    ASSERT_NEAR(bigger[2].x, 22.0, 1e-9);
    ASSERT_NEAR(bigger[2].y, 32.0, 1e-9);

    return true;
}

TEST_CASE(Polygon_OffsetMiterLimitClamp) {
    // Acute vertex (20, 0) is convex. An inset meets on the concave side,
    // so the corner is the exact shifted-line intersection at limit 1 and
    // at the default limit 4. The base shifts onto y = 1; the slanted edge
    // runs from (20, 0) to (0.5, 3).
    const std::vector<Point2D> ring{{0.0, 0.0}, {20.0, 0.0}, {0.5, 3.0}};
    const std::vector<Point2D> expect{
        {1.1804604, 1.0},
        {6.9235268, 1.0},
        {1.3240371, 1.8614600},
    };
    if (!expect_offset(ring, 1.0, 1.0, expect)) {
        return false;
    }
    if (!expect_offset(ring, 1.0, 4.0, expect)) {
        return false;
    }

    const Polygon2D wedge(ring);
    const Polygon2D inner = offset(wedge, 1.0, 1.0);
    const Polygon2D inner4 = offset(wedge, 1.0, 4.0);
    const double side = std::hypot(19.5, 3.0);
    const double closed_x = 20.0 - (side + 19.5) / 3.0;
    // One ulp near this magnitude is about 1.8e-15. A few ulps covers
    // the rounded line intersection.
    ASSERT_NEAR(inner[1].x, closed_x, 1e-14);
    ASSERT_NEAR(inner[1].y, 1.0, 0.0);
    ASSERT_NEAR(inner4[1].x, inner[1].x, 0.0);
    ASSERT_NEAR(inner4[1].y, inner[1].y, 0.0);

    const double dists[3] = {1.0, 1.0, 1.0};
    const Polygon2D edges = offset_edges(wedge, dists, 4.0);
    ASSERT_EQ(edges.size(), std::size_t{3});
    ASSERT_NEAR(edges[1].x, inner[1].x, 0.0);
    ASSERT_NEAR(edges[1].y, inner[1].y, 0.0);
    return true;
}

TEST_CASE(Polygon_OffsetMiterLimitBelowOne) {
    // A limit below 1, or a non-finite limit, is the same empty polygon
    // an invalid ring produces. A limit of 1 is kept.
    Polygon2D rect{{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}, {0.0, 3.0}};
    const double dists[4] = {1.0, 1.0, 1.0, 1.0};
    const double bad[] = {
        0.999,
        0.0,
        -1.0,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
    };
    for (double lim : bad) {
        const Polygon2D uniform = offset(rect, 1.0, lim);
        const Polygon2D per_edge = offset_edges(rect, dists, lim);
        ASSERT_TRUE(uniform.empty());
        ASSERT_EQ(uniform.size(), std::size_t{0});
        ASSERT_TRUE(per_edge.empty());
        ASSERT_EQ(per_edge.size(), std::size_t{0});
    }
    const Polygon2D kept = offset(rect, 1.0, 1.0);
    ASSERT_FALSE(kept.empty());
    ASSERT_EQ(kept.size(), std::size_t{4});
    ASSERT_TRUE(kept.is_ccw());
    return true;
}

TEST_CASE(Polygon_OffsetEdgeCollapseTrapezoid) {
    // Tall symmetrical trapezoid with a narrow top edge
    Polygon2D trap{{0.0, 0.0}, {10.0, 0.0}, {5.5, 8.0}, {4.5, 8.0}};
    ASSERT_TRUE(trap.is_ccw());

    // Inward offset of 1.0: top edge collapses into a triangle instead of empty result
    Polygon2D inner = offset(trap, 1.0);
    ASSERT_FALSE(inner.empty());
    ASSERT_EQ(inner.size(), std::size_t{3});
    ASSERT_TRUE(inner.is_ccw());
    ASSERT_TRUE(inner.area() > 0.0);
    return true;
}

TEST_CASE(Polygon_OffsetSharpCornerExactAndCut) {
    // Convex acute corner. Inset stays the exact intersection. Outset past
    // the limit is two points on the shifted lines.
    const std::vector<Point2D> tri{{0.0, 0.0}, {10.0, 0.0}, {10.0, 3.6397}};
    if (!expect_offset(tri, 0.1, 4.0, {
            {0.5671285, 0.1000000},
            {9.9000000, 0.1000000},
            {9.9000000, 3.4968852},
        })) {
        return false;
    }
    return expect_offset(tri, -0.1, 4.0, {
        {-0.3993083, -0.0389185},
        {-0.3885379, -0.1000000},
        {10.1000000, -0.1000000},
        {10.1000000, 3.7825148},
    });
}

TEST_CASE(Polygon_OffsetSpikeApex) {
    // 10 degree and 1 degree isosceles spikes, length 100, apex at origin.
    // Inset is the exact apex join. Outset is the square cut at x = -0.4.
    if (!expect_offset(apex_spike(10.0), 0.1, 4.0, {
            {1.1473713, 0.0},
            {99.9000000, -8.6397355},
            {99.9000000, 8.6397355},
        })) {
        return false;
    }
    if (!expect_offset(apex_spike(10.0), -0.1, 4.0, {
            {-0.4000000, 0.0653865},
            {-0.4000000, -0.0653865},
            {100.1000000, -8.8579972},
            {100.1000000, 8.8579972},
        })) {
        return false;
    }
    if (!expect_offset(apex_spike(1.0), 0.1, 4.0, {
            {11.4593013, 0.0},
            {99.9000000, -0.7718103},
            {99.9000000, 0.7718103},
        })) {
        return false;
    }
    return expect_offset(apex_spike(1.0), -0.1, 4.0, {
        {-0.4000000, 0.0965131},
        {-0.4000000, -0.0965131},
        {100.1000000, -0.9735633},
        {100.1000000, 0.9735633},
    });
}

TEST_CASE(Polygon_OffsetNotchApex) {
    // 1 degree bite. Inset is the convex side of a reflex vertex, so the
    // apex is cut. Outset is the concave side, so the apex stays exact.
    if (!expect_offset(apex_notch(1.0), 0.1, 4.0, {
            {0.1000000, 0.1000000},
            {99.9000000, 0.1000000},
            {99.9000000, 39.9000000},
            {50.3609372, 39.9000000},
            {50.0965131, 9.6000000},
            {49.9034869, 9.6000000},
            {49.6390628, 39.9000000},
            {0.1000000, 39.9000000},
        })) {
        return false;
    }
    return expect_offset(apex_notch(1.0), -0.1, 4.0, {
        {-0.1000000, -0.1000000},
        {100.1000000, -0.1000000},
        {100.1000000, 40.1000000},
        {50.1626749, 40.1000000},
        {50.0000000, 21.4593013},
        {49.8373251, 40.1000000},
        {-0.1000000, 40.1000000},
    });
}

TEST_CASE(Polygon_OffsetRightAngleLimit) {
    // Right angles. At the default limit every corner is the exact
    // intersection. At limit 1 each convex-side corner is the 45-degree cut.
    const std::vector<Point2D> ell{
        {0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0},
    };
    if (!expect_offset(ell, 0.5, 4.0, {
            {0.5000000, 0.5000000},
            {5.5000000, 0.5000000},
            {5.5000000, 1.5000000},
            {1.5000000, 1.5000000},
            {1.5000000, 5.5000000},
            {0.5000000, 5.5000000},
        })) {
        return false;
    }
    if (!expect_offset(ell, -0.5, 4.0, {
            {-0.5000000, -0.5000000},
            {6.5000000, -0.5000000},
            {6.5000000, 2.5000000},
            {2.5000000, 2.5000000},
            {2.5000000, 6.5000000},
            {-0.5000000, 6.5000000},
        })) {
        return false;
    }
    if (!expect_offset(ell, 0.5, 1.0, {
            {0.5000000, 0.5000000},
            {5.5000000, 0.5000000},
            {5.5000000, 1.5000000},
            {1.7928932, 1.5000000},
            {1.5000000, 1.7928932},
            {1.5000000, 5.5000000},
            {0.5000000, 5.5000000},
        })) {
        return false;
    }
    return expect_offset(ell, -0.5, 1.0, {
        {-0.5000000, -0.2071068},
        {-0.2071068, -0.5000000},
        {6.2071068, -0.5000000},
        {6.5000000, -0.2071068},
        {6.5000000, 2.2071068},
        {6.2071068, 2.5000000},
        {2.5000000, 2.5000000},
        {2.5000000, 6.2071068},
        {2.2071068, 6.5000000},
        {-0.2071068, 6.5000000},
        {-0.5000000, 6.2071068},
    });
}

TEST_CASE(Polygon_OffsetNearlyStraightCut) {
    // Turn of about 2.5e-7 rad. At limit 1 the convex side is just over
    // the limit, and the two cut hits land inside GEOMETRIC_EPS. The
    // corner is the single miter point a limit that does not cut that
    // kink already returns. The right-angle cuts still follow the limit.
    const std::vector<Point2D> bump{
        {0.0, 0.0}, {2.0, -2.5e-7}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0},
    };
    const Polygon2D kept = offset(Polygon2D(bump), -0.5, 1.000001);
    const Polygon2D cut = offset(Polygon2D(bump), -0.5, 1.0);
    ASSERT_FALSE(cut.empty());
    ASSERT_EQ(cut.size(), kept.size());
    ASSERT_EQ(cut.size(), std::size_t{9});
    // The square corners move with the limit. The kink is the one point
    // that a limit just above 1 already keeps as the miter.
    const auto kink_near = [](const Polygon2D& poly, double x, double y) {
        Point2D best = poly[0];
        double best_d = std::numeric_limits<double>::infinity();
        for (std::size_t i = 0; i < poly.size(); ++i) {
            const double score = std::abs(poly[i].x - x) + std::abs(poly[i].y - y);
            if (score < best_d) {
                best_d = score;
                best = poly[i];
            }
        }
        return best;
    };
    const Point2D kink_cut = kink_near(cut, 2.0, -0.5);
    const Point2D kink_kept = kink_near(kept, 2.0, -0.5);
    ASSERT_NEAR(kink_cut.x, kink_kept.x, kCoord);
    ASSERT_NEAR(kink_cut.y, kink_kept.y, kCoord);
    ASSERT_TRUE(clearance_holds(cut, Polygon2D(bump), -0.5));
    ASSERT_TRUE(expect_stable(bump, -0.5, 1.0, cut));

    for (double turn : {1e-7, 1e-6, 3.98e-6}) {
        for (int side : {1, -1}) {
            const double h = static_cast<double>(side) * 50.0 * std::tan(turn / 2.0);
            const std::vector<Point2D> ring{
                {0.0, 0.0}, {50.0, -h}, {100.0, 0.0}, {100.0, 100.0}, {0.0, 100.0},
            };
            // side > 0 dips outside (convex); the cut side is the outset.
            const double d = side > 0 ? -0.5 : 0.5;
            const Polygon2D open = offset(Polygon2D(ring), d, 1.000001);
            const Polygon2D at_one = offset(Polygon2D(ring), d, 1.0);
            ASSERT_FALSE(at_one.empty());
            ASSERT_EQ(at_one.size(), open.size());
            const double ky = side > 0 ? -0.5 : 0.5;
            const Point2D at_kink = kink_near(at_one, 50.0, ky);
            const Point2D open_kink = kink_near(open, 50.0, ky);
            ASSERT_NEAR(at_kink.x, open_kink.x, kCoord);
            ASSERT_NEAR(at_kink.y, open_kink.y, kCoord);
            ASSERT_TRUE(clearance_holds(at_one, Polygon2D(ring), d));
            ASSERT_TRUE(expect_stable(ring, d, 1.0, at_one));
        }
    }
    return true;
}

TEST_CASE(Polygon_OffsetShortEdgeCut) {
    // The reflex corner's square cut is longer than the two edges beside
    // it, so those edges drop. The cut stays, clipped to the neighbours.
    const std::vector<Point2D> step{
        {0.0, 0.0}, {4.0, 0.0}, {4.0, 1.8}, {3.8, 1.8}, {3.8, 2.0}, {0.0, 2.0},
    };
    const std::vector<Point2D> inset{
        {0.5000000, 0.5000000},
        {3.5000000, 0.5000000},
        {3.5000000, 1.3928932},
        {3.3928932, 1.5000000},
        {0.5000000, 1.5000000},
    };
    const std::vector<Point2D> outset{
        {-0.5000000, -0.2071068},
        {-0.2071068, -0.5000000},
        {4.2071068, -0.5000000},
        {4.5000000, -0.2071068},
        {4.5000000, 2.0071068},
        {4.0071068, 2.5000000},
        {-0.2071068, 2.5000000},
        {-0.5000000, 2.2071068},
    };
    if (!expect_offset(step, 0.5, 1.0, inset)) {
        return false;
    }
    if (!expect_offset(step, -0.5, 1.0, outset)) {
        return false;
    }
    const Polygon2D inset_at = offset(Polygon2D(step), 0.5, 1.0);
    const Polygon2D outset_at = offset(Polygon2D(step), -0.5, 1.0);
    if (!expect_stable(step, 0.5, 1.0, inset_at)) {
        return false;
    }
    if (!expect_stable(step, -0.5, 1.0, outset_at)) {
        return false;
    }
    // Limit 4 does not bevel a right angle, and the short edges stay.
    if (!expect_offset(step, 0.5, 4.0, {
            {0.5000000, 0.5000000},
            {3.5000000, 0.5000000},
            {3.5000000, 1.3000000},
            {3.3000000, 1.3000000},
            {3.3000000, 1.5000000},
            {0.5000000, 1.5000000},
        })) {
        return false;
    }
    return expect_offset(step, -0.5, 4.0, {
        {-0.5000000, -0.5000000},
        {4.5000000, -0.5000000},
        {4.5000000, 2.3000000},
        {4.3000000, 2.3000000},
        {4.3000000, 2.5000000},
        {-0.5000000, 2.5000000},
    });
}

TEST_CASE(Polygon_OffsetRandomClearance) {
    // Deterministic. Empty is an offset that did not stay a simple ring.
    // Every kept ring clears the offset at limit 1 and at limit 4.
    if (!random_clearance(1.0, 800, 0.0, 1e-9)) {
        return false;
    }
    if (!random_clearance(4.0, 800, 0.0, 1e-9)) {
        return false;
    }
    if (!random_clearance(1.0, 200, 9.9e7, 5e-8)) {
        return false;
    }
    return random_clearance(4.0, 200, 9.9e7, 5e-8);
}

TEST_CASE(Polygon_OffsetFalseEmptyJoin) {
    // Rings the cut join pulled inside the clearance. The plain join is a
    // simple ring at clearance |d|. 25 limit-1 ids and rand#3554 at limit 4.
    return false_empty_regression();
}

TEST_CASE(Polygon_OffsetShortEdge_NoPlaceholderNormal) {
    // rg 35694 (limit 1) and 35695 (limit 4), d = 0.374: tooth sides of
    // length ~9e-7 (< GEOMETRIC_EPS) previously received a (0, 1) placeholder
    // normal, producing a ring with 1.0808e-6 clearance deficit at 9.99e7.
    const std::vector<Point2D> base = {
        {4.9999977298671201, 0.0047645906065668948},
        {4.9989256969806428, 1.129764079826669},
        {5.6098250328475689, 1.1303462171384207},
        {5.6098250337051949, 1.1303453171388291},
        {5.6098265337045143, 1.1303453185682064},
        {5.6098265328468884, 1.1303462185677979},
        {6.998924788927491, 1.1316699160692958},
        {6.9999968218139683, 0.0066704268491936522},
        {11.999994551681088, 0.011435017455760546},
        {11.997135797317148, 3.0114336553760324},
        {6.9971380674500283, 3.0066690647694654},
        {6.9982101003365056, 1.8816695755493638},
        {5.75398383268407, 1.8804839292535886},
        {5.7539838335416968, 1.8804830292539971},
        {5.7539823335423783, 1.8804830278246198},
        {5.7539823326847515, 1.8804839278242114},
        {4.9982110083896574, 1.879763739306737},
        {4.9971389755031801, 3.0047632285268389},
        {-0.0028587543639401365, 2.9999986379202719}};
    const std::size_t rot = 1 + (35694u * 7919u) % (base.size() - 1);
    for (const double limit : {1.0, 4.0}) {
        for (const double shift : {0.0, 12345.678, 9.99e7}) {
            for (int var = 0; var < 3; ++var) {
                std::vector<Point2D> pts = base;
                if (var >= 1) {
                    std::rotate(pts.begin(), pts.begin() + static_cast<std::ptrdiff_t>(rot), pts.end());
                }
                if (var == 2) {
                    std::reverse(pts.begin(), pts.end());
                }
                for (Point2D& p : pts) {
                    p.x += shift;
                    p.y += shift;
                }
                const Polygon2D src(pts);
                const Polygon2D one = offset(src, 0.374, limit);
                const auto rings = offset_rings(src, 0.374, limit);
                if (!one.empty()) {
                    ASSERT_EQ(detail::check_offset_rings(src, 0.374, {one}), 0);
                    ASSERT_EQ(rings.size(), std::size_t{1});
                    ASSERT_EQ(rings[0].size(), one.size());
                }
                ASSERT_FALSE(rings.empty());
                ASSERT_EQ(detail::check_offset_rings(src, 0.374, rings), 0);
            }
        }
    }
    return true;
}

TEST_CASE(Polygon_OffsetShortEdge_AntiparallelCap) {
    // Regression: rg 13042 (dropped 3e-7 tooth floor between antiparallel sides).
    // Outward offset must cap the convex tooth instead of losing the ring.
    const std::vector<Point2D> base = {
        {0.0, 0.0},
        {5.0, 0.0},
        {5.0, 1.0},
        {6.0762852449028726, 1.0},
        {6.0762852449028726, 0.99999700000000002},
        {6.0762855449028725, 0.99999700000000002},
        {6.0762855449028725, 1.0},
        {7.0, 1.0},
        {7.0, 0.0},
        {12.0, 0.0},
        {12.0, 3.0},
        {7.0, 3.0},
        {7.0, 2.0},
        {6.5953438698840117, 2.0},
        {6.5953438698840117, 2.000003},
        {6.5953435698840117, 2.000003},
        {6.5953435698840117, 2.0},
        {5.0, 2.0},
        {5.0, 3.0},
        {0.0, 3.0}};
    const std::size_t rot = 1 + (13042u * 7919u) % (base.size() - 1);
    for (const double shift : {0.0, 12345.678, 9.99e7}) {
        for (int var = 0; var < 3; ++var) {
            std::vector<Point2D> pts = base;
            if (var >= 1) {
                std::rotate(pts.begin(), pts.begin() + static_cast<std::ptrdiff_t>(rot), pts.end());
            }
            if (var == 2) {
                std::reverse(pts.begin(), pts.end());
            }
            for (Point2D& p : pts) {
                p.x += shift;
                p.y += shift;
            }
            const Polygon2D src(pts);
            const Polygon2D one = offset(src, -0.5, 1.0);
            ASSERT_FALSE(one.empty());
            ASSERT_EQ(detail::check_offset_rings(src, -0.5, {one}), 0);
            const auto rings = offset_rings(src, -0.5, 1.0);
            ASSERT_EQ(rings.size(), std::size_t{1});
            ASSERT_EQ(rings[0].size(), one.size());
            for (std::size_t i = 0; i < one.size(); ++i) {
                ASSERT_TRUE(std::memcmp(&rings[0][i].x, &one[i].x, sizeof(double)) == 0 &&
                            std::memcmp(&rings[0][i].y, &one[i].y, sizeof(double)) == 0);
            }
        }
    }
    return true;
}


TEST_CASE(Polygon_OffsetInvalidInputReturnsEmpty) {
    // n < 3 -> empty result (documented rejection policy)
    Polygon2D degenerate{{0.0, 0.0}, {10.0, 0.0}};
    ASSERT_TRUE(offset(degenerate, 2.0).empty());

    // distances.size() < n -> empty result
    Polygon2D rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};
    const double bad_dists[3] = {1.0, 1.0, 1.0};
    ASSERT_TRUE(offset_edges(rect, bad_dists).empty());

    return true;
}

TEST_CASE(Polygon_ALimitBelowOneLeavesTheSquare) {
    const Polygon2D square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_TRUE(offset(square, 1.0, 0.5).empty());
    ASSERT_TRUE(offset_rings(square, 1.0, 0.5).empty());
    ASSERT_TRUE(offset_rings(square, nan, 4.0).empty());
    ASSERT_NEAR(square.area(), 100.0, 1e-9);
    return true;
}

TEST_CASE(OffsetRings_ErrChannelAndBudgetOverflow) {
    const Polygon2D square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Polygon2D> grown = offset_rings(square, 1.0, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(grown.size(), std::size_t{1});

    err = KernelError::None;
    ASSERT_TRUE(offset_rings(square, 1.0, 0.5, &err).empty());
    ASSERT_EQ(err, KernelError::InvalidTolerance);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    err = KernelError::None;
    ASSERT_TRUE(offset_rings(square, nan, 4.0, &err).empty());
    ASSERT_EQ(err, KernelError::InvalidCoordinates);

    constexpr std::size_t n64 = 64;
    std::vector<Point2D> verts64;
    verts64.reserve(n64);
    for (std::size_t i = 0; i < n64; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n64);
        verts64.push_back(Point2D{1000.0 * std::cos(t), 1000.0 * std::sin(t)});
    }
    const Polygon2D poly64(verts64);
    ASSERT_EQ(poly64.validate(), KernelError::None);
    const Polygon2D kept64 = offset(poly64, 1.0, 4.0);
    ASSERT_EQ(kept64.size(), n64);
    err = KernelError::None;
    detail::WorkBudget tight_ok{0, 1000, false};
    std::vector<Polygon2D> same64;
    {
        detail::BudgetScope scope(tight_ok);
        same64 = offset_rings(poly64, 1.0, 4.0, &err);
    }
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(same64.size(), std::size_t{1});
    ASSERT_EQ(same64[0].size(), kept64.size());
    for (std::size_t i = 0; i < kept64.size(); ++i) {
        ASSERT_TRUE(same64[0][i].exact_equal(kept64[i]));
    }
    // offset() now charges one build_ring iteration on the shared budget.
    ASSERT_EQ(tight_ok.used, std::size_t{257});

    err = KernelError::None;
    detail::WorkBudget tight_over{0, 100, false};
    std::vector<Polygon2D> over64;
    {
        detail::BudgetScope scope(tight_over);
        over64 = offset_rings(poly64, 1.0, 4.0, &err);
    }
    ASSERT_TRUE(over64.empty());
    ASSERT_EQ(err, KernelError::WorkBudgetExceeded);
    ASSERT_EQ(tight_over.used, std::size_t{100});

    constexpr std::size_t n = 14143;
    std::vector<Point2D> verts;
    verts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        verts.push_back(Point2D{1000.0 * std::cos(t), 1000.0 * std::sin(t)});
    }
    const Polygon2D huge(verts);
    ASSERT_EQ(huge.validate(), KernelError::None);
    ASSERT_TRUE(offset(huge, 2000.0, 4.0).empty());
    err = KernelError::None;
    ASSERT_TRUE(offset_rings(huge, 2000.0, 4.0, &err).empty());
    ASSERT_EQ(err, KernelError::None);
    return true;
}

TEST_CASE(Polygon_OffsetFifteenThousandGonKeepsVertexCount) {
    constexpr std::size_t n = 15000;
    std::vector<Point2D> verts;
    verts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        verts.push_back(Point2D{10.0 * std::cos(t), 10.0 * std::sin(t)});
    }
    const Polygon2D huge(verts);
    ASSERT_EQ(huge.validate(), KernelError::None);
    const auto t0 = std::chrono::steady_clock::now();
    const Polygon2D grown = offset(huge, -0.2, 4.0);
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    ASSERT_EQ(grown.size(), n);
    ASSERT_TRUE(ms <= 4000.0);
    return true;
}
