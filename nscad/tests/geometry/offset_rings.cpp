// Multi-ring inset coverage. A facing pair used to delete the whole edge
// when only part of it had closed, so the uncrossed span never became a
// side and the main body had no ring. These shapes lock the rings that
// remain, and a grid oracle checks the clearance and coverage contracts.
//
// At a convex-side vertex V the uncovered set is bounded by a multiple of
// |d| that depends on the miter limit, not on the notch angle.
// Let M be the intersection of the shifted lines and L = miter_limit*|d|.
// When |M-V| is at most max(L, |d|*sqrt(2)), the set is the part of the
// wedge of the two shifted lines that contains V, outside the circle of
// radius |d| and inside the circle of radius |M-V|. That radius is at
// most max(miter_limit, sqrt(2))*|d|. When |M-V| is larger the join is
// the square cut, and the set is the same wedge on the vertex side of
// the cut (projection onto the bisector at most L) and no farther from V
// than the farther cut hit. A kept cut's hits lie within
// |d|*(miter_limit*sqrt(2) + 1) of V. A point past that is not excused.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/offset_rings.hpp"
#include "nscad/precision.hpp"
#include "nscad/polygon_boolean.hpp"
#include "internal/offset_construction.hpp"
#include "internal/tolerance.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

const double kPointTol = 1e-9;
const double kGridStep = 0.25;

double clearance_slack(const Polygon2D& result, const Polygon2D& src) {
    double magnitude = 1.0;
    for (const Point2D& p : result.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    for (const Point2D& p : src.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    return detail::clearance_slack(magnitude);
}

double boundary_distance(const Polygon2D& src, const Point2D& p) {
    double best = 1e300;
    const std::size_t n = src.size();
    for (std::size_t i = 0; i < n; ++i) {
        best = std::min(best, Geometry::distance_to_segment(p, src[i], src[(i + 1) % n]));
    }
    return best;
}

// Same predicate as the offset corner rule. Positive distance, CCW ring:
// true at a reflex vertex, where the miter sits on the convex side.
bool inset_convex_side(const Point2D& prev, const Point2D& vertex, const Point2D& next,
                       double distance) {
    const Point2D incoming = vertex - prev;
    const Point2D outgoing = next - vertex;
    const double incoming_len = incoming.length();
    const double outgoing_len = outgoing.length();
    if (!(incoming_len > policy::GEOMETRIC_EPS) || !(outgoing_len > policy::GEOMETRIC_EPS)) {
        return false;
    }
    const Point2D u = incoming / incoming_len;
    const Point2D w = outgoing / outgoing_len;
    const double along = distance * u.dot(w) - distance;
    return along * u.cross(w) > 0.0;
}

// Bounded uncovered corner. See the file comment. pad keeps a grid point
// that lands on the cut from failing the comparison.
bool in_bounded_corner(const Polygon2D& ccw, double distance, double miter_limit,
                       const Point2D& p) {
    const double ad = std::abs(distance);
    const double pad = 1e-7;
    if (!(ad > 0.0)) {
        return false;
    }
    const double limit_len = miter_limit * ad;
    const double right = ad * std::sqrt(2.0);
    const std::size_t n = ccw.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D prev = ccw[(i + n - 1) % n];
        const Point2D vertex = ccw[i];
        const Point2D next = ccw[(i + 1) % n];
        if (!inset_convex_side(prev, vertex, next, distance)) {
            continue;
        }
        const Point2D e1 = vertex - prev;
        const Point2D e2 = next - vertex;
        const double l1 = e1.length();
        const double l2 = e2.length();
        if (!(l1 > 0.0) || !(l2 > 0.0)) {
            continue;
        }
        const Point2D n1{-e1.y / l1, e1.x / l1};
        const Point2D n2{-e2.y / l2, e2.x / l2};
        Point2D meet{0.0, 0.0};
        if (!Geometry::intersect_lines(prev + n1 * distance, vertex + n1 * distance,
                                       vertex + n2 * distance, next + n2 * distance, meet)) {
            continue;
        }
        const double miter = vertex.distance_to(meet);
        if (!(miter > 0.0)) {
            continue;
        }
        const Point2D bisector = (meet - vertex) * (1.0 / miter);
        double radius = miter;
        double along_cap = miter;
        if (miter > limit_len + pad) {
            if (miter <= right + pad) {
                radius = miter;
                along_cap = miter;
            } else {
                const double cut = limit_len;
                const Point2D d1 = (vertex + n1 * distance) - (prev + n1 * distance);
                const Point2D d2 = (next + n2 * distance) - (vertex + n2 * distance);
                const double den1 = d1.dot(bisector);
                const double den2 = d2.dot(bisector);
                if (!(std::abs(den1) > 0.0) || !(std::abs(den2) > 0.0)) {
                    continue;
                }
                const Point2D s1 = prev + n1 * distance;
                const Point2D s2 = vertex + n2 * distance;
                const double t1 = (cut - (s1 - vertex).dot(bisector)) / den1;
                const double t2 = (cut - (s2 - vertex).dot(bisector)) / den2;
                const Point2D h1 = s1 + d1 * t1;
                const Point2D h2 = s2 + d2 * t2;
                radius = std::max(vertex.distance_to(h1), vertex.distance_to(h2));
                radius = std::max(radius, cut);
                along_cap = cut;
            }
        }
        const Point2D rel = p - vertex;
        const double dist = rel.length();
        if (dist < ad - pad || dist > radius + pad) {
            continue;
        }
        if (rel.dot(bisector) > along_cap + pad) {
            continue;
        }
        // On the vertex side of each shifted line. The cone of an acute
        // notch reaches sideways past the vertex, so a negative normal
        // coordinate is still inside that wedge. The radius and the
        // bisector cap keep it near the corner.
        const double c1 = rel.dot(n1);
        const double c2 = rel.dot(n2);
        if (c1 <= ad + pad && c2 <= ad + pad) {
            return true;
        }
    }
    return false;
}

bool segments_cross(const Point2D& a, const Point2D& b, const Point2D& c, const Point2D& d) {
    const double o1 = (b - a).cross(c - a);
    const double o2 = (b - a).cross(d - a);
    const double o3 = (d - c).cross(a - c);
    const double o4 = (d - c).cross(b - c);
    const bool ab_splits = (o1 > 0.0 && o2 < 0.0) || (o1 < 0.0 && o2 > 0.0);
    const bool cd_splits = (o3 > 0.0 && o4 < 0.0) || (o3 < 0.0 && o4 > 0.0);
    return ab_splits && cd_splits;
}

bool rings_disjoint(const std::vector<Polygon2D>& rings) {
    for (std::size_t i = 0; i < rings.size(); ++i) {
        for (std::size_t j = i + 1; j < rings.size(); ++j) {
            const std::size_t ni = rings[i].size();
            const std::size_t nj = rings[j].size();
            for (std::size_t a = 0; a < ni; ++a) {
                for (std::size_t b = 0; b < nj; ++b) {
                    if (segments_cross(rings[i][a], rings[i][(a + 1) % ni], rings[j][b],
                                       rings[j][(b + 1) % nj])) {
                        return false;
                    }
                }
            }
            std::size_t long_i = 0;
            double long_len = -1.0;
            for (std::size_t a = 0; a < ni; ++a) {
                const double len = (rings[i][(a + 1) % ni] - rings[i][a]).length();
                if (len > long_len) {
                    long_len = len;
                    long_i = a;
                }
            }
            const Point2D pa = rings[i][long_i];
            const Point2D pb = rings[i][(long_i + 1) % ni];
            const Point2D delta = pb - pa;
            const double len = delta.length();
            if (!(len > 0.0)) {
                return false;
            }
            const Point2D left{-delta.y / len, delta.x / len};
            const Point2D sample = (pa + pb) * 0.5 + left * std::min(1e-4, len * 0.25);
            if (rings[j].contains_point(sample)) {
                return false;
            }
        }
    }
    return true;
}

// Coverage tolerance is 4*slack. Slack is the clearance allowance in
// contract (a). Four times that absorbs the rounding of a distance query
// and stays far below the 0.25 grid and below a unit-wide piece. A dropped
// body the size of the repro (several units) cannot hide in it.
bool grid_covered(const Polygon2D& src, const Polygon2D& ccw, double distance,
                  double miter_limit, const std::vector<Polygon2D>& rings, double tol) {
    double minx = src[0].x;
    double maxx = src[0].x;
    double miny = src[0].y;
    double maxy = src[0].y;
    for (const Point2D& p : src.vertices) {
        minx = std::min(minx, p.x);
        maxx = std::max(maxx, p.x);
        miny = std::min(miny, p.y);
        maxy = std::max(maxy, p.y);
    }
    for (double y = miny; y <= maxy; y += kGridStep) {
        for (double x = minx; x <= maxx; x += kGridStep) {
            const Point2D q{x, y};
            if (!src.contains_point(q)) {
                continue;
            }
            const double dist = boundary_distance(src, q);
            if (dist < std::abs(distance) + tol) {
                continue;
            }
            bool covered = false;
            for (const Polygon2D& ring : rings) {
                if (ring.contains_point(q)) {
                    covered = true;
                    break;
                }
            }
            if (covered || in_bounded_corner(ccw, distance, miter_limit, q)) {
                continue;
            }
            std::cerr << "  uncovered (" << x << "," << y << ") dist=" << dist << "\n";
            return false;
        }
    }
    return true;
}

// Same doubles in the same order, compared by representation.
bool bit_identical(const Polygon2D& a, const Polygon2D& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::memcmp(&a[i].x, &b[i].x, sizeof(double)) != 0 ||
            std::memcmp(&a[i].y, &b[i].y, sizeof(double)) != 0) {
            return false;
        }
    }
    return true;
}

bool same_vertices(const Polygon2D& got, const std::vector<Point2D>& want) {
    if (got.size() != want.size()) {
        std::cerr << "  ring n=" << got.size() << " want=" << want.size() << "\n";
        return false;
    }
    for (std::size_t i = 0; i < want.size(); ++i) {
        if (!got[i].nearly_equals(want[i], kPointTol)) {
            std::cerr << "  vertex " << i << " got=(" << got[i].x << "," << got[i].y
                      << ") want=(" << want[i].x << "," << want[i].y << ")\n";
            return false;
        }
    }
    return true;
}

bool expect_offset_rings(const std::vector<Point2D>& pts, double distance, double limit,
                         const std::vector<std::vector<Point2D>>& expect_ccw) {
    for (int wind = 0; wind < 2; ++wind) {
        std::vector<Point2D> src_pts = pts;
        std::vector<std::vector<Point2D>> expect = expect_ccw;
        if (wind == 1) {
            std::reverse(src_pts.begin(), src_pts.end());
            for (std::vector<Point2D>& ring : expect) {
                std::reverse(ring.begin(), ring.end());
            }
        }
        const Polygon2D src(src_pts);
        const std::vector<Polygon2D> got = offset_rings(src, distance, limit);
        if (got.size() != expect.size()) {
            std::cerr << "  rings n=" << got.size() << " want=" << expect.size()
                      << " lim=" << limit << (wind == 1 ? " CW" : " CCW") << "\n";
            return false;
        }
        const Polygon2D single = offset(src, distance, limit);
        // Contract: when offset() returns a ring, offset_rings returns
        // exactly that ring, bit for bit.
        if (!single.empty() && !bit_identical(single, got[0])) {
            std::cerr << "  offset_rings differs from offset\n";
            return false;
        }
        Polygon2D ccw(src_pts);
        ccw.ensure_ccw();
        // offset() rings keep the rounding-level clearance slack. A ring of
        // the boolean construction may lie up to GEOMETRIC_EPS closer, the
        // reach of the coincidence rule that resolves its nodes.
        const double slack = single.empty()
                                 ? std::max(policy::GEOMETRIC_EPS,
                                            clearance_slack(got.empty() ? src : got[0], src))
                                 : clearance_slack(got.empty() ? src : got[0], src);
        for (std::size_t r = 0; r < got.size(); ++r) {
            if (!got[r].is_simple() || got[r].is_ccw() != src.is_ccw() ||
                !(got[r].area() > policy::GEOMETRIC_EPS)) {
                std::cerr << "  ring " << r << " simple/orient/area\n";
                return false;
            }
            if (!same_vertices(got[r], expect[r])) {
                return false;
            }
            for (const Point2D& p : got[r].vertices) {
                const double dist = boundary_distance(src, p);
                if (dist < std::abs(distance) - slack ||
                    (distance > 0.0 && !src.contains_point(p))) {
                    std::cerr << "  ring " << r << " clearance " << dist << "\n";
                    return false;
                }
            }
        }
        if (!rings_disjoint(got)) {
            std::cerr << "  rings overlap\n";
            return false;
        }
        // 4*slack: see grid_covered.
        if (!grid_covered(src, ccw, distance, limit, got, 4.0 * slack)) {
            return false;
        }
    }
    return true;
}

