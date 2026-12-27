// Siblings probe for ga-tessellate-curves F01-F09.
// Geometry.cpp is included so ChordFrame::at and chord_frame can be called.
#include "geometry/Geometry.cpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::ChordFrame;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::chord_frame;

namespace {

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

double nanv() { return vol(std::numeric_limits<double>::quiet_NaN()); }
double pinf() { return vol(std::numeric_limits<double>::infinity()); }
double dmax() { return vol(std::numeric_limits<double>::max()); }

void print_num(double v) {
    if (std::isnan(v)) {
        std::printf("nan");
        return;
    }
    if (std::isinf(v)) {
        std::printf(v > 0.0 ? "+inf" : "-inf");
        return;
    }
    std::printf("%.17g", v);
}

void print_pt(const char* tag, const Point2D& p) {
    std::printf("%s_x=", tag);
    print_num(p.x);
    std::printf(" %s_y=", tag);
    print_num(p.y);
}

int same_pt(const Point2D& a, const Point2D& b) {
    if (std::isnan(a.x) && std::isnan(b.x) && std::isnan(a.y) && std::isnan(b.y)) {
        return 1;
    }
    return (!(a.x < b.x) && !(b.x < a.x) && !(a.y < b.y) && !(b.y < a.y)) ? 1 : 0;
}

int finite_box(const Bounds2D& b) {
    return (std::isfinite(b.min_pt.x) && std::isfinite(b.min_pt.y) && std::isfinite(b.max_pt.x) &&
            std::isfinite(b.max_pt.y) && !b.empty)
               ? 1
               : 0;
}

const char* kind_name(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return "straight";
    }
    if (k == BulgeKind::Arc) {
        return "arc";
    }
    return "degenerate";
}

}  // namespace

