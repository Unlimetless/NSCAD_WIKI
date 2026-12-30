// NSCAD 2D CAD Kernel - Transform2D Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

TEST_CASE(Transform2D_Identity) {
    Transform2D t1;
    Transform2D t2 = Transform2D::identity();

    ASSERT_TRUE(t1.is_identity());
    ASSERT_TRUE(t2.is_identity());
    ASSERT_NEAR(t1.determinant(), 1.0, 1e-12);

    Point2D pt(15.2, -42.8);
    Point2D transformed = t1.transform(pt);
    ASSERT_NEAR(transformed.x, pt.x, 1e-12);
    ASSERT_NEAR(transformed.y, pt.y, 1e-12);

    Point2D op_transformed = t1 * pt;
    ASSERT_NEAR(op_transformed.x, pt.x, 1e-12);
    ASSERT_NEAR(op_transformed.y, pt.y, 1e-12);
    return true;
}

TEST_CASE(Transform2D_Translation) {
    Transform2D t = Transform2D::translation(10.5, -20.25);
    ASSERT_NEAR(t.tx(), 10.5, 1e-12);
    ASSERT_NEAR(t.ty(), -20.25, 1e-12);
    ASSERT_NEAR(t.determinant(), 1.0, 1e-12);

    Point2D pt(5.0, 10.0);
    Point2D p_out = t * pt;
    ASSERT_NEAR(p_out.x, 15.5, 1e-12);
    ASSERT_NEAR(p_out.y, -10.25, 1e-12);

    // Direction vectors are unaffected by translation
    Point2D vec(3.0, 4.0);
    Point2D v_out = t.transform_vector(vec);
    ASSERT_NEAR(v_out.x, 3.0, 1e-12);
    ASSERT_NEAR(v_out.y, 4.0, 1e-12);

    // Inverse translation
    bool ok = false;
    Transform2D inv = t.inverse(&ok);
    ASSERT_TRUE(ok);
    Point2D p_back = inv * p_out;
    ASSERT_NEAR(p_back.x, pt.x, 1e-12);
    ASSERT_NEAR(p_back.y, pt.y, 1e-12);
    return true;
}