const std::vector<Point2D> kRepro = {
    {0.0, 0.2},       {2.125, 0.2},      {2.125, 1.2},     {3.34375, 1.2},
    {3.34375, 0.2},   {5.734375, 0.2},   {5.734375, 0.0},  {8.934375, 0.0},
    {8.934375, 0.2},  {8.734375, 0.2},   {8.734375, 1.2},  {8.934375, 1.2},
    {8.934375, 5.415625}, {0.0, 5.415625}};

// Pure strips+Y8: lim=4 keeps full miters (8-gon). lim=1 square-cuts
// reflex corners past L=d (12-gon, larger area). The old table used the
// lim=4 ring for both limits.
const std::vector<Point2D> kReproRingLim1 = {
    {4.84375, 1.8213203435596426}, {4.84375, 1.7}, {6.3556953435596419, 1.7},
    {6.5556953435596421, 1.5}, {7.234375, 1.5}, {7.234375, 1.8213203435596428},
    {7.4343749999999993, 2.0213203435596419}, {7.4343749999999993, 3.9156250000000004},
    {1.5, 3.9156250000000004}, {1.5, 2.6963203435596426},
    {1.5036796564403576, 2.7000000000000002}, {3.9650703435596424, 2.7000000000000002}};
const std::vector<Point2D> kReproRing = {
    {4.84375, 2.7000000000000002}, {4.84375, 1.7}, {7.234375, 1.7},
    {7.234375, 2.7000000000000002}, {7.4343749999999993, 2.7000000000000002},
    {7.4343749999999993, 3.9156250000000004}, {1.5, 3.9156250000000004},
    {1.5, 2.7000000000000002}};

// Arms of width 4, gap of width 2, base of height 2. Inset 1.5 closes
// the gap and leaves both arms.
const std::vector<Point2D> kU = {
    {0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {6.0, 8.0},
    {6.0, 2.0}, {4.0, 2.0}, {4.0, 8.0}, {0.0, 8.0}};
const std::vector<std::vector<Point2D>> kURings = {
    {{2.5, 6.5}, {1.5, 6.5}, {1.5, 1.5}, {2.5, 1.5}},
    {{8.5, 1.5}, {8.5, 6.5}, {7.5, 6.5}, {7.5, 1.5}}};

// Horizontal bar of height 4, a neck of width 2, upright of width 4.
// Inset 1.5 closes the neck and leaves the bar and the upright.
const std::vector<Point2D> kLPinch = {
    {0.0, 0.0}, {10.0, 0.0}, {10.0, 4.0}, {3.0, 4.0}, {3.0, 6.0}, {4.0, 6.0},
    {4.0, 12.0}, {0.0, 12.0}, {0.0, 6.0}, {1.0, 6.0}, {1.0, 4.0}, {0.0, 4.0}};
const std::vector<std::vector<Point2D>> kLRings = {
    {{1.5, 1.5}, {8.5, 1.5}, {8.5, 2.5}, {1.5, 2.5}},
    {{2.5, 7.5}, {2.5, 10.5}, {1.5, 10.5}, {1.5, 7.5}}};

// Stem of width 4 and height 5, a neck of width 2 and height 2, bar of
// height 4. Inset 1.5 closes the neck and leaves the stem and the bar.
const std::vector<Point2D> kT = {
    {3.0, 0.0}, {7.0, 0.0}, {7.0, 5.0}, {6.0, 5.0}, {6.0, 7.0}, {10.0, 7.0},
    {10.0, 11.0}, {0.0, 11.0}, {0.0, 7.0}, {4.0, 7.0}, {4.0, 5.0}, {3.0, 5.0}};
const std::vector<std::vector<Point2D>> kTRings = {
    {{4.5, 1.5}, {5.5, 1.5}, {5.5, 3.5}, {4.5, 3.5}},
    {{8.5, 8.5}, {8.5, 9.5}, {1.5, 9.5}, {1.5, 8.5}}};

// Three blocks of width 3, two notches of width 3 and height 2.
// Inset 1 leaves three rectangles.
const std::vector<Point2D> kNotches = {
    {0.0, 0.0}, {3.0, 0.0}, {3.0, 2.0}, {6.0, 2.0}, {6.0, 0.0}, {9.0, 0.0},
    {9.0, 2.0}, {12.0, 2.0}, {12.0, 0.0}, {15.0, 0.0}, {15.0, 6.0}, {12.0, 6.0},
    {12.0, 4.0}, {9.0, 4.0}, {9.0, 6.0}, {6.0, 6.0}, {6.0, 4.0}, {3.0, 4.0},
    {3.0, 6.0}, {0.0, 6.0}};
const std::vector<std::vector<Point2D>> kNotchRings = {
    {{2.0, 5.0}, {1.0, 5.0}, {1.0, 1.0}, {2.0, 1.0}},
    {{7.0, 1.0}, {8.0, 1.0}, {8.0, 5.0}, {7.0, 5.0}},
    {{13.0, 1.0}, {14.0, 1.0}, {14.0, 5.0}, {13.0, 5.0}}};

} // namespace

TEST_CASE(OffsetRings_Repro_KeepsTheMainBody) {
    // (6.5, 3.5) is 1.915625 below the top edge, inside the inset, and
    // used to fall in neither returned rectangle.
    const Point2D probe{6.5, 3.5};
    const Polygon2D src(kRepro);
    ASSERT_TRUE(offset(src, 1.5, 1.0).empty());
    ASSERT_TRUE(offset(src, 1.5, 4.0).empty());
    if (!expect_offset_rings(kRepro, 1.5, 1.0, {kReproRingLim1}) ||
        !expect_offset_rings(kRepro, 1.5, 4.0, {kReproRing})) {
        return false;
    }
    const std::vector<Polygon2D> rings = offset_rings(src, 1.5, 4.0);
    ASSERT_EQ(rings.size(), std::size_t{1});
    ASSERT_TRUE(rings[0].contains_point(probe));
    double dist = 1e300;
    for (std::size_t i = 0; i < src.size(); ++i) {
        dist = std::min(dist, Geometry::distance_to_segment(probe, src[i], src[(i + 1) % src.size()]));
    }
    ASSERT_TRUE(dist > 1.5);

    CadDatabase db;
    const uint64_t id = db.add_polyline(kRepro, true);
    ASSERT_TRUE(id > 0);
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.5);
    ASSERT_EQ(copies.size(), std::size_t{1});
    ASSERT_EQ(db.last_error(), KernelError::None);
    const CadEntity* written = db.get_entity(copies[0]);
    ASSERT_TRUE(written != nullptr);
    ASSERT_TRUE(written->is_closed());
    ASSERT_EQ(written->points().size(), kReproRing.size());
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    ASSERT_EQ(db.get_entity(id)->points().size(), kRepro.size());
    return true;
}

TEST_CASE(OffsetRings_U_TwoArms) {
    const Polygon2D src(kU);
    ASSERT_TRUE(offset(src, 1.5).empty());
    return expect_offset_rings(kU, 1.5, 1.0, kURings) &&
           expect_offset_rings(kU, 1.5, 4.0, kURings);
}

TEST_CASE(OffsetRings_LPinch_BarAndUpright) {
    // The plain L of width 2 collapses at inset 1 and 1.5. It stays empty.
    const std::vector<Point2D> plain = {
        {0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}};
    ASSERT_TRUE(offset_rings(Polygon2D(plain), 1.0).empty());
    ASSERT_TRUE(offset_rings(Polygon2D(plain), 1.5).empty());
    ASSERT_TRUE(offset(Polygon2D(plain), 1.0).empty());
    const Polygon2D src(kLPinch);
    ASSERT_TRUE(offset(src, 1.5).empty());
    // Limit 4 leaves the 90-degree reflex miters (1.5*sqrt(2) < 6). Limit 1
    // square-cuts them. h is how far the cut rises off the straight side.
    const double s2 = std::sqrt(2.0);
    const double h = 2.5 - 1.5 * s2;
    const std::vector<std::vector<Point2D>> cut = {
        {{1.5, 2.5}, {1.5, 1.5}, {8.5, 1.5}, {8.5, 2.5}, {2.0 + h, 2.5}, {2.0, 2.5 + h},
         {2.0 - h, 2.5}},
        {{2.5, 7.5}, {2.5, 10.5}, {1.5, 10.5}, {1.5, 7.5}, {2.0 - h, 7.5}, {2.0, 7.5 - h},
         {2.0 + h, 7.5}}};
    return expect_offset_rings(kLPinch, 1.5, 1.0, cut) &&
           expect_offset_rings(kLPinch, 1.5, 4.0, kLRings);
}

TEST_CASE(OffsetRings_T_StemAndBar) {
    const Polygon2D src(kT);
    ASSERT_TRUE(offset(src, 1.5).empty());
    const double s2 = std::sqrt(2.0);
    const double h = 2.5 - 1.5 * s2;
    const std::vector<std::vector<Point2D>> cut = {
        {{4.5, 3.5}, {4.5, 1.5}, {5.5, 1.5}, {5.5, 3.5}, {5.0 + h, 3.5}, {5.0, 3.5 + h},
         {5.0 - h, 3.5}},
        {{8.5, 8.5}, {8.5, 9.5}, {1.5, 9.5}, {1.5, 8.5}, {5.0 - h, 8.5}, {5.0, 8.5 - h},
         {5.0 + h, 8.5}}};
    return expect_offset_rings(kT, 1.5, 1.0, cut) &&
           expect_offset_rings(kT, 1.5, 4.0, kTRings);
}

TEST_CASE(OffsetRings_TwoNotches_ThreeRectangles) {
    const Polygon2D src(kNotches);
    ASSERT_TRUE(offset(src, 1.0).empty());
    const double s2 = std::sqrt(2.0);
    const std::vector<std::vector<Point2D>> cut = {
        {{2, 5}, {1, 5}, {1, 1}, {2, 1}, {2, 1.0 + s2}, {4.0 - s2, 3}, {2, 5.0 - s2}},
        {{7, 1}, {8, 1}, {8, 1.0 + s2}, {10.0 - s2, 3}, {8, 5.0 - s2}, {8, 5}, {7, 5},
         {7, 5.0 - s2}, {5.0 + s2, 3}, {7, 1.0 + s2}},
        {{13, 1}, {14, 1}, {14, 5}, {13, 5}, {13, 5.0 - s2}, {11.0 + s2, 3}, {13, 1.0 + s2}}};
    if (!expect_offset_rings(kNotches, 1.0, 1.0, cut) ||
        !expect_offset_rings(kNotches, 1.0, 4.0, kNotchRings)) {
        return false;
    }
    CadDatabase db;
    const uint64_t id = db.add_polyline(kNotches, true);
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{3});
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

// Square cut of the 5-degree notch at limit 1. The hits are the two
// vertices at y=1; the tip is (2, 1.5).
const std::vector<Point2D> kAcute = {
    {0, 0}, {4, 0}, {4, 4}, {2.1, 4}, {2, 1.5}, {1.9, 4}, {0, 4}};
const std::vector<Point2D> kAcuteRing = {
    {0.5, 0.5},
    {3.5, 0.5},
    {3.5, 3.5},
    {2.580399840127872, 3.5},
    {2.480399840127872, 0.99999999999999956},
    {1.519600159872128, 1},
    {1.419600159872128, 3.5},
    {0.5, 3.5}};