int main() {
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const double bulge = vol(1.0);
    const double nbulge = vol(-1.0);
    const double err = vol(0.01);

    // ----- Family A: F01/F02 vs bulge_arc / bulge_midpoint -----
    BulgeArc arc{};
    const bool arc_ok = Geometry::bulge_arc(p1, p2, bulge, arc);
    const ChordFrame f = chord_frame(p1, p2, bulge, arc);
    const Point2D at0 = f.at(vol(0.0));
    const Point2D mid = Geometry::bulge_midpoint(p1, p2, bulge);
    std::printf("A_semi arc_ok=%d kind=%s r=", arc_ok ? 1 : 0,
                kind_name(Geometry::bulge_kind(p1, p2, bulge)));
    print_num(arc.radius);
    std::printf(" f_r=");
    print_num(f.r);
    std::printf(" f_s=");
    print_num(f.s);
    std::printf(" f_half=");
    print_num(f.half);
    std::printf(" ");
    print_pt("at0", at0);
    std::printf(" ");
    print_pt("arc_mid", arc.midpoint);
    std::printf(" ");
    print_pt("bmid", mid);
    std::printf(" at0_eq_mid=%d\n", same_pt(at0, arc.midpoint));

    BulgeArc narc{};
    const bool narc_ok = Geometry::bulge_arc(p1, p2, nbulge, narc);
    const ChordFrame nf = chord_frame(p1, p2, nbulge, narc);
    const Point2D nat0 = nf.at(vol(0.0));
    std::printf("A_neg arc_ok=%d ", narc_ok ? 1 : 0);
    print_pt("at0", nat0);
    std::printf(" ");
    print_pt("arc_mid", narc.midpoint);
    std::printf(" n_y=");
    print_num(nf.n.y);
    std::printf("\n");

    BulgeArc sarc{};
    const bool sarc_ok = Geometry::bulge_arc(p2, p1, nbulge, sarc);
    const ChordFrame sf = chord_frame(p2, p1, nbulge, sarc);
    const Point2D sat0 = sf.at(vol(0.0));
    std::printf("A_swap arc_ok=%d ", sarc_ok ? 1 : 0);
    print_pt("at0", sat0);
    std::printf(" r=");
    print_num(sf.r);
    std::printf("\n");

    const Bounds2D semi_box = Geometry::arc_segment_bounds(p1, p2, bulge);
    std::printf("A_box min_x=");
    print_num(semi_box.min_pt.x);
    std::printf(" min_y=");
    print_num(semi_box.min_pt.y);
    std::printf(" max_x=");
    print_num(semi_box.max_pt.x);
    std::printf(" max_y=");
    print_num(semi_box.max_pt.y);
    std::printf(" empty=%d\n", semi_box.empty ? 1 : 0);

    std::printf("CELL F01.C9 unit_at0_x=");
    print_num(at0.x);
    std::printf(" unit_at0_y=");
    print_num(at0.y);
    std::printf(" neg_at0_x=");
    print_num(nat0.x);
    std::printf(" neg_at0_y=");
    print_num(nat0.y);
    std::printf("\n");

    std::printf("CELL F02.C8 swap_at0_x=");
    print_num(sat0.x);
    std::printf(" swap_at0_y=");
    print_num(sat0.y);
    std::printf(" swap_r=");
    print_num(sf.r);
    std::printf(" unit_r=");
    print_num(f.r);
    std::printf("\n");

    // ----- Family B: F03/F04/F05 vs bulge metrics -----
    const std::vector<Point2D> tb = Geometry::tessellate_bulge(p1, p2, bulge, err);
    const Point2D open_pts[2] = {p1, p2};
    const double open_b[1] = {bulge};
    const std::vector<Point2D> tp =
        Geometry::tessellate_polyline(std::span<const Point2D>(open_pts, 2),
                                      std::span<const double>(open_b, 1), false, err);
    std::printf("B_open tb_n=%zu tp_n=%zu tb0_eq=%d tblast_eq=%d tp0_eq=%d tplast_eq=%d\n",
                tb.size(), tp.size(), same_pt(tb.front(), p1), same_pt(tb.back(), p2),
                same_pt(tp.front(), p1), same_pt(tp.back(), p2));

    const double nan_b = nanv();
    const double inf_b = pinf();
    const std::vector<Point2D> tb_nan = Geometry::tessellate_bulge(p1, p2, nan_b, err);
    const std::vector<Point2D> tb_inf = Geometry::tessellate_bulge(p1, p2, inf_b, err);
    const double nan_open_b[1] = {nan_b};
    const double inf_open_b[1] = {inf_b};
    const std::vector<Point2D> tp_nan =
        Geometry::tessellate_polyline(std::span<const Point2D>(open_pts, 2),
                                      std::span<const double>(nan_open_b, 1), false, err);
    const std::vector<Point2D> tp_inf =
        Geometry::tessellate_polyline(std::span<const Point2D>(open_pts, 2),
                                      std::span<const double>(inf_open_b, 1), false, err);
    const Bounds2D box_nan = Geometry::arc_segment_bounds(p1, p2, nan_b);
    const Bounds2D box_inf = Geometry::arc_segment_bounds(p1, p2, inf_b);
    const Point2D mid_nan = Geometry::bulge_midpoint(p1, p2, nan_b);
    const Point2D mid_inf = Geometry::bulge_midpoint(p1, p2, inf_b);
    const double len_nan = Geometry::bulge_segment_length(p1, p2, nan_b);
    BulgeArc nan_arc{};
    const bool nan_arc_ok = Geometry::bulge_arc(p1, p2, nan_b, nan_arc);
    std::printf("B_nan_bulge kind=%s arc_ok=%d tb_n=%zu tp_n=%zu ",
                kind_name(Geometry::bulge_kind(p1, p2, nan_b)), nan_arc_ok ? 1 : 0, tb_nan.size(),
                tp_nan.size());
    print_pt("tb0", tb_nan.front());
    std::printf(" ");
    print_pt("tblast", tb_nan.back());
    std::printf(" box_empty=%d box_finite=%d min_x=", box_nan.empty ? 1 : 0, finite_box(box_nan));
    print_num(box_nan.min_pt.x);
    std::printf(" min_y=");
    print_num(box_nan.min_pt.y);
    std::printf(" max_x=");
    print_num(box_nan.max_pt.x);
    std::printf(" max_y=");
    print_num(box_nan.max_pt.y);
    std::printf(" ");
    print_pt("mid", mid_nan);
    std::printf(" len=");
    print_num(len_nan);
    std::printf("\n");

    std::printf("B_inf_bulge kind=%s tb_n=%zu tp_n=%zu box_empty=%d min_y=",
                kind_name(Geometry::bulge_kind(p1, p2, inf_b)), tb_inf.size(), tp_inf.size(),
                box_inf.empty ? 1 : 0);
    print_num(box_inf.min_pt.y);
    std::printf(" max_y=");
    print_num(box_inf.max_pt.y);
    std::printf(" ");
    print_pt("mid", mid_inf);
    std::printf("\n");

    const Point2D nan_p1 = pt(nanv(), 0.0);
    const std::vector<Point2D> tb_np = Geometry::tessellate_bulge(nan_p1, p2, bulge, err);
    const Point2D nan_open_pts[2] = {nan_p1, p2};
    const std::vector<Point2D> tp_np =
        Geometry::tessellate_polyline(std::span<const Point2D>(nan_open_pts, 2),
                                      std::span<const double>(open_b, 1), false, err);
    const Bounds2D box_np = Geometry::arc_segment_bounds(nan_p1, p2, bulge);
    const Point2D mid_np = Geometry::bulge_midpoint(nan_p1, p2, bulge);
    std::printf("B_nan_p1 kind=%s tb_n=%zu tp_n=%zu box_empty=%d ",
                kind_name(Geometry::bulge_kind(nan_p1, p2, bulge)), tb_np.size(), tp_np.size(),
                box_np.empty ? 1 : 0);
    print_pt("tb0", tb_np.front());
    std::printf(" ");
    print_pt("tp0", tp_np.front());
    std::printf(" ");
    print_pt("mid", mid_np);
    std::printf("\n");

    const Point2D dmax_p2 = pt(dmax(), 0.0);
    const Bounds2D box_dmax = Geometry::arc_segment_bounds(p1, dmax_p2, bulge);
    const Point2D mid_dmax = Geometry::bulge_midpoint(p1, dmax_p2, bulge);
    const std::vector<Point2D> tb_dmax = Geometry::tessellate_bulge(p1, dmax_p2, bulge, err);
    std::printf("B_dmax_p2 kind=%s box_empty=%d box_finite=%d min_x=",
                kind_name(Geometry::bulge_kind(p1, dmax_p2, bulge)), box_dmax.empty ? 1 : 0,
                finite_box(box_dmax));
    print_num(box_dmax.min_pt.x);
    std::printf(" min_y=");
    print_num(box_dmax.min_pt.y);
    std::printf(" max_x=");
    print_num(box_dmax.max_pt.x);
    std::printf(" max_y=");
    print_num(box_dmax.max_pt.y);
    std::printf(" ");
    print_pt("mid", mid_dmax);
    std::printf(" tb_n=%zu\n", tb_dmax.size());

    const Point2D sq[4] = {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const double sq_semi[4] = {vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
    const double sq_miss[3] = {vol(1.0), vol(0.0), vol(0.0)};
    const double sq_excess[5] = {vol(1.0), vol(0.0), vol(0.0), vol(0.0), nan_b};
    const double sq_excess_inf[5] = {vol(1.0), vol(0.0), vol(0.0), vol(0.0), inf_b};
    const std::vector<Point2D> tp_sq =
        Geometry::tessellate_polyline(std::span<const Point2D>(sq, 4),
                                      std::span<const double>(sq_semi, 4), true, err);
    const std::vector<Point2D> tp_miss =
        Geometry::tessellate_polyline(std::span<const Point2D>(sq, 4),
                                      std::span<const double>(sq_miss, 3), true, err);
    const std::vector<Point2D> tp_ex =
        Geometry::tessellate_polyline(std::span<const Point2D>(sq, 4),
                                      std::span<const double>(sq_excess, 5), true, err);
    const std::vector<Point2D> tp_exi =
        Geometry::tessellate_polyline(std::span<const Point2D>(sq, 4),
                                      std::span<const double>(sq_excess_inf, 5), true, err);
    const std::vector<Point2D> tp_emptyb =
        Geometry::tessellate_polyline(std::span<const Point2D>(sq, 4), std::span<const double>(),
                                      true, err);
    const double ring_sq = Geometry::bulge_ring_signed_area(std::span<const Point2D>(sq, 4),
                                                            std::span<const double>(sq_semi, 4));
    const double ring_ex = Geometry::bulge_ring_signed_area(std::span<const Point2D>(sq, 4),
                                                            std::span<const double>(sq_excess, 5));
    const double ring_exi =
        Geometry::bulge_ring_signed_area(std::span<const Point2D>(sq, 4),
                                         std::span<const double>(sq_excess_inf, 5));
    std::printf("B_square tp_n=%zu miss_n=%zu excess_nan_n=%zu excess_inf_n=%zu empty_b_n=%zu "
                "ring=",
                tp_sq.size(), tp_miss.size(), tp_ex.size(), tp_exi.size(), tp_emptyb.size());
    print_num(ring_sq);
    std::printf(" ring_ex=");
    print_num(ring_ex);
    std::printf(" ring_exi=");
    print_num(ring_exi);
    std::printf("\n");

    const double tiny = vol(1e-7);
    std::printf("B_tiny kind=%s is_arc=%d tb_n=%zu box_min_y=",
                kind_name(Geometry::bulge_kind(p1, p2, tiny)),
                Geometry::is_arc_bulge(p1, p2, tiny) ? 1 : 0,
                Geometry::tessellate_bulge(p1, p2, tiny, err).size());
    print_num(Geometry::arc_segment_bounds(p1, p2, tiny).min_pt.y);
    std::printf("\n");

    std::printf("CELL F03.C11 base_n=4 over_nan_in=[1,0,0,0,nan] over_pinf_in=[1,0,0,0,+inf] "
                "over_ninf_in=[1,0,0,0,-inf] base_tp_n=%zu over_nan_tp_n=%zu over_pinf_tp_n=%zu "
                "ring_ex=",
                tp_sq.size(), tp_ex.size(), tp_exi.size());
    print_num(ring_ex);
    std::printf("\n");

    std::printf("CELL F04.bulge.C1 nan_box_empty=%d nan_min_y=", box_nan.empty ? 1 : 0);
    print_num(box_nan.min_pt.y);
    std::printf(" nan_max_y=");
    print_num(box_nan.max_pt.y);
    std::printf(" mid_nan_x=");
    print_num(mid_nan.x);
    std::printf("\n");

    std::printf("CELL F05.bulge.C1 nan_tb_n=%zu nan_tb0_x=", tb_nan.size());
    print_num(tb_nan.front().x);
    std::printf(" nan_tbL_x=");
    print_num(tb_nan.back().x);
    std::printf("\n");

    std::printf("CELL F03.pts.C1 nan_tp_n=%zu nan_tp0_x=", tp_np.size());
    print_num(tp_np.front().x);
    std::printf(" box_empty=%d\n", box_np.empty ? 1 : 0);

    // ----- Family C: F06 vs normalize_angle -----
    const double a0 = vol(0.0);
    const double a05 = vol(0.5);
    const double a1 = vol(1.0);
    const double a2 = vol(2.0);
    const double aeps = vol(nscad::kernel::policy::ANGLE_EPS);
    std::printf("C_finite on_mid=%d off_far=%d on_start=%d on_end=%d wrap=%d full=%d\n",
                Geometry::is_angle_on_arc(a05, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(a2, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(a0, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(a1, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(a0, vol(5.0), a1) ? 1 : 0,
                Geometry::is_angle_on_arc(vol(4.0), a0, a0) ? 1 : 0);
    const double nrm_nan = Geometry::normalize_angle(nan_b);
    const double nrm_inf = Geometry::normalize_angle(inf_b);
    std::printf("C_nan on_nan=%d start_nan=%d end_nan=%d nrm_nan=",
                Geometry::is_angle_on_arc(nan_b, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(a05, nan_b, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(a05, a0, nan_b) ? 1 : 0);
    print_num(nrm_nan);
    std::printf(" on_inf=%d nrm_inf=", Geometry::is_angle_on_arc(inf_b, a0, a1) ? 1 : 0);
    print_num(nrm_inf);
    std::printf("\n");
    const double below = vol(1.0 + 0.5 * nscad::kernel::policy::ANGLE_EPS);
    const double above = vol(1.0 + 2.0 * nscad::kernel::policy::ANGLE_EPS);
    std::printf("C_eps on_end=%d on_below=%d on_above=%d aeps=",
                Geometry::is_angle_on_arc(a1, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(below, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(above, a0, a1) ? 1 : 0);
    print_num(aeps);
    std::printf("\n");

    std::printf("CELL F06.angle.C1 nan_on=%d nrm_nan=",
                Geometry::is_angle_on_arc(nan_b, a0, a1) ? 1 : 0);
    print_num(nrm_nan);
    std::printf("\n");
    std::printf("CELL F06.C10 eps_val=");
    print_num(aeps);
    std::printf(" below_eps_in=");
    print_num(below);
    std::printf(" above_eps_in=");
    print_num(above);
    std::printf(" below_eps_on=%d above_eps_on=%d\n",
                Geometry::is_angle_on_arc(below, a0, a1) ? 1 : 0,
                Geometry::is_angle_on_arc(above, a0, a1) ? 1 : 0);

    // ----- Family D: F07/F08/F09 vs intersect_lines -----
    const Point2D lp1 = pt(-2.0, 0.0);
    const Point2D lp2 = pt(2.0, 0.0);
    const Point2D ctr = pt(0.0, 0.0);
    const double rad = vol(1.0);
    Point2D i1 = pt(7.0, 7.0);
    Point2D i2 = pt(8.0, 8.0);
    int cnt = 99;
    const bool lc_ok = Geometry::intersect_line_circle(lp1, lp2, ctr, rad, i1, i2, cnt);
    std::printf("D_lc ok=%d count=%d ", lc_ok ? 1 : 0, cnt);
    print_pt("i1", i1);
    std::printf(" ");
    print_pt("i2", i2);
    std::printf("\n");

    Point2D c1 = pt(0.0, 0.0);
    Point2D c2 = pt(1.0, 0.0);
    Point2D j1 = pt(7.0, 7.0);
    Point2D j2 = pt(8.0, 8.0);
    int jcnt = 99;
    const bool cc_ok = Geometry::intersect_circle_circle(c1, rad, c2, rad, j1, j2, jcnt);
    std::printf("D_cc ok=%d count=%d ", cc_ok ? 1 : 0, jcnt);
    print_pt("j1", j1);
    std::printf(" ");
    print_pt("j2", j2);
    std::printf("\n");

    Point2D k1 = pt(7.0, 7.0);
    Point2D k2 = pt(8.0, 8.0);
    int kcnt = 99;
    const bool la_ok = Geometry::intersect_line_arc(lp1, lp2, ctr, rad, vol(-1.5707963267948966),
                                                    vol(1.5707963267948966), k1, k2, kcnt);
    std::printf("D_la ok=%d count=%d ", la_ok ? 1 : 0, kcnt);
    print_pt("k1", k1);
    std::printf(" ");
    print_pt("k2", k2);
    std::printf("\n");

    Point2D n1 = pt(7.0, 7.0);
    Point2D n2 = pt(8.0, 8.0);
    int ncnt = 99;
    const bool lc_nan =
        Geometry::intersect_line_circle(pt(nanv(), 0.0), lp2, ctr, rad, n1, n2, ncnt);
    std::printf("D_lc_nan ok=%d count=%d i1_kept=%d i2_kept=%d\n", lc_nan ? 1 : 0, ncnt,
                same_pt(n1, pt(7.0, 7.0)), same_pt(n2, pt(8.0, 8.0)));

    Point2D m1 = pt(7.0, 7.0);
    Point2D m2 = pt(8.0, 8.0);
    int mcnt = 99;
    const bool cc_nan =
        Geometry::intersect_circle_circle(pt(nanv(), 0.0), rad, c2, rad, m1, m2, mcnt);
    std::printf("D_cc_nan ok=%d count=%d i1_kept=%d i2_kept=%d\n", cc_nan ? 1 : 0, mcnt,
                same_pt(m1, pt(7.0, 7.0)), same_pt(m2, pt(8.0, 8.0)));

    Point2D q1 = pt(7.0, 7.0);
    Point2D q2 = pt(8.0, 8.0);
    int qcnt = 99;
    const bool la_nan = Geometry::intersect_line_arc(pt(nanv(), 0.0), lp2, ctr, rad, a0, a1, q1, q2,
                                                     qcnt);
    std::printf("D_la_nan ok=%d count=%d i1_kept=%d i2_kept=%d\n", la_nan ? 1 : 0, qcnt,
                same_pt(q1, pt(7.0, 7.0)), same_pt(q2, pt(8.0, 8.0)));

    Point2D lines_hit = pt(7.0, 7.0);
    const bool lines_nan = Geometry::intersect_lines(pt(nanv(), 0.0), lp2, pt(0.0, -2.0),
                                                     pt(0.0, 2.0), lines_hit);
    std::printf("D_lines_nan ok=%d kept=%d\n", lines_nan ? 1 : 0, same_pt(lines_hit, pt(7.0, 7.0)));

    Point2D o1 = pt(7.0, 7.0);
    Point2D o2 = pt(8.0, 8.0);
    int ocnt = 99;
    const bool lc_ov =
        Geometry::intersect_line_circle(pt(-dmax(), 0.0), pt(dmax(), 0.0), ctr, rad, o1, o2, ocnt);
    std::printf("D_lc_ov ok=%d count=%d i1_kept=%d i2_kept=%d ", lc_ov ? 1 : 0, ocnt,
                same_pt(o1, pt(7.0, 7.0)), same_pt(o2, pt(8.0, 8.0)));
    print_pt("o1", o1);
    std::printf(" ");
    print_pt("o2", o2);
    std::printf("\n");

    Point2D r1 = pt(7.0, 7.0);
    Point2D r2 = pt(8.0, 8.0);
    int rcnt = 99;
    const bool cc_ov =
        Geometry::intersect_circle_circle(c1, dmax(), c2, dmax(), r1, r2, rcnt);
    std::printf("D_cc_ov ok=%d count=%d i1_kept=%d i2_kept=%d ", cc_ov ? 1 : 0, rcnt,
                same_pt(r1, pt(7.0, 7.0)), same_pt(r2, pt(8.0, 8.0)));
    print_pt("r1", r1);
    std::printf(" ");
    print_pt("r2", r2);
    std::printf("\n");

    Point2D s1 = pt(7.0, 7.0);
    Point2D s2 = pt(8.0, 8.0);
    int scnt = 99;
    const bool la_ov = Geometry::intersect_line_arc(pt(-dmax(), 0.0), pt(dmax(), 0.0), ctr, rad, a0,
                                                    vol(3.1415926535897931), s1, s2, scnt);
    std::printf("D_la_ov ok=%d count=%d i1_kept=%d i2_kept=%d ", la_ov ? 1 : 0, scnt,
                same_pt(s1, pt(7.0, 7.0)), same_pt(s2, pt(8.0, 8.0)));
    print_pt("s1", s1);
    std::printf(" ");
    print_pt("s2", s2);
    std::printf("\n");

    Point2D lines_ov = pt(7.0, 7.0);
    const bool lines_ov_ok = Geometry::intersect_lines(pt(-dmax(), 0.0), pt(dmax(), 0.0),
                                                       pt(0.0, -1.0), pt(0.0, 1.0), lines_ov);
    std::printf("D_lines_ov ok=%d kept=%d ", lines_ov_ok ? 1 : 0, same_pt(lines_ov, pt(7.0, 7.0)));
    print_pt("hit", lines_ov);
    std::printf("\n");

    Point2D both = pt(7.0, 7.0);
    int bcnt = 99;
    const bool lc_alias = Geometry::intersect_line_circle(lp1, lp2, ctr, rad, both, both, bcnt);
    std::printf("D_lc_alias ok=%d count=%d ", lc_alias ? 1 : 0, bcnt);
    print_pt("both", both);
    std::printf("\n");

    Point2D bothc = pt(7.0, 7.0);
    int bccnt = 99;
    const bool cc_alias = Geometry::intersect_circle_circle(c1, rad, c2, rad, bothc, bothc, bccnt);
    std::printf("D_cc_alias ok=%d count=%d ", cc_alias ? 1 : 0, bccnt);
    print_pt("both", bothc);
    std::printf("\n");

    Point2D botha = pt(7.0, 7.0);
    int bacnt = 99;
    const bool la_alias =
        Geometry::intersect_line_arc(lp1, lp2, ctr, rad, vol(-3.1415926535897931),
                                     vol(3.1415926535897931), botha, botha, bacnt);
    std::printf("D_la_alias ok=%d count=%d ", la_alias ? 1 : 0, bacnt);
    print_pt("both", botha);
    std::printf("\n");

    Point2D z1 = pt(7.0, 7.0);
    Point2D z2 = pt(8.0, 8.0);
    int zcnt = 99;
    const bool lc_short = Geometry::intersect_line_circle(pt(0.0, 0.0), pt(1e-7, 0.0), ctr, rad, z1,
                                                          z2, zcnt);
    std::printf("D_lc_short ok=%d count=%d i1_kept=%d\n", lc_short ? 1 : 0, zcnt,
                same_pt(z1, pt(7.0, 7.0)));

    Point2D y1 = pt(7.0, 7.0);
    Point2D y2 = pt(8.0, 8.0);
    int ycnt = 99;
    const bool cc_close =
        Geometry::intersect_circle_circle(c1, rad, pt(5e-7, 0.0), rad, y1, y2, ycnt);
    std::printf("D_cc_close ok=%d count=%d i1_kept=%d\n", cc_close ? 1 : 0, ycnt,
                same_pt(y1, pt(7.0, 7.0)));

    Point2D w1 = pt(7.0, 7.0);
    Point2D w2 = pt(8.0, 8.0);
    int wcnt = 99;
    const bool lc_r0 = Geometry::intersect_line_circle(lp1, lp2, ctr, vol(0.0), w1, w2, wcnt);
    std::printf("D_lc_r0 ok=%d count=%d ", lc_r0 ? 1 : 0, wcnt);
    print_pt("w1", w1);
    std::printf("\n");

    Point2D v1 = pt(7.0, 7.0);
    Point2D v2 = pt(8.0, 8.0);
    int vcnt = 99;
    const bool cc_r0 = Geometry::intersect_circle_circle(c1, vol(0.0), c2, rad, v1, v2, vcnt);
    std::printf("D_cc_r0 ok=%d count=%d ", cc_r0 ? 1 : 0, vcnt);
    print_pt("v1", v1);
    std::printf("\n");

    Point2D miss1 = pt(7.0, 7.0);
    Point2D miss2 = pt(8.0, 8.0);
    int missc = 99;
    const bool lc_miss =
        Geometry::intersect_line_circle(pt(-2.0, 3.0), pt(2.0, 3.0), ctr, rad, miss1, miss2, missc);
    std::printf("D_lc_miss ok=%d count=%d i1_kept=%d i2_kept=%d\n", lc_miss ? 1 : 0, missc,
                same_pt(miss1, pt(7.0, 7.0)), same_pt(miss2, pt(8.0, 8.0)));

    std::printf("CELL F07.C12 nan_ok=%d nan_i1_kept=%d ov_ok=%d ov_i1_kept=%d ov_i1_x=",
                lc_nan ? 1 : 0, same_pt(n1, pt(7.0, 7.0)), lc_ov ? 1 : 0,
                same_pt(o1, pt(7.0, 7.0)));
    print_num(o1.x);
    std::printf(" ov_i1_y=");
    print_num(o1.y);
    std::printf("\n");

    std::printf("CELL F08.C12 nan_ok=%d nan_i1_kept=%d ov_ok=%d ov_i1_kept=%d ov_i1_x=",
                cc_nan ? 1 : 0, same_pt(m1, pt(7.0, 7.0)), cc_ov ? 1 : 0,
                same_pt(r1, pt(7.0, 7.0)));
    print_num(r1.x);
    std::printf(" ov_i1_y=");
    print_num(r1.y);
    std::printf("\n");

    std::printf("CELL F09.C12 nan_ok=%d nan_i1_kept=%d ov_ok=%d ov_i1_kept=%d ov_i1_x=",
                la_nan ? 1 : 0, same_pt(q1, pt(7.0, 7.0)), la_ov ? 1 : 0,
                same_pt(s1, pt(7.0, 7.0)));
    print_num(s1.x);
    std::printf(" ov_i1_y=");
    print_num(s1.y);
    std::printf("\n");

    std::printf("CELL F07.C13 alias_ok=%d alias_count=%d alias_x=", lc_alias ? 1 : 0, bcnt);
    print_num(both.x);
    std::printf(" alias_y=");
    print_num(both.y);
    std::printf("\n");
    std::printf("CELL F08.C13 alias_ok=%d alias_count=%d alias_x=", cc_alias ? 1 : 0, bccnt);
    print_num(bothc.x);
    std::printf(" alias_y=");
    print_num(bothc.y);
    std::printf("\n");
    std::printf("CELL F09.C13 alias_ok=%d alias_count=%d alias_x=", la_alias ? 1 : 0, bacnt);
    print_num(botha.x);
    std::printf(" alias_y=");
    print_num(botha.y);
    std::printf("\n");

    return 0;
}
