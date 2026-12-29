// Offset closure. The U notch tie closes at every placement, and a pocket
// the span-2/3 rule could not see returns the outer ring.
// Outward distance is negative. Limits 1 and 4. Both windings, quarter
// turns, and the placements 0, 1e6, 1e7, 9.9e7, and the envelope.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/offset_rings.hpp"
#include "nscad/precision.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

const double kNear = 1e-9;
const double kFar = 1e-6;

std::vector<Point2D> rot90(std::vector<Point2D> p) {
    for (Point2D& v : p) {
        const double x = v.x;
        v.x = -v.y;
        v.y = x;
    }
    return p;
}

std::vector<Point2D> pose(std::vector<Point2D> p, int turns, double dx, double dy, bool cw) {
    for (int i = 0; i < turns; ++i) {
        p = rot90(std::move(p));
    }
    for (Point2D& v : p) {
        v.x += dx;
        v.y += dy;
    }
    if (cw) {
        std::reverse(p.begin(), p.end());
    }
    return p;
}

bool ring_match(const Polygon2D& got, const std::vector<Point2D>& want, double tol) {
    if (got.size() != want.size() || want.empty()) {
        return false;
    }
    const std::size_t n = want.size();
    for (int flip = 0; flip < 2; ++flip) {
        for (std::size_t s = 0; s < n; ++s) {
            bool same = true;
            for (std::size_t i = 0; i < n; ++i) {
                const std::size_t j = flip == 0 ? (s + i) % n : (s + n - i) % n;
                if (!got[i].nearly_equals(want[j], tol)) {
                    same = false;
                    break;
                }
            }
            if (same) {
                return true;
            }
        }
    }
    return false;
}

double min_clearance(const Polygon2D& result, const Polygon2D& src) {
    double best = 1e300;
    const std::size_t n = result.size();
    const std::size_t s = src.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D a = result[i];
        const Point2D b = result[(i + 1) % n];
        for (int k = 0; k <= 8; ++k) {
            const Point2D p = a + (b - a) * (static_cast<double>(k) / 8.0);
            for (std::size_t j = 0; j < s; ++j) {
                best = std::min(best, Geometry::distance_to_segment(p, src[j], src[(j + 1) % s]));
            }
        }
    }
    return best;
}

double place_tol(double dx) {
    return std::abs(dx) < 1.0 ? kNear : kFar;
}