TEST_CASE(OffsetRings_AcuteNotch_UOrEmpty) {
    // Limit 1: Y8 square-cut caps the notch inside P, giving one U. Limit 4: the
    // unshortened cut severs the notch, giving two rectangles. The old expect
    // shortened any cut that left the source so both limits matched one U.
    const std::vector<std::vector<Point2D>> at4 = {
        {{1.419600159872128, 3.5}, {0.5, 3.5}, {0.5, 0.5}, {1.5396001598721281, 0.5}},
        {{3.5, 0.5}, {3.5, 3.5}, {2.580399840127872, 3.5}, {2.4603998401278724, 0.5}}};
    if (!expect_offset_rings(kAcute, 0.5, 1.0, {kAcuteRing}) ||
        !expect_offset_rings(kAcute, 0.5, 4.0, at4)) {
        return false;
    }
    const Polygon2D src(kAcute);
    ASSERT_TRUE(offset_rings(src, 0.5, 1.0)[0].contains_point(Point2D{2.0, 0.8}));
    ASSERT_TRUE(offset(src, 0.5, 4.0).empty());
    CadDatabase db;
    const uint64_t id = db.add_polyline(kAcute, true);
    const std::vector<uint64_t> copies = db.offset_entity(id, 0.5);
    ASSERT_EQ(copies.size(), std::size_t{2});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.get_entity(id) != nullptr);

    Polygon2D ccw(kAcute);
    ccw.ensure_ccw();
    const Point2D two_down{2.0, 1.5 - 2.0};
    const Point2D twenty_down{2.0, 1.5 - 20.0};
    ASSERT_TRUE(!in_bounded_corner(ccw, 0.5, 1.0, two_down));
    ASSERT_TRUE(in_bounded_corner(ccw, 0.5, 4.0, two_down));
    ASSERT_TRUE(!in_bounded_corner(ccw, 0.5, 4.0, twenty_down));
    ASSERT_TRUE(!in_bounded_corner(ccw, 0.5, 1.0, twenty_down));
    return true;
}

TEST_CASE(OffsetRings_TwoNotchesAndChannel_TwoRingsOrEmpty) {
    // Two lobes, channel height 0.5, each with a 5-degree notch. Limit 1
    // caps notches and chamfers channel mouths: two rings. Limit 4's
    // unshortened notch cuts sever each lobe (old expect shortened them):
    // four rectangles; the channel still closes.
    const std::vector<Point2D> shape = {
        {0, 0}, {4, 0}, {4, 1.75}, {5, 1.75}, {5, 0}, {9, 0}, {9, 4}, {7.1, 4}, {7, 1.5},
        {6.9, 4}, {5, 4}, {5, 2.25}, {4, 2.25}, {4, 4}, {2.1, 4}, {2, 1.5}, {1.9, 4}, {0, 4}};
    const std::vector<std::vector<Point2D>> at1 = {
        {{3.5, 3.5}, {2.580399840127872, 3.5}, {2.480399840127872, 0.99999999999999956},
         {1.519600159872128, 1}, {1.419600159872128, 3.5}, {0.5, 3.5}, {0.5, 0.5}, {3.5, 0.5},
         {3.5, 1.9571067811865479}, {3.5428932188134521, 2}, {3.5, 2.0428932188134525}},
        {{5.5, 0.5}, {8.5, 0.5}, {8.5, 3.5}, {7.580399840127872, 3.5},
         {7.4803998401278724, 0.99999999999999956}, {6.5196001598721276, 1},
         {6.419600159872128, 3.5}, {5.5, 3.5}, {5.5, 2.0428932188134521},
         {5.4571067811865479, 2}, {5.5, 1.9571067811865477}}};
    const std::vector<std::vector<Point2D>> at4 = {
        {{1.419600159872128, 3.5}, {0.5, 3.5}, {0.5, 0.5}, {1.5396001598721281, 0.5}},
        {{3.5, 0.5}, {3.5, 3.5}, {2.580399840127872, 3.5}, {2.4603998401278724, 0.5}},
        {{5.5, 0.5}, {6.5396001598721272, 0.5}, {6.419600159872128, 3.5}, {5.5, 3.5}},
        {{8.5, 0.5}, {8.5, 3.5}, {7.580399840127872, 3.5}, {7.4603998401278728, 0.5}}};
    if (!expect_offset_rings(shape, 0.5, 1.0, at1) ||
        !expect_offset_rings(shape, 0.5, 4.0, at4)) {
        return false;
    }
    CadDatabase db;
    const uint64_t id = db.add_polyline(shape, true);
    const std::vector<uint64_t> copies = db.offset_entity(id, 0.5);
    ASSERT_EQ(copies.size(), std::size_t{4});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    return true;
}

TEST_CASE(OffsetRings_NotchAboveLobes_BottomStaysWhole) {
    // Notch tip (5, 16). Limit 1 square-cuts the channel-mouth reflex
    // (7-gon bottom). Limit 4 leaves that corner sharp. The old lim=4
    // expect shortened the notch cut so the top stayed one ring; pure Y8
    // severs the top into two lobes.
    const std::vector<Point2D> shape = {
        {0, 0}, {10, 0}, {10, 10}, {9, 10}, {9, 12}, {10, 12}, {10, 22}, {5.02, 22}, {5, 16},
        {4.98, 22}, {0, 22}, {0, 12}, {8, 12}, {8, 10}, {0, 10}};
    const std::vector<std::vector<Point2D>> at1 = {
        {{1, 9}, {1, 1}, {9, 1}, {9, 9}, {8.5857864376269042, 9},
         {8.5, 9.0857864376269042}, {8.4142135623730958, 9}},
        {{9, 13}, {9, 21}, {6.0166722222067897, 21}, {5.9966722222067901, 15},
         {4.0033277777932099, 15}, {3.9833277777932103, 21}, {1, 21}, {1, 13},
         {8.414213562373094, 13}, {8.5, 12.914213562373096}, {8.5857864376269042, 13}}};
    const std::vector<std::vector<Point2D>> at4 = {
        {{1, 9}, {1, 1}, {9, 1}, {9, 9}},
        {{9, 13}, {9, 21}, {6.0166722222067897, 21}, {5.9900055555401233, 13}},
        {{3.9833277777932103, 21}, {1, 21}, {1, 13}, {4.0099944444598767, 13}}};
    if (!expect_offset_rings(shape, 1.0, 1.0, at1) ||
        !expect_offset_rings(shape, 1.0, 4.0, at4)) {
        return false;
    }
    const Point2D lobe{5.0, 5.0};
    for (double limit : {1.0, 4.0}) {
        const std::vector<Polygon2D> rings = offset_rings(Polygon2D(shape), 1.0, limit);
        int holders = 0;
        for (const Polygon2D& ring : rings) {
            if (ring.contains_point(lobe)) {
                ++holders;
            }
        }
        ASSERT_EQ(holders, 1);
    }
    return true;
}

TEST_CASE(OffsetRings_DeepNotch_KeepsTheLowerLobe) {
    // The old cone left one triangle of area 0.195. The lower lobe is the
    // rectangle [1.5, 3.265625] x [1.5, 5.25] at limit 1, area 6.62109375.
    // Limit 4's cut reaches that lobe and clips its top; the clip stays
    // within the cut radius of the tip.
    const std::vector<Point2D> shape = {
        {0, 0},
        {4.765625, 0},
        {4.765625, 6.75},
        {2.375, 6.75},
        {2.375, 9.515625},
        {4.765625, 9.515625},
        {4.765625, 18.9375},
        {2.8999704286139494, 18.9375},
        {2.3125, 11.116224692042907},
        {2.2345811586294038, 18.9375},
        {0, 18.9375},
        {0, 9.515625},
        {1.5625, 9.515625},
        {1.5625, 6.75},
        {0, 6.75}};
    const std::vector<Point2D> at1 = {{1.5, 5.25}, {1.5, 1.5}, {3.265625, 1.5}, {3.265625, 5.25}};
    const std::vector<Point2D> at4 = {{1.5, 1.5},
                                      {3.265625, 1.5},
                                      {3.265625, 5.0820619155702955},
                                      {1.5, 5.1394728722031822}};
    if (!expect_offset_rings(shape, 1.5, 1.0, {at1}) ||
        !expect_offset_rings(shape, 1.5, 4.0, {at4})) {
        return false;
    }
    const Polygon2D lobe(at1);
    ASSERT_TRUE(std::abs(lobe.area() - 6.62109375) < 1e-9);
    ASSERT_TRUE(Polygon2D(at4).contains_point(Point2D{2.0, 3.0}));
    ASSERT_TRUE(Polygon2D(at4).area() > 6.0);
    return true;
}

TEST_CASE(OffsetRings_SlitTipNearFloor) {
    // The tip is 1.609 above the floor and 2*d is 3, so nothing connects
    // under the tip. The left of the slit is 1.80 wide, also under 2*d, so
    // that lobe has no point at clearance 1.5. One ring is the inset.
    const std::vector<Point2D> slit = {
        {0, 6.25},
        {1.797981355454922, 6.25},
        {2.015625, 1.609375},
        {2.3039673264714358, 6.25},
        {9.71875, 6.25},
        {9.71875, 0},
        {0, 0}};
    const std::vector<Point2D> one = {{3.5117217738998008, 1.5},
                                      {3.7136584873882139, 4.75},
                                      {8.21875, 4.75},
                                      {8.21875, 1.5}};
    if (!expect_offset_rings(slit, 1.5, 4.0, {one})) {
        return false;
    }
    ASSERT_TRUE(Polygon2D(one).contains_point(Point2D{6.0, 3.0}));
    // Both lobes wider than 2*d, tip still closer than 2*d to the floor.
    // The inset is the two pieces.
    const std::vector<Point2D> wide = {
        {0, 0}, {20, 0}, {20, 8}, {12, 8}, {10, 1.2}, {8, 8}, {0, 8}};
    const std::vector<std::vector<Point2D>> two = {
        {{6.8776430752938813, 6.5}, {1.5, 6.5}, {1.5, 1.5}, {8.3482313105879999, 1.5}},
        {{18.5, 1.5}, {18.5, 6.5}, {13.122356924706118, 6.5}, {11.651768689412, 1.5}}};
    return expect_offset_rings(wide, 1.5, 4.0, two);
}

