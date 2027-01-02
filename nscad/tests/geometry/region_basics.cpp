// NSCAD 2D CAD Kernel - Formal Region Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include "internal/work_budget.hpp"
#include <cmath>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

// CCW unit square (x1,y1)-(x2,y2): AutoCAD winding convention for outers.
[[nodiscard]] Polygon2D make_ccw_square(double x1, double y1, double x2, double y2) {
    return Polygon2D{Point2D{x1, y1}, Point2D{x2, y1}, Point2D{x2, y2}, Point2D{x1, y2}};
}

// CW unit square: winding convention for holes.
[[nodiscard]] Polygon2D make_cw_square(double x1, double y1, double x2, double y2) {
    return Polygon2D{Point2D{x1, y1}, Point2D{x1, y2}, Point2D{x2, y2}, Point2D{x2, y1}};
}

} // namespace

// 1. Outer-only region: inside test, outside rejection, positive area
TEST_CASE(Region_OuterOnly_InsideTest) {
    Region r;
    r.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    ASSERT_TRUE(is_point_inside(r, Point2D{5.0, 5.0}));
    ASSERT_FALSE(is_point_inside(r, Point2D{15.0, 15.0}));
    ASSERT_TRUE(signed_area(r) > 0.0);
    ASSERT_NEAR(r.area(), 100.0, 1e-9);
    ASSERT_EQ(r.hole_count(), std::size_t{0});

    // Winding convention holds: CCW outer passes ensure_winding unchanged.
    ensure_winding(r);
    ASSERT_TRUE(r.outer.is_ccw());

    // Simple region decomposes to itself.
    const std::vector<Region> parts = decompose_into_simple_regions(r);
    ASSERT_EQ(parts.size(), std::size_t{1});
    return true;
}

// 2. Single hole: material ring test and outer-minus-hole area (100 - 16)
TEST_CASE(Region_WithHole_HoleExcluded) {
    Region r;
    r.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    r.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    ASSERT_TRUE(is_point_inside(r, Point2D{2.0, 2.0}));    // Material ring.
    ASSERT_FALSE(is_point_inside(r, Point2D{5.0, 5.0}));   // Inside the hole.
    ASSERT_NEAR(signed_area(r), 84.0, 1e-9);               // 100 - 16.
    return true;
}

// 3. Multiple holes: every hole excludes its interior
TEST_CASE(Region_MultipleHoles_AllExcluded) {
    Region r;
    r.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    r.holes = {make_cw_square(2.0, 2.0, 3.0, 3.0),
               make_cw_square(7.0, 2.0, 8.0, 3.0),
               make_cw_square(4.0, 7.0, 6.0, 8.0)};
    ASSERT_FALSE(is_point_inside(r, Point2D{2.5, 2.5}));
    ASSERT_FALSE(is_point_inside(r, Point2D{7.5, 2.5}));
    ASSERT_FALSE(is_point_inside(r, Point2D{5.0, 7.5}));
    ASSERT_TRUE(is_point_inside(r, Point2D{1.0, 5.0}));    // Material.
    ASSERT_EQ(r.hole_count(), std::size_t{3});
    return true;
}

// 4. Area calculation: outer minus holes (10000 - 400 - 400 = 9200)
TEST_CASE(Region_AreaCalculation_OuterMinusHoles) {
    Region r;
    r.outer = make_ccw_square(0.0, 0.0, 100.0, 100.0);
    r.holes = {make_cw_square(10.0, 10.0, 30.0, 30.0),
               make_cw_square(50.0, 50.0, 70.0, 70.0)};
    ASSERT_NEAR(signed_area(r), 9200.0, 1e-9);
    ASSERT_NEAR(r.area(), 9200.0, 1e-9);

    // Winding-agnostic subtraction: a CCW-wound hole still subtracts.
    Region mixed;
    mixed.outer = make_ccw_square(0.0, 0.0, 100.0, 100.0);
    mixed.holes = {make_ccw_square(10.0, 10.0, 30.0, 30.0)};  // CCW hole.
    ASSERT_NEAR(signed_area(mixed), 9600.0, 1e-9);
    return true;
}

// 5. Bounds include holes even when they exceed the outer boundary
TEST_CASE(Region_BoundsIncludeHoles) {
    Region r;
    r.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    r.holes = {make_cw_square(-5.0, -5.0, 15.0, 15.0)};  // Invalid topology
    const Bounds2D b = region_bounds(r);                  // but bounds-wise.
    ASSERT_TRUE(b.contains(Point2D{15.0, 15.0}));
    ASSERT_TRUE(b.contains(Point2D{-5.0, -5.0}));
    return true;
}

