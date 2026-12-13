// Isolated Transform2D measurements. Every printf is one reported result.
#include "nscad/entities.hpp"
#include "nscad/policy.hpp"
#include "nscad/transform2d.hpp"

#include <cfenv>
#include <cinttypes>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadBlock;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::Transform2D;

namespace {

std::uint64_t bits_of(double x) {
    std::uint64_t u = 0;
    std::memcpy(&u, &x, sizeof(u));
    return u;
}

int ker(KernelError e) { return static_cast<int>(e); }

int nan_count(const Transform2D& t) {
    const double c[6] = {t.m00(), t.m01(), t.m02(), t.m10(), t.m11(), t.m12()};
    int n = 0;
    for (double v : c) {
        if (std::isnan(v)) {
            ++n;
        }
    }
    return n;
}

double max_abs_coeff(const Transform2D& a, const Transform2D& b) {
    const double d[6] = {
        std::fabs(a.m00() - b.m00()), std::fabs(a.m01() - b.m01()), std::fabs(a.m02() - b.m02()),
        std::fabs(a.m10() - b.m10()), std::fabs(a.m11() - b.m11()), std::fabs(a.m12() - b.m12())};
    double m = 0.0;
    for (double v : d) {
        if (v > m) {
            m = v;
        }
    }
    return m;
}

void trig_line(const char* name, double angle) {
    const Transform2D r = Transform2D::rotation(angle);
    const Point2D p = r.transform(Point2D{1.0e8, 0.0});
    std::printf("trig %s %016" PRIx64 " %016" PRIx64 " %016" PRIx64 " %016" PRIx64 " %016" PRIx64 "\n",
                name, bits_of(angle), bits_of(r.m10()), bits_of(r.m00()), bits_of(p.x), bits_of(p.y));
}

void probe_inverse(const char* name, const Transform2D& t) {
    std::feclearexcept(FE_ALL_EXCEPT);
    const bool invertible = t.is_invertible();
    const int flags_pred = std::fetestexcept(FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW);
    const double det = t.determinant();
    bool ok = false;
    std::feclearexcept(FE_ALL_EXCEPT);
    const Transform2D inv = t.inverse(&ok);
    const int flags_inv = std::fetestexcept(FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW);
    const Point2D back = t.transform(inv.transform(Point2D{1.0e8, -1.0e8}));
    const double dx = back.x - 1.0e8;
    const double dy = back.y - (-1.0e8);
    std::printf(
        "inverse %s det %a invertible %d validate %d ok %d nans %d "
        "inv_m00 %a inv_m11 %a inv_validate %d "
        "flags_pred %d flags_inv %d round_dx %a round_dy %a\n",
        name, det, invertible ? 1 : 0, ker(t.validate()), ok ? 1 : 0, nan_count(inv), inv.m00(),
        inv.m11(), ker(inv.validate()), flags_pred, flags_inv, dx, dy);
}

void fixed_point(const char* name, double angle, const Point2D& pivot) {
    const Transform2D r = Transform2D::rotation(angle, pivot);
    const Point2D q = r.transform(pivot);
    std::printf("fixed %s dx %a dy %a hypot %a\n", name, q.x - pivot.x, q.y - pivot.y,
                std::hypot(q.x - pivot.x, q.y - pivot.y));
}

CadEntity make_insert(const Point2D& at, const Point2D& scale, double rotation) {
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.insert_pt() = at;
    ins.scale() = scale;
    ins.rotation_rad() = rotation;
    return ins;
}

void run_measurements() {
    std::printf("fenv FE_INVALID %d FE_DIVBYZERO %d FE_OVERFLOW %d FE_UNDERFLOW %d FE_INEXACT %d\n",
                FE_INVALID, FE_DIVBYZERO, FE_OVERFLOW, FE_UNDERFLOW, FE_INEXACT);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const Transform2D id = Transform2D::identity();

    std::printf("identity_eq_default %d det %a validate %d\n", (id == Transform2D{}) ? 1 : 0,
                id.determinant(), ker(id.validate()));

    const Transform2D tr = Transform2D::translation(10.5, -20.25);
    const Point2D tr_pt = tr * Point2D{3.0, -4.0};
    const Point2D tr_vec = tr.transform_vector(Point2D{3.0, -4.0});
    std::printf("translation_point %a %a exact_dx %d vec_unchanged %d\n", tr_pt.x, tr_pt.y,
                (tr_pt.x == 13.5 && tr_pt.y == -24.25) ? 1 : 0,
                tr_vec.exact_equal(Point2D{3.0, -4.0}) ? 1 : 0);
    const Transform2D tr_pt_factory = Transform2D::translation(Point2D{10.5, -20.25});
    std::printf("translation_overload_eq %d\n", (tr == tr_pt_factory) ? 1 : 0);

    const Transform2D neg0 = Transform2D::translation(-0.0, -0.0);
    std::printf("neg0_eq_identity %d signbit_tx %d signbit_ty %d\n", (neg0 == id) ? 1 : 0,
                std::signbit(neg0.tx()) ? 1 : 0, std::signbit(neg0.ty()) ? 1 : 0);

    const Transform2D sc = Transform2D::scaling(2.0, -3.0);
    const Point2D sc_pt = sc.transform(Point2D{4.0, 5.0});
    std::printf("scale_point %a %a det %a uniform_eq %d\n", sc_pt.x, sc_pt.y, sc.determinant(),
                (Transform2D::scaling(2.5) == Transform2D::scaling(2.5, 2.5)) ? 1 : 0);
    const Transform2D sc_piv = Transform2D::scaling(2.0, -3.0, Point2D{10.0, 10.0});
    const Point2D sc_piv_pt = sc_piv * Point2D{12.0, 13.0};
    std::printf("scale_pivot %a %a\n", sc_piv_pt.x, sc_piv_pt.y);

    const Transform2D sh = Transform2D::shear(0.5, -0.25);
    const Point2D sh_pt = sh * Point2D{1.0, 1.0};
    std::printf("shear_point %a %a det %a singular_11 %d\n", sh_pt.x, sh_pt.y, sh.determinant(),
                Transform2D::shear(1.0, 1.0).is_invertible() ? 1 : 0);

    const Transform2D mx = Transform2D::mirror_x();
    const Transform2D my = Transform2D::mirror_y();
    const Point2D mx_pt = mx * Point2D{3.0, 5.0};
    const Point2D my_pt = my * Point2D{3.0, 5.0};
    std::printf("mirror_xy detx %a dety %a px %a py %a qx %a qy %a\n", mx.determinant(),
                my.determinant(), mx_pt.x, mx_pt.y, my_pt.x, my_pt.y);

    const Transform2D axis = Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{1.0, 0.0});
    const Point2D axis_pt = axis * Point2D{0.0, 1.0};
    std::printf("mirror_xaxis_exact %d det %a bits_x %016" PRIx64 " bits_y %016" PRIx64 "\n",
                (axis == mx) ? 1 : 0, axis.determinant(), bits_of(axis_pt.x), bits_of(axis_pt.y));

