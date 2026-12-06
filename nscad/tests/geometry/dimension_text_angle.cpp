// NSCAD 2D CAD Kernel - one readable text angle for both pick orders
// (part 1 of 2: calculate, calculate_radial, calculate_diameter; part 2
// of 2: transform_selection)
//
// A dimension measures an undirected segment, so its text angle must be the
// same for a to b and for b to a: f(theta) = f(theta + PI). Four copies of
// the old fold kept the closed window [-PI/2 - eps, PI/2 + eps], which holds
// both +PI/2 and -PI/2, so (0,0) to (0,10) gave +PI/2 and (0,10) to (0,0)
// gave -PI/2, in calculate, calculate_radial, calculate_diameter and after
// transform_selection. The shared helper keeps the half-open window
// (-PI/2 + eps, PI/2 + eps] of width PI: vertical text is +PI/2, as
// Selection_TransformDimensionRebuildsAutoText already expects. Part 2
// moves transform_selection to the same helper.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

// Two atan2 results of opposite directions differ by PI up to rounding, so
// the folded angles agree to a few ulp of PI.
constexpr double kTol = 1e-12;

double aligned(const Point2D& a, const Point2D& b) {
    return Dimension::calculate(a, b, 2.0).text_rotation;
}

// True when angle lies in (-PI/2 + eps, PI/2 + eps].
bool in_window(double angle) {
    return angle > -PI * 0.5 + policy::ANGLE_EPS && !(angle > PI * 0.5 + policy::ANGLE_EPS);
}

} // namespace

TEST_CASE(DimensionTextAngle_Vertical_BothOrders_PlusHalfPi) {
    ASSERT_NEAR(aligned({0.0, 0.0}, {0.0, 10.0}), PI * 0.5, kTol);
    ASSERT_NEAR(aligned({0.0, 10.0}, {0.0, 0.0}), PI * 0.5, kTol);
    ASSERT_NEAR(Dimension::calculate({0.0, 10.0}, {0.0, 0.0}, Point2D{3.0, 5.0}).text_rotation, PI * 0.5, kTol);
    ASSERT_NEAR(Dimension::calculate_diameter({0.0, 5.0}, {0.0, -5.0}).text_rotation, PI * 0.5, kTol);
    ASSERT_NEAR(Dimension::calculate_diameter({0.0, -5.0}, {0.0, 5.0}).text_rotation, PI * 0.5, kTol);
    ASSERT_NEAR(Dimension::calculate_radial({0.0, 0.0}, {0.0, -5.0}).text_rotation, PI * 0.5, kTol);
    ASSERT_NEAR(Dimension::calculate_radial({0.0, 0.0}, {0.0, 5.0}).text_rotation, PI * 0.5, kTol);
    // Horizontal stays 0 either way.
    ASSERT_NEAR(aligned({10.0, 0.0}, {0.0, 0.0}), 0.0, kTol);
    ASSERT_NEAR(aligned({0.0, 0.0}, {10.0, 0.0}), 0.0, kTol);
    return true;
}

// theta and theta + PI give the same angle, for a sweep of directions and
// for the directions right at and around the cut.
TEST_CASE(DimensionTextAngle_ThetaAndThetaPlusPi_SameAngle) {
    std::vector<double> thetas;
    for (int k = 0; k < 720; ++k) {
        thetas.push_back(-PI + k * (PI / 360.0) + 1e-3);
    }
    for (double d : {0.0, 1e-10, -1e-10, 0.5 * policy::ANGLE_EPS, -0.5 * policy::ANGLE_EPS,
                     2.0 * policy::ANGLE_EPS, -2.0 * policy::ANGLE_EPS}) {
        thetas.push_back(PI * 0.5 + d);
        thetas.push_back(-PI * 0.5 + d);
    }
    for (double t : thetas) {
        const Point2D a{0.0, 0.0};
        const Point2D b{10.0 * std::cos(t), 10.0 * std::sin(t)};
        const double ab = aligned(a, b);
        const double ba = aligned(b, a);
        ASSERT_NEAR(ab, ba, kTol);
        ASSERT_TRUE(in_window(ab));
        ASSERT_TRUE(in_window(ba));
        ASSERT_NEAR(Dimension::calculate_diameter(a, b).text_rotation,
                    Dimension::calculate_diameter(b, a).text_rotation, kTol);
    }
    return true;
}

TEST_CASE(DimensionTextAngle_NearVertical_BothOrders_Same) {
    const double down = aligned({1e-9, 10.0}, {0.0, 0.0});
    const double up = aligned({0.0, 0.0}, {1e-9, 10.0});
    ASSERT_NEAR(down, up, kTol);
    ASSERT_NEAR(up, PI * 0.5 - 1e-10, kTol);
    return true;
}

// A downward chain and its exploded text read upward.
TEST_CASE(DimensionTextAngle_ChainDownward_TextPlusHalfPi) {
    CadDatabase db;
    const std::vector<Point2D> pts{{0.0, 20.0}, {0.0, 10.0}, {0.0, 0.0}};
    const auto ids = Dimension::measure_chain(db, pts, 2.0);
    ASSERT_EQ(ids.size(), std::size_t{2});
    for (const std::uint64_t id : ids) {
        const CadEntity* dim = db.get_entity(id);
        ASSERT_TRUE(dim != nullptr);
        ASSERT_NEAR(dim->rotation_rad(), PI * 0.5, kTol);
        bool saw_text = false;
        for (const CadEntity& e : Dimension::explode(*dim)) {
            if (e.type() == EntityType::Text) {
                saw_text = true;
                ASSERT_NEAR(e.rotation_rad(), PI * 0.5, kTol);
            }
        }
        ASSERT_TRUE(saw_text);
    }
    return true;
}

// Rotating a horizontal dimension by -90 or +90 degrees
// makes it vertical; both give +PI/2, the angle calculate gives for that
// vertical segment.
TEST_CASE(DimensionTextAngle_TransformToVertical_PlusHalfPi) {
    for (double turn : {-PI * 0.5, PI * 0.5}) {
        CadDatabase db;
        const auto id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0);
        ASSERT_TRUE(id != 0u);
        SelectionSet sel;
        sel.add(id);
        db.set_selection(sel);
        ASSERT_EQ(db.transform_selection(Transform2D::rotation(turn, {0.0, 0.0})), std::size_t{1});
        const CadEntity* dim = db.get_entity(id);
        ASSERT_TRUE(dim != nullptr);
        ASSERT_NEAR(dim->rotation_rad(), PI * 0.5, 1e-9);
        ASSERT_NEAR(dim->rotation_rad(), aligned(dim->origin1(), dim->origin2()), 1e-9);
    }
    return true;
}