TEST_CASE(Transform2D_Rotation) {
    // 90 degrees CCW rotation around origin
    Transform2D r90 = Transform2D::rotation(PI * 0.5);
    ASSERT_NEAR(r90.determinant(), 1.0, 1e-12);

    Point2D p1(1.0, 0.0);
    Point2D p1_rot = r90 * p1;
    ASSERT_NEAR(p1_rot.x, 0.0, 1e-9);
    ASSERT_NEAR(p1_rot.y, 1.0, 1e-9);

    Point2D p2(0.0, 1.0);
    Point2D p2_rot = r90 * p2;
    ASSERT_NEAR(p2_rot.x, -1.0, 1e-9);
    ASSERT_NEAR(p2_rot.y, 0.0, 1e-9);

    // 180 degrees rotation around a pivot point (5.0, 0.0)
    Point2D pivot(5.0, 0.0);
    Transform2D r_pivot = Transform2D::rotation(PI, pivot);
    Point2D test_pt(7.0, 0.0); // 2 units to right of pivot
    Point2D res_pt = r_pivot * test_pt;
    // Should end up 2 units to left of pivot -> (3.0, 0.0)
    ASSERT_NEAR(res_pt.x, 3.0, 1e-9);
    ASSERT_NEAR(res_pt.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Transform2D_Scaling) {
    // Non-uniform scaling around origin
    Transform2D s = Transform2D::scaling(2.5, -3.0);
    ASSERT_NEAR(s.determinant(), -7.5, 1e-12);

    Point2D pt(4.0, 2.0);
    Point2D s_pt = s * pt;
    ASSERT_NEAR(s_pt.x, 10.0, 1e-12);
    ASSERT_NEAR(s_pt.y, -6.0, 1e-12);

    // Scaling around pivot point (10.0, 10.0)
    Point2D pivot(10.0, 10.0);
    Transform2D s_piv = Transform2D::scaling(2.0, 2.0, pivot);
    Point2D pt2(12.0, 13.0); // Offset is (+2, +3) from pivot
    Point2D s_piv_pt = s_piv * pt2;
    // Scaled offset is (+4, +6) -> (14.0, 16.0)
    ASSERT_NEAR(s_piv_pt.x, 14.0, 1e-12);
    ASSERT_NEAR(s_piv_pt.y, 16.0, 1e-12);
    return true;
}

TEST_CASE(Transform2D_Mirror) {
    // 1. Mirror across X-axis
    Transform2D mx = Transform2D::mirror_x();
    ASSERT_NEAR(mx.determinant(), -1.0, 1e-12);
    Point2D p1(3.0, 5.0);
    Point2D p1_mx = mx * p1;
    ASSERT_NEAR(p1_mx.x, 3.0, 1e-12);
    ASSERT_NEAR(p1_mx.y, -5.0, 1e-12);

    // 2. Mirror across line y = x (passes through (0,0) and (1,1))
    Transform2D m_diag = Transform2D::mirror(Point2D(0.0, 0.0), Point2D(1.0, 1.0));
    ASSERT_NEAR(m_diag.determinant(), -1.0, 1e-12);
    Point2D p2(2.0, 7.0);
    Point2D p2_m = m_diag * p2;
    ASSERT_NEAR(p2_m.x, 7.0, 1e-9);
    ASSERT_NEAR(p2_m.y, 2.0, 1e-9);

    // 3. Mirror across vertical line x = 5.0 (passes through (5,0) and (5,10))
    Transform2D m_vert = Transform2D::mirror(Point2D(5.0, 0.0), Point2D(5.0, 10.0));
    Point2D p3(2.0, 8.0); // 3 units left of line
    Point2D p3_m = m_vert * p3;
    // Should be 3 units right of line -> x = 8.0, y unchanged
    ASSERT_NEAR(p3_m.x, 8.0, 1e-9);
    ASSERT_NEAR(p3_m.y, 8.0, 1e-9);

    // Double mirror is identity (involution)
    Transform2D double_m = m_vert * m_vert;
    ASSERT_TRUE(double_m.is_identity(1e-9));
    return true;
}

TEST_CASE(Transform2D_Composition) {
    Transform2D t = Transform2D::translation(10.0, 0.0);
    Transform2D r = Transform2D::rotation(PI * 0.5);

    // First rotate, then translate: M = T * R
    Transform2D m = t * r;
    Point2D pt(1.0, 0.0);
    // R(1, 0) -> (0, 1) -> T(0, 1) -> (10, 1)
    Point2D out = m * pt;
    ASSERT_NEAR(out.x, 10.0, 1e-9);
    ASSERT_NEAR(out.y, 1.0, 1e-9);

    // First translate, then rotate: M2 = R * T
    Transform2D m2 = r * t;
    // T(1, 0) -> (11, 0) -> R(11, 0) -> (0, 11)
    Point2D out2 = m2 * pt;
    ASSERT_NEAR(out2.x, 0.0, 1e-9);
    ASSERT_NEAR(out2.y, 11.0, 1e-9);

    // Composition is associative
    Transform2D s = Transform2D::scaling(2.0, 2.0);
    Transform2D c1 = (t * r) * s;
    Transform2D c2 = t * (r * s);
    ASSERT_TRUE(c1.nearly_equals(c2, 1e-12));
    return true;
}

TEST_CASE(Transform2D_InverseAndSingularity) {
    Transform2D m = Transform2D::translation(25.0, -14.0) *
                    Transform2D::rotation(0.75) *
                    Transform2D::scaling(1.5, 0.8);

    ASSERT_TRUE(m.is_invertible());

    bool ok = false;
    Transform2D inv = m.inverse(&ok);
    ASSERT_TRUE(ok);

    Transform2D prod = m * inv;
    ASSERT_TRUE(prod.is_identity(1e-9));

    Point2D original(12.34, 56.78);
    Point2D forward = m * original;
    Point2D back = inv * forward;
    ASSERT_NEAR(back.x, original.x, 1e-9);
    ASSERT_NEAR(back.y, original.y, 1e-9);

    // Singular matrix (non-invertible)
    Transform2D singular(1.0, 2.0, 0.0,
                         2.0, 4.0, 0.0); // det = 1*4 - 2*2 = 0
    ASSERT_FALSE(singular.is_invertible());
    bool singular_ok = true;
    Transform2D inv_sing = singular.inverse(&singular_ok);
    ASSERT_FALSE(singular_ok);
    ASSERT_TRUE(inv_sing.is_identity());
    return true;
}

TEST_CASE(Transform2D_BoundsTransformation) {
    Bounds2D box(Point2D(0.0, 0.0), Point2D(10.0, 5.0));

    // 1. Translation
    Transform2D t = Transform2D::translation(20.0, 30.0);
    Bounds2D t_box = t.transform_bounds(box);
    ASSERT_FALSE(t_box.empty);
    ASSERT_NEAR(t_box.min_pt.x, 20.0, 1e-12);
    ASSERT_NEAR(t_box.min_pt.y, 30.0, 1e-12);
    ASSERT_NEAR(t_box.max_pt.x, 30.0, 1e-12);
    ASSERT_NEAR(t_box.max_pt.y, 35.0, 1e-12);

    // 2. 90-degree rotation: [0, 10] x [0, 5] -> [-5, 0] x [0, 10]
    Transform2D r90 = Transform2D::rotation(PI * 0.5);
    Bounds2D r_box = r90.transform_bounds(box);
    ASSERT_NEAR(r_box.min_pt.x, -5.0, 1e-9);
    ASSERT_NEAR(r_box.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(r_box.max_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(r_box.max_pt.y, 10.0, 1e-9);

    // 3. Empty box preserves empty
    Bounds2D empty_box;
    Bounds2D res_empty = t.transform_bounds(empty_box);
    ASSERT_TRUE(res_empty.empty);
    return true;
}

TEST_CASE(Transform2D_TransformPoints) {
    Transform2D t = Transform2D::translation(5.0, 10.0);
    std::vector<Point2D> pts = {
        {0.0, 0.0},
        {1.0, 2.0},
        {3.0, 4.0}
    };

    auto res = t.transform_points(pts);
    ASSERT_EQ(res.size(), pts.size());
    ASSERT_NEAR(res[0].x, 5.0, 1e-12);
    ASSERT_NEAR(res[0].y, 10.0, 1e-12);
    ASSERT_NEAR(res[1].x, 6.0, 1e-12);
    ASSERT_NEAR(res[1].y, 12.0, 1e-12);
    ASSERT_NEAR(res[2].x, 8.0, 1e-12);
    ASSERT_NEAR(res[2].y, 14.0, 1e-12);

    ASSERT_TRUE(t.transform_points({}).empty());
    return true;
}

TEST_CASE(Transform2D_ZeroAxisMirrorAndSingularInverse) {
    const Transform2D rejected = Transform2D::mirror({2.0, 3.0}, {2.0, 3.0});
    ASSERT_EQ(rejected.validate(), KernelError::InvalidCoordinates);
    ASSERT_FALSE(std::isfinite(rejected.determinant()));
    const Point2D image = rejected * Point2D{0.0, 0.0};
    ASSERT_FALSE(std::isfinite(image.x));
    ASSERT_FALSE(std::isfinite(image.y));

    volatile double dx = 1e-12;
    const Transform2D short_axis = Transform2D::mirror({0.0, 0.0}, {dx, 0.0});
    ASSERT_EQ(short_axis.validate(), KernelError::None);
    ASSERT_TRUE(short_axis.determinant() < 0.0);
    const Point2D flipped = short_axis * Point2D{1.0, 0.5};
    ASSERT_NEAR(flipped.x, 1.0, 1e-6);
    ASSERT_NEAR(flipped.y, -0.5, 1e-6);

    bool ok = true;
    const Transform2D inv = Transform2D::scaling(0.0, 1.0).inverse(&ok);
    ASSERT_FALSE(ok);
    ASSERT_TRUE(inv.is_identity());
    const Point2D kept = inv * Point2D{5.0, 5.0};
    ASSERT_NEAR(kept.x, 5.0, 1e-12);
    ASSERT_NEAR(kept.y, 5.0, 1e-12);

    const Transform2D shift = Transform2D::translation(1.0, 0.0);
    ASSERT_TRUE(shift.nearly_equals(Transform2D::translation(1.0, 1e-9), 1e-6));
    ASSERT_FALSE(shift.nearly_equals(Transform2D::translation(1.0, 0.01), 1e-6));
    return true;
}

TEST_CASE(Transform2D_AChangeOnEachTermMovesAPoint) {
    const Point2D p{1.0, 1.0};
    const Point2D wide = Transform2D::scaling(2.0, 1.0) * p;
    ASSERT_NEAR(wide.x, 2.0, 1e-12);
    ASSERT_NEAR(wide.y, 1.0, 1e-12);
    ASSERT_FALSE(Transform2D::scaling(2.0, 1.0).is_identity());

    const Point2D sheared = Transform2D::shear(0.2, 0.0) * Point2D{0.0, 1.0};
    ASSERT_NEAR(sheared.x, 0.2, 1e-12);
    ASSERT_NEAR(sheared.y, 1.0, 1e-12);

    const Point2D right = Transform2D::translation(3.0, 0.0) * p;
    ASSERT_NEAR(right.x, 4.0, 1e-12);
    ASSERT_NEAR(right.y, 1.0, 1e-12);

    const Point2D lifted = Transform2D::shear(0.0, 0.2) * Point2D{1.0, 0.0};
    ASSERT_NEAR(lifted.x, 1.0, 1e-12);
    ASSERT_NEAR(lifted.y, 0.2, 1e-12);

    const Point2D tall = Transform2D::scaling(1.0, 2.0) * p;
    ASSERT_NEAR(tall.x, 1.0, 1e-12);
    ASSERT_NEAR(tall.y, 2.0, 1e-12);

    const Point2D up = Transform2D::translation(0.0, 3.0) * p;
    ASSERT_NEAR(up.x, 1.0, 1e-12);
    ASSERT_NEAR(up.y, 4.0, 1e-12);
    return true;
}

// A move of (10, 0) is the same move twice, and it is not a move of (0, 10).
// The point (0, 0) lands at (10, 0).
TEST_CASE(Transform2D_AMoveEqualsTheSameMove) {
    const Transform2D right = Transform2D::translation(10.0, 0.0);
    const Transform2D again = Transform2D::translation(10.0, 0.0);
    const Transform2D up = Transform2D::translation(0.0, 10.0);
    ASSERT_TRUE(right == again);
    ASSERT_FALSE(right == up);
    const Point2D landed = right * Point2D{0.0, 0.0};
    ASSERT_NEAR(landed.x, 10.0, 0.0);
    ASSERT_NEAR(landed.y, 0.0, 0.0);
    return true;
}

TEST_CASE(Transform2D_DetEpsBoundary) {
    auto rejected = [](const Transform2D& t) {
        ASSERT_FALSE(t.is_invertible());
        ASSERT_EQ(t.validate(), KernelError::SingularTransform);
        bool ok = true;
        const Transform2D inv = t.inverse(&ok);
        ASSERT_FALSE(ok);
        ASSERT_TRUE(inv.is_identity());
        return true;
    };
    // m11 is 1, so scale is 1 and the relative threshold equals DET_EPS.
    ASSERT_TRUE(rejected(Transform2D(policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0)));
    ASSERT_TRUE(rejected(Transform2D(-policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0)));
    ASSERT_TRUE(rejected(Transform2D(std::nextafter(policy::DET_EPS, 0.0), 0.0, 0.0, 0.0, 1.0, 0.0)));

    const Transform2D above(std::nextafter(policy::DET_EPS, 1.0), 0.0, 0.0, 0.0, 1.0, 0.0);
    ASSERT_TRUE(above.is_invertible());
    ASSERT_EQ(above.validate(), KernelError::None);
    bool ok = false;
    (void)above.inverse(&ok);
    ASSERT_TRUE(ok);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Transform2D broken(nan, 0.0, 0.0, 0.0, 1.0, 0.0);
    ASSERT_FALSE(broken.is_invertible());
    ASSERT_EQ(broken.validate(), KernelError::InvalidCoordinates);
    bool nan_ok = true;
    const Transform2D nan_inv = broken.inverse(&nan_ok);
    ASSERT_FALSE(nan_ok);
    ASSERT_TRUE(nan_inv.is_identity());
    return true;
}

TEST_CASE(Transform2D_NearlyEqualsRejectsNonFinite) {
    const Transform2D id = Transform2D::identity();
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(Transform2D::rotation(nan).nearly_equals(id));
    ASSERT_FALSE(Transform2D::rotation(pos_inf).nearly_equals(id));
    const Transform2D inf_shift = Transform2D::translation(pos_inf, 0.0);
    ASSERT_FALSE(inf_shift.nearly_equals(inf_shift));
    ASSERT_FALSE(id.nearly_equals(id, nan));
    ASSERT_FALSE(id.nearly_equals(id, pos_inf));
    ASSERT_FALSE(id.nearly_equals(id, -1.0));
    ASSERT_TRUE(Transform2D::translation(1.0, 0.0).nearly_equals(Transform2D::translation(1.0, 0.0)));
    return true;
}

TEST_CASE(Transform2D_UniformScaleInverseCloses) {
    const double scales[2] = {1e6, 1e8};
    const Point2D p{1e8, -4e7};
    for (double s : scales) {
        volatile double sv = s;
        const Transform2D forward = Transform2D::scaling(sv);
        ASSERT_TRUE(forward.is_invertible());
        ASSERT_EQ(forward.validate(), KernelError::None);
        bool ok1 = false;
        const Transform2D inv = forward.inverse(&ok1);
        ASSERT_TRUE(ok1);
        ASSERT_TRUE(inv.is_invertible());
        ASSERT_EQ(inv.validate(), KernelError::None);
        bool ok2 = false;
        const Transform2D back = inv.inverse(&ok2);
        ASSERT_TRUE(ok2);
        ASSERT_EQ(back.validate(), KernelError::None);
        ASSERT_TRUE(back.nearly_equals(forward, policy::GEOMETRIC_EPS));
        const Point2D round = forward * (inv * p);
        ASSERT_NEAR(round.x, p.x, policy::GEOMETRIC_EPS);
        ASSERT_NEAR(round.y, p.y, policy::GEOMETRIC_EPS);
    }
    return true;
}

TEST_CASE(Transform2D_OverflowDeterminantIsSingular) {
    volatile double big = 1e200;
    const Transform2D huge = Transform2D::scaling(big);
    ASSERT_FALSE(std::isfinite(huge.determinant()));
    ASSERT_FALSE(huge.is_invertible());
    ASSERT_FALSE(huge.is_invertible(-1.0));
    ASSERT_EQ(huge.validate(), KernelError::SingularTransform);
    bool ok = true;
    const Transform2D inv = huge.inverse(&ok);
    ASSERT_FALSE(ok);
    ASSERT_TRUE(inv.is_identity());
    const Point2D kept = inv * Point2D{1e8, -1e8};
    ASSERT_NEAR(kept.x, 1e8, 0.0);
    ASSERT_NEAR(kept.y, -1e8, 0.0);
    return true;
}

TEST_CASE(Transform2D_NonFiniteCornerIsEmpty) {
    const Bounds2D box(Point2D{0.0, 0.0}, Point2D{2.0, 1.0});
    volatile double big = 1e308;
    const Bounds2D dropped = Transform2D::scaling(big, 1.0).transform_bounds(box);
    ASSERT_TRUE(dropped.empty);

    Bounds2D nan_box(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    nan_box.empty = false;
    nan_box.max_pt.x = std::numeric_limits<double>::quiet_NaN();
    const Bounds2D nan_out = Transform2D::identity().transform_bounds(nan_box);
    ASSERT_TRUE(nan_out.empty);
    return true;
}

TEST_CASE(Transform2D_IsInvertibleRejectsNegativeAndNonFiniteEps) {
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    volatile double neg_inf = -std::numeric_limits<double>::infinity();

    const Transform2D singular(1.0, 2.0, 0.0,
                               2.0, 4.0, 0.0);
    ASSERT_FALSE(singular.is_invertible(-1.0));
    ASSERT_FALSE(singular.is_invertible(neg_inf));
    ASSERT_FALSE(singular.is_invertible(nan));
    ASSERT_FALSE(singular.is_invertible(pos_inf));

    const Transform2D id = Transform2D::identity();
    ASSERT_FALSE(id.is_invertible(-1.0));
    ASSERT_FALSE(id.is_invertible(neg_inf));
    ASSERT_FALSE(id.is_invertible(nan));
    ASSERT_FALSE(id.is_invertible(pos_inf));
    ASSERT_TRUE(id.is_invertible(0.0));
    return true;
}

TEST_CASE(Transform2D_InverseValidatesInputAndResult) {
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();

    // Non-finite translation on an invertible linear part must fail closed.
    {
        bool ok = true;
        const Transform2D inv = Transform2D::translation(nan, 0.0).inverse(&ok);
        ASSERT_FALSE(ok);
        ASSERT_TRUE(inv.is_identity());
    }
    {
        bool ok = true;
        const Transform2D inv = Transform2D::translation(pos_inf, 0.0).inverse(&ok);
        ASSERT_FALSE(ok);
        ASSERT_TRUE(inv.is_identity());
    }

    // Valid input whose inverse translation overflows to -Inf must fail closed.
    {
        const Transform2D t(1e-150, 0.0, 1e200,
                            0.0, 1e-150, 0.0);
        ASSERT_EQ(t.validate(), KernelError::None);
        bool ok = true;
        const Transform2D inv = t.inverse(&ok);
        ASSERT_FALSE(ok);
        ASSERT_TRUE(inv.is_identity());
    }

    // Valid input with subnormal det whose inverse produces Inf/NaN entries must fail closed.
    {
        const Transform2D t = Transform2D::scaling(1e-155, 1e-155);
        ASSERT_EQ(t.validate(), KernelError::None);
        bool ok = true;
        const Transform2D inv = t.inverse(&ok);
        ASSERT_FALSE(ok);
        ASSERT_TRUE(inv.is_identity());
    }
    return true;
}

TEST_CASE(Transform2D_IsIdentityRejectsNonFiniteAndNegativeEps) {
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    volatile double neg_inf = -std::numeric_limits<double>::infinity();

    const Transform2D id = Transform2D::identity();
    const Transform2D far_shift = Transform2D::translation(1e6, 1e6);
    const Transform2D inf_lin(pos_inf, 0.0, 0.0,
                              0.0, 1.0, 0.0);
    const Transform2D nan_lin(nan, 0.0, 0.0,
                              0.0, 1.0, 0.0);

    ASSERT_FALSE(far_shift.is_identity(pos_inf));
    ASSERT_FALSE(id.is_identity(pos_inf));
    ASSERT_FALSE(inf_lin.is_identity(pos_inf));
    ASSERT_FALSE(id.is_identity(nan));
    ASSERT_FALSE(id.is_identity(neg_inf));
    ASSERT_FALSE(id.is_identity(-1.0));
    ASSERT_FALSE(nan_lin.is_identity(1.0));
    ASSERT_TRUE(id.is_identity(0.0));
    return true;
}
