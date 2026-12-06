// Placement locks for the L, U and T rings. Expected area, perimeter and
// centroid are the exact shoelace values of the integer vertices (derived
// below, not copied from a run). A rigid pose is a 90-degree turn, then a
// translation. Rotating by swapping and negating preserves area, perimeter
// and distances; these origins are exact doubles, and so are the vertices,
// so every edge vector stays an exact integer.
//
// Not locked here: the offset notch tie, jog and stepped-U offsets, and the
// 2*eps boolean strips. Those are fixed on other branches.
#include "test_framework.h"

#include "kernel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

// L: rectangle (0,0)-(6,6) minus (2,2)-(6,6).
//   area 36-16 = 20, perimeter 24.
//   centroid (36*(3,3) - 16*(4,4)) / 20 = (2.2, 2.2).
// U: square (0,0)-(10,10) minus pocket (3,3)-(7,10).
//   area 100-28 = 72, perimeter 54.
//   centroid (100*(5,5) - 28*(5, 6.5)) / 72 = (5, 53/12).
// T: bar (0,4)-(6,6) plus stem (2,0)-(4,4).
//   area 12+8 = 20, perimeter 24.
//   centroid x = 3, y = (12*5 + 8*2) / 20 = 3.8.
struct Spec {
    const char* name;
    int n;
    Point2D v[8];
    double area;
    double peri;
    double cx;
    double cy;
    Point2D interior;
    Point2D notch;
    Point2D material;
    double hx0, hy0, hx1, hy1;
    double cut;          // 0.5 * bottom-edge length; kink triangle area = cut * height
    bool trim_bottom;
};

// 0.2 mm kink. 2e-4 > 5e-5 and 2e-4 < 1e-3, so Douglas-Peucker (keep when
// the distance to the chord exceeds epsilon) keeps it at 5e-5. A collinear
// vertex has distance 0, so 1e-3 drops it. On these three rings the first
// split is the far corner, and the next chord is the bottom edge itself,
// which is the chord that distance is measured against.
constexpr double kKink = 2e-4;

const Spec kSpec[] = {
    {"L", 6,
     {{0, 0}, {6, 0}, {6, 2}, {2, 2}, {2, 6}, {0, 6}},
     20.0, 24.0, 11.0 / 5.0, 11.0 / 5.0,
     {1, 1}, {4, 4}, {4, 0.5},
     0.5, 0.5, 1.5, 1.5, 3.0, true},
    {"U", 8,
     {{0, 0}, {10, 0}, {10, 10}, {7, 10}, {7, 3}, {3, 3}, {3, 10}, {0, 10}},
     72.0, 54.0, 5.0, 53.0 / 12.0,
     {1, 1}, {5, 5}, {8, 1},
     0.5, 0.5, 1.5, 1.5, 5.0, false},
    {"T", 8,
     {{2, 0}, {4, 0}, {4, 4}, {6, 4}, {6, 6}, {0, 6}, {0, 4}, {2, 4}},
     20.0, 24.0, 3.0, 19.0 / 5.0,
     {3, 3}, {1, 1}, {3, 5},
     2.5, 0.5, 3.5, 1.5, 1.0, false},
};

// Four ulps of the larger coordinate. The local centroid is exact up to one
// division; adding it to the origin rounds by at most half an ulp, and four
// ulps covers that. Area and perimeter of these integer edges do not round
// at all (axis-aligned hypot of an integer is the integer).
double metric_tol(double ox, double oy) {
    const double mag = std::max(std::max(std::fabs(ox), std::fabs(oy)), 1.0);
    const double ulp = std::ldexp(std::numeric_limits<double>::epsilon(), std::ilogb(mag));
    return 4.0 * ulp;
}

// The kept kink cuts a triangle of area cut*2e-4. Rebuilding the height as
// (origin + 2e-4) - origin loses at most ~1 ulp of the origin; three times
// that, times the longest base, is under 1e-7 at 1e8. 1e-6 is below a tenth
// of the smallest such triangle (T, area 2e-4) and above that rounding.
constexpr double kKinkTol = 1e-6;

Point2D placed(Point2D p, int quarter, double ox, double oy) {
    for (int i = 0; i < quarter; ++i) {
        p = Point2D{-p.y, p.x};
    }
    return Point2D{p.x + ox, p.y + oy};
}

