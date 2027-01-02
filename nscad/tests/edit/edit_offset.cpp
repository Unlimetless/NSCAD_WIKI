// Tests for src/edit/EditOffset.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "internal/work_budget.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace nscad::kernel;

TEST_CASE(Edit_OffsetLineOpensASecondLine) {
    CadDatabase db;
    db.add_layer(CadLayer{"A"});
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0}, "A");
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{1});
    const uint64_t copy = copies[0];
    ASSERT_TRUE(copy != id);
    const CadEntity* src = db.get_entity(id);
    const CadEntity* off = db.get_entity(copy);
    ASSERT_TRUE(src != nullptr && off != nullptr);
    ASSERT_NEAR(src->start_pt().y, 0.0, 1e-6);
    ASSERT_NEAR(off->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(off->start_pt().y, 1.0, 1e-6);
    ASSERT_NEAR(off->end_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(off->end_pt().y, 1.0, 1e-6);
    ASSERT_EQ(off->layer, std::string{"A"});
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(copy) == nullptr);
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    return true;
}

TEST_CASE(Edit_OffsetClosedPolylineUsesEdges) {
    CadDatabase db;
    const uint64_t id = db.add_polyline(
        {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, true);
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{1});
    const uint64_t copy = copies[0];
    const CadEntity* off = db.get_entity(copy);
    ASSERT_TRUE(off != nullptr);
    ASSERT_TRUE(off->is_closed());
    ASSERT_NEAR(off->points()[0].x, 1.0, 1e-6);
    ASSERT_NEAR(off->points()[0].y, 1.0, 1e-6);
    ASSERT_NEAR(off->points()[2].x, 9.0, 1e-6);
    ASSERT_NEAR(off->points()[2].y, 9.0, 1e-6);
    return true;
}

TEST_CASE(Edit_OffsetCircleAndArcChangeRadius) {
    CadDatabase db;
    const uint64_t circle = db.add_circle({0.0, 0.0}, 5.0);
    const std::vector<uint64_t> grown_ids = db.offset_entity(circle, 1.0);
    ASSERT_EQ(grown_ids.size(), std::size_t{1});
    const uint64_t grown = grown_ids[0];
    ASSERT_NEAR(db.get_entity(grown)->radius(), 6.0, 1e-6);
    ASSERT_TRUE(db.offset_entity(circle, -5.0).empty());

    const uint64_t arc = db.add_arc({0.0, 0.0}, 4.0, 0.0, PI * 0.5);
    const std::vector<uint64_t> wider_ids = db.offset_entity(arc, 1.0);
    ASSERT_EQ(wider_ids.size(), std::size_t{1});
    const uint64_t wider = wider_ids[0];
    ASSERT_TRUE(db.get_entity(wider)->type() == EntityType::Arc);
    ASSERT_NEAR(db.get_entity(wider)->radius(), 5.0, 1e-6);
    return true;
}

TEST_CASE(Edit_OffsetRefusesDimension) {
    CadDatabase db;
    const uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0);
    ASSERT_TRUE(db.offset_entity(id, 1.0).empty());
    return true;
}