TEST_CASE(OffsetRings_ShallowNotchClosedNeck_TwoRings) {
    // Lobes, channel, shallow obtuse notch. Channel width 1.703125 with
    // 2*d = 1.7031248 leaves inset sides 2e-7 apart; they split into two
    // lobes. The old vertex table snapped that 2e-7 (e.g. 2.3671874); the
    // expects below are the exact pure strips+Y8 doubles.
    const std::vector<Point2D> shape = {
        {0, 4.703125},
        {1.515625, 4.703125},
        {1.515625, 5.453125},
        {0, 5.453125},
        {0, 13.9375},
        {2.6669270217606988, 13.9375},
        {4.0625, 13.555706115804366},
        {4.5983728119728342, 13.9375},
        {7.34375, 13.9375},
        {7.34375, 5.453125},
        {3.21875, 5.453125},
        {3.21875, 4.703125},
        {7.34375, 4.703125},
        {7.34375, 0},
        {0, 0}};
    const std::vector<std::vector<Point2D>> at1 = {
        {{1.8683536952869826, 3.8515625999999998}, {2.3671875999999998, 4.3503963047130174},
         {2.8660213047130165, 3.8515625999999998}, {6.4921876000000003, 3.8515625999999998},
         {6.4921876000000003, 0.85156239999999994}, {0.85156240000000005, 0.85156240000000005},
         {0.85156240000000005, 3.8515625999999998}},
        {{2.866021304713017, 6.3046873999999997}, {2.3671875999999998, 5.8058536952869826},
         {1.8683536952869826, 6.3046873999999997}, {0.85156240000000005, 6.3046873999999997},
         {0.85156240000000005, 13.085937599999999}, {2.5525454878452023, 13.085937599999999},
         {4.022780561968136, 12.683718032565956}, {4.4004292805174439, 12.750880263562824},
         {4.8707042756944645, 13.085937599999999}, {6.4921876000000003, 13.085937599999999},
         {6.4921876000000003, 6.3046873999999997}}};
    const std::vector<std::vector<Point2D>> at4 = {
        {{6.4921876000000003, 3.8515625999999998}, {6.4921876000000003, 0.85156239999999994},
         {0.85156240000000005, 0.85156240000000005}, {0.85156240000000005, 3.8515625999999998}},
        {{0.85156240000000005, 6.3046873999999997}, {0.85156240000000005, 13.085937599999999},
         {2.5525454878452027, 13.085937599999999}, {4.2275393085286588, 12.627701157496478},
         {4.8707042756944645, 13.085937599999999}, {6.4921876000000003, 13.085937599999999},
         {6.4921876000000003, 6.3046873999999997}}};
    if (!expect_offset_rings(shape, 0.8515624, 1.0, at1) ||
        !expect_offset_rings(shape, 0.8515624, 4.0, at4)) {
        return false;
    }
    CadDatabase db;
    const uint64_t id = db.add_polyline(shape, true);
    const std::vector<uint64_t> copies = db.offset_entity(id, 0.8515624);
    ASSERT_EQ(copies.size(), std::size_t{2});
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

TEST_CASE(OffsetRings_StarCutClipped_KeepsNormalSide) {
    // The square cut leaves the star. The raw intersection is a spike
    // through (-0.991, -2.154) and it drops (-0.579, -0.986) and
    // (-0.546, -0.926), both about 6.5|d| from every vertex. The clip
    // stays on the cut, and both points are covered.
    const std::vector<Point2D> star = {
        {4.3020010348217141, -4.9596645028998116},  {-0.32442708570651985, -8.1942661808780404},
        {-2.1439662893768014, -4.7621982539630316}, {-4.0036625282194649, -8.4710643458887045},
        {-6.0304604546292815, 4.787959953932484},   {-4.6912119866883364, 5.8476963473917269},
        {0.021241270135899749, 1.7690544346385926}, {3.073887480455197, 9.2113592079153506},
        {0.75324836524323635, 1.928860926090153},   {3.5021415348434646, 6.9721414798768935},
        {4.1426162960636628, 6.7328428458528062},   {0.88948222552334133, 1.4066179446596099},
        {2.104575444696319, 2.8366915129203716},    {4.4422748255678002, 5.281644146971634},
        {5.718499733909673, 5.9690802510071643},    {1.9293797977392122, 1.8103399460361511},
        {3.7904863936840938, 1.7153611015254264}};
    const std::vector<Point2D> ring = {
        {0.95841979427716062, 0.83535046413043657},  {1.5751223050186764, 1.5611630570866819},
        {1.640589563126055, 1.4020959107445479},     {3.3976930598575956, 1.3124247118089567},
        {3.8623848822572073, -4.7515851194363314},   {-0.17496527258468397, -7.5743285502682731},
        {-1.8913300542058178, -4.3368712281034112},  {-2.406191490636135, -4.34271513145098},
        {-3.7865701818469955, -7.095659195603508},   {-5.5757746177081513, 4.6090622190532651},
        {-4.7032798535313134, 5.2994602122818124},   {-0.091452875467462919, 1.3079106346053497},
        {0.32988529244602383, 1.4083711355317456},   {0.41434489577226441, 1.6142823593037823},
        {0.49918576920001073, 1.578035100580085},    {0.32532320497820733, 1.2933769528174679}};
    if (!expect_offset_rings(star, 0.42243228305327496, 1.0, {ring})) {
        return false;
    }
    const std::vector<Polygon2D> got = offset_rings(Polygon2D(star), 0.42243228305327496, 1.0);
    ASSERT_EQ(got.size(), std::size_t{1});
    ASSERT_TRUE(got[0].contains_point(Point2D{-0.579, -0.986}));
    ASSERT_TRUE(got[0].contains_point(Point2D{-0.546, -0.926}));
    return true;
}

TEST_CASE(OffsetRings_NotchCutClipped_KeepsThePentagon) {
    // Limit 1, d=2. The notch cut runs out through x=0. Clipping it to the
    // inset ends on the left side's offset, and (2.9, 8.6) stays covered.
    const std::vector<Point2D> shape = {
        {0, 0},
        {5.734375, 0},
        {5.734375, 4.40625},
        {3.484375, 4.40625},
        {3.484375, 6.5},
        {5.734375, 6.5},
        {5.734375, 13.0625},
        {2.1300356776210152, 13.0625},
        {1.65625, 10.728477697246483},
        {1.4533085405396022, 13.0625},
        {0, 13.0625},
        {0, 6.5},
        {2.125, 6.5},
        {2.125, 4.40625},
        {0, 4.40625}};
    const std::vector<std::vector<Point2D>> rings = {
        {{2, 2.40625}, {2, 2}, {3.734375, 2}, {3.734375, 2.40625}},
        {{3.734375, 8.5},
         {3.734375, 10.912404860405596},
         {3.2717655097252445, 8.6334400905367836},
         {2, 8.7057151238698616},
         {2, 8.5}}};
    if (!expect_offset_rings(shape, 2.0, 1.0, rings)) {
        return false;
    }
    int holders = 0;
    for (const Polygon2D& ring : offset_rings(Polygon2D(shape), 2.0, 1.0)) {
        if (ring.contains_point(Point2D{2.9, 8.6})) {
            ++holders;
        }
    }
    ASSERT_EQ(holders, 1);
    return true;
}

TEST_CASE(OffsetRings_ClosedNeck_SameRectanglesWhenTranslated) {
    // The neck is 1e-9 under 2*d. Base returns two rectangles. The same
    // two rectangles come back at the origin, at 1e6, and at 9.99e7.
    const std::vector<Point2D> neck = {
        {0, 0},
        {6.578125, 0},
        {6.578125, 0.796875},
        {9.046875, 0.796875},
        {9.046875, 0},
        {15.078125, 0},
        {15.078125, 2.984375},
        {9.046875, 2.984375},
        {9.046875, 2.1968749989999998},
        {6.578125, 2.1968749989999998},
        {6.578125, 2.984375},
        {0, 2.984375}};
    const std::vector<std::vector<Point2D>> lobes = {
        {{5.878125, 2.284375}, {0.7, 2.284375}, {0.7, 0.7}, {5.878125, 0.7}},
        {{9.746875, 0.7}, {14.378125, 0.7}, {14.378125, 2.284375}, {9.746875, 2.284375}}};
    if (!expect_offset_rings(neck, 0.7, 4.0, lobes)) {
        return false;
    }
    const double shifts[] = {1e6, 9.99e7};
    for (double shift : shifts) {
        std::vector<Point2D> moved = neck;
        for (Point2D& p : moved) {
            p.x += shift;
            p.y += shift;
        }
        const double slack = detail::clearance_slack(shift);
        const std::vector<Polygon2D> got = offset_rings(Polygon2D(moved), 0.7, 4.0);
        if (got.size() != lobes.size()) {
            std::cerr << "  translated rings " << got.size() << " shift " << shift << "\n";
            return false;
        }
        for (std::size_t r = 0; r < lobes.size(); ++r) {
            if (got[r].size() != lobes[r].size() || !got[r].is_simple()) {
                std::cerr << "  translated ring " << r << " n=" << got[r].size() << "\n";
                return false;
            }
            for (std::size_t i = 0; i < lobes[r].size(); ++i) {
                const Point2D want{lobes[r][i].x + shift, lobes[r][i].y + shift};
                if (!got[r][i].nearly_equals(want, slack)) {
                    std::cerr << "  shift " << shift << " ring " << r << " vertex " << i
                              << " got=(" << got[r][i].x << "," << got[r][i].y << ") want=("
                              << want.x << "," << want.y << ")\n";
                    return false;
                }
            }
        }
    }
    return true;
}

// The construction, called even where offset() already returned a ring,
// covers the same region. Symmetric-difference area is the boolean xor.
bool same_region_as_offset(const std::vector<Point2D>& pts, double distance) {
    const Polygon2D src(pts);
    const Polygon2D one = offset(src, distance, 4.0);
    detail::OffsetConstructionStats stats;
    const std::vector<Polygon2D> built =
        detail::offset_rings_by_boolean(src, distance, 4.0, &stats);
    if (one.empty() || built.size() != 1 || !built[0].is_simple()) {
        std::cerr << "  cross empty or split n=" << built.size() << "\n";
        return false;
    }
    if (stats.inset_holes != 0) {
        std::cerr << "  inset hole\n";
        return false;
    }
    const PolyBoolResult diff = polygon_boolean(one.vertices, built[0].vertices, PolygonBoolOp::Xor);
    if (diff.error != KernelError::None) {
        std::cerr << "  xor failed\n";
        return false;
    }
    // A wrong corner is on the order of d*d. Zero is the match seen on
    // these families; 1e-9 leaves no lobe for a shaved corner.
    if (diff.total_shape_area() > 1e-9) {
        std::cerr << "  xor area " << diff.total_shape_area() << "\n";
        return false;
    }
    return true;
}

TEST_CASE(OffsetRings_ConstructionMatchesOffsetWhenOffsetSucceeds) {
    const std::vector<Point2D> ell = {
        {0, 0}, {6, 0}, {6, 2}, {2, 2}, {2, 6}, {0, 6}};
    const std::vector<Point2D> uu = {
        {0, 0}, {10, 0}, {10, 8}, {6, 8}, {6, 2}, {4, 2}, {4, 8}, {0, 8}};
    const std::vector<Point2D> tee = {
        {3, 0}, {7, 0}, {7, 5}, {6, 5}, {6, 7}, {10, 7},
        {10, 11}, {0, 11}, {0, 7}, {4, 7}, {4, 5}, {3, 5}};
    const std::vector<Point2D> comb = {
        {0, 0}, {12, 0}, {12, 2}, {10, 2}, {10, 5}, {8, 5}, {8, 2},
        {6, 2}, {6, 5}, {4, 5}, {4, 2}, {2, 2}, {2, 5}, {0, 5}};
    std::vector<Point2D> star;
    for (int i = 0; i < 10; ++i) {
        const double ang = static_cast<double>(i) * PI / 5.0;
        const double radius = (i % 2 == 0) ? 10.0 : 6.0;
        star.push_back(Point2D{radius * std::cos(ang), radius * std::sin(ang)});
    }
    return same_region_as_offset(ell, 0.5) && same_region_as_offset(uu, 0.5) &&
           same_region_as_offset(tee, 0.5) && same_region_as_offset(comb, 0.5) &&
           same_region_as_offset(star, 0.5);
}

TEST_CASE(OffsetRings_Case28511_FourGonAtThreeTranslations) {
    const std::vector<Point2D> shape = {
        {1.5, 15.40625},      {6.46875, 15.40625},  {6.46875, 16.90625},
        {9.71875, 16.90625},  {9.71875, 11.921875}, {6.71875, 11.921875},
        {6.71875, 9.953125},  {6.46875, 9.953125},  {6.46875, 11.921875},
        {1.5, 11.921875}};
    const double d = 1.6249999989999999;
    const std::vector<Point2D> quad = {
        {3.1249999989999999, 13.546874999},
        {3.1249999989999999, 13.781250001},
        {8.0937500010000001, 13.781250001},
        {8.0937500010000001, 13.546874999}};
    if (!expect_offset_rings(shape, d, 4.0, {quad})) {
        return false;
    }
    const double area = Polygon2D(quad).area();
    // 4.96875 by 0.234375, reported as 1.164551.
    if (!(std::abs(area - 1.164551) < 5e-7)) {
        std::cerr << "  area " << area << "\n";
        return false;
    }
    const double shifts[] = {1e6, 9.99e7};
    for (double shift : shifts) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += shift;
            p.y += shift;
        }
        const double slack = detail::clearance_slack(shift);
        const std::vector<Polygon2D> got = offset_rings(Polygon2D(moved), d, 4.0);
        if (got.size() != 1 || got[0].size() != quad.size()) {
            std::cerr << "  28511 shift " << shift << " n=" << got.size() << "\n";
            return false;
        }
        for (std::size_t i = 0; i < quad.size(); ++i) {
            const Point2D want{quad[i].x + shift, quad[i].y + shift};
            if (!got[0][i].nearly_equals(want, slack)) {
                std::cerr << "  28511 shift " << shift << " vertex " << i << "\n";
                return false;
            }
        }
        if (!(std::abs(got[0].area() - area) < 5e-7)) {
            std::cerr << "  28511 shift area " << got[0].area() << "\n";
            return false;
        }
    }
    return true;
}

