// NSCAD 2D CAD Kernel - intersection snap tests
//
// the intersection snap section of SnapEngine used to
// compute the intersection of every i<j pair of the candidate list, and then
// threw away almost all of them, because test_candidate_point() rejects every
// point that is farther than tolerance_ from the cursor.
//
// The section now first keeps only the candidates whose conservative bounding
// box, expanded by tolerance_ + 2 * policy::GEOMETRIC_EPS, contains the
// cursor. An accepted intersection lies on BOTH entities and is within
// tolerance_ of the cursor, so both entities pass that test: the filter never
// drops a valid result.
//
// is a performance fix with unchanged observable behavior, so these
// tests pin the exact results of the intersection snap through the span
// overload with SNAP_INTERSECTION only: the accepted point, the mode and the
// reported entity id.
#include "test_framework.h"
#include "kernel.h"

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

CadEntity make_line(uint64_t id, Point2D a, Point2D b) {
    CadEntity e;
    e.id = id;
    e.become(EntityType::Line);
    e.start_pt() = a;
    e.end_pt() = b;
    return e;
}

CadEntity make_circle(uint64_t id, Point2D center, double radius) {
    CadEntity e;
    e.id = id;
    e.become(EntityType::Circle);
    e.center_pt() = center;
    e.radius() = radius;
    return e;
}

CadEntity make_arc(uint64_t id, Point2D center, double radius,
                   double start_angle, double end_angle) {
    CadEntity e;
    e.id = id;
    e.become(EntityType::Arc);
    e.center_pt() = center;
    e.radius() = radius;
    e.start_angle() = start_angle;
    e.end_angle() = end_angle;
    return e;
}

// Two snap results are identical when they agree on the hit, the point, the
// mode and the entity id.
bool same_result(const SnapResult& a, const SnapResult& b) {
    return a.snapped == b.snapped &&
           a.mode == b.mode &&
           a.entity_id == b.entity_id &&
           a.point.exact_equal(b.point);
}

} // namespace

// 1) Two crossing lines: the crossing point is at the cursor, so the cursor
//    snaps to it. The reported id is the id of the FIRST entity of the pair.
TEST_CASE(SnapIntersection_LineCrossLineSnapsToCursor) {
    const CadEntity l1 = make_line(10, Point2D{0.0, 5.0}, Point2D{10.0, 5.0});
    const CadEntity l2 = make_line(20, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});

    const CadEntity* candidates[] = {&l1, &l2};
    SnapEngine engine(SNAP_INTERSECTION, 2.0);

    const SnapResult res = engine.snap(Point2D{5.0, 5.0}, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, uint64_t{10});
    ASSERT_NEAR(res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(res.point.y, 5.0, 1e-9);
    ASSERT_NEAR(res.distance, 0.0, 1e-9);
    return true;
}

// 2) Line vs circle: the line cuts the circle at (5,0) and (-5,0); only the
//    one inside the snap tolerance is accepted.
TEST_CASE(SnapIntersection_LineCrossCircleSnapsToPoint) {
    const CadEntity line = make_line(101, Point2D{-10.0, 0.0}, Point2D{10.0, 0.0});
    const CadEntity circle = make_circle(102, Point2D{0.0, 0.0}, 5.0);

    const CadEntity* candidates[] = {&line, &circle};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    const SnapResult res = engine.snap(Point2D{5.0, 0.0}, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, uint64_t{101});
    ASSERT_NEAR(res.point.x, 5.0, 1e-6);
    ASSERT_NEAR(res.point.y, 0.0, 1e-6);
    return true;
}

// 3) Circle vs circle: the two circles meet at (3,4) and (3,-4); the cursor
//    selects the (3,4) intersection.
TEST_CASE(SnapIntersection_CircleCrossCircleSnapsToPoint) {
    const CadEntity c1 = make_circle(201, Point2D{0.0, 0.0}, 5.0);
    const CadEntity c2 = make_circle(202, Point2D{6.0, 0.0}, 5.0);

    const CadEntity* candidates[] = {&c1, &c2};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    const SnapResult res = engine.snap(Point2D{3.0, 4.0}, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, uint64_t{201});
    ASSERT_NEAR(res.point.x, 3.0, 1e-6);
    ASSERT_NEAR(res.point.y, 4.0, 1e-6);
    return true;
}