namespace {

bool near_pt(const Point2D& a, const Point2D& b, double tol) {
    return std::abs(a.x - b.x) <= tol && std::abs(a.y - b.y) <= tol;
}

bool clearance_ok(const std::vector<Point2D>& result, const std::vector<Point2D>& src,
                  double distance, double slack) {
    const double need = std::abs(distance) - slack;
    if (result.size() < 2) {
        return false;
    }
    for (std::size_t i = 0; i + 1 < result.size(); ++i) {
        for (std::size_t j = 0; j + 1 < src.size(); ++j) {
            const double gap = std::min(
                std::min(Geometry::distance_to_segment(result[i], src[j], src[j + 1]),
                         Geometry::distance_to_segment(result[i + 1], src[j], src[j + 1])),
                std::min(Geometry::distance_to_segment(src[j], result[i], result[i + 1]),
                         Geometry::distance_to_segment(src[j + 1], result[i], result[i + 1])));
            if (!(gap >= need)) {
                return false;
            }
        }
    }
    return true;
}

// Both directions of travel, at the origin and at 9.9e7. Reversing the
// chain and the distance keeps the same side, so the vertices reverse.
bool expect_open_join(const std::vector<Point2D>& src, double distance,
                      const std::vector<Point2D>& want) {
    const std::vector<Point2D> rev_src(src.rbegin(), src.rend());
    const std::vector<Point2D> rev_want(want.rbegin(), want.rend());
    for (int place = 0; place < 2; ++place) {
        const double off = place == 0 ? 0.0 : 9.9e7;
        // At 9.9e7 the square-cut hit moves by about 5e-8.
        const double slack = place == 0 ? 1e-9 : 1e-7;
        for (int wind = 0; wind < 2; ++wind) {
            const std::vector<Point2D>& local = wind == 0 ? src : rev_src;
            const std::vector<Point2D>& expected = wind == 0 ? want : rev_want;
            const double d = wind == 0 ? distance : -distance;
            std::vector<Point2D> moved = local;
            for (Point2D& p : moved) {
                p.x += off;
                p.y += off;
            }
            CadDatabase db;
            const uint64_t id = db.add_polyline(moved, false);
            const std::vector<uint64_t> copies = db.offset_entity(id, d);
            const CadEntity* ent = copies.size() == 1 ? db.get_entity(copies[0]) : nullptr;
            if (ent == nullptr || ent->is_closed() || ent->points().size() != expected.size() ||
                !ent->bulges().empty()) {
                std::cerr << "  open join n=" << (ent ? ent->points().size() : 0)
                          << " place=" << place << " wind=" << wind << "\n";
                return false;
            }
            for (std::size_t i = 0; i < expected.size(); ++i) {
                const Point2D back{ent->points()[i].x - off, ent->points()[i].y - off};
                if (!near_pt(back, expected[i], slack)) {
                    std::cerr << "  open join vertex " << i << " place=" << place
                              << " wind=" << wind << "\n";
                    return false;
                }
            }
            if (!clearance_ok(ent->points(), moved, d, slack)) {
                std::cerr << "  open join clearance place=" << place
                          << " wind=" << wind << "\n";
                return false;
            }
        }
    }
    return true;
}

std::vector<Point2D> acute_corner() {
    const double a = 10.0 * PI / 180.0;
    return {{0.0, 0.0},
            {10.0, 0.0},
            {10.0 - 8.0 * std::cos(a), -8.0 * std::sin(a)}};
}

std::vector<Point2D> short_leg() {
    const double a = 10.0 * PI / 180.0;
    const Point2D tip = Point2D{10.0, 0.0} + Point2D{-std::cos(a), -std::sin(a)} * 0.15;
    return {{0.0, 0.0}, {10.0, 0.0}, tip, {tip.x, tip.y - 10.0}};
}

} // namespace

TEST_CASE(Edit_OffsetOpenSharpOuterCut) {
    // 10-degree wedge. Limit 4 cuts the outside; the raw miter is the spike
    // the old join emitted at (15.715026151380673, 0.5).
    const std::vector<Point2D> cut = {
        {0.0, 0.5},
        {11.963895343323735, 0.5},
        {12.020883449043248, -0.15137702900936739},
        {2.2083620647358009, -1.8815892978415467}};
    ASSERT_TRUE(expect_open_join(acute_corner(), 0.5, cut));
    const std::vector<Point2D> inner = {
        {0.0, -0.5},
        {4.2849738486193285, -0.5},
        {2.0347138870688708, -0.89678154482933858}};
    ASSERT_TRUE(expect_open_join(acute_corner(), -0.5, inner));
    return true;
}