TEST_CASE(OffsetRings_ThreeDegreeNotch_TwoQuadsBothLimits) {
    // Tip at y=1, so the limit-4 cut is swallowed by the floor strip and
    // both limits are the same two quads. The figures below are the exact
    // hits; they round to (3.1425, 7), (3.2997, 1), (5.4575, 7), (5.3003, 1).
    const std::vector<Point2D> shape = {
        {0, 0}, {10, 0}, {10, 8}, {4.4833014509843085, 8}, {4.3, 1.0},
        {4.116698549015691, 8}, {0, 8}};
    const std::vector<std::vector<Point2D>> quads = {
        {{3.1425416780940103, 7}, {1, 7}, {1, 1}, {3.2996572075091324, 1}},
        {{9, 1}, {9, 7}, {5.4574583219059898, 7}, {5.3003427924908681, 1}}};
    const double shown[][2] = {
        {3.1425, 7}, {1, 7}, {1, 1}, {3.2997, 1},
        {9, 1}, {9, 7}, {5.4575, 7}, {5.3003, 1}};
    int s = 0;
    for (const std::vector<Point2D>& ring : quads) {
        for (const Point2D& p : ring) {
            if (!(std::abs(p.x - shown[s][0]) < 5e-5) || !(std::abs(p.y - shown[s][1]) < 5e-5)) {
                std::cerr << "  3deg display\n";
                return false;
            }
            ++s;
        }
    }
    return expect_offset_rings(shape, 1.0, 1.0, quads) &&
           expect_offset_rings(shape, 1.0, 4.0, quads);
}

TEST_CASE(OffsetRings_Neck13_TwoRectanglesAtThreeTranslations) {
    const std::vector<Point2D> shape = {
        {0, 0},
        {3.703125, 0},
        {3.703125, 2.546875},
        {5.78125, 2.546875},
        {5.78125, 0},
        {9.875, 0},
        {9.875, 8.09375},
        {5.78125, 8.09375},
        {5.78125, 5.5468749989999999},
        {3.703125, 5.5468749989999999},
        {3.703125, 8.09375},
        {0, 8.09375}};
    // [1.5, 2.203125] x [1.5, 6.59375] and [7.28125, 8.375] x [1.5, 6.59375].
    const std::vector<std::vector<Point2D>> lobes = {
        {{2.203125, 6.59375}, {1.5, 6.59375}, {1.5, 1.5}, {2.203125, 1.5}},
        {{7.28125, 1.5}, {8.375, 1.5}, {8.375, 6.59375}, {7.28125, 6.59375}}};
    if (!expect_offset_rings(shape, 1.5, 4.0, lobes)) {
        return false;
    }
    const double shifts[] = {1e6, 9.99e7};
    for (double shift : shifts) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += shift;
            p.y += shift;
        }
        const double slack = detail::clearance_slack(shift);
        const std::vector<Polygon2D> got = offset_rings(Polygon2D(moved), 1.5, 4.0);
        if (got.size() != lobes.size()) {
            std::cerr << "  neck13 rings " << got.size() << " shift " << shift << "\n";
            return false;
        }
        for (std::size_t r = 0; r < lobes.size(); ++r) {
            if (got[r].size() != lobes[r].size()) {
                std::cerr << "  neck13 ring " << r << " n=" << got[r].size() << "\n";
                return false;
            }
            for (std::size_t i = 0; i < lobes[r].size(); ++i) {
                const Point2D want{lobes[r][i].x + shift, lobes[r][i].y + shift};
                if (!got[r][i].nearly_equals(want, slack)) {
                    std::cerr << "  neck13 shift " << shift << " ring " << r << " vertex " << i
                              << " got=(" << got[r][i].x << "," << got[r][i].y << ")\n";
                    return false;
                }
            }
        }
    }
    return true;
}

// Eps-tie check at shifts 0, 1e6 and 9.99e7: the rings are valid, simple,
// keep the source orientation, have disjoint interiors, and their total
// area is the exact inset area within GEOMETRIC_EPS times the exact ring
// perimeter. When offset() returns a ring the list is that ring.
bool expect_eps_tie(const std::vector<Point2D>& shape, double distance, double limit,
                    double exact_area, double exact_perimeter) {
    const double shifts[] = {0.0, 1e6, 9.99e7};
    for (double shift : shifts) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += shift;
            p.y += shift;
        }
        const Polygon2D src(moved);
        const std::vector<Polygon2D> got = offset_rings(src, distance, limit);
        const Polygon2D single = offset(src, distance, limit);
        if (got.empty() || (!single.empty() && !bit_identical(single, got[0]))) {
            std::cerr << "  tie shift " << shift << " rings " << got.size() << "\n";
            return false;
        }
        double area = 0.0;
        for (const Polygon2D& ring : got) {
            if (ring.validate() != KernelError::None || !ring.is_simple() ||
                ring.is_ccw() != src.is_ccw()) {
                std::cerr << "  tie shift " << shift << " invalid ring\n";
                return false;
            }
            area += ring.area();
        }
        if (!rings_disjoint(got) ||
            std::abs(area - exact_area) > policy::GEOMETRIC_EPS * exact_perimeter) {
            std::cerr << "  tie shift " << shift << " area " << area << "\n";
            return false;
        }
    }
    return true;
}

TEST_CASE(OffsetRings_NeedleA_EpsTieAtThreeTranslations) {
    // The inset at d=0.3 (limit 4, all joins are miters) is the 12-gon of
    // the shifted-line intersections. Two of its edges, on the shifted
    // lines of the facing sides (-2.965,2.560)-(-3.119,2.715) and
    // (-3.545,2.292)-(-3.391,2.137), are 1.000000000035e-6 apart: the sides
    // are 2*d + 1.000000000035e-6 apart. That channel is exactly
    // GEOMETRIC_EPS wide, a tie in the tolerance model, decided by the
    // stored doubles of each translation: offset() returns the 12-gon at
    // shift 0, while at 1e6 and 9.99e7 offset() is empty and the boolean
    // construction resolves the channel into two rings. Exact inset area
    // and perimeter (50-digit evaluation of the 12-gon from the source
    // doubles): 2.5274715218749995 and 12.431248. The channel holds at most
    // its width times its length (about 1e-6 * 0.82) of area, so every
    // translation agrees with the exact area within eps * perimeter.
    const std::vector<Point2D> shape = {
        {0, 0},
        {-2.7545932726138753, 2.7696579147920741},
        {-2.9650872741380727, 2.5603088260734195},
        {-3.11934449740445, 2.715409669301776},
        {-2.9088504958802521, 2.9247587580204302},
        {-3.9555959394735245, 3.9772287656414185},
        {-4.8086505772294839, 3.1288140376763449},
        {-3.761905133636211, 2.0763440300553566},
        {-3.5447646621489386, 2.2923034374524067},
        {-3.3905074388825618, 2.1372025942240507},
        {-3.6076479103698338, 1.9212431868270006},
        {-0.8530546377559588, -0.84841472796507356}};
    ASSERT_EQ(offset_rings(Polygon2D(shape), 0.3, 4.0).size(), std::size_t{1});
    return expect_eps_tie(shape, 0.3, 4.0, 2.5274715218749995, 12.431248);
}

TEST_CASE(OffsetRings_NeedleB_EpsTieAtThreeTranslations) {
    // Same structure as NeedleA at d=0.5: the sides are 2*d +
    // 1.0000000001713e-6 apart, so the inset 12-gon has a channel exactly
    // GEOMETRIC_EPS wide. offset() returns the 12-gon at shift 1e6 and is
    // empty at 0 and 9.99e7, where the construction gives two rings.
    // Exact inset area and perimeter (50-digit evaluation of the 12-gon):
    // 17.797853609374999 and 28.281248.
    const std::vector<Point2D> shape = {
        {0, 0},
        {1.3975449618265201, 4.3595982148930092},
        {0.19233180344312845, 4.7459502350566547},
        {0.5119069312328105, 5.7428549463120522},
        {1.717120089616202, 5.3565029261484067},
        {3.0765068272290286, 9.5970677426825617},
        {-0.28618667640858214, 10.675037576719401},
        {-1.6455734140214089, 6.4344727601852449},
        {-0.44036120790520428, 6.0481210452873935},
        {-0.75993633569488639, 5.0512163340319951},
        {-1.9651485418110908, 5.4375680489298466},
        {-3.3626935036376109, 1.077969834036838}};
    return expect_eps_tie(shape, 0.5, 4.0, 17.797853609374999, 28.281248);
}

TEST_CASE(OffsetRings_RightAngleBite_KeepsChamfers) {
    // Moving a far notch tip must not strip Y8 chamfers from the bite at
    // (8,3)/(8,5). Both A and B keep 10-gon right rings (no global
    // right-angle switch).
    const std::vector<Point2D> A = {
        {0, 0}, {10, 0}, {10, 3}, {8, 3}, {8, 5}, {10, 5}, {10, 8},
        {4.470208490199715, 8}, {4.3, 1.5}, {4.129791509800285, 8}, {0, 8}};
    const std::vector<Point2D> B = {
        {0, 0}, {10, 0}, {10, 3}, {8, 3}, {8, 5}, {10, 5}, {10, 8},
        {4.485920043141227, 8}, {4.3, 0.9}, {4.114079956858773, 8}, {0, 8}};
    const std::vector<std::vector<Point2D>> a_rings = {
        {{3.1556346388786038, 7}, {1, 7}, {1, 1}, {3.3127501682937259, 1}},
        {{9, 1}, {9, 2}, {7.5857864376269042, 2}, {7, 2.5857864376269046},
         {7, 5.4142135623730958}, {7.5857864376269051, 6}, {9, 6}, {9, 7},
         {5.4443653611213954, 7}, {5.2872498317062746, 1}}};
    const std::vector<std::vector<Point2D>> b_rings = {
        {{3.1399230859370921, 7}, {1, 7}, {1, 1}, {3.2970386153522129, 1}},
        {{9, 1}, {9, 2}, {7.5857864376269042, 2}, {7, 2.5857864376269046},
         {7, 5.4142135623730958}, {7.5857864376269051, 6}, {9, 6}, {9, 7},
         {5.4600769140629088, 7}, {5.3029613846477872, 1}}};
    return expect_offset_rings(A, 1.0, 1.0, a_rings) &&
           expect_offset_rings(B, 1.0, 1.0, b_rings);
}