    const Transform2D diag = Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    const Point2D diag_pt = diag * Point2D{1.0, 0.0};
    const Point2D diag_back = diag * diag_pt;
    std::printf("mirror_diag img %a %a back %a %a det %a same_reverse %d\n", diag_pt.x, diag_pt.y,
                diag_back.x, diag_back.y, diag.determinant(),
                (diag == Transform2D::mirror(Point2D{1.0, 1.0}, Point2D{0.0, 0.0})) ? 1 : 0);

    const Point2D far_a{-1.0e8, -1.0e8};
    const Point2D far_b{1.0e8, 1.0e8};
    const Transform2D far = Transform2D::mirror(far_a, far_b);
    const Point2D far_img = far * Point2D{1.0e8, -1.0e8};
    std::printf("mirror_far img %a %a det %a\n", far_img.x, far_img.y, far.determinant());

    const double axis_hi = std::sqrt(nscad::kernel::policy::NORMALIZATION_EPS);
    const double axis_lo = std::nextafter(axis_hi, 0.0);
    for (double dx : {axis_hi, axis_lo}) {
        const double len_sq = dx * dx;
        const Transform2D m = Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{dx, 0.0});
        const Point2D img = m * Point2D{1.0, 0.5};
        std::printf("mirror_floor dx %a len_sq %a below %d det %a img %a %a\n", dx, len_sq,
                    (len_sq < nscad::kernel::policy::NORMALIZATION_EPS) ? 1 : 0, m.determinant(),
                    img.x, img.y);
    }
    const Transform2D noise_x =
        Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{5.0e-7, 0.0});
    const Transform2D noise_y =
        Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{0.0, 5.0e-7});
    const Point2D nx = noise_x * Point2D{1.0, 0.0};
    const Point2D ny = noise_y * Point2D{1.0, 0.0};
    std::printf("mirror_sub_eps img_x %a %a img_y %a %a detx %a dety %a len_sq %a\n", nx.x, nx.y,
                ny.x, ny.y, noise_x.determinant(), noise_y.determinant(), (5.0e-7) * (5.0e-7));

    const Transform2D point_m = Transform2D::mirror(Point2D{2.0, 3.0}, Point2D{2.0, 3.0});
    const Point2D point_img = point_m * Point2D{0.0, 0.0};
    std::printf("mirror_point img %a %a det %a validate %d\n", point_img.x, point_img.y,
                point_m.determinant(), ker(point_m.validate()));

    volatile double nan_v = nan;
    volatile double inf_v = inf;
    const Transform2D mirror_nan =
        Transform2D::mirror(Point2D{nan_v, 0.0}, Point2D{1.0, 0.0});
    const Transform2D mirror_inf =
        Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{inf_v, 0.0});
    std::printf("mirror_nan nans %d validate %d mirror_inf nans %d validate %d\n",
                nan_count(mirror_nan), ker(mirror_nan.validate()), nan_count(mirror_inf),
                ker(mirror_inf.validate()));

    const Transform2D rot0 = Transform2D::rotation(0.0);
    const Transform2D rot_neg0 = Transform2D::rotation(-0.0);
    std::printf("rot0_eq_identity %d rot_neg0_eq_identity %d m10_signbit %d\n", (rot0 == id) ? 1 : 0,
                (rot_neg0 == id) ? 1 : 0, std::signbit(rot_neg0.m10()) ? 1 : 0);

    const double deg90 = Geometry::deg_to_rad(90.0);
    const double pi_half = nscad::kernel::PI * 0.5;
    const Transform2D r90 = Transform2D::rotation(deg90);
    const Point2D r90_pt = r90 * Point2D{1.0e8, 0.0};
    std::printf("rot90_deg bits_cos %016" PRIx64 " documented %d disp_x %a disp_y %a\n",
                bits_of(r90.m00()),
                (bits_of(r90.m00()) == UINT64_C(0x3c91a62633145c07)) ? 1 : 0, r90_pt.x,
                r90_pt.y - 1.0e8);
    std::printf("rot90_angles_equal %d\n", (bits_of(deg90) == bits_of(pi_half)) ? 1 : 0);

    const Point2D pivot{1.0e8, -1.0e8};
    fixed_point("zero", 0.0, pivot);
    fixed_point("deg90", deg90, pivot);
    fixed_point("pi", nscad::kernel::PI, pivot);
    fixed_point("tiny", 1.0e-8, pivot);
    fixed_point("rad_0_3", 0.3, pivot);
    fixed_point("a1e8", 1.0e8, pivot);
    fixed_point("a1e20", 1.0e20, pivot);
    const double just_over = std::nextafter(1048576.0, inf);
    fixed_point("just_over_2_20", just_over, pivot);

    const Transform2D piv = Transform2D::rotation(0.3, pivot);
    const Transform2D piv_comp = Transform2D::translation(pivot) * Transform2D::rotation(0.3) *
                                 Transform2D::translation(-pivot.x, -pivot.y);
    const Point2D sample{1.0e8 + 1.0, -1.0e8 + 2.0};
    const Point2D piv_img = piv * sample;
    const Point2D comp_img = piv_comp * sample;
    std::printf("pivot_vs_compose coeff %a img_dx %a img_dy %a\n", max_abs_coeff(piv, piv_comp),
                piv_img.x - comp_img.x, piv_img.y - comp_img.y);

    trig_line("zero", 0.0);
    trig_line("one", 1.0);
    trig_line("deg45", Geometry::deg_to_rad(45.0));
    trig_line("deg90", deg90);
    trig_line("pi_half", pi_half);
    trig_line("pi", nscad::kernel::PI);
    trig_line("two_pi", nscad::kernel::TWO_PI);
    trig_line("a1e6", 1.0e6);
    trig_line("a1e7", 1.0e7);
    trig_line("a_neg1e7", -1.0e7);
    trig_line("a1e8", 1.0e8);
    trig_line("a_neg1e8", -1.0e8);
    trig_line("a1e20", 1.0e20);
    trig_line("a_neg1e20", -1.0e20);
    trig_line("bound", 1048576.0);
    trig_line("just_over", just_over);
    trig_line("just_over_neg", -just_over);

    const double lib_s = std::sin(1.0);
    const double lib_c = std::cos(1.0);
    const Transform2D r1 = Transform2D::rotation(1.0);
    std::printf("libm_cross sin_bits_eq %d cos_bits_eq %d\n",
                (bits_of(r1.m10()) == bits_of(lib_s)) ? 1 : 0,
                (bits_of(r1.m00()) == bits_of(lib_c)) ? 1 : 0);

    volatile double nan_angle = nan;
    volatile double inf_angle = inf;
    const Transform2D r_nan = Transform2D::rotation(nan_angle);
    const Transform2D r_inf = Transform2D::rotation(inf_angle);
    const Transform2D r_nan_p = Transform2D::rotation(nan_angle, Point2D{3.0, 4.0});
    std::printf(
        "rot_nan nearly_id %d is_id %d eq_id %d validate %d nans %d tx %a\n",
        r_nan.nearly_equals(id) ? 1 : 0, r_nan.is_identity() ? 1 : 0, (r_nan == id) ? 1 : 0,
        ker(r_nan.validate()), nan_count(r_nan), r_nan.tx());
    std::printf("rot_inf nearly_id %d validate %d nans %d tx %a\n", r_inf.nearly_equals(id) ? 1 : 0,
                ker(r_inf.validate()), nan_count(r_inf), r_inf.tx());
    std::printf("rot_nan_pivot nans %d tx_nan %d validate %d\n", nan_count(r_nan_p),
                std::isnan(r_nan_p.tx()) ? 1 : 0, ker(r_nan_p.validate()));

    std::printf("nearly_nan_eps %d is_identity_nan_eps %d nearly_neg_self %d is_identity_neg %d\n",
                Transform2D::translation(1.0e6, -1.0e6).nearly_equals(id, nan_v) ? 1 : 0,
                id.is_identity(nan_v) ? 1 : 0, id.nearly_equals(id, -1.0) ? 1 : 0,
                id.is_identity(-1.0) ? 1 : 0);
    std::printf("invertible_neg_eps_on_zero %d invertible_nan_eps_on_id %d invertible_inf_eps_on_id %d\n",
                Transform2D::scaling(0.0, 0.0).is_invertible(-1.0) ? 1 : 0, id.is_invertible(nan_v) ? 1 : 0,
                id.is_invertible(inf_v) ? 1 : 0);

    const Transform2D at_eps(nscad::kernel::policy::GEOMETRIC_EPS, 0.0, 0.0, 0.0, 1.0, 0.0);
    const Transform2D over_eps(std::nextafter(nscad::kernel::policy::GEOMETRIC_EPS, 2.0), 0.0, 0.0,
                               0.0, 1.0, 0.0);
    std::printf("is_identity_at_eps %d is_identity_over_eps %d nearly_at_eps %d nearly_over_eps %d\n",
                Transform2D(1.0, nscad::kernel::policy::GEOMETRIC_EPS, 0.0, 0.0, 1.0, 0.0).is_identity()
                    ? 1
                    : 0,
                Transform2D(1.0, std::nextafter(nscad::kernel::policy::GEOMETRIC_EPS, 2.0), 0.0, 0.0, 1.0,
                            0.0)
                        .is_identity()
                    ? 1
                    : 0,
                id.nearly_equals(Transform2D::translation(0.0, nscad::kernel::policy::GEOMETRIC_EPS)) ? 1
                                                                                                    : 0,
                id.nearly_equals(Transform2D::translation(
                    0.0, std::nextafter(nscad::kernel::policy::GEOMETRIC_EPS, 2.0)))
                    ? 1
                    : 0);
    (void)at_eps;
    (void)over_eps;

    const Transform2D t_then_r =
        Transform2D::translation(10.0, 0.0) * Transform2D::rotation(deg90);
    const Point2D comp_pt = t_then_r * Point2D{1.0, 0.0};
    std::printf("compose_tr %a %a\n", comp_pt.x, comp_pt.y);
    const Transform2D A = Transform2D::translation(10.0, -4.0);
    const Transform2D B = Transform2D::rotation(0.3);
    const Transform2D C = Transform2D::scaling(1.5, -2.0);
    const Point2D p0{3.0, -5.0};
    const Point2D left = (A * B) * p0;
    const Point2D right = A * (B * p0);
    const Transform2D assoc_l = (A * B) * C;
    const Transform2D assoc_r = A * (B * C);
    Transform2D acc = A;
    acc *= B;
    std::printf("compose_point_dx %a dy %a assoc_coeff %a mul_eq %d\n", left.x - right.x,
                left.y - right.y, max_abs_coeff(assoc_l, assoc_r),
                (acc == (A * B)) ? 1 : 0);

    probe_inverse("ordinary", Transform2D::translation(25.0, -14.0) * Transform2D::rotation(0.75) *
                                  Transform2D::scaling(1.5, 0.8));
    probe_inverse("det_eps", Transform2D(nscad::kernel::policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0));
    probe_inverse("det_eps_neg",
                  Transform2D(-nscad::kernel::policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0));
    probe_inverse("det_below", Transform2D(std::nextafter(nscad::kernel::policy::DET_EPS, 0.0), 0.0,
                                           0.0, 0.0, 1.0, 0.0));
    probe_inverse("det_above", Transform2D(std::nextafter(nscad::kernel::policy::DET_EPS, 1.0), 0.0,
                                           0.0, 0.0, 1.0, 0.0));
    probe_inverse("singular", Transform2D(1.0, 2.0, 3.0, 2.0, 4.0, 5.0));
    probe_inverse("nan_entry", Transform2D(nan_v, 0.0, 0.0, 0.0, 1.0, 0.0));
    probe_inverse("zero_scale", Transform2D::scaling(0.0, 1.0));

    const Transform2D silent = Transform2D::scaling(0.0, 1.0).inverse(nullptr);
    std::printf("inverse_null_returns_identity %d\n", silent.is_identity() ? 1 : 0);

    volatile double big = 1.0e308;
    volatile double mid = 1.0e200;
    volatile double edge = 1.0e154;
    volatile double under = 1.0e153;
    const double big_v = big;
    const double mid_v = mid;
    const double edge_v = edge;
    const double under_v = under;
    probe_inverse("scale_1e308", Transform2D::scaling(big_v, big_v));
    probe_inverse("scale_1e200", Transform2D::scaling(mid_v, mid_v));
    probe_inverse("scale_1e154", Transform2D::scaling(edge_v, edge_v));
    probe_inverse("scale_1e153", Transform2D::scaling(under_v, under_v));
    probe_inverse("rotlike_1e200", Transform2D(mid_v, mid_v, 0.0, -mid_v, mid_v, 0.0));
    probe_inverse("rotlike_1e8", Transform2D(1.0e8, 1.0e8, 0.0, -1.0e8, 1.0e8, 0.0));
    for (double s : {1.0e3, 1.0e5, 1.0e6, 1.0e7}) {
        const Transform2D fwd = Transform2D::scaling(s, s);
        bool ok1 = false;
        const Transform2D inv1 = fwd.inverse(&ok1);
        bool ok2 = false;
        const Transform2D inv2 = inv1.inverse(&ok2);
        const Point2D back = fwd.transform(inv1.transform(Point2D{1.0e8, -4.0e7}));
        std::printf(
            "scale_chain s %a fwd_det %a fwd_validate %d ok1 %d inv_det %a inv_validate %d "
            "inv_invertible %d ok2 %d coeff_back %a point_dx %a point_dy %a\n",
            s, fwd.determinant(), ker(fwd.validate()), ok1 ? 1 : 0, inv1.determinant(),
            ker(inv1.validate()), inv1.is_invertible() ? 1 : 0, ok2 ? 1 : 0,
            max_abs_coeff(inv2, fwd), back.x - 1.0e8, back.y - (-4.0e7));
    }
    {
        const Transform2D fwd(1.0e8, 1.0e8, 0.0, -1.0e8, 1.0e8, 0.0);
        bool ok1 = false;
        const Transform2D inv1 = fwd.inverse(&ok1);
        bool ok2 = false;
        const Transform2D inv2 = inv1.inverse(&ok2);
        std::printf("rotlike_1e8_chain ok1 %d ok2 %d inv_det %a coeff_back %a\n", ok1 ? 1 : 0,
                    ok2 ? 1 : 0, inv1.determinant(), max_abs_coeff(inv2, fwd));
    }
    probe_inverse("col_1e308", Transform2D(big_v, 0.0, 0.0, 0.0, 1.0, 0.0));

    const Transform2D huge_x = Transform2D::scaling(big_v, 1.0);
    const Bounds2D box(Point2D{0.0, 0.0}, Point2D{2.0, 1.0});
    const Bounds2D dropped = huge_x.transform_bounds(box);
    std::printf("bounds_overflow empty %d min %a %a max %a %a validate %d\n", dropped.empty ? 1 : 0,
                dropped.min_pt.x, dropped.min_pt.y, dropped.max_pt.x, dropped.max_pt.y,
                ker(huge_x.validate()));

    const Bounds2D unit(Point2D{0.0, 0.0}, Point2D{1.0e8, 1.0e8});
    const Bounds2D spun = Transform2D::rotation(deg90).transform_bounds(unit);
    std::printf("bounds_rot90 empty %d min %a %a max %a %a\n", spun.empty ? 1 : 0, spun.min_pt.x,
                spun.min_pt.y, spun.max_pt.x, spun.max_pt.y);
    const Bounds2D empty_box;
    const Bounds2D empty_out = Transform2D::translation(1.0, 2.0).transform_bounds(empty_box);
    std::printf("bounds_empty %d\n", empty_out.empty ? 1 : 0);
    Bounds2D nan_box(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    nan_box.min_pt = Point2D{nan_v, 0.0};
    nan_box.empty = false;
    const Bounds2D nan_out = id.transform_bounds(nan_box);
    std::printf("bounds_nan_input empty %d\n", nan_out.empty ? 1 : 0);

    const std::vector<Point2D> pts{{0.0, 0.0}, {1.0, -2.0}};
    const auto moved = Transform2D::translation(5.0, 6.0).transform_points(pts);
    std::printf("points_n %zu p0 %a %a p1 %a %a empty_n %zu\n", moved.size(), moved[0].x, moved[0].y,
                moved[1].x, moved[1].y, id.transform_points({}).size());

    const auto m3 = Transform2D::translation(nan_v, 4.0).matrix3x3();
    std::printf("matrix3_tail %a %a %a nan0 %d\n", m3[6], m3[7], m3[8], std::isnan(m3[2]) ? 1 : 0);

    const CadEntity ins = make_insert(Point2D{10.0, 20.0}, Point2D{2.0, 3.0}, 0.7);
    CadBlock blk;
    blk.base_point = Point2D{2.0, 3.0};
    const Transform2D built = Transform2D::from_block_insert(ins, blk);
    const Transform2D manual =
        Transform2D::translation(ins.insert_pt()) * Transform2D::rotation(ins.rotation_rad()) *
        Transform2D::scaling(ins.scale().x, ins.scale().y) *
        Transform2D::translation(-blk.base_point.x, -blk.base_point.y);
    const Point2D base_img = built.transform(blk.base_point);
    std::printf("insert_vs_compose coeff %a base_dx %a base_dy %a det %a\n",
                max_abs_coeff(built, manual), base_img.x - 10.0, base_img.y - 20.0,
                built.determinant());

    const CadEntity neg = make_insert(Point2D{0.0, 0.0}, Point2D{-1.0, 1.0}, 0.0);
    CadBlock origin;
    const Transform2D neg_t = Transform2D::from_block_insert(neg, origin);
    const Point2D neg_img = neg_t * Point2D{3.0, 4.0};
    std::printf("insert_neg_scale img %a %a det %a\n", neg_img.x, neg_img.y, neg_t.determinant());

    const CadEntity big_ins =
        make_insert(Point2D{1.0e8, -1.0e8}, Point2D{2.0, -3.0}, 1.0e8);
    CadBlock big_blk;
    big_blk.base_point = Point2D{-1.0e8, 1.0e8};
    const Transform2D big_built = Transform2D::from_block_insert(big_ins, big_blk);
    const Transform2D big_manual =
        Transform2D::translation(big_ins.insert_pt()) * Transform2D::rotation(big_ins.rotation_rad()) *
        Transform2D::scaling(big_ins.scale().x, big_ins.scale().y) *
        Transform2D::translation(-big_blk.base_point.x, -big_blk.base_point.y);
    const Point2D big_base = big_built.transform(big_blk.base_point);
    std::printf("insert_large coeff %a base_dx %a base_dy %a validate %d\n",
                max_abs_coeff(big_built, big_manual), big_base.x - 1.0e8, big_base.y - (-1.0e8),
                ker(big_built.validate()));

    const CadEntity zero_scale = make_insert(Point2D{1.0, 1.0}, Point2D{0.0, 2.0}, 0.0);
    const Transform2D zero_t = Transform2D::from_block_insert(zero_scale, origin);
    std::printf("insert_zero_scale validate %d invertible %d\n", ker(zero_t.validate()),
                zero_t.is_invertible() ? 1 : 0);

    const std::vector<Point2D> one{{8.0, 9.0}};
    const Point2D via_vec = id.transform_vector(one[0]);
    const Point2D via_op = id * one[0];
    std::printf("vector_vs_point %a %a op_eq %d\n", via_vec.x, via_vec.y,
                via_op.exact_equal(id.transform(one[0])) ? 1 : 0);
    std::printf("geom_eps %a det_eps %a norm_eps %a max_coord %a\n",
                nscad::kernel::policy::GEOMETRIC_EPS, nscad::kernel::policy::DET_EPS,
                nscad::kernel::policy::NORMALIZATION_EPS, nscad::kernel::policy::MAX_COORDINATE);
}

void run_abort(const char* which) {
    CadEntity ent;
    CadBlock blk;
    if (std::strcmp(which, "text") == 0) {
        ent.become(EntityType::Text);
        ent.insert_pt() = Point2D{1.0, 2.0};
        ent.rotation_rad() = 0.0;
    }
    const Transform2D t = Transform2D::from_block_insert(ent, blk);
    std::printf("abort_returned nans %d\n", nan_count(t));
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1) {
        run_abort(argv[1]);
        return 0;
    }
    run_measurements();
    return 0;
}