TEST_CASE(Edit_OffsetOpenNearStraightAndRightAngle) {
    const double a = 2.0 * PI / 180.0;
    const std::vector<Point2D> mild = {
        {0.0, 0.0},
        {10.0, 0.0},
        {10.0 + 10.0 * std::cos(-a), 10.0 * std::sin(-a)}};
    const std::vector<Point2D> miter = {
        {0.0, 1.0},
        {10.017455064928216, 1.0},
        {20.028807766893458, 0.650395859994086}};
    ASSERT_TRUE(expect_open_join(mild, 1.0, miter));
    ASSERT_TRUE(expect_open_join({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}}, 1.0,
                                 {{0.0, 1.0}, {9.0, 1.0}, {9.0, 10.0}}));
    ASSERT_TRUE(expect_open_join({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}}, -1.0,
                                 {{0.0, -1.0}, {11.0, -1.0}, {11.0, 10.0}}));
    return true;
}

TEST_CASE(Edit_OffsetOpenShortEdgeBesideCut) {
    const std::vector<Point2D> src = short_leg();
    const std::vector<Point2D> cut = {
        {0.0, 0.5},
        {11.963895343323735, 0.5},
        {12.02088344904325, -0.15137702900936623},
        {10.35227883704817, -0.44559704223867924},
        {10.35227883704817, src[2].y - 10.0}};
    ASSERT_TRUE(expect_open_join(src, 0.5, cut));
    const std::vector<Point2D> dropped = {
        {0.0, -0.5},
        {src[2].x - 0.5, -0.5},
        {src[2].x - 0.5, src[2].y - 10.0}};
    ASSERT_TRUE(expect_open_join(src, -0.5, dropped));
    return true;
}

TEST_CASE(Edit_OffsetOpenBulgeStaysChordAndCrossFails) {
    CadDatabase db;
    const uint64_t bulged = db.add_polyline(
        {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}}, {0.5, 0.0, 0.0}, false);
    const std::vector<uint64_t> copies = db.offset_entity(bulged, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{1});
    const CadEntity* off = db.get_entity(copies[0]);
    ASSERT_TRUE(off != nullptr);
    ASSERT_TRUE(off->bulges().empty());
    ASSERT_NEAR(off->points()[0].y, 1.0, 1e-12);
    ASSERT_NEAR(off->points()[1].x, 9.0, 1e-12);
    ASSERT_NEAR(off->points()[1].y, 1.0, 1e-12);
    ASSERT_NEAR(off->points()[2].x, 9.0, 1e-12);

    CadDatabase crossed;
    const std::vector<Point2D> bow = {
        {0.0, 0.0}, {4.0, 0.0}, {4.0, 2.0}, {1.0, 2.0}, {1.0, -1.0}};
    const uint64_t id = crossed.add_polyline(bow, false);
    const std::size_t depth = crossed.undo_depth();
    ASSERT_TRUE(crossed.offset_entity(id, 0.5).empty());
    ASSERT_TRUE(crossed.last_error() == KernelError::DegeneratePolyline);
    ASSERT_EQ(crossed.undo_depth(), depth);
    ASSERT_TRUE(crossed.get_entity(id) != nullptr);
    ASSERT_EQ(crossed.get_entity(id)->points().size(), bow.size());
    ASSERT_NEAR(crossed.get_entity(id)->points()[3].x, 1.0, 1e-12);
    return true;
}