TEST_CASE(OffsetRings_ChannelNeck_ChamferTipsAndRectangles) {
    // Lobes [0,2.5625]x[0,6.4375] and [4.96875,10.640625]x[0,6.4375]
    // joined by a channel of height g = 3.718749 - 2.71875 = 0.999999,
    // inset by d = 0.5. The channel strips overlap (g < 2d), so the
    // channel is removed. Limit 1: the reflex corners of the channel have
    // miter length d*sqrt(2) > L = d, so each gets the square cut at
    // distance L from the vertex along the bisector. On the lobe side line
    // x = 2.0625 the lower cut passes y1 = 2.71875 + d*sqrt(2) - d and the
    // upper cut y2 = 3.718749 - d*sqrt(2) + d. The two cuts (slopes +1 and
    // -1) meet at x = 2.0625 + (y2 - y1)/2, y = (y1 + y2)/2, so each lobe is
    // its inset rectangle plus a right triangle of area (y2 - y1)^2 / 4:
    // y2 - y1 = 1.999999 - sqrt(2), triangle 0.08578614... Lobes:
    // 8.49609375 + 0.0857861... and 25.4033203125 + 0.0857861.... Limit 4:
    // the miter (length d*sqrt(2) < 4d) lies in the removed channel, so
    // the lobes are the inset rectangles.
    const std::vector<Point2D> shape = {
        {0, 0}, {2.5625, 0}, {2.5625, 2.71875}, {4.96875, 2.71875}, {4.96875, 0},
        {10.640625, 0}, {10.640625, 6.4375}, {4.96875, 6.4375},
        {4.96875, 3.7187489999999999}, {2.5625, 3.7187489999999999},
        {2.5625, 6.4375}, {0, 6.4375}};
    const double root2 = std::sqrt(2.0);
    const double y1 = 2.71875 + 0.5 * root2 - 0.5;
    const double y2 = 3.7187489999999999 - 0.5 * root2 + 0.5;
    const double tip = 0.5 * (y2 - y1);
    const double tri = tip * tip;
    const double rect1 = 1.5625 * 5.4375;
    const double rect2 = 4.671875 * 5.4375;
    // Perimeter of each lobe ring is below 21; 2 rings.
    const double tol = policy::GEOMETRIC_EPS * 42.0;
    const double shifts[] = {0.0, 1e6, 9.99e7};
    for (double shift : shifts) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += shift;
            p.y += shift;
        }
        const std::vector<Polygon2D> at1 = offset_rings(Polygon2D(moved), 0.5, 1.0);
        ASSERT_EQ(at1.size(), std::size_t{2});
        ASSERT_TRUE(at1[0].size() == 7 && at1[1].size() == 7);
        ASSERT_TRUE(std::abs(at1[0].area() - (rect1 + tri)) <= tol);
        ASSERT_TRUE(std::abs(at1[1].area() - (rect2 + tri)) <= tol);
        const std::vector<Polygon2D> at4 = offset_rings(Polygon2D(moved), 0.5, 4.0);
        ASSERT_EQ(at4.size(), std::size_t{2});
        ASSERT_TRUE(at4[0].size() == 4 && at4[1].size() == 4);
        ASSERT_TRUE(std::abs(at4[0].area() - rect1) <= tol);
        ASSERT_TRUE(std::abs(at4[1].area() - rect2) <= tol);
    }
    const std::vector<std::vector<Point2D>> lobes1 = {
        {{2.0625, 5.9375}, {0.5, 5.9375}, {0.5, 0.5}, {2.0625, 0.5}, {2.0625, y1},
         {2.0625 + tip, 0.5 * (y1 + y2)}, {2.0625, y2}},
        {{5.46875, 0.5}, {10.140625, 0.5}, {10.140625, 5.9375}, {5.46875, 5.9375},
         {5.46875, y2}, {5.46875 - tip, 0.5 * (y1 + y2)}, {5.46875, y1}}};
    const std::vector<std::vector<Point2D>> lobes4 = {
        {{2.0625, 5.9375}, {0.5, 5.9375}, {0.5, 0.5}, {2.0625, 0.5}},
        {{5.46875, 0.5}, {10.140625, 0.5}, {10.140625, 5.9375}, {5.46875, 5.9375}}};
    return expect_offset_rings(shape, 0.5, 1.0, lobes1) &&
           expect_offset_rings(shape, 0.5, 4.0, lobes4);
}

TEST_CASE(OffsetRings_ChannelNeckOpen_OffsetRingAtLimit1) {
    // Channel height 3.718751 - 2.71875 = 1.000001 > 2d: a channel 1e-6
    // wide stays open, so the inset at limit 1 is one 16-gon (lobes, the
    // four square cuts and the channel), which offset() returns. Area:
    // both inset rectangles 33.8994140625, plus the two cut triangles of
    // each lobe side and the channel trapezoids; offset() evaluates it to
    // 34.070990344.
    const std::vector<Point2D> shape = {
        {0, 0}, {2.5625, 0}, {2.5625, 2.71875}, {4.96875, 2.71875}, {4.96875, 0},
        {10.640625, 0}, {10.640625, 6.4375}, {4.96875, 6.4375},
        {4.96875, 3.718751}, {2.5625, 3.718751}, {2.5625, 6.4375}, {0, 6.4375}};
    const Polygon2D src(shape);
    const Polygon2D single = offset(src, 0.5, 1.0);
    ASSERT_EQ(single.size(), std::size_t{16});
    const std::vector<Polygon2D> got = offset_rings(src, 0.5, 1.0);
    ASSERT_EQ(got.size(), std::size_t{1});
    ASSERT_TRUE(bit_identical(single, got[0]));
    ASSERT_TRUE(std::abs(got[0].area() - 34.070990344) <= 1e-9);
    return true;
}

TEST_CASE(OffsetRings_Case8324_OneRing) {
    const std::vector<Point2D> shape = {
        {0, 0.234375}, {2.712890625, 0.234375}, {2.712890625, 1.41015625},
        {4.267578125, 1.41015625}, {4.267578125, 0.234375}, {7.318359375, 0.234375},
        {7.318359375, 0}, {11.404296875, 0}, {11.404296875, 0.234375},
        {11.1484375, 0.234375}, {11.1484375, 1.41015625}, {11.404296875, 1.41015625},
        {11.404296875, 6.359375}, {0, 6.359375}};
    const double d = 1.1757822561776474;
    const std::vector<std::vector<Point2D>> at1 = {
        {{9.9726552438223521, 1.1757822561776474}, {9.9726552438223521, 1.8971812069064178},
         {10.228514618822352, 2.153040581906418}, {10.228514618822352, 5.1835927438223521},
         {1.1757822561776474, 5.1835927438223521}, {1.1757822561776474, 1.4101572561776474},
         {1.5371083688223526, 1.4101572561776474}, {1.5371083688223526, 1.8971812069064182},
         {2.2258656680935816, 2.5859385061776474}, {4.7546030819064189, 2.5859385061776474},
         {5.4433603811776479, 1.8971812069064178}, {5.4433603811776479, 1.4101572561776474},
         {7.8053843319064189, 1.4101572561776474}, {8.0397593319064189, 1.1757822561776474}}};
    const std::vector<std::vector<Point2D>> at4 = {
        {{9.9726552438223521, 2.5859385061776474}, {10.228514618822352, 2.5859385061776474},
         {10.228514618822352, 5.1835927438223521}, {1.1757822561776474, 5.1835927438223521},
         {1.1757822561776474, 1.4101572561776474}, {1.5371083688223526, 1.4101572561776474},
         {1.5371083688223526, 2.5859385061776474}, {5.4433603811776479, 2.5859385061776474},
         {5.4433603811776479, 1.4101572561776474}, {8.4941416311776479, 1.4101572561776474},
         {8.4941416311776479, 1.1757822561776474}, {9.9726552438223521, 1.1757822561776474}}};
    return expect_offset_rings(shape, d, 1.0, at1) &&
           expect_offset_rings(shape, d, 4.0, at4);
}

TEST_CASE(OffsetRings_NeckWiderThanTwoD_RingsDoNotCross) {
    // Rotated channel whose neck is 2*d + 1e-6 wide (neck sweep 2766,
    // d = 0.5, limit 4). The exact inset keeps a 1e-6 wide channel between
    // the lobes. A tip of the construction lies within GEOMETRIC_EPS of
    // two nodes of the other operand and is routed back over itself;
    // reading the sides from net directions produced a 1e-6 spike of one
    // ring crossing the other ring. With winding-number sides every ring
    // validates and no two rings cross. The total area is the two lobes
    // (5.220703125 + 8.63671875, the rings of 7db3d60, which dropped the
    // channel) within GEOMETRIC_EPS times the source perimeter.
    const std::vector<Point2D> shape = {
        {0.0, 0}, {-2.0951559967331241, 0.86219370792080618},
        {-2.8800495791162031, -1.0451207166914174},
        {-5.2208445547766589, -0.081842229221275348},
        {-4.4359509723935808, 1.8254721953909483}, {-7.2969226093119159, 3.0028125689655663},
        {-9.2472642382638082, -1.7365747891617773}, {-6.3862926013454731, -2.9139151627363953},
        {-5.6013993995168585, -1.0066016628826806}, {-3.2606044238564023, -1.9698801503528227},
        {-4.0454976256850168, -3.8771936502065376}, {-1.9503416289518924, -4.7393873581273436}};
    for (const double t : {0.0, 1e6, 9.99e7}) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += t;
            p.y += t;
        }
        const Polygon2D src(moved);
        double perimeter = 0.0;
        for (std::size_t i = 0; i < src.size(); ++i) {
            perimeter += (src[(i + 1) % src.size()] - src[i]).length();
        }
        const std::vector<Polygon2D> rings = offset_rings(src, 0.5, 4.0);
        ASSERT_FALSE(rings.empty());
        double area = 0.0;
        for (const Polygon2D& ring : rings) {
            ASSERT_EQ(ring.validate(), KernelError::None);
            area += ring.area();
        }
        ASSERT_TRUE(rings_disjoint(rings));
        ASSERT_TRUE(std::abs(area - (5.220703125 + 8.63671875)) <=
                    policy::GEOMETRIC_EPS * perimeter);
    }
    return true;
}

namespace {

// Smallest angle at a ring vertex between the directions to its two
// neighbours. A needle (a spike that runs out and back) has an angle
// near 0; a straight pass-through vertex has pi.
double smallest_vertex_angle(const Polygon2D& ring) {
    double best = 4.0;
    const std::size_t n = ring.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D u = ring[(i + n - 1) % n] - ring[i];
        const Point2D v = ring[(i + 1) % n] - ring[i];
        const double ang = std::abs(std::atan2(u.x * v.y - u.y * v.x, u.x * v.x + u.y * v.y));
        best = std::min(best, ang);
    }
    return best;
}

} // namespace

TEST_CASE(OffsetRings_NeckChannel_NoDanglingNeedle) {
    // Rotated channel (neck sweep repro, d = 1.5, limit 4). Both mouths
    // of the channel between the lobes are within GEOMETRIC_EPS of
    // closing, and rounding decided them differently: one mouth stayed
    // open 1.0000001e-6 wide, the other merged, which left a 1e-6 wide
    // needle hanging into the closed channel (vertex angle 3.1e-7). A
    // part of a loop no wider than 2*GEOMETRIC_EPS that hangs on a chord
    // of at most 2*GEOMETRIC_EPS is cut at that chord, so the channel is
    // either open (one ring, shift 1e6, where offset() returns it) or
    // closed (two rings). Every shift: no needle, valid disjoint rings at
    // the construction clearance, and the area of the open channel within
    // GEOMETRIC_EPS times the source perimeter.
    const std::vector<Point2D> shape = {
        {0, 0},
        {-6.0999740039550288, 2.4200668174810498},
        {-6.4399357711726042, 1.5631657074016529},
        {-8.0230242626752197, 2.1912306671764967},
        {-7.6830624954576434, 3.0481317772558936},
        {-11.618998102771483, 4.6096510809162856},
        {-13.410999960477689, 0.092765568463871406},
        {-9.4750643531638499, -1.4687537351965203},
        {-9.1293408908672138, -0.59732980700850713},
        {-7.5462523993645991, -1.2253947667833511},
        {-7.8919758616612343, -2.0968186949713643},
        {-1.792001857706206, -4.5168855124524141}};
    const double d = 1.5;
    for (const double t : {0.0, 1e6, 9.99e7}) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += t;
            p.y += t;
        }
        const Polygon2D src(moved);
        double perimeter = 0.0;
        for (std::size_t i = 0; i < src.size(); ++i) {
            perimeter += (src[(i + 1) % src.size()] - src[i]).length();
        }
        const std::vector<Polygon2D> rings = offset_rings(src, d, 4.0);
        ASSERT_FALSE(rings.empty());
        ASSERT_TRUE(rings.size() <= std::size_t{2});
        double area = 0.0;
        for (const Polygon2D& ring : rings) {
            ASSERT_EQ(ring.validate(), KernelError::None);
            ASSERT_TRUE(smallest_vertex_angle(ring) > 1e-3);
            const double slack = clearance_slack(ring, src);
            for (const Point2D& p : ring.vertices) {
                ASSERT_TRUE(boundary_distance(src, p) >= d - policy::GEOMETRIC_EPS - slack);
            }
            area += ring.area();
        }
        ASSERT_TRUE(rings_disjoint(rings));
        ASSERT_TRUE(std::abs(area - 8.9191941573) <= policy::GEOMETRIC_EPS * perimeter);
    }
    return true;
}