// A query that is not a number is not inside the square (0, 0)-(10, 10).
// A point 0.2 below a hole, asked with a margin of 0.5, is not material.
// A point 1.0 below that hole is material. The square still has area 100.
TEST_CASE(Region_ANumberlessQueryAndAPointBesideAHole) {
    Region square;
    square.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(is_point_inside(square, Point2D{nan, 5.0}));
    ASSERT_TRUE(is_point_inside(square, Point2D{5.0, 5.0}));
    ASSERT_NEAR(square.area(), 100.0, 0.0);

    Region ring;
    ring.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    ring.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    ASSERT_FALSE(is_point_inside(ring, Point2D{5.0, 2.8}, 0.5));
    ASSERT_TRUE(is_point_inside(ring, Point2D{5.0, 2.0}, 0.5));
    ASSERT_NEAR(signed_area(ring), 84.0, 1e-9);
    return true;
}

// Island case: C lies strictly inside hole H. (O union C) \ (H \ C) is two
// components, {O, holes including H} and island {C}, not one invalid
// annulus Region. Total material 100 - 16 + 4 = 88.
TEST_CASE(Region_AnnulusUnionPiece_StrictlyInsideHole_TwoRegions) {
    Region annulus;
    annulus.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    annulus.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    const Point2D in_c{5.0, 5.0};
    const Point2D in_ring{1.0, 1.0};
    const Point2D in_residual_hole{3.5, 3.5};
    ASSERT_FALSE(is_point_inside(annulus, in_c));
    ASSERT_TRUE(is_point_inside(annulus, in_ring));

    const Polygon2D piece = make_ccw_square(4.0, 4.0, 6.0, 6.0);
    ASSERT_TRUE(piece.contains_point(in_c));

    const std::vector<Region> got = region_union_polygon(annulus, piece);
    ASSERT_EQ(got.size(), std::size_t{2});
    double total_area = 0.0;
    bool saw_c = false;
    bool saw_ring = false;
    bool saw_residual = false;
    for (const Region& reg : got) {
        ASSERT_EQ(validate(reg), KernelError::None);
        total_area += reg.area();
        if (is_point_inside(reg, in_c)) {
            saw_c = true;
        }
        if (is_point_inside(reg, in_ring)) {
            saw_ring = true;
        }
        if (is_point_inside(reg, in_residual_hole)) {
            saw_residual = true;
        }
    }
    ASSERT_NEAR(total_area, 88.0, 1e-9);
    ASSERT_TRUE(saw_c);
    ASSERT_TRUE(saw_ring);
    ASSERT_FALSE(saw_residual);
    return true;
}

// Partial-overlap case: C crosses the hole boundary into the ring, so the
// bite connects to material and the result is one Region (residual hole,
// no island). Material 100 - 12 = 88 (H\C area 12).
TEST_CASE(Region_AnnulusUnionPiece_PartialHoleOverlap_OneRegion) {
    Region annulus;
    annulus.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    annulus.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    // Overlaps H in [5,7]x[5,7] and the ring beyond.
    const Polygon2D piece = make_ccw_square(5.0, 5.0, 9.0, 9.0);

    const std::vector<Region> got = region_union_polygon(annulus, piece);
    ASSERT_EQ(got.size(), std::size_t{1});
    ASSERT_EQ(validate(got[0]), KernelError::None);
    ASSERT_NEAR(got[0].area(), 88.0, 1e-9);
    ASSERT_TRUE(is_point_inside(got[0], Point2D{6.0, 6.0}));   // was in H, now C.
    ASSERT_TRUE(is_point_inside(got[0], Point2D{1.0, 1.0}));   // ring.
    ASSERT_FALSE(is_point_inside(got[0], Point2D{4.0, 4.0}));  // residual hole.
    return true;
}

// Void case: C is a bracket whose two arms cross the right side of O and
// whose spine lies outside O. O union C encloses the rectangle
// [10,14]x[2,8], which belongs to neither O nor C, so it is a hole of the
// single united Region next to H = [3,7]^2. Material: O minus H is
// 100 - 16 = 84; C has area 7*8 - 6*6 = 20, of which the arm ends
// [8,10]x[1,2] and [8,10]x[8,9] (area 4) already lie in O. 84 + 16 = 100.
TEST_CASE(Region_UnionPieceEnclosesVoid_VoidBecomesHole) {
    Region annulus;
    annulus.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    annulus.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    const Polygon2D bracket{Point2D{8.0, 1.0},  Point2D{15.0, 1.0}, Point2D{15.0, 9.0},
                            Point2D{8.0, 9.0},  Point2D{8.0, 8.0},  Point2D{14.0, 8.0},
                            Point2D{14.0, 2.0}, Point2D{8.0, 2.0}};
    ASSERT_EQ(bracket.validate(), KernelError::None);

    const std::vector<Region> got = region_union_polygon(annulus, bracket);
    ASSERT_EQ(got.size(), std::size_t{1});
    ASSERT_EQ(validate(got[0]), KernelError::None);
    ASSERT_EQ(got[0].holes.size(), std::size_t{2});
    ASSERT_NEAR(got[0].area(), 100.0, 1e-9);
    double hole_area = 0.0;
    for (const Polygon2D& hole : got[0].holes) {
        hole_area += hole.area();
    }
    ASSERT_NEAR(hole_area, 16.0 + 24.0, 1e-9);
    ASSERT_FALSE(is_point_inside(got[0], Point2D{5.0, 5.0}));   // H.
    ASSERT_FALSE(is_point_inside(got[0], Point2D{12.0, 5.0}));  // enclosed void.
    ASSERT_TRUE(is_point_inside(got[0], Point2D{9.0, 5.0}));    // O beside the void.
    ASSERT_TRUE(is_point_inside(got[0], Point2D{14.5, 5.0}));   // bracket spine.
    ASSERT_TRUE(is_point_inside(got[0], Point2D{12.0, 1.5}));   // bracket arm.
    return true;
}