TEST_CASE(Edit_OffsetOpenClearanceRejectsTheThreeProbes) {
    // A chain closer than |d| to the source is DegeneratePolyline.
    // The first probe's surviving segment runs through a source vertex.
    // The second would have been joined at the midpoint (10, 0.5), which
    // lies on the source. The third's rejoin is 0.187 from the source.
    const auto refused = [](const std::vector<Point2D>& src, double distance) {
        CadDatabase db;
        const uint64_t id = db.add_polyline(src, false);
        const std::size_t depth = db.undo_depth();
        const std::size_t before = db.size();
        if (!db.offset_entity(id, distance).empty()) {
            return false;
        }
        if (db.last_error() != KernelError::DegeneratePolyline) {
            return false;
        }
        if (db.undo_depth() != depth || db.size() != before) {
            return false;
        }
        const CadEntity* ent = db.get_entity(id);
        if (ent == nullptr || ent->points().size() != src.size()) {
            return false;
        }
        for (std::size_t i = 0; i < src.size(); ++i) {
            if (!ent->points()[i].exact_equal(src[i])) {
                return false;
            }
        }
        return true;
    };
    ASSERT_TRUE(refused({{0.0, 0.0}, {10.0, 0.0}, {8.0, 1.0}}, 1.0));
    ASSERT_TRUE(refused({{0.0, 0.0}, {10.0, 0.0}, {10.0, 1.0}, {0.0, 1.0}}, 0.8));
    ASSERT_TRUE(refused({{-3.8298509322309933, 9.0391205680527769},
                         {-6.3884556885489552, 4.3780035440101699},
                         {-4.5210277274836841, 0.72500943667639106},
                         {-4.2007796691370363, 4.9853983291659745}},
                        1.438900838974454));
    return true;
}

TEST_CASE(Edit_OffsetOpenLAndZigzagKeepExactPoints) {
    // Inner L: exact intersection, one |d| in from the corner.
    ASSERT_TRUE(expect_open_join({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}}, 1.0,
                                 {{0.0, 1.0}, {9.0, 1.0}, {9.0, 10.0}}));
    // Zigzag: inner intersection, then the outer miter. Its length is
    // sqrt(2), inside 4 times d, so the corner stays the exact miter.
    ASSERT_TRUE(expect_open_join({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {20.0, 10.0}}, 1.0,
                                 {{0.0, 1.0}, {9.0, 1.0}, {9.0, 11.0}, {20.0, 11.0}}));
    return true;
}