std::vector<Point2D> ring_of(const Spec& s, int quarter, double ox, double oy, bool cw,
                             bool extra, Point2D bonus) {
    std::vector<Point2D> r;
    r.push_back(placed(s.v[0], quarter, ox, oy));
    if (extra) {
        r.push_back(placed(bonus, quarter, ox, oy));
    }
    for (int i = 1; i < s.n; ++i) {
        r.push_back(placed(s.v[i], quarter, ox, oy));
    }
    if (cw) {
        std::reverse(r.begin(), r.end());
    }
    return r;
}

double chain_dist(const std::vector<Point2D>& pts, Point2D p) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const double d = Geometry::distance_to_segment(p, pts[i], pts[i + 1]);
        if (d < best) {
            best = d;
        }
    }
    return best;
}

Point2D bottom_mid(const Spec& s) {
    return Point2D{(s.v[0].x + s.v[1].x) * 0.5, s.v[0].y};
}

} // namespace

TEST_CASE(ConcaveOrtho_PlacementLocks) {
    // (t, t) origins, so the envelope corner is included. 9.9e7 is 99000000,
    // an exact double. Every vertex of these rings stays inside the envelope
    // after a quadrant turn (the rings span at most 10).
    const double origins[][2] = {
        {0.0, 0.0},
        {1e7, 1e7},
        {99000000.0, 99000000.0},
        {policy::MAX_COORDINATE - 10.0, policy::MAX_COORDINATE - 10.0},
    };
    // ANSI31 spacing is 3.175, at 45 degrees. These origins are shifts
    // (t, t), and the scan coordinate is proportional to y - x, so an
    // exact shift adds nothing. Multiplying a coordinate near 1e8 by
    // sin(pi/4) rounds by about one ulp (2^-26). That can include or
    // exclude a single scanline that sits within an ulp of the boundary.
    // One scanline meets one of these rings in at most two chords (the
    // unit hole splits a chord), so the counts of one turn differ by at
    // most 2. A quadrant turn changes the projected height, so each turn
    // is tracked on its own.
    std::size_t ansi_lo[3][4] = {};
    std::size_t ansi_hi[3][4] = {};
    bool ansi_set[3][4] = {};

    const double eps = policy::GEOMETRIC_EPS;
    for (int si = 0; si < 3; ++si) {
        const Spec& s = kSpec[si];
        for (int quarter = 0; quarter < 4; ++quarter) {
            for (int wind = 0; wind < 2; ++wind) {
                const bool cw = wind == 1;
                for (const auto& org : origins) {
                    const double ox = org[0];
                    const double oy = org[1];
                    const double tol = metric_tol(ox, oy);
                    const auto ring = ring_of(s, quarter, ox, oy, cw, false, {});
                    Polygon2D poly(ring);

                    ASSERT_NEAR(poly.area(), s.area, tol);
                    ASSERT_NEAR(poly.perimeter(), s.peri, tol);
                    const Point2D c = placed({s.cx, s.cy}, quarter, ox, oy);
                    const Point2D got = poly.centroid();
                    ASSERT_NEAR(got.x, c.x, tol);
                    ASSERT_NEAR(got.y, c.y, tol);

                    // Closed band: a point within GEOMETRIC_EPS of an edge is
                    // inside, including the boundary itself. 0.5*eps is in
                    // that band; 2*eps is not. The notch is a full unit away.
                    ASSERT_TRUE(poly.contains_point(placed(s.interior, quarter, ox, oy)));
                    ASSERT_FALSE(poly.contains_point(placed(s.notch, quarter, ox, oy)));
                    const Point2D mid = bottom_mid(s);
                    ASSERT_TRUE(poly.contains_point(placed(mid, quarter, ox, oy)));
                    ASSERT_TRUE(poly.contains_point(
                        placed({mid.x, mid.y - 0.5 * eps}, quarter, ox, oy)));
                    ASSERT_FALSE(poly.contains_point(
                        placed({mid.x, mid.y - 2.0 * eps}, quarter, ox, oy)));

                    // Unit hole in material. Area is the ring area minus 1.
                    // Hole is clockwise while the outer is counter-clockwise;
                    // a reversed winding reverses both, then ensure_winding
                    // restores the convention. The hole center is outside the
                    // material, the notch is outside, the material point is in.
                    Region reg;
                    reg.outer = Polygon2D(ring);
                    const Point2D hole_cw[4] = {
                        {s.hx0, s.hy0}, {s.hx0, s.hy1}, {s.hx1, s.hy1}, {s.hx1, s.hy0},
                    };
                    std::vector<Point2D> hole;
                    for (const Point2D& h : hole_cw) {
                        hole.push_back(placed(h, quarter, ox, oy));
                    }
                    if (cw) {
                        std::reverse(hole.begin(), hole.end());
                    }
                    reg.holes.push_back(Polygon2D(std::move(hole)));
                    ensure_winding(reg);
                    ASSERT_EQ(validate(reg), KernelError::None);
                    ASSERT_NEAR(reg.area(), s.area - 1.0, tol);
                    const Point2D hole_pt{(s.hx0 + s.hx1) * 0.5, (s.hy0 + s.hy1) * 0.5};
                    ASSERT_TRUE(is_point_inside(reg, placed(s.material, quarter, ox, oy)));
                    ASSERT_FALSE(is_point_inside(reg, placed(hole_pt, quarter, ox, oy)));
                    ASSERT_FALSE(is_point_inside(reg, placed(s.notch, quarter, ox, oy)));
                    const auto parts = decompose_into_simple_regions(reg);
                    ASSERT_EQ(parts.size(), std::size_t{1});
                    ASSERT_NEAR(parts[0].area(), s.area - 1.0, tol);

                    HatchKernel solid;
                    solid.pattern_id = "SOLID";
                    solid.flags = HATCH_SOLID;
                    solid.boundary_loops = {reg};
                    const HatchResult fill = compute_hatch_fill(solid);
                    ASSERT_EQ(fill.error, KernelError::None);
                    ASSERT_TRUE(fill.is_solid);
                    ASSERT_EQ(fill.dropped_pattern_lines, std::size_t{0});
                    double signed_fill = 0.0;
                    for (const auto& loop : fill.fill_loops) {
                        signed_fill += loop.signed_area();
                    }
                    ASSERT_NEAR(std::fabs(signed_fill), s.area - 1.0, tol);

                    HatchKernel ansi;
                    ansi.pattern_id = "ANSI31";
                    ansi.flags = HATCH_NONE;
                    ansi.scale = 1.0;
                    ansi.boundary_loops = {reg};
                    const HatchResult hat = compute_hatch_fill(ansi);
                    ASSERT_EQ(hat.error, KernelError::None);
                    ASSERT_FALSE(hat.is_solid);
                    ASSERT_FALSE(hat.truncated);
                    ASSERT_FALSE(hat.output_capped);
                    ASSERT_EQ(hat.dropped_pattern_lines, std::size_t{0});
                    ASSERT_EQ(hat.clipped_pattern_lines, std::size_t{0});
                    ASSERT_TRUE(!hat.segments.empty());
                    if (!ansi_set[si][quarter]) {
                        ansi_set[si][quarter] = true;
                        ansi_lo[si][quarter] = hat.segments.size();
                        ansi_hi[si][quarter] = hat.segments.size();
                    } else {
                        if (hat.segments.size() < ansi_lo[si][quarter]) {
                            ansi_lo[si][quarter] = hat.segments.size();
                        }
                        if (hat.segments.size() > ansi_hi[si][quarter]) {
                            ansi_hi[si][quarter] = hat.segments.size();
                        }
                    }

                    // Collinear midpoint of the bottom edge: distance 0 to
                    // that edge, so tolerance 1e-3 removes it and the ring
                    // area is the original integer area.
                    const Point2D collinear = bottom_mid(s);
                    const auto collinear_ring =
                        ring_of(s, quarter, ox, oy, cw, true, collinear);
                    const SimplifyResult dropped = simplify_dp_closed(collinear_ring, 1e-3);
                    ASSERT_EQ(dropped.error, KernelError::None);
                    ASSERT_EQ(dropped.points.size(), static_cast<std::size_t>(s.n));
                    ASSERT_NEAR(Polygon2D(dropped.points).area(), s.area, tol);

                    // Kink of height 2e-4 on the same edge. 2e-4 exceeds
                    // 5e-5, so the vertex stays and the area falls by the
                    // triangle cut * 2e-4.
                    const Point2D kink{collinear.x, collinear.y + kKink};
                    const auto kink_ring = ring_of(s, quarter, ox, oy, cw, true, kink);
                    const SimplifyResult kept = simplify_dp_closed(kink_ring, 5e-5);
                    ASSERT_EQ(kept.error, KernelError::None);
                    ASSERT_EQ(kept.points.size(), static_cast<std::size_t>(s.n) + 1);
                    ASSERT_NEAR(Polygon2D(kept.points).area(), s.area - s.cut * kKink,
                                kKinkTol);

                    // 1 mm capture. The cursor sits 0.4 mm off the corner and
                    // off the midpoint (both inside the radius) and 5 mm off
                    // the corner (outside it). The hit is the stored vertex.
                    CadEntity ent;
                    ent.become(EntityType::Polyline);
                    ent.points() = ring;
                    ent.is_closed() = true;
                    const CadEntity* cands[] = {&ent};
                    const SnapFlags flags = SNAP_ENDPOINT | SNAP_MIDPOINT |
                                            SNAP_NEAREST | SNAP_PERPENDICULAR;
                    SnapEngine eng(flags, 1e-3);
                    const Point2D corner = s.v[1];
                    const SnapResult end_hit = eng.snap(
                        placed({corner.x + 4e-4, corner.y - 4e-4}, quarter, ox, oy), cands);
                    ASSERT_TRUE(end_hit.snapped);
                    ASSERT_EQ(end_hit.mode, SnapMode::Endpoint);
                    const Point2D corner_w = placed(corner, quarter, ox, oy);
                    ASSERT_NEAR(end_hit.point.x, corner_w.x, tol);
                    ASSERT_NEAR(end_hit.point.y, corner_w.y, tol);

                    const SnapResult mid_hit = eng.snap(
                        placed({mid.x, mid.y - 4e-4}, quarter, ox, oy), cands);
                    ASSERT_TRUE(mid_hit.snapped);
                    ASSERT_EQ(mid_hit.mode, SnapMode::Midpoint);
                    const Point2D mid_w = placed(mid, quarter, ox, oy);
                    ASSERT_NEAR(mid_hit.point.x, mid_w.x, tol);
                    ASSERT_NEAR(mid_hit.point.y, mid_w.y, tol);

                    const SnapResult far_hit = eng.snap(
                        placed({corner.x + 5e-3, corner.y + 5e-3}, quarter, ox, oy), cands);
                    ASSERT_FALSE(far_hit.snapped);

                    // Trim the L at local x = 4. A closed ring opens only
                    // when the cutter hits twice: this line crosses the
                    // bottom edge at (4, 0) and the inner edge at (4, 2).
                    // The pick (5, 0) sits on the stub between those hits,
                    // so the entity that remains is the open chain on the
                    // other side. The pick is a full unit from that chain,
                    // and local (1, 0) stays on it.
                    if (s.trim_bottom) {
                        CadDatabase db;
                        const uint64_t id = db.add_polyline(ring, true);
                        const uint64_t cut = db.add_line(
                            placed({4, -1}, quarter, ox, oy),
                            placed({4, 3}, quarter, ox, oy));
                        ASSERT_TRUE(id != 0 && cut != 0);
                        ASSERT_TRUE(db.trim_entity(id, {cut}, placed({5, 0}, quarter, ox, oy)));
                        const CadEntity* kept_ent = db.get_entity(id);
                        ASSERT_TRUE(kept_ent != nullptr);
                        ASSERT_FALSE(kept_ent->is_closed());
                        ASSERT_TRUE(chain_dist(kept_ent->points(),
                                               placed({5, 0}, quarter, ox, oy)) > 0.5);
                        ASSERT_TRUE(chain_dist(kept_ent->points(),
                                               placed({1, 0}, quarter, ox, oy)) <= 1e-6);
                    }
                }
            }
        }
    }
    for (int si = 0; si < 3; ++si) {
        for (int quarter = 0; quarter < 4; ++quarter) {
            ASSERT_TRUE(ansi_set[si][quarter]);
            ASSERT_TRUE(ansi_hi[si][quarter] - ansi_lo[si][quarter] <= 2);
        }
    }
    return true;
}