// The bowtie (0, 0), (10, 10), (0, 10), (10, 0) crosses itself. NonZero
// fill is the two lobes, area 50. The same bowtie scaled into the square
// (0, 0)-(20, 20) as a hole leaves remaining material area 368.
TEST_CASE(Region_ABowtieSplitsIntoSimpleRegions) {
    Region crossed;
    crossed.outer = Polygon2D{Point2D{0.0, 0.0}, Point2D{10.0, 10.0},
                              Point2D{0.0, 10.0}, Point2D{10.0, 0.0}};
    ASSERT_EQ(crossed.outer.validate(), KernelError::None);
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Region> lobes = decompose_into_simple_regions(crossed, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_FALSE(lobes.empty());
    double lobe_area = 0.0;
    for (const Region& part : lobes) {
        ASSERT_EQ(validate(part), KernelError::None);
        ASSERT_TRUE(part.outer.is_simple());
        ASSERT_TRUE(part.outer.is_ccw());
        lobe_area += part.area();
    }
    ASSERT_NEAR(lobe_area, 50.0, 1e-9);

    Region holed;
    holed.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    holed.holes = {Polygon2D{Point2D{4.0, 4.0}, Point2D{12.0, 12.0},
                             Point2D{4.0, 12.0}, Point2D{12.0, 4.0}}};
    ASSERT_EQ(holed.outer.validate(), KernelError::None);
    ASSERT_EQ(holed.holes[0].validate(), KernelError::None);
    err = KernelError::BooleanTopologyError;
    const std::vector<Region> rest = decompose_into_simple_regions(holed, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_FALSE(rest.empty());
    double rest_area = 0.0;
    for (const Region& part : rest) {
        ASSERT_EQ(validate(part), KernelError::None);
        ASSERT_TRUE(part.outer.is_simple());
        rest_area += part.area();
    }
    ASSERT_NEAR(rest_area, 368.0, 1e-9);
    ASSERT_NEAR(holed.outer.area(), 400.0, 1e-9);
    ASSERT_EQ(rest.size(), std::size_t{1});
    ASSERT_EQ(rest[0].holes.size(), std::size_t{2});
    return true;
}

TEST_CASE(Region_StarNonZeroIsOneSimpleRing) {
    Region star;
    const double radius = 10.0;
    for (int k = 0; k < 5; ++k) {
        const int v = (k * 2) % 5;
        const double t = PI / 2.0 + (2.0 * PI * static_cast<double>(v)) / 5.0;
        star.outer.vertices.push_back(
            Point2D{radius * std::cos(t), radius * std::sin(t)});
    }
    ASSERT_EQ(star.outer.validate(), KernelError::None);
    ASSERT_FALSE(star.outer.is_simple());
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Region> parts = decompose_into_simple_regions(star, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].outer.size(), std::size_t{10});
    ASSERT_TRUE(parts[0].outer.is_simple());
    ASSERT_EQ(parts[0].holes.size(), std::size_t{0});
    ASSERT_NEAR(parts[0].area(), 112.25699414489634, 1e-9);
    return true;
}

TEST_CASE(Region_OverlappingHolesMerge) {
    Region overlap;
    overlap.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    overlap.holes = {make_cw_square(4.0, 4.0, 12.0, 12.0),
                     make_cw_square(8.0, 4.0, 16.0, 12.0)};
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Region> parts = decompose_into_simple_regions(overlap, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].holes.size(), std::size_t{1});
    ASSERT_TRUE(parts[0].holes[0].is_simple());
    ASSERT_NEAR(parts[0].area(), 304.0, 1e-9);
    ASSERT_NEAR(parts[0].holes[0].area(), 96.0, 1e-9);
    return true;
}