double clearance_slack(const Polygon2D& result, const Polygon2D& src) {
    double magnitude = 1.0;
    for (const Point2D& p : result.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    for (const Point2D& p : src.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    return std::max(policy::ANGLE_EPS, 64.0 * std::numeric_limits<double>::epsilon() * magnitude);
}

// Sharp square of the 10 by 10 block, or the limit-1 chamfer.
// k = m*(sqrt(2)-1) is the hit's inset coordinate. Leg from the sharp
// corner to a hit is m*(2-sqrt(2)).
std::vector<Point2D> square_out(double m, bool chamfer) {
    const double lo = -m;
    const double hi = 10.0 + m;
    if (!chamfer) {
        return {{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}};
    }
    const double k = m * (std::sqrt(2.0) - 1.0);
    return {{lo, -k}, {-k, lo}, {10.0 + k, lo}, {hi, -k},
            {hi, 10.0 + k}, {10.0 + k, hi}, {-k, hi}, {lo, 10.0 + k}};
}

// Plain L, outward m. Limit 1 chamfers each convex corner and leaves the
// reflex corner (2+m, 2+m) sharp.
std::vector<Point2D> l_out(double m, bool chamfer) {
    if (!chamfer) {
        return {{-m, -m}, {6.0 + m, -m}, {6.0 + m, 2.0 + m},
                {2.0 + m, 2.0 + m}, {2.0 + m, 6.0 + m}, {-m, 6.0 + m}};
    }
    const double k = m * (std::sqrt(2.0) - 1.0);
    return {{-m, -k}, {-k, -m}, {6.0 + k, -m}, {6.0 + m, -k},
            {6.0 + m, 2.0 + k}, {6.0 + k, 2.0 + m}, {2.0 + m, 2.0 + m},
            {2.0 + m, 6.0 + k}, {2.0 + k, 6.0 + m}, {-k, 6.0 + m}, {-m, 6.0 + k}};
}

const std::vector<Point2D> kU = {
    {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {7.0, 10.0},
    {7.0, 3.0}, {3.0, 3.0}, {3.0, 10.0}, {0.0, 10.0}};
const std::vector<Point2D> kJog = {
    {0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.2, 2.0},
    {2.2, 1.8}, {2.0, 1.8}, {2.0, 6.0}, {0.0, 6.0}};
const std::vector<Point2D> kStep = {
    {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {7.0, 10.0}, {7.0, 4.0},
    {5.0, 4.0}, {5.0, 3.0}, {3.0, 3.0}, {3.0, 10.0}, {0.0, 10.0}};
// 10 by 4 with a 2 by 0.2 bite. Wider than 2*|d| at d = 0.5, so the
// cap stays. Closing it would be the wrong ring.
const std::vector<Point2D> kBite = {
    {0.0, 0.0}, {10.0, 0.0}, {10.0, 4.0}, {6.0, 4.0},
    {6.0, 3.8}, {4.0, 3.8}, {4.0, 4.0}, {0.0, 4.0}};

const double kOrigins[] = {0.0, 1e6, 1e7, 9.9e7, policy::MAX_COORDINATE - 30.0};

bool expect_ring(const std::vector<Point2D>& local, double distance, double limit,
                 const std::vector<Point2D>& expect_local) {
    for (double origin : kOrigins) {
        const double tol = place_tol(origin);
        for (int turns = 0; turns < 4; ++turns) {
            for (int wind = 0; wind < 2; ++wind) {
                const bool cw = wind == 1;
                const std::vector<Point2D> src_pts = pose(local, turns, origin, origin, cw);
                const Polygon2D src(src_pts);
                const Polygon2D got = offset(src, distance, limit);
                if (got.size() < 3 || !got.is_simple() || got.is_ccw() == cw) {
                    std::cerr << "  ring n=" << got.size() << " d=" << distance
                              << " lim=" << limit << " turn=" << turns
                              << " off=" << origin << (cw ? " CW" : " CCW") << "\n";
                    return false;
                }
                const std::vector<Point2D> want = pose(expect_local, turns, origin, origin, false);
                if (!ring_match(got, want, tol)) {
                    std::cerr << "  vertices d=" << distance << " lim=" << limit
                              << " turn=" << turns << " off=" << origin
                              << (cw ? " CW" : " CCW") << " n=" << got.size() << "\n";
                    return false;
                }
                const double slack = clearance_slack(got, src);
                const double clear = min_clearance(got, src);
                if (clear < std::abs(distance) - slack) {
                    std::cerr << "  clearance " << clear << " d=" << distance << "\n";
                    return false;
                }
            }
        }
    }
    return true;
}

bool expect_rings(const std::vector<Point2D>& local, double distance, double limit,
                  const std::vector<std::vector<Point2D>>& expect_local) {
    for (double origin : kOrigins) {
        const double tol = place_tol(origin);
        for (int turns = 0; turns < 4; ++turns) {
            for (int wind = 0; wind < 2; ++wind) {
                const bool cw = wind == 1;
                const Polygon2D src(pose(local, turns, origin, origin, cw));
                const std::vector<Polygon2D> got = offset_rings(src, distance, limit);
                const Polygon2D single = offset(src, distance, limit);
                if (got.size() != expect_local.size()) {
                    std::cerr << "  rings n=" << got.size() << " d=" << distance
                              << " off=" << origin << "\n";
                    return false;
                }
                if (expect_local.size() == 1) {
                    if (single.size() < 3 || !ring_match(single, got[0].vertices, tol)) {
                        std::cerr << "  rings differ from offset d=" << distance << "\n";
                        return false;
                    }
                } else if (!single.empty()) {
                    std::cerr << "  offset kept a split d=" << distance << "\n";
                    return false;
                }
                for (std::size_t r = 0; r < got.size(); ++r) {
                    if (got[r].size() < 3 || !got[r].is_simple() || got[r].is_ccw() == cw) {
                        std::cerr << "  ring " << r << " n=" << got[r].size() << "\n";
                        return false;
                    }
                    const std::vector<Point2D> want =
                        pose(expect_local[r], turns, origin, origin, false);
                    if (!ring_match(got[r], want, tol)) {
                        std::cerr << "  ring " << r << " vertices off=" << origin
                                  << " turn=" << turns << (cw ? " CW" : " CCW") << "\n";
                        return false;
                    }
                    const double clear = min_clearance(got[r], src);
                    if (clear < std::abs(distance) - clearance_slack(got[r], src)) {
                        std::cerr << "  ring " << r << " clearance " << clear << "\n";
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE(ConcaveOrtho_OffsetClosure_UTie_SameSquareEverywhere) {
    // Notch width 4. Distance 2 - 0.5*eps leaves a gap of eps. The snap
    // closes it. The ring is the square of that distance, not the open
    // 8-vertex notch, at every placement and at both limits.
    const double e = policy::GEOMETRIC_EPS;
    const double m = 2.0 - 0.5 * e;
    if (!expect_ring(kU, -m, 4.0, square_out(m, false))) {
        return false;
    }
    return expect_ring(kU, -m, 1.0, square_out(m, true));
}

TEST_CASE(ConcaveOrtho_OffsetClosure_UTwoEps_NotchStaysOpen) {
    // Gap left is 2*eps, above the snap. Eight vertices, both windings,
    // every turn and placement. Area 72 + 54*d + 4*d*d.
    const double e = policy::GEOMETRIC_EPS;
    const double d = 2.0 - e;
    const double area = 72.0 + 54.0 * d + 4.0 * d * d;
    for (double origin : kOrigins) {
        const double area_tol = place_tol(origin);
        for (int turns = 0; turns < 4; ++turns) {
            for (int wind = 0; wind < 2; ++wind) {
                const bool cw = wind == 1;
                const Polygon2D src(pose(kU, turns, origin, origin, cw));
                const Polygon2D got = offset(src, -d, 4.0);
                if (got.size() != 8 || !got.is_simple() || got.is_ccw() == cw) {
                    std::cerr << "  open n=" << got.size() << " off=" << origin << "\n";
                    return false;
                }
                if (std::abs(got.area() - area) > area_tol) {
                    std::cerr << "  open area " << got.area() << " vs " << area << "\n";
                    return false;
                }
                const double clear = min_clearance(got, src);
                if (clear < d - clearance_slack(got, src)) {
                    std::cerr << "  open clearance " << clear << "\n";
                    return false;
                }
            }
        }
    }
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetClosure_Jog_OuterRingIsL) {
    // The 0.2 bite cannot hold a disk of radius 0.1 or 0.5. The outer
    // ring is the plain L at that distance. 0.09 leaves the bite (n=8).
    for (double m : {0.1, 0.5}) {
        for (double lim : {4.0, 1.0}) {
            if (!expect_ring(kJog, -m, lim, l_out(m, lim < 2.0))) {
                return false;
            }
        }
    }
    for (double origin : kOrigins) {
        for (int turns = 0; turns < 4; ++turns) {
            for (int wind = 0; wind < 2; ++wind) {
                const bool cw = wind == 1;
                const Polygon2D src(pose(kJog, turns, origin, origin, cw));
                const Polygon2D got = offset(src, -0.09, 4.0);
                if (got.size() != 8 || !got.is_simple() || got.is_ccw() == cw) {
                    std::cerr << "  jog 0.09 n=" << got.size() << "\n";
                    return false;
                }
                if (min_clearance(got, src) < 0.09 - clearance_slack(got, src)) {
                    std::cerr << "  jog 0.09 clearance\n";
                    return false;
                }
            }
        }
    }
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetClosure_SteppedU_OuterSquare) {
    // Outward 2 and 3 fill the stepped notch. The ring is [-m, 10+m]^2.
    // Outward 0.5 leaves the step (n=10).
    for (double m : {2.0, 3.0}) {
        if (!expect_ring(kStep, -m, 4.0, square_out(m, false))) {
            return false;
        }
        if (!expect_ring(kStep, -m, 1.0, square_out(m, true))) {
            return false;
        }
    }
    for (double origin : kOrigins) {
        for (int turns = 0; turns < 4; ++turns) {
            for (int wind = 0; wind < 2; ++wind) {
                const bool cw = wind == 1;
                const Polygon2D src(pose(kStep, turns, origin, origin, cw));
                const Polygon2D got = offset(src, -0.5, 4.0);
                if (got.size() != 10 || !got.is_simple() || got.is_ccw() == cw) {
                    std::cerr << "  step 0.5 n=" << got.size() << "\n";
                    return false;
                }
                if (min_clearance(got, src) < 0.5 - clearance_slack(got, src)) {
                    std::cerr << "  step 0.5 clearance\n";
                    return false;
                }
            }
        }
    }
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetClosure_WideBite_CapStays) {
    // Mouth width 2, outward 0.5, remaining gap 1. The cap is
    // (4.5, 4.3)-(5.5, 4.3), not the filled rectangle.
    const std::vector<Point2D> cap = {
        {-0.5, -0.5}, {10.5, -0.5}, {10.5, 4.5}, {5.5, 4.5},
        {5.5, 4.3}, {4.5, 4.3}, {4.5, 4.5}, {-0.5, 4.5}};
    return expect_ring(kBite, -0.5, 4.0, cap);
}

// Origins named by the follow-up. Both windings, no extra turns.
bool expect_placed(const std::vector<Point2D>& local, double distance, double limit,
                   const std::vector<Point2D>& expect_local) {
    const double origins[] = {0.0, 9.9e7};
    for (double origin : origins) {
        const double tol = place_tol(origin);
        for (int wind = 0; wind < 2; ++wind) {
            const bool cw = wind == 1;
            const std::vector<Point2D> src_pts = pose(local, 0, origin, origin, cw);
            const Polygon2D src(src_pts);
            const Polygon2D got = offset(src, distance, limit);
            if (got.size() < 3 || !got.is_simple() || got.is_ccw() == cw) {
                std::cerr << "  placed n=" << got.size() << " d=" << distance
                          << " lim=" << limit << " off=" << origin
                          << (cw ? " CW" : " CCW") << "\n";
                return false;
            }
            const std::vector<Point2D> want = pose(expect_local, 0, origin, origin, false);
            if (!ring_match(got, want, tol)) {
                std::cerr << "  placed vertices d=" << distance << " lim=" << limit
                          << " off=" << origin << " n=" << got.size() << "\n";
                return false;
            }
            const double clear = min_clearance(got, src);
            if (clear < std::abs(distance) - clearance_slack(got, src)) {
                std::cerr << "  placed clearance " << clear << "\n";
                return false;
            }
        }
    }
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetClosure_SlotAndStep_KeepHeadRing) {
    // A slot and a step in one ring. Closing only the slot deletes the
    // step's edge and the ring comes back empty. The collapse pass keeps
    // the ring HEAD returns.
    const std::vector<Point2D> both = {
        {0, 0}, {4, 0}, {4, 2}, {2, 2}, {2, 3}, {4, 3},
        {4, 4}, {6, 4}, {6, 3}, {8, 3}, {8, 6}, {0, 6}};
    const std::vector<Point2D> out2 = {
        {-2, -2}, {6, -2}, {6, 1}, {10, 1}, {10, 8}, {-2, 8}};
    const std::vector<Point2D> out3 = {
        {-3, -3}, {7, -3}, {7, 0}, {11, 0}, {11, 9}, {-3, 9}};
    const std::vector<Point2D> lim1_d3 = {
        {-3, -1.2426406871192848}, {-1.2426406871192848, -3},
        {5.2426406871192848, -3}, {8.2426406871192839, 0},
        {9.2426406871192839, 0}, {11, 1.7573593128807155},
        {11, 7.2426406871192848}, {9.2426406871192839, 9},
        {-1.2426406871192839, 9}, {-3, 7.2426406871192848}};
    const std::vector<Point2D> lim1_d1 = {
        {-1, -0.41421356237309581}, {-0.4142135623730952, -1},
        {4.4142135623730949, -1}, {5, -0.4142135623730952},
        {5, 2.4142135623730954}, {5.4142135623730949, 2},
        {8.4142135623730958, 2}, {9, 2.5857864376269051},
        {9, 6.4142135623730949}, {8.4142135623730958, 7},
        {-0.41421356237309404, 7}, {-1, 6.4142135623730949}};
    if (!expect_placed(both, -2.0, 4.0, out2) || !expect_placed(both, -2.0, 2.0, out2)) {
        return false;
    }
    if (!expect_placed(both, -3.0, 4.0, out3)) {
        return false;
    }
    if (!expect_placed(both, -3.0, 1.0, lim1_d3)) {
        return false;
    }
    return expect_placed(both, -1.0, 1.0, lim1_d1);
}

TEST_CASE(ConcaveOrtho_OffsetClosure_FarU_ChordOrPlacedSquare) {
    // Chord separation at the origin is 1.000000000001e-6, inside the
    // snap, so the mouth closes. At 9.9e7 the edge-vector sum is
    // 1.002980232e-6, over the snap, and the placed edges are
    // 9.983778e-7 apart, so the open ring is not simple. The closed
    // square is the fallback. Limit 1 is the same square, chamfered.
    const std::vector<Point2D> uu = {
        {0, 0}, {6.2, 0}, {6.2, 13.421875}, {3.2, 13.421875},
        {3.2, 9.484375}, {3, 9.484375}, {3, 13.421875}, {0, 13.421875}};
    const double m = 0.099999500000000088;
    const double w = 6.2;
    const double h = 13.421875;
    const double k = m * (std::sqrt(2.0) - 1.0);
    const std::vector<Point2D> sharp = {
        {-m, -m}, {w + m, -m}, {w + m, h + m}, {-m, h + m}};
    const std::vector<Point2D> chamfer = {
        {-m, -k}, {-k, -m}, {w + k, -m}, {w + m, -k},
        {w + m, h + k}, {w + k, h + m}, {-k, h + m}, {-m, h + k}};
    if (!expect_placed(uu, -m, 4.0, sharp)) {
        return false;
    }
    return expect_placed(uu, -m, 1.0, chamfer);
}

TEST_CASE(ConcaveOrtho_OffsetClosure_ClosedMouthLimit1_FlatCap) {
    // A 0.2-deep bite, outward 2. The mouth has closed and the floor
    // has flipped. Limit 1 fills it flat: the ring is the solid
    // rectangle's chamfer, with no dip where the edge tops were.
    const std::vector<Point2D> box = {{0, 0}, {10, 0}, {10, 4}, {0, 4}};
    const double origins[] = {0.0, 9.9e7};
    for (double origin : origins) {
        const double tol = place_tol(origin);
        for (int wind = 0; wind < 2; ++wind) {
            const bool cw = wind == 1;
            const Polygon2D bite(pose(kBite, 0, origin, origin, cw));
            const Polygon2D solid(pose(box, 0, origin, origin, cw));
            const Polygon2D got = offset(bite, -2.0, 1.0);
            const Polygon2D want = offset(solid, -2.0, 1.0);
            if (got.size() != want.size() || !got.is_simple() || got.is_ccw() == cw) {
                std::cerr << "  flat n=" << got.size() << " off=" << origin << "\n";
                return false;
            }
            if (!ring_match(got, want.vertices, tol)) {
                std::cerr << "  flat dip off=" << origin << "\n";
                return false;
            }
            if (min_clearance(got, bite) < 2.0 - clearance_slack(got, bite)) {
                std::cerr << "  flat clearance\n";
                return false;
            }
        }
    }
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetClosure_UnevenC_SteppedRing) {
    // Mouth height 6. Outward 3 and 4 close to the step. The long tip
    // stays 3 past the short tip. Outward 2 and 0.5 leave that mouth
    // open. The equal-tip neighbour at -3 is the outer rectangle.
    const std::vector<Point2D> uneven = {
        {0, 0}, {10, 0}, {10, 2}, {3, 2}, {3, 8}, {7, 8}, {7, 10}, {0, 10}};
    const std::vector<Point2D> step3 = {
        {-3, -3}, {13, -3}, {13, 5}, {10, 5}, {10, 13}, {-3, 13}};
    const std::vector<Point2D> step4 = {
        {-4, -4}, {14, -4}, {14, 6}, {11, 6}, {11, 14}, {-4, 14}};
    const std::vector<Point2D> open2 = {
        {-2, -2}, {12, -2}, {12, 4}, {5, 4}, {5, 6}, {9, 6}, {9, 12}, {-2, 12}};
    const std::vector<Point2D> open05 = {
        {-0.5, -0.5}, {10.5, -0.5}, {10.5, 2.5}, {3.5, 2.5},
        {3.5, 7.5}, {7.5, 7.5}, {7.5, 10.5}, {-0.5, 10.5}};
    const std::vector<Point2D> even = {
        {0, 0}, {8, 0}, {8, 2}, {2, 2}, {2, 8}, {8, 8}, {8, 10}, {0, 10}};
    const std::vector<Point2D> rect = {
        {-3, -3}, {11, -3}, {11, 13}, {-3, 13}};
    if (!expect_ring(uneven, -3.0, 4.0, step3) ||
        !expect_ring(uneven, -4.0, 4.0, step4) ||
        !expect_ring(uneven, -2.0, 4.0, open2) ||
        !expect_ring(uneven, -0.5, 4.0, open05)) {
        return false;
    }
    return expect_ring(even, -3.0, 4.0, rect);
}

TEST_CASE(ConcaveOrtho_OffsetRings_Strip_TwoRectangles) {
    // Height-2 neck. Inset 1 and 1.5 leave two rectangles at limit 4:
    // a right angle's miter is |d|*sqrt(2), inside the limit. Limit 1
    // square-cuts those reflex corners. Inset 2 leaves none. Inset 0.5
    // is still one ring, the same one offset returns.
    const std::vector<Point2D> strip = {
        {0, 0}, {4, 0}, {4, 2}, {8, 2}, {8, 0}, {12, 0},
        {12, 6}, {8, 6}, {8, 4}, {4, 4}, {4, 6}, {0, 6}};
    const std::vector<std::vector<Point2D>> at1 = {
        {{1, 1}, {3, 1}, {3, 5}, {1, 5}},
        {{9, 1}, {11, 1}, {11, 5}, {9, 5}}};
    const double s2 = std::sqrt(2.0);
    const std::vector<std::vector<Point2D>> at1_cut = {
        {{3, 5}, {1, 5}, {1, 1}, {3, 1}, {3, 1.0 + s2}, {5.0 - s2, 3}, {3, 5.0 - s2}},
        {{9, 1}, {11, 1}, {11, 5}, {9, 5}, {9, 5.0 - s2}, {7.0 + s2, 3}, {9, 1.0 + s2}}};
    const std::vector<std::vector<Point2D>> at15 = {
        {{1.5, 1.5}, {2.5, 1.5}, {2.5, 4.5}, {1.5, 4.5}},
        {{9.5, 1.5}, {10.5, 1.5}, {10.5, 4.5}, {9.5, 4.5}}};
    const std::vector<Point2D> open05 = {
        {0.5, 0.5}, {3.5, 0.5}, {3.5, 2.5}, {8.5, 2.5}, {8.5, 0.5}, {11.5, 0.5},
        {11.5, 5.5}, {8.5, 5.5}, {8.5, 3.5}, {3.5, 3.5}, {3.5, 5.5}, {0.5, 5.5}};
    if (!expect_rings(strip, 1.0, 4.0, at1) || !expect_rings(strip, 1.0, 1.0, at1_cut) ||
        !expect_rings(strip, 1.5, 4.0, at15) || !expect_rings(strip, 2.0, 4.0, {})) {
        return false;
    }
    return expect_rings(strip, 0.5, 4.0, {open05});
}