TEST_CASE(Edit_RefusalsLeaveTheOriginalGeometry) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t other = db.add_line({0.0, 2.0}, {10.0, 2.0});
    const uint64_t circle = db.add_circle({0.0, 0.0}, 4.0);
    const uint64_t closed = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}}, true);
    const uint64_t dim = db.add_dimension({0.0, 5.0}, {4.0, 5.0}, {2.0, 6.0});
    ASSERT_TRUE(line > 0 && other > 0 && circle > 0 && closed > 0 && dim > 0);

    ASSERT_TRUE(db.offset_entity(line, std::numeric_limits<double>::quiet_NaN()).empty());
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_TRUE(db.offset_entity(99, 1.0).empty());
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ASSERT_FALSE(db.trim_entity(dim, {line}, {2.0, 6.0}));
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityType);
    ASSERT_FALSE(db.trim_entity(line, {other}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_FALSE(db.trim_entity(line, {other}, {5.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    ASSERT_FALSE(db.extend_entity(circle, {line}, {4.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityType);
    ASSERT_FALSE(db.extend_entity(closed, {line}, {0.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityType);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 4.0, 1e-9);

    ASSERT_EQ(db.fillet_lines(line, line, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityId);
    ASSERT_EQ(db.fillet_lines(line, other, 0.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidRadius);
    ASSERT_EQ(db.fillet_lines(line, other, 1.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    const uint64_t east = db.add_line({0.0, 8.0}, {10.0, 8.0});
    const uint64_t north = db.add_line({0.0, 8.0}, {0.0, 18.0});
    ASSERT_TRUE(east > 0 && north > 0);
    ASSERT_EQ(db.chamfer_lines(east, north, 20.0, 20.0), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::OutOfReach);
    ASSERT_NEAR(db.get_entity(east)->end_pt().x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(north)->end_pt().y, 18.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(other)->end_pt().y, 2.0, 1e-9);
    return true;
}

TEST_CASE(Edit_ASharpOpenCornerCutsTheMiterAtFourWidths) {
    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {0.0, -1.0}});
    ASSERT_TRUE(id > 0);
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{1});
    const CadEntity* off = db.get_entity(copies[0]);
    ASSERT_TRUE(off != nullptr);
    ASSERT_FALSE(off->is_closed());
    ASSERT_EQ(off->points().size(), std::size_t{4});

    const double side = std::sqrt(101.0);
    const double reach = std::sqrt(202.0 + 20.0 * side);
    const double ux = (10.0 + side) / reach;
    const double uy = 1.0 / reach;
    const double along = 1.0 + (4.0 - uy) / (10.0 * ux);
    const double nx = 1.0 / side;
    const double ny = -10.0 / side;
    const double t = (nx * ux + ny * uy - 4.0) / (10.0 * ux + uy);

    ASSERT_NEAR(off->points()[0].x, 0.0, 1e-9);
    ASSERT_NEAR(off->points()[0].y, 1.0, 1e-9);
    ASSERT_NEAR(off->points()[1].x, 10.0 * along, 1e-9);
    ASSERT_NEAR(off->points()[1].y, 1.0, 1e-9);
    ASSERT_NEAR(off->points()[2].x, 10.0 + nx - 10.0 * t, 1e-9);
    ASSERT_NEAR(off->points()[2].y, ny - t, 1e-9);
    ASSERT_NEAR(off->points()[3].x, nx, 1e-9);
    ASSERT_NEAR(off->points()[3].y, -1.0 + ny, 1e-9);

    ASSERT_NEAR(db.get_entity(id)->points()[1].x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->points()[2].y, -1.0, 1e-9);
    return true;
}

TEST_CASE(Edit_ARepeatedPointDropsOutOfTheOffset) {
    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}});
    ASSERT_TRUE(id > 0);
    const std::vector<uint64_t> copies = db.offset_entity(id, 1.0);
    ASSERT_EQ(copies.size(), std::size_t{1});
    const CadEntity* off = db.get_entity(copies[0]);
    ASSERT_TRUE(off != nullptr);
    ASSERT_EQ(off->points().size(), std::size_t{3});
    ASSERT_NEAR(off->points()[0].x, 0.0, 1e-9);
    ASSERT_NEAR(off->points()[0].y, 1.0, 1e-9);
    ASSERT_NEAR(off->points()[1].x, 9.0, 1e-9);
    ASSERT_NEAR(off->points()[1].y, 1.0, 1e-9);
    ASSERT_NEAR(off->points()[2].x, 9.0, 1e-9);
    ASSERT_NEAR(off->points()[2].y, 5.0, 1e-9);
    ASSERT_EQ(db.get_entity(id)->points().size(), std::size_t{4});
    ASSERT_NEAR(db.get_entity(id)->points()[2].x, 10.0, 1e-9);
    return true;
}

TEST_CASE(Edit_OffsetBudgetOverflowIsWorkBudgetExceeded) {
    CadDatabase db;
    constexpr std::size_t n = 14143;
    std::vector<Point2D> verts;
    verts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        verts.push_back(Point2D{1000.0 * std::cos(t), 1000.0 * std::sin(t)});
    }
    const uint64_t id = db.add_polyline(verts, true);
    ASSERT_TRUE(id != 0);
    const std::size_t depth = db.undo_depth();
    ASSERT_TRUE(db.offset_entity(id, 2000.0).empty());
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_TRUE(db.get_entity(id) != nullptr);

    CadDatabase small;
    const uint64_t square = small.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}},
                                               true);
    ASSERT_TRUE(square != 0);
    detail::WorkBudget tight{0, 1, false};
    std::vector<uint64_t> over;
    {
        detail::BudgetScope scope(tight);
        over = small.offset_entity(square, 1.0);
    }
    ASSERT_TRUE(over.empty());
    ASSERT_EQ(small.last_error(), KernelError::WorkBudgetExceeded);
    ASSERT_EQ(tight.used, std::size_t{1});
    ASSERT_TRUE(tight.exceeded);
    ASSERT_TRUE(small.get_entity(square) != nullptr);
    return true;
}