TEST_CASE(Region_ThinStripCrossingHoleIsKept) {
    Region thin;
    thin.outer = Polygon2D{Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                           Point2D{10.0, 3.0e-6}, Point2D{0.0, 3.0e-6}};
    thin.holes = {Polygon2D{Point2D{5.0, -1.0}, Point2D{15.0, -1.0},
                            Point2D{15.0, 1.0}, Point2D{5.0, 1.0}}};
    ASSERT_EQ(thin.outer.validate(), KernelError::None);
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Region> parts = decompose_into_simple_regions(thin, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_NEAR(parts[0].area(), 1.5e-5, 1e-12);
    return true;
}

TEST_CASE(Region_CrossingHoleAndNanErr) {
    Region cut;
    cut.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    cut.holes = {make_cw_square(5.0, -1.0, 12.0, 4.0)};
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Region> parts = decompose_into_simple_regions(cut, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_NEAR(parts[0].area(), 80.0, 1e-9);

    Region nanr;
    nanr.outer = Polygon2D{Point2D{0.0, 0.0},
                           Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0},
                           Point2D{10.0, 10.0}, Point2D{0.0, 10.0}};
    err = KernelError::None;
    ASSERT_TRUE(decompose_into_simple_regions(nanr, &err).empty());
    ASSERT_EQ(err, KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(Region_WellFormedCopyKeepsWindingAndErr) {
    Region cw;
    cw.outer = Polygon2D{Point2D{0.0, 0.0}, Point2D{0.0, 10.0},
                         Point2D{10.0, 10.0}, Point2D{10.0, 0.0}};
    cw.holes = {make_ccw_square(3.0, 3.0, 7.0, 7.0)};
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<Region> parts = decompose_into_simple_regions(cw, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_TRUE(parts[0].outer.is_ccw());
    ASSERT_FALSE(parts[0].holes[0].is_ccw());
    ASSERT_NEAR(parts[0].area(), 84.0, 1e-9);

    Region bad;
    bad.outer = Polygon2D{Point2D{0.0, 0.0}, Point2D{10.0, 0.0}};
    err = KernelError::None;
    ASSERT_TRUE(decompose_into_simple_regions(bad, &err).empty());
    ASSERT_EQ(err, KernelError::DegeneratePolygon);
    return true;
}

TEST_CASE(Region_TopologyBudgetOverflowIsEmpty) {
    constexpr std::size_t n = 15000;
    std::vector<Point2D> verts;
    verts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        verts.push_back(Point2D{1000.0 * std::cos(t), 1000.0 * std::sin(t)});
    }
    Region huge;
    huge.outer = Polygon2D(verts);
    ASSERT_EQ(huge.outer.validate(), KernelError::None);
    KernelError err = KernelError::None;
    const std::vector<Region> parts = decompose_into_simple_regions(huge, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});

    const Polygon2D clip{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    const PolyBoolResult over = polygon_boolean(verts, clip.vertices, PolygonBoolOp::Union);
    ASSERT_EQ(over.error, KernelError::None);
    ASSERT_EQ(over.shapes.size(), std::size_t{1});

    Region square;
    square.outer = make_ccw_square(0.0, 0.0, 2.0, 2.0);
    detail::WorkBudget tight{0, 1, false};
    KernelError tight_err = KernelError::None;
    std::vector<Region> tight_parts;
    {
        detail::BudgetScope scope(tight);
        tight_parts = decompose_into_simple_regions(square, &tight_err);
    }
    ASSERT_TRUE(tight_parts.empty());
    ASSERT_EQ(tight_err, KernelError::WorkBudgetExceeded);
    ASSERT_EQ(tight.used, std::size_t{1});
    ASSERT_TRUE(tight.exceeded);
    return true;
}

// A valid small hole (side 9e-4, area 8.1e-7) and a valid small island are
// kept: region_union_polygon keeps every loop the boolean returns (the
// boolean already drops loops no wider than 2*GEOMETRIC_EPS). The old
// filter compared an area with GEOMETRIC_EPS, a length, and dropped them.
TEST_CASE(Region_UnionPiece_KeepsSmallHoleAndIsland) {
    for (const double t : {0.0, 1e6, 9.99e7}) {
        Region r;
        r.outer = make_ccw_square(t, t, t + 10.0, t + 10.0);
        r.holes = {make_cw_square(t + 3.0, t + 3.0, t + 3.0009, t + 3.0009)};
        const Polygon2D far = make_ccw_square(t + 20.0, t + 20.0, t + 21.0, t + 21.0);
        const std::vector<Region> a = region_union_polygon(r, far);
        ASSERT_EQ(a.size(), std::size_t{2});
        std::size_t holes = 0;
        double area = 0.0;
        for (const Region& g : a) {
            ASSERT_EQ(validate(g), KernelError::None);
            holes += g.holes.size();
            area += g.area();
        }
        ASSERT_EQ(holes, std::size_t{1});
        ASSERT_NEAR(area, 101.0 - 0.0009 * 0.0009, 1e-6);

        Region q;
        q.outer = make_ccw_square(t, t, t + 10.0, t + 10.0);
        q.holes = {make_cw_square(t + 3.0, t + 3.0, t + 3.4, t + 3.4)};
        const Polygon2D island = make_ccw_square(t + 3.1, t + 3.1, t + 3.1009, t + 3.1009);
        const std::vector<Region> b = region_union_polygon(q, island);
        ASSERT_EQ(b.size(), std::size_t{2});
        double area_b = 0.0;
        for (const Region& g : b) {
            ASSERT_EQ(validate(g), KernelError::None);
            area_b += g.area();
        }
        ASSERT_NEAR(area_b, 100.0 - 0.16 + 0.0009 * 0.0009, 1e-6);
    }
    return true;
}

// Shoelace area of a loop, taken relative to (t, t) so that it is exact
// to the stored coordinates even at a large origin.
static double shifted_area(const Polygon2D& p, double t) {
    double s = 0.0;
    const std::size_t n = p.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D a = p[i];
        const Point2D b = p[(i + 1) % n];
        s += (a.x - t) * (b.y - t) - (b.x - t) * (a.y - t);
    }
    return std::abs(0.5 * s);
}

// A residual hole fragment 2.1e-6 .. 3.25e-6 wide (valid: wider than
// 2*GEOMETRIC_EPS) belongs to the component that contains O. It used to
// be assigned by sampling a point at the edge midpoint stepped 1, 2, 4,
// 8 eps along the normal; no sample was strictly inside the thin strip,
// so the fragment was dropped and the strip became material.
TEST_CASE(Region_UnionPiece_KeepsThinHoleFragment) {
    const double r2 = std::sqrt(2.0);
    for (const double t : {0.0, 1e6, 9.99e7}) {
        for (const double w : {2.1e-6, 2.5e-6, 3e-6, 3.25e-6}) {
            // Diamond hole; C leaves the strip 8 <= x + y <= 8 + w*sqrt(2).
            const double s = w * r2;
            const double k = 8.0 + s;
            Region r;
            r.outer = make_ccw_square(t, t, t + 10.0, t + 10.0);
            r.holes = {Polygon2D{Point2D{t + 5.0, t + 3.0}, Point2D{t + 3.0, t + 5.0},
                                 Point2D{t + 5.0, t + 7.0}, Point2D{t + 7.0, t + 5.0}}};
            const Polygon2D c{Point2D{t + k - 2.0, t + 2.0}, Point2D{t + 9.0, t + 2.0},
                              Point2D{t + 9.0, t + 9.0}, Point2D{t + 2.0, t + 9.0},
                              Point2D{t + 2.0, t + k - 2.0}};
            const std::vector<Region> got = region_union_polygon(r, c);
            ASSERT_EQ(got.size(), std::size_t{1});
            ASSERT_EQ(validate(got[0]), KernelError::None);
            ASSERT_EQ(got[0].holes.size(), std::size_t{1});
            ASSERT_NEAR(shifted_area(got[0].holes[0], t), 2.0 * r2 * w, 0.05 * w);
            const double m = 4.0 + 0.25 * s;  // on x + y = 8 + s/2
            ASSERT_FALSE(is_point_inside(got[0], Point2D{t + m, t + m}, 0.0));
            ASSERT_TRUE(is_point_inside(got[0], Point2D{t + 5.0, t + 5.0}, 0.0));

            // Axis-parallel: H = [3, 7]^2, C = [3 + w, 8] x [2, 8].
            Region q;
            q.outer = make_ccw_square(t, t, t + 10.0, t + 10.0);
            q.holes = {make_cw_square(t + 3.0, t + 3.0, t + 7.0, t + 7.0)};
            const Polygon2D c2 = make_ccw_square(t + 3.0 + w, t + 2.0, t + 8.0, t + 8.0);
            const std::vector<Region> got2 = region_union_polygon(q, c2);
            ASSERT_EQ(got2.size(), std::size_t{1});
            ASSERT_EQ(validate(got2[0]), KernelError::None);
            ASSERT_EQ(got2[0].holes.size(), std::size_t{1});
            const double w_stored = (t + 3.0 + w) - (t + 3.0);
            ASSERT_NEAR(shifted_area(got2[0].holes[0], t), 4.0 * w_stored, 1e-9);
            ASSERT_FALSE(is_point_inside(got2[0], Point2D{t + 3.0 + 0.5 * w_stored, t + 5.0}, 0.0));
        }
    }
    return true;
}

TEST_CASE(Region_IsPointInside_HoleToleranceContract) {
    Region r;
    r.outer = Polygon2D{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    r.holes = {Polygon2D{{3.0, 3.0}, {3.0, 7.0}, {7.0, 7.0}, {7.0, 3.0}}};

    // Point 0.5 um outside the hole boundary (within GEOMETRIC_EPS = 1e-6,
    // outside tol = 0.0 and tol = 1e-7).
    const Point2D near_hole{3.0 - 5e-7, 5.0};
    ASSERT_FALSE(is_point_inside(r, near_hole));
    ASSERT_TRUE(is_point_inside(r, near_hole, 0.0));
    ASSERT_TRUE(is_point_inside(r, near_hole, 1e-7));

    // Strictly inside the hole and on the exact hole edge stay excluded at tol = 0.
    ASSERT_FALSE(is_point_inside(r, {5.0, 5.0}, 0.0));
    ASSERT_FALSE(is_point_inside(r, {3.0, 5.0}, 0.0));

    // Outer boundary stays at GEOMETRIC_EPS (not expanded by tol).
    ASSERT_TRUE(is_point_inside(r, {-5e-7, 5.0}, 0.0));
    ASSERT_FALSE(is_point_inside(r, {-0.25, 5.0}, 0.5));

    // Non-finite or negative tol returns false even in solid material.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    ASSERT_TRUE(is_point_inside(r, {1.0, 1.0}, 0.0));
    ASSERT_FALSE(is_point_inside(r, {1.0, 1.0}, qnan));
    ASSERT_FALSE(is_point_inside(r, {1.0, 1.0}, -1.0));
    ASSERT_FALSE(is_point_inside(r, {1.0, 1.0}, inf));
    ASSERT_FALSE(is_point_inside(r, {1.0, 1.0}, -inf));
    return true;
}

TEST_CASE(RegionBoolean_HoleFreeMatchesPolygonBoolean) {
    Region a;
    a.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    Region b;
    b.outer = make_ccw_square(5.0, 0.0, 15.0, 10.0);
    const PolygonBoolOp ops[] = {PolygonBoolOp::Union, PolygonBoolOp::Intersection,
                                 PolygonBoolOp::Difference, PolygonBoolOp::Xor};
    for (const PolygonBoolOp op : ops) {
        const PolyBoolResult pb = polygon_boolean(a.outer.vertices, b.outer.vertices, op);
        const RegionBoolResult rb = region_boolean(a, b, op);
        ASSERT_EQ(rb.error, pb.error);
        ASSERT_EQ(rb.shapes.size(), pb.shapes.size());
        double area_pb = 0.0;
        double area_rb = 0.0;
        for (const Region& s : pb.shapes) {
            area_pb += s.area();
        }
        for (const Region& s : rb.shapes) {
            ASSERT_EQ(validate(s), KernelError::None);
            ASSERT_TRUE(s.outer.is_ccw());
            area_rb += s.area();
        }
        ASSERT_NEAR(area_rb, area_pb, 1e-9);
    }
    return true;
}

TEST_CASE(RegionBoolean_DisjointIntersectionIsEmptyNone) {
    Region a;
    a.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    Region b;
    b.outer = make_ccw_square(20.0, 0.0, 30.0, 10.0);
    const RegionBoolResult rb = region_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_TRUE(rb.empty());
    ASSERT_EQ(rb.error, KernelError::None);
    return true;
}

TEST_CASE(RegionBoolean_AnnulusDifferenceKeepsHole) {
    Region a;
    a.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    a.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    Region b;
    b.outer = make_ccw_square(20.0, 20.0, 21.0, 21.0);
    const RegionBoolResult rb = region_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_EQ(rb.error, KernelError::None);
    ASSERT_EQ(rb.shapes.size(), std::size_t{1});
    ASSERT_EQ(rb.shapes[0].holes.size(), std::size_t{1});
    ASSERT_NEAR(rb.shapes[0].area(), 84.0, 1e-9);
    ASSERT_TRUE(is_point_inside(rb.shapes[0], Point2D{1.0, 1.0}));
    ASSERT_FALSE(is_point_inside(rb.shapes[0], Point2D{5.0, 5.0}));
    return true;
}

TEST_CASE(RegionBoolean_AnnulusUnionFillsCoveredHole) {
    Region a;
    a.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    a.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    Region b;
    b.outer = make_ccw_square(3.0, 3.0, 7.0, 7.0);
    const RegionBoolResult rb = region_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_EQ(rb.error, KernelError::None);
    ASSERT_EQ(rb.shapes.size(), std::size_t{1});
    ASSERT_EQ(rb.shapes[0].holes.size(), std::size_t{0});
    ASSERT_NEAR(rb.shapes[0].area(), 100.0, 1e-9);
    ASSERT_TRUE(is_point_inside(rb.shapes[0], Point2D{5.0, 5.0}));
    return true;
}

TEST_CASE(RegionBoolean_RejectsSelfIntersectingAndIllFormed) {
    Region bowtie;
    bowtie.outer = Polygon2D{{0.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}, {10.0, 0.0}};
    Region square;
    square.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    const RegionBoolResult crossed = region_boolean(bowtie, square, PolygonBoolOp::Union);
    ASSERT_TRUE(crossed.empty());
    ASSERT_EQ(crossed.error, KernelError::SelfIntersectingPolygon);

    Region outside;
    outside.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    outside.holes = {make_cw_square(12.0, 12.0, 14.0, 14.0)};
    const RegionBoolResult bad_hole = region_boolean(outside, square, PolygonBoolOp::Union);
    ASSERT_TRUE(bad_hole.empty());
    ASSERT_EQ(bad_hole.error, KernelError::BooleanTopologyError);

    Region nanr;
    nanr.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    nanr.outer.vertices[0].x = std::numeric_limits<double>::quiet_NaN();
    const RegionBoolResult nan_res = region_boolean(nanr, square, PolygonBoolOp::Union);
    ASSERT_TRUE(nan_res.empty());
    ASSERT_EQ(nan_res.error, KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(RegionBoolean_BudgetOverflowIsEmpty) {
    constexpr std::size_t n = 15000;
    std::vector<Point2D> verts;
    verts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        verts.push_back(Point2D{1000.0 * std::cos(t), 1000.0 * std::sin(t)});
    }
    Region huge;
    huge.outer = Polygon2D(verts);
    Region clip;
    clip.outer = make_ccw_square(0.0, 0.0, 1.0, 1.0);
    const RegionBoolResult over = region_boolean(huge, clip, PolygonBoolOp::Union);
    ASSERT_EQ(over.error, KernelError::None);
    ASSERT_EQ(over.shapes.size(), std::size_t{1});

    Region hole;
    hole.outer = make_ccw_square(0.0, 0.0, 2.0, 2.0);
    hole.holes.push_back(make_cw_square(0.5, 0.5, 1.5, 1.5));
    Region clip_small;
    clip_small.outer = make_ccw_square(1.0, 1.0, 3.0, 3.0);
    detail::WorkBudget tight{0, 1, false};
    RegionBoolResult tight_over;
    {
        detail::BudgetScope scope(tight);
        tight_over = region_boolean(hole, clip_small, PolygonBoolOp::Union);
    }
    ASSERT_TRUE(tight_over.empty());
    ASSERT_EQ(tight_over.error, KernelError::WorkBudgetExceeded);
    ASSERT_EQ(tight.used, std::size_t{1});
    ASSERT_TRUE(tight.exceeded);
    return true;
}

TEST_CASE(RegionBoolean_ConcaveCwHoleIsWellFormed) {
    Region cshape;
    cshape.outer = Polygon2D{{0.0, 0.0},  {20.0, 0.0},  {20.0, 6.0},  {6.0, 6.0},
                             {6.0, 14.0}, {20.0, 14.0}, {20.0, 20.0}, {0.0, 20.0}};
    cshape.holes = {Polygon2D{{1.0, 1.0},  {1.0, 19.0},  {19.0, 19.0}, {19.0, 15.0},
                              {5.0, 15.0}, {5.0, 5.0},   {19.0, 5.0},  {19.0, 1.0}}};
    ASSERT_EQ(validate(cshape), KernelError::None);
    ASSERT_TRUE(cshape.outer.is_simple());
    ASSERT_TRUE(cshape.holes[0].is_simple());
    ASSERT_FALSE(cshape.holes[0].is_ccw());

    Region far;
    far.outer = make_ccw_square(30.0, 0.0, 40.0, 10.0);
    const RegionBoolResult united = region_boolean(cshape, far, PolygonBoolOp::Union);
    ASSERT_EQ(united.error, KernelError::None);
    ASSERT_EQ(united.shapes.size(), std::size_t{2});
    double union_area = 0.0;
    for (const Region& s : united.shapes) {
        union_area += s.area();
    }
    ASSERT_NEAR(union_area, 204.0, 1e-9);

    const RegionBoolResult diff = region_boolean(cshape, far, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_EQ(diff.shapes.size(), std::size_t{1});
    ASSERT_EQ(diff.shapes[0].holes.size(), std::size_t{1});
    ASSERT_NEAR(diff.shapes[0].area(), 104.0, 1e-9);

    KernelError err = KernelError::None;
    const std::vector<Region> parts = decompose_into_simple_regions(cshape, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].holes.size(), std::size_t{1});
    ASSERT_NEAR(parts[0].area(), 104.0, 1e-9);
    return true;
}

TEST_CASE(RegionBoolean_VertexTouchHolesRefeed) {
    Region a;
    a.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    a.holes = {make_cw_square(4.0, 4.0, 10.0, 10.0)};
    Region b;
    b.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    b.holes = {make_cw_square(10.0, 10.0, 16.0, 16.0)};
    const RegionBoolResult inter = region_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_EQ(inter.error, KernelError::None);
    ASSERT_EQ(inter.shapes.size(), std::size_t{1});
    ASSERT_EQ(inter.shapes[0].holes.size(), std::size_t{2});
    ASSERT_NEAR(inter.shapes[0].area(), 328.0, 1e-9);

    Region far;
    far.outer = make_ccw_square(30.0, 0.0, 40.0, 10.0);
    const RegionBoolResult refeed = region_boolean(inter.shapes[0], far, PolygonBoolOp::Union);
    ASSERT_EQ(refeed.error, KernelError::None);
    ASSERT_EQ(refeed.shapes.size(), std::size_t{2});
    double area = 0.0;
    for (const Region& s : refeed.shapes) {
        area += s.area();
    }
    ASSERT_NEAR(area, 428.0, 1e-9);

    Region bowtie_hole;
    bowtie_hole.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    bowtie_hole.holes = {Polygon2D{{4.0, 4.0}, {12.0, 12.0}, {4.0, 12.0}, {12.0, 4.0}}};
    KernelError err = KernelError::None;
    const std::vector<Region> parts = decompose_into_simple_regions(bowtie_hole, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].holes.size(), std::size_t{2});
    const RegionBoolResult bowtie_refeed = region_boolean(parts[0], far, PolygonBoolOp::Union);
    ASSERT_EQ(bowtie_refeed.error, KernelError::None);
    ASSERT_EQ(bowtie_refeed.shapes.size(), std::size_t{2});
    return true;
}

TEST_CASE(RegionBoolean_RejectsNestedDiamondAndTeeHoles) {
    Region square;
    square.outer = make_ccw_square(30.0, 0.0, 40.0, 10.0);

    Region nested;
    nested.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    nested.holes = {Polygon2D{{4.0, 4.0}, {4.0, 12.0}, {12.0, 12.0}, {12.0, 4.0}},
                    Polygon2D{{4.0, 4.0}, {4.0, 8.0}, {8.0, 8.0}, {8.0, 4.0}}};
    const RegionBoolResult nested_res = region_boolean(nested, square, PolygonBoolOp::Union);
    ASSERT_TRUE(nested_res.empty());
    ASSERT_EQ(nested_res.error, KernelError::BooleanTopologyError);

    Region diamond;
    diamond.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    diamond.holes = {make_cw_square(4.0, 4.0, 12.0, 12.0),
                     Polygon2D{{8.0, 4.0}, {4.0, 8.0}, {8.0, 12.0}, {12.0, 8.0}}};
    const RegionBoolResult diamond_res = region_boolean(diamond, square, PolygonBoolOp::Union);
    ASSERT_TRUE(diamond_res.empty());
    ASSERT_EQ(diamond_res.error, KernelError::BooleanTopologyError);

    Region tee;
    tee.outer = make_ccw_square(0.0, 0.0, 20.0, 20.0);
    tee.holes = {make_cw_square(4.0, 4.0, 10.0, 10.0),
                 Polygon2D{{10.0, 7.0}, {10.0, 13.0}, {16.0, 13.0}, {16.0, 7.0}}};
    const RegionBoolResult tee_res = region_boolean(tee, square, PolygonBoolOp::Union);
    ASSERT_TRUE(tee_res.empty());
    ASSERT_EQ(tee_res.error, KernelError::BooleanTopologyError);
    return true;
}

TEST_CASE(RegionBoolean_HoledAnnulusOpsAndUnionErr) {
    Region a;
    a.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    a.holes = {make_cw_square(3.0, 3.0, 7.0, 7.0)};
    Region b;
    b.outer = make_ccw_square(5.0, 5.0, 12.0, 12.0);
    b.holes = {make_cw_square(6.0, 6.0, 8.0, 8.0)};

    const RegionBoolResult united = region_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_EQ(united.error, KernelError::None);
    double union_area = 0.0;
    for (const Region& s : united.shapes) {
        union_area += s.area();
    }
    ASSERT_NEAR(union_area, 111.0, 1e-9);

    const RegionBoolResult inter = region_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_EQ(inter.error, KernelError::None);
    ASSERT_EQ(inter.shapes.size(), std::size_t{1});
    ASSERT_NEAR(inter.shapes[0].area(), 18.0, 1e-9);

    const RegionBoolResult diff = region_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    double diff_area = 0.0;
    for (const Region& s : diff.shapes) {
        diff_area += s.area();
    }
    ASSERT_NEAR(diff_area, 66.0, 1e-9);

    const RegionBoolResult xored = region_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_EQ(xored.error, KernelError::None);
    double xor_area = 0.0;
    for (const Region& s : xored.shapes) {
        xor_area += s.area();
    }
    ASSERT_NEAR(xor_area, 93.0, 1e-9);

    KernelError err = KernelError::InvalidCoordinates;
    const Polygon2D piece = make_ccw_square(4.0, 4.0, 6.0, 6.0);
    const std::vector<Region> got = region_union_polygon(a, piece, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(got.size(), std::size_t{2});

    Region nanr;
    nanr.outer = make_ccw_square(0.0, 0.0, 10.0, 10.0);
    nanr.outer.vertices[0].x = std::numeric_limits<double>::quiet_NaN();
    err = KernelError::None;
    ASSERT_TRUE(region_union_polygon(nanr, piece, &err).empty());
    ASSERT_EQ(err, KernelError::InvalidCoordinates);
    return true;
}