// 4) Line vs arc: the horizontal line y=3 cuts the upper half circle at
//    (-4,3) and (4,3); only (4,3) is inside the snap tolerance.
TEST_CASE(SnapIntersection_LineCrossArcSnapsToPoint) {
    const CadEntity line = make_line(301, Point2D{-10.0, 3.0}, Point2D{10.0, 3.0});
    const CadEntity arc = make_arc(302, Point2D{0.0, 0.0}, 5.0, 0.0, PI);

    const CadEntity* candidates[] = {&line, &arc};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    const SnapResult res = engine.snap(Point2D{4.0, 3.0}, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, uint64_t{301});
    ASSERT_NEAR(res.point.x, 4.0, 1e-6);
    ASSERT_NEAR(res.point.y, 3.0, 1e-6);
    return true;
}

// 5) Arc vs arc: two upper half circles meet at (3,4); the lower meeting
//    point is outside both arcs.
TEST_CASE(SnapIntersection_ArcCrossArcSnapsToPoint) {
    const CadEntity a1 = make_arc(401, Point2D{0.0, 0.0}, 5.0, 0.0, PI);
    const CadEntity a2 = make_arc(402, Point2D{6.0, 0.0}, 5.0, 0.0, PI);

    const CadEntity* candidates[] = {&a1, &a2};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    const SnapResult res = engine.snap(Point2D{3.0, 4.0}, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, uint64_t{401});
    ASSERT_NEAR(res.point.x, 3.0, 1e-6);
    ASSERT_NEAR(res.point.y, 4.0, 1e-6);
    return true;
}

// 6) An intersection that is farther from the cursor than the tolerance is
//    not snapped, even though both entities are in the candidate list.
TEST_CASE(SnapIntersection_FarIntersectionIsNotSnapped) {
    const CadEntity l1 = make_line(501, Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    const CadEntity l2 = make_line(502, Point2D{5.0, -5.0}, Point2D{5.0, 5.0});

    const CadEntity* candidates[] = {&l1, &l2};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    // The lines cross at (5,0), the cursor is 3 units away.
    const SnapResult res = engine.snap(Point2D{5.0, 3.0}, candidates);

    ASSERT_FALSE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::None);
    return true;
}

// 7) Entities that are far away from the cursor do not change the result:
//    the same cursor with the two crossing lines only and with the two
//    crossing lines plus 3000 far lines (before and after the crossing
//    lines) gives the identical point, mode and id.
TEST_CASE(SnapIntersection_FarEntitiesDoNotChangeResult) {
    const CadEntity l1 = make_line(601, Point2D{0.0, 5.0}, Point2D{10.0, 5.0});
    const CadEntity l2 = make_line(602, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});
    const Point2D cursor{5.0, 5.0};

    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    const CadEntity* small[] = {&l1, &l2};
    const SnapResult reference = engine.snap(cursor, small);
    ASSERT_TRUE(reference.snapped);
    ASSERT_TRUE(reference.mode == SnapMode::Intersection);
    ASSERT_EQ(reference.entity_id, uint64_t{601});
    ASSERT_NEAR(reference.point.x, 5.0, 1e-9);
    ASSERT_NEAR(reference.point.y, 5.0, 1e-9);

    // 3000 far lines, stored in one block so the pointers stay valid.
    std::vector<CadEntity> far;
    far.reserve(3000);
    for (int i = 0; i < 3000; ++i) {
        const double x = 1000.0 + static_cast<double>(i);
        far.push_back(make_line(static_cast<uint64_t>(10000 + i),
                                Point2D{x, 0.0}, Point2D{x, 1.0}));
    }

    std::vector<const CadEntity*> candidates;
    candidates.reserve(far.size() * 2 + 2);
    // Far entities BEFORE the crossing lines.
    for (const CadEntity& e : far) candidates.push_back(&e);
    candidates.push_back(&l1);
    candidates.push_back(&l2);
    // Far entities AFTER the crossing lines.
    for (const CadEntity& e : far) candidates.push_back(&e);

    const SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(same_result(res, reference));
    ASSERT_EQ(res.entity_id, uint64_t{601});
    ASSERT_NEAR(res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(res.point.y, 5.0, 1e-9);
    return true;
}

// 8) Null pointers inside the candidate span are tolerated.
TEST_CASE(SnapIntersection_NullCandidatesAreTolerated) {
    const CadEntity l1 = make_line(701, Point2D{0.0, 5.0}, Point2D{10.0, 5.0});
    const CadEntity l2 = make_line(702, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});

    const CadEntity* candidates[] = {nullptr, &l1, nullptr, &l2, nullptr};
    SnapEngine engine(SNAP_INTERSECTION, 2.0);

    const SnapResult res = engine.snap(Point2D{5.0, 5.0}, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, uint64_t{701});
    ASSERT_NEAR(res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(res.point.y, 5.0, 1e-9);
    return true;
}