TEST_CASE(OffsetRings_FoldedShortEdge_NotSimple_Empty) {
    // Short-edge sweep repro (outset d = -0.25, limit 1). The edge from
    // vertex 2 to vertex 3 is 1.76e-6 long and folds back at a convex
    // corner: the turns are -147 and -123 degrees (sum -270, that is +90
    // modulo 360), so the two neighbouring edges cross and the source is
    // valid but not simple. The construction attached no corner piece
    // there and the strip of the short edge is degenerate, so the outset
    // ring passed through the source vertex (clearance 0). The
    // construction is defined only for a simple ring; offset() is empty
    // here, and so is the list, at every shift.
    const std::vector<Point2D> shape = {
        {0.0, 0.0},
        {-1.2804916636221344, 1.6750264590526622},
        {-6.6243164011010904, -2.4101167882185202},
        {-6.6243158064497205, -2.4101151328166792},
        {-5.3438247374789558, -4.0851432472711826}};
    for (const double t : {0.0, 1e6, 9.99e7}) {
        std::vector<Point2D> moved = shape;
        for (Point2D& p : moved) {
            p.x += t;
            p.y += t;
        }
        const Polygon2D src(moved);
        ASSERT_EQ(src.validate(), KernelError::None);
        ASSERT_FALSE(src.is_simple());
        ASSERT_TRUE(offset(src, -0.25, 1.0).empty());
        ASSERT_TRUE(offset_rings(src, -0.25, 1.0).empty());
        detail::OffsetConstructionStats stats;
        const std::vector<Polygon2D> built =
            detail::offset_rings_by_boolean(src, -0.25, 1.0, &stats);
        ASSERT_TRUE(built.empty());
        ASSERT_EQ(stats.fail_reason, 2);
    }
    // The same corner without the fold is simple and keeps the clearance.
    const std::vector<Point2D> unfolded = {shape[0], shape[1], shape[2], shape[4]};
    const Polygon2D plain(unfolded);
    ASSERT_TRUE(plain.is_simple());
    const std::vector<Polygon2D> rings = offset_rings(plain, -0.25, 1.0);
    ASSERT_EQ(rings.size(), std::size_t{1});
    const double slack = clearance_slack(rings[0], plain);
    for (const Point2D& p : rings[0].vertices) {
        ASSERT_TRUE(boundary_distance(plain, p) >= 0.25 - policy::GEOMETRIC_EPS - slack);
    }
    return true;
}

TEST_CASE(OffsetRings_CollinearDisjointEdges_SourceIsSimple) {
    // Neck sweep repro (shape 106, kind 2, d = 1.5, neck 2d - 2e-6,
    // limit 1, shift 0). Two collinear edges of the source about 1.95
    // apart gave rounding-noise orientation signs, is_simple reported a
    // crossing and the construction returned empty although the region
    // exists. The source is simple, and the list holds rings that keep
    // the clearance.
    const std::vector<Point2D> shape = {
        {0.0, 0.0},
        {-6.0971101034092934, 3.625815418551297},
        {-7.103393677720887, 1.9336659184861626},
        {-7.8957493960053542, 2.4048621953463534},
        {-6.8894658216937605, 4.0970116954114877},
        {-13.671493579891322, 8.1301323702317632},
        {-17.209458845129703, 2.1807496041297427},
        {-10.42743108693214, -1.8523710706905325},
        {-9.4291328679381188, -0.17364960955340636},
        {-8.6367771496536516, -0.64484588641359697},
        {-9.6350753686476729, -2.323567347550723},
        {-3.53796526523838, -5.94938276610202}};
    const Polygon2D src(shape);
    ASSERT_TRUE(src.is_simple());
    ASSERT_TRUE(offset(src, 1.5, 1.0).empty());
    const std::vector<Polygon2D> rings = offset_rings(src, 1.5, 1.0);
    ASSERT_FALSE(rings.empty());
    for (const Polygon2D& r : rings) {
        ASSERT_TRUE(r.is_simple());
        const double slack = clearance_slack(r, src);
        for (const Point2D& q : r.vertices) {
            ASSERT_TRUE(boundary_distance(src, q) >= 1.5 - policy::GEOMETRIC_EPS - slack);
        }
    }
    return true;
}

TEST_CASE(OffsetRings_NearCollinearShortEdge_KeepsClearance) {
    // Blind offset set repro (case 12373: outset d = -0.25, limit 1,
    // shift 0). The source is simple; edge 3 is 1.47e-6 long and nearly
    // collinear with its neighbours (vertex 3 concave, vertex 4 convex).
    // The square cut of the corner at vertex 4 puts its two hits within
    // GEOMETRIC_EPS of each other and of the end of shifted line 3, and
    // the last hit lies 4e-7 from the end of shifted line 2 already in
    // the region. The boolean merged that chain transitively, moved the
    // piece corner by 1.5e-6 and lost the 1.5e-6 x 0.25 slab of edge 3:
    // the ring ran through source vertex 4 (clearance 0). Every ring
    // keeps the clearance now.
    const std::vector<Point2D> shape = {
        {0.0, 0.0},
        {-860068.47269037075, 510178.61801927077},
        {-860068.98286898877, 510177.75795079808},
        {-430034.74652509351, 255088.44894192799},
        {-430034.74652380339, 255088.4489411627},
        {-0.51017861801927078, -0.86006847269037079}};
    const Polygon2D src(shape);
    ASSERT_EQ(src.validate(), KernelError::None);
    ASSERT_TRUE(src.is_simple());
    const std::vector<Polygon2D> rings = offset_rings(src, -0.25, 1.0);
    ASSERT_EQ(rings.size(), std::size_t{1});
    ASSERT_TRUE(rings[0].is_simple());
    const double slack = clearance_slack(rings[0], src);
    for (const Point2D& q : rings[0].vertices) {
        ASSERT_TRUE(boundary_distance(src, q) >= 0.25 - policy::GEOMETRIC_EPS - slack);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Output check of the arrangement construction. Every list it builds is
// checked against the original source, and a list that fails is not
// returned (fail_reason 7).

namespace {

std::vector<Point2D> rg_variant(const std::vector<Point2D>& shape, long id, int variant,
                                double shift) {
    std::vector<Point2D> g = shape;
    const std::size_t rot = 1 + static_cast<std::size_t>(id * 7919) % (g.size() - 1);
    if (variant >= 1) {
        std::rotate(g.begin(), g.begin() + static_cast<std::ptrdiff_t>(rot), g.end());
    }
    if (variant == 2) {
        std::reverse(g.begin(), g.end());
    }
    for (Point2D& p : g) {
        p.x += shift;
        p.y += shift;
    }
    return g;
}

std::vector<Point2D> pairs_to_points(const std::vector<double>& v) {
    std::vector<Point2D> out;
    for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
        out.push_back({v[i], v[i + 1]});
    }
    return out;
}

// Smallest distance between the ring boundaries and the source boundary
// (both directions; segments are closest at an endpoint of one of them
// unless they cross, which the disjointness check below excludes).
double ring_source_distance(const std::vector<Polygon2D>& rings, const Polygon2D& src) {
    double best = 1e300;
    for (const Polygon2D& ring : rings) {
        for (const Point2D& p : ring.vertices) {
            best = std::min(best, boundary_distance(src, p));
        }
        for (const Point2D& p : src.vertices) {
            best = std::min(best, boundary_distance(ring, p));
        }
    }
    return best;
}

// Every list offset_rings returns for rg-style cases keeps the contract;
// a construction list that would not is rejected (fail_reason 7).
bool expect_contract_or_rejected(const std::vector<Point2D>& shape, long id, double d,
                                 double limit, int& rejected) {
    rejected = 0;
    for (const double shift : {0.0, 12345.678, 9.99e7}) {
        for (int variant = 0; variant < 3; ++variant) {
            const Polygon2D src(rg_variant(shape, id, variant, shift));
            if (src.validate() != KernelError::None || !offset(src, d, limit).empty()) {
                continue;
            }
            const std::vector<Polygon2D> rings = offset_rings(src, d, limit);
            detail::OffsetConstructionStats stats;
            const std::vector<Polygon2D> built =
                detail::offset_rings_by_boolean(src, d, limit, &stats);
            if (rings.size() != built.size()) {
                return false;
            }
            if (rings.empty()) {
                if (stats.fail_reason == 7) {
                    ++rejected;
                }
                continue;
            }
            if (stats.fail_reason != 0 || !rings_disjoint(rings)) {
                return false;
            }
            double slack = 0.0;
            for (const Polygon2D& ring : rings) {
                if (!ring.is_simple() || ring.validate() != KernelError::None) {
                    return false;
                }
                slack = std::max(slack, clearance_slack(ring, src));
            }
            if (!(ring_source_distance(rings, src) >= std::abs(d) - policy::GEOMETRIC_EPS - slack)) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE(OffsetRings_Check_AcceptsAndRejectsSyntheticLists) {
    // check_offset_rings on hand-made lists around a 10 x 10 square,
    // inset d = 1 (threshold 1 - GEOMETRIC_EPS).
    const Polygon2D src({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    const auto box = [](double x0, double y0, double x1, double y1) {
        return Polygon2D({{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}});
    };
    // Exact clearance 1, and clearance 1 - 0.5e-6: accepted.
    ASSERT_EQ(detail::check_offset_rings(src, 1.0, {box(1.0, 1.0, 9.0, 9.0)}), 0);
    ASSERT_EQ(detail::check_offset_rings(src, 1.0, {box(0.9999995, 1.0, 9.0, 9.0)}), 0);
    // Clearance 1 - 1.1e-6: rejected (3).
    ASSERT_EQ(detail::check_offset_rings(src, 1.0, {box(0.9999989, 1.0, 9.0, 9.0)}), 3);
    // A ring through the source: clearance 0 (3).
    ASSERT_EQ(detail::check_offset_rings(src, 1.0, {box(-1.0, 1.0, 9.0, 9.0)}), 3);
    // An inset ring outside the source, far enough away (4).
    ASSERT_EQ(detail::check_offset_rings(src, 1.0, {box(12.0, 12.0, 14.0, 14.0)}), 4);
    // A bow-tie (2).
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0, {Polygon2D({{2.0, 2.0}, {8.0, 8.0}, {8.0, 2.0}, {2.0, 8.0}})}),
              2);
    // Two rings that touch at one vertex from outside: accepted.
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0, {box(1.0, 1.0, 5.0, 5.0), box(5.0, 5.0, 9.0, 9.0)}),
              0);
    // Two rings sharing an edge piece (5), overlapping (5), nested (5),
    // and nested touching at a vertex from inside (5).
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0, {box(1.0, 1.0, 5.0, 5.0), box(5.0, 2.0, 9.0, 4.0)}),
              5);
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0, {box(1.0, 1.0, 5.0, 5.0), box(4.0, 4.0, 9.0, 9.0)}),
              5);
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0, {box(1.0, 1.0, 9.0, 9.0), box(3.0, 3.0, 6.0, 6.0)}),
              5);
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0, {box(1.0, 1.0, 9.0, 9.0), box(1.0, 1.0, 4.0, 4.0)}),
              5);
    ASSERT_EQ(detail::check_offset_rings(
                  src, 1.0,
                  {box(1.0, 1.0, 9.0, 9.0), Polygon2D({{1.0, 1.0}, {4.0, 2.0}, {2.0, 4.0}})}),
              5);
    // Outset d = -1: the ring must enclose the source.
    ASSERT_EQ(detail::check_offset_rings(src, -1.0, {box(-1.0, -1.0, 11.0, 11.0)}), 0);
    ASSERT_EQ(detail::check_offset_rings(src, -1.0, {box(12.0, 12.0, 14.0, 14.0)}), 4);
    // The same at 9.99e7.
    const double t = 9.99e7;
    const Polygon2D far({{t, t}, {t + 10.0, t}, {t + 10.0, t + 10.0}, {t, t + 10.0}});
    ASSERT_EQ(detail::check_offset_rings(far, 1.0, {box(t + 1.0, t + 1.0, t + 9.0, t + 9.0)}), 0);
    ASSERT_EQ(detail::check_offset_rings(far, 1.0, {box(t + 0.9999985, t + 1.0, t + 9.0, t + 9.0)}),
              3);
    return true;
}

TEST_CASE(OffsetRings_UnprovenClearance_ListRejected) {
    // rg 23215 (d = 0.374999, limit 4) at shift 12345.678: the old chain of
    // booleans built a ring 1.457e-6 closer than |d| to the original
    // source. The one arrangement now returns rings that pass the output
    // check. rg 10568 (d = 0.750003, limit 1) at the same shift: a sliver
    // ring still reaches a source vertex next to a GEOMETRIC_EPS-sized
    // loop of the source (clearance 0). That list is rejected:
    // offset_rings is empty, the construction reports fail_reason 7 with
    // check 3 (clearance). Every other shift and start variant of both
    // cases returns rings that keep the contract, or is rejected the same
    // way.
    const std::vector<Point2D> c23215 = pairs_to_points(
        {-0.0, 0.0, -1.1500097190715972, 4.8659508470637949, -2.731443744367331,
         4.4921976883655255, -3.0677038561882615, 5.9149901646497689, -3.0677009366177534,
         5.9149908546556009, -3.0677011896198918, 5.9149919251647871, -3.0677041091903998,
         5.9149912351589551, -3.1914476319959695, 6.4385780271910438, -1.6100136067002362,
         6.8123311858893132, -2.7600233257718334, 11.678282032953108, -6.6527840034228696,
         10.758274257695831, -5.5027742843512719, 5.8923234106320352, -3.9213402590555391,
         6.2660765693303047, -3.7752612675256394, 5.6479833647381046, -3.7752583479551309,
         5.6479840547439357, -3.775258094952993, 5.6479829842347486, -3.775261014523501,
         5.6479822942289175, -3.4613363714269001, 4.3196962305047863, -5.0427703967226334,
         3.9459430718065169, -3.8927606776510362, -0.92000777525727784});
    const std::vector<Point2D> c10568 = pairs_to_points(
        {0.0, 0.0, 2.5179088375601895, -3.1080757850696457, 3.1006730472607478,
         -2.6359678780271101, 3.3023219264095793, -2.8848807810757444, 3.302321615602001,
         -2.8848810328666281, 3.3023219932883268, -2.8848814990779958, 3.3023223040959051,
         -2.8848812472871121, 3.4154116519557718, -3.0244773511608156, 2.832647442255213,
         -3.4965852582033512, 5.3505562798154029, -6.6046610432729969, 7.6816131186176371,
         -4.7162294151028545, 5.1637042810574467, -1.6081536300332091, 4.5809400713568884,
         -2.0802615370757449, 4.3641670963270194, -1.8126796355797821, 4.3641667855194406,
         -1.8126798873706655, 4.3641664078331148, -1.8126794211592978, 4.3641667186406936,
         -1.8126791693684143, 4.2662014666618653, -1.6917520639420391, 4.8489656763624236,
         -1.2196441568995036, 2.3310568388022341, 1.8884316281701421});
    struct Case {
        const std::vector<Point2D>* shape;
        long id;
        double d;
        double limit;
        int variants;
    };
    const Case cases[] = {{&c23215, 23215, 0.37499900000000003, 4.0, 1},
                          {&c10568, 10568, 0.75000299999999998, 1.0, 3}};
    for (const Case& c : cases) {
        for (int variant = 0; variant < c.variants; ++variant) {
            const Polygon2D src(rg_variant(*c.shape, c.id, variant, 12345.678));
            ASSERT_EQ(src.validate(), KernelError::None);
            ASSERT_TRUE(offset(src, c.d, c.limit).empty());
            detail::OffsetConstructionStats stats;
            const std::vector<Polygon2D> built =
                detail::offset_rings_by_boolean(src, c.d, c.limit, &stats);
            if (c.id == 23215) {
                ASSERT_FALSE(built.empty());
                ASSERT_EQ(stats.fail_reason, 0);
                ASSERT_EQ(stats.check_failure, 0);
                ASSERT_EQ(offset_rings(src, c.d, c.limit).size(), built.size());
            } else {
                ASSERT_TRUE(offset_rings(src, c.d, c.limit).empty());
                ASSERT_TRUE(built.empty());
                ASSERT_EQ(stats.fail_reason, 7);
                ASSERT_EQ(stats.check_failure, 3);
            }
        }
        int rejected = 0;
        ASSERT_TRUE(expect_contract_or_rejected(*c.shape, c.id, c.d, c.limit, rejected));
        if (c.id == 10568) {
            ASSERT_TRUE(rejected >= c.variants);
        }
    }
    return true;
}

TEST_CASE(OffsetRings_Cases19256And33283_KeepClearance) {
    // Blind-verifier clearance cases. rg 33283 (d = 0.7499995, limit 4)
    // returned a ring 1.078e-6 closer than |d| at shift 0 when a vertex
    // could move twice in one boolean; rg 19256 (d = 0.750001, limit 1)
    // fell short by 1.33e-6 at shift 12345.678 in a rejected variant of
    // the node rule. Every shift and start variant now returns rings that
    // keep |d| - GEOMETRIC_EPS (none of them needs the output check).
    const std::vector<Point2D> c33283 = pairs_to_points(
        {0.0, 0.0, 5.0, 0.0, 5.0, 0.74999823223304707, 5.0000017677669533, 0.75, 5.4999989393398279,
         0.75, 5.5, 0.7499989393398282, 5.5, 0.0, 10.5, 0.0, 10.5, 3.0, 5.5, 3.0, 5.5, 2.25,
         5.0000014849242405, 2.25, 5.0, 2.2500014849242405, 5.0, 3.0, 0.0, 3.0});
    const std::vector<Point2D> c19256 = pairs_to_points(
        {0.0, -0.0, -4.9626645272467123, -0.60988588277412092, -4.8711816448305942,
         -1.3542855618611278, -5.2737857730764679, -1.4037635333854224, -5.2737855901107027,
         -1.4037650221847806, -5.273787674429804, -1.4037652783368513, -5.2737878573955692,
         -1.4037637895374933, -6.8562474557292781, -1.598239914970776, -6.9477303381453961,
         -0.85384023588376923, -11.910394865392108, -1.46372611865789, -11.544463335727636,
         -4.4413248350059167, -6.581798808480924, -3.8314389522317964, -6.673281690897042,
         -3.0870392731447898, -6.2088348400723694, -3.0299611498782109, -6.2088346571066042,
         -3.0299626386775693, -6.2088325727875029, -3.0299623825254987, -6.2088327557532681,
         -3.0299608937261402, -4.6882158799983582, -2.8430849200351416, -4.5967329975822402,
         -3.5874845991221482, 0.36593152966447251, -2.9775987163480271});
    int rejected = 0;
    ASSERT_TRUE(expect_contract_or_rejected(c33283, 33283, 0.74999950000000004, 4.0, rejected));
    ASSERT_EQ(rejected, 0);
    ASSERT_TRUE(expect_contract_or_rejected(c19256, 19256, 0.75000100000000003, 1.0, rejected));
    ASSERT_EQ(rejected, 0);
    for (const double shift : {0.0, 12345.678, 9.99e7}) {
        ASSERT_FALSE(offset_rings(Polygon2D(rg_variant(c33283, 33283, 0, shift)), 0.74999950000000004, 4.0).empty());
        ASSERT_FALSE(offset_rings(Polygon2D(rg_variant(c19256, 19256, 0, shift)), 0.75000100000000003, 1.0).empty());
    }
    return true;
}


TEST_CASE(Polygon_ANeckFirstPutsTheRightRectangleFirst) {
    const std::vector<Point2D> neck = {
        {4.0, 2.0}, {8.0, 2.0}, {8.0, 0.0}, {12.0, 0.0}, {12.0, 6.0}, {8.0, 6.0},
        {8.0, 4.0}, {4.0, 4.0}, {4.0, 6.0}, {0.0, 6.0}, {0.0, 0.0}, {4.0, 0.0}};
    const Polygon2D src(neck);
    ASSERT_TRUE(src.is_ccw());
    ASSERT_TRUE(offset(src, 1.0).empty());
    const std::vector<Polygon2D> rings = offset_rings(src, 1.0);
    ASSERT_EQ(rings.size(), std::size_t{2});

    ASSERT_EQ(rings[0].size(), std::size_t{4});
    ASSERT_NEAR(rings[0].vertices[0].x, 9.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[0].y, 1.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[1].x, 11.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[1].y, 1.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[2].x, 11.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[2].y, 5.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[3].x, 9.0, 1e-9);
    ASSERT_NEAR(rings[0].vertices[3].y, 5.0, 1e-9);
    ASSERT_NEAR(rings[0].area(), 8.0, 1e-9);

    ASSERT_EQ(rings[1].size(), std::size_t{4});
    ASSERT_NEAR(rings[1].vertices[0].x, 3.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[0].y, 5.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[1].x, 1.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[1].y, 5.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[2].x, 1.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[2].y, 1.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[3].x, 3.0, 1e-9);
    ASSERT_NEAR(rings[1].vertices[3].y, 1.0, 1e-9);
    ASSERT_NEAR(rings[1].area(), 8.0, 1e-9);

    CadDatabase db;
    const uint64_t id = db.add_polyline(neck, true);
    ASSERT_TRUE(id > 0);
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{2});
    const CadEntity* right = db.get_entity(copies[0]);
    const CadEntity* left = db.get_entity(copies[1]);
    ASSERT_TRUE(right != nullptr && left != nullptr);
    ASSERT_TRUE(right->is_closed() && left->is_closed());
    ASSERT_NEAR(right->points()[0].x, 9.0, 1e-9);
    ASSERT_NEAR(right->points()[0].y, 1.0, 1e-9);
    ASSERT_NEAR(left->points()[0].x, 3.0, 1e-9);
    ASSERT_NEAR(left->points()[0].y, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->points()[0].x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->points()[0].y, 2.0, 1e-9);
    return true;
}

namespace {

std::vector<Point2D> timing_chain(int n) {
    const int lobes = n / 8 > 2 ? n / 8 : 2;
    std::vector<Point2D> v;
    for (int i = 0; i < lobes; ++i) {
        const double x = 5.0 * static_cast<double>(i);
        v.push_back(Point2D{x, 0.0});
        v.push_back(Point2D{x + 4.0, 0.0});
        if (i < lobes - 1) {
            v.push_back(Point2D{x + 4.0, 1.75});
            v.push_back(Point2D{x + 5.0, 1.75});
        }
    }
    for (int i = lobes - 1; i >= 0; --i) {
        const double x = 5.0 * static_cast<double>(i);
        v.push_back(Point2D{x + 4.0, 4.0});
        v.push_back(Point2D{x, 4.0});
        if (i > 0) {
            v.push_back(Point2D{x, 2.25});
            v.push_back(Point2D{x - 1.0, 2.25});
        }
    }
    return v;
}

std::vector<Point2D> timing_star(int n) {
    std::vector<Point2D> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        const double r = (i % 2) != 0 ? 6.0 : 10.0;
        v.push_back(Point2D{r * std::cos(t), r * std::sin(t)});
    }
    return v;
}

}  // namespace

TEST_CASE(OffsetRings_Chain996InsetKeepsLobes) {
    const Polygon2D chain(timing_chain(1000));
    ASSERT_EQ(chain.size(), std::size_t{996});
    KernelError err = KernelError::None;
    const std::vector<Polygon2D> rings = offset_rings(chain, 0.5, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(rings.size(), std::size_t{125});
    return true;
}

TEST_CASE(OffsetRings_Star1000DistanceOneKeepsRing) {
    const Polygon2D star(timing_star(1000));
    ASSERT_EQ(star.size(), std::size_t{1000});
    KernelError err = KernelError::None;
    detail::OffsetConstructionStats stats;
    const std::vector<Polygon2D> rings = offset_rings(star, 1.0, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(rings.size(), std::size_t{1});
    ASSERT_EQ(rings[0].size(), std::size_t{500});
    const std::vector<Polygon2D> built =
        detail::offset_rings_by_boolean(star, 1.0, 4.0, &stats);
    ASSERT_TRUE(stats.fail_reason != 75);
    ASSERT_EQ(built.size(), std::size_t{1});
    return true;
}
