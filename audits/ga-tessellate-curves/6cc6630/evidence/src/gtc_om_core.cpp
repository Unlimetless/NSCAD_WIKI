// Oracle-math probe for ga-tessellate-curves F01-F09.
// Geometry.cpp is included so ChordFrame::at and chord_frame can be called.
#include "geometry/Geometry.cpp"

#include <cmath>
#include <cstdio>
#include <span>
#include <vector>

using nscad::kernel::BulgeArc;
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

}  // namespace

int main() {
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const double bulge = vol(1.0);

    BulgeArc arc{};
    const bool arc_ok = Geometry::bulge_arc(p1, p2, bulge, arc);
    std::printf("semi_arc_ok=%d radius=", arc_ok ? 1 : 0);
    print_num(arc.radius);
    std::printf(" cx=");
    print_num(arc.center.x);
    std::printf(" cy=");
    print_num(arc.center.y);
    std::printf(" mx=");
    print_num(arc.midpoint.x);
    std::printf(" my=");
    print_num(arc.midpoint.y);
    std::printf(" sweep=");
    print_num(arc.sweep);
    std::printf(" start=");
    print_num(arc.start_angle);
    std::printf("\n");

    const ChordFrame f = chord_frame(p1, p2, bulge, arc);
    std::printf("cf mid_x=");
    print_num(f.mid.x);
    std::printf(" mid_y=");
    print_num(f.mid.y);
    std::printf(" t_x=");
    print_num(f.t.x);
    std::printf(" t_y=");
    print_num(f.t.y);
    std::printf(" n_x=");
    print_num(f.n.x);
    std::printf(" n_y=");
    print_num(f.n.y);
    std::printf(" r=");
    print_num(f.r);
    std::printf(" s=");
    print_num(f.s);
    std::printf(" half=");
    print_num(f.half);
    std::printf("\n");

    const Point2D at_m = f.at(-f.half);
    const Point2D at_0 = f.at(0.0);
    const Point2D at_p = f.at(f.half);
    std::printf("at_m ");
    print_pt("p", at_m);
    std::printf(" at_0 ");
    print_pt("p", at_0);
    std::printf(" at_p ");
    print_pt("p", at_p);
    std::printf("\n");

    const Point2D q1 = pt(1.0, 0.0);
    const Point2D q2 = pt(0.0, 1.0);
    const double qb = vol(0.41421356237309503);
    BulgeArc qarc{};
    const bool q_ok = Geometry::bulge_arc(q1, q2, qb, qarc);
    const ChordFrame qf = chord_frame(q1, q2, qb, qarc);
    const Point2D qmid = qf.at(0.0);
    std::printf("quarter_ok=%d q_r=", q_ok ? 1 : 0);
    print_num(qarc.radius);
    std::printf(" q_cx=");
    print_num(qarc.center.x);
    std::printf(" q_cy=");
    print_num(qarc.center.y);
    std::printf(" q_at0_x=");
    print_num(qmid.x);
    std::printf(" q_at0_y=");
    print_num(qmid.y);
    std::printf(" q_mx=");
    print_num(qarc.midpoint.x);
    std::printf(" q_my=");
    print_num(qarc.midpoint.y);
    std::printf("\n");

    const std::vector<Point2D> tb =
        Geometry::tessellate_bulge(p1, p2, bulge, vol(0.01));
    std::printf("tb_n=%zu tb0_x=", tb.size());
    print_num(tb.front().x);
    std::printf(" tb0_y=");
    print_num(tb.front().y);
    std::printf(" tblast_x=");
    print_num(tb.back().x);
    std::printf(" tblast_y=");
    print_num(tb.back().y);
    std::printf("\n");
    double tb_max_d = 0.0;
    for (std::size_t i = 0; i < tb.size(); ++i) {
        const double d = Geometry::distance(tb[i], arc.center);
        if (d > tb_max_d) {
            tb_max_d = d;
        }
        std::printf("tb_i=%zu x=", i);
        print_num(tb[i].x);
        std::printf(" y=");
        print_num(tb[i].y);
        std::printf(" d=");
        print_num(d);
        std::printf("\n");
    }
    std::printf("tb_max_d=");
    print_num(tb_max_d);
    std::printf("\n");

    const std::vector<Point2D> open_pts{p1, p2};
    const std::vector<double> open_b{vol(1.0)};
    const std::vector<Point2D> tp_open = Geometry::tessellate_polyline(
        std::span<const Point2D>(open_pts), std::span<const double>(open_b), false,
        vol(0.01));
    std::printf("tp_open_n=%zu tp_open0_x=", tp_open.size());
    print_num(tp_open.front().x);
    std::printf(" tp_open0_y=");
    print_num(tp_open.front().y);
    std::printf(" tp_openlast_x=");
    print_num(tp_open.back().x);
    std::printf(" tp_openlast_y=");
    print_num(tp_open.back().y);
    std::printf("\n");

    const std::vector<Point2D> ring{pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0),
                                    pt(0.0, 2.0)};
    const std::vector<double> ring_b{vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
    const std::vector<Point2D> tp_closed = Geometry::tessellate_polyline(
        std::span<const Point2D>(ring), std::span<const double>(ring_b), true,
        vol(0.01));
    std::printf("tp_closed_n=%zu tp_c0_x=", tp_closed.size());
    print_num(tp_closed.front().x);
    std::printf(" tp_c0_y=");
    print_num(tp_closed.front().y);
    std::printf(" tp_clast_x=");
    print_num(tp_closed.back().x);
    std::printf(" tp_clast_y=");
    print_num(tp_closed.back().y);
    std::printf("\n");

    const std::vector<double> empty_b;
    const std::vector<Point2D> tp_miss = Geometry::tessellate_polyline(
        std::span<const Point2D>(ring), std::span<const double>(empty_b), true,
        vol(0.01));
    std::printf("tp_miss_n=%zu\n", tp_miss.size());

    const auto bb = Geometry::arc_segment_bounds(p1, p2, bulge);
    std::printf("bb_min_x=");
    print_num(bb.min_pt.x);
    std::printf(" bb_min_y=");
    print_num(bb.min_pt.y);
    std::printf(" bb_max_x=");
    print_num(bb.max_pt.x);
    std::printf(" bb_max_y=");
    print_num(bb.max_pt.y);
    std::printf("\n");

    const auto bb_neg = Geometry::arc_segment_bounds(p1, p2, vol(-1.0));
    std::printf("bbn_min_x=");
    print_num(bb_neg.min_pt.x);
    std::printf(" bbn_min_y=");
    print_num(bb_neg.min_pt.y);
    std::printf(" bbn_max_x=");
    print_num(bb_neg.max_pt.x);
    std::printf(" bbn_max_y=");
    print_num(bb_neg.max_pt.y);
    std::printf("\n");

    const auto bb_q = Geometry::arc_segment_bounds(q1, q2, qb);
    std::printf("bbq_min_x=");
    print_num(bb_q.min_pt.x);
    std::printf(" bbq_min_y=");
    print_num(bb_q.min_pt.y);
    std::printf(" bbq_max_x=");
    print_num(bb_q.max_pt.x);
    std::printf(" bbq_max_y=");
    print_num(bb_q.max_pt.y);
    std::printf("\n");

    const int on_mid = Geometry::is_angle_on_arc(vol(0.5), vol(0.0), vol(1.0)) ? 1 : 0;
    const int off_far = Geometry::is_angle_on_arc(vol(2.0), vol(0.0), vol(1.0)) ? 1 : 0;
    const int on_wrap = Geometry::is_angle_on_arc(vol(0.0), vol(5.0), vol(1.0)) ? 1 : 0;
    const int off_wrap = Geometry::is_angle_on_arc(vol(3.0), vol(5.0), vol(1.0)) ? 1 : 0;
    const int on_start = Geometry::is_angle_on_arc(vol(0.0), vol(0.0), vol(1.0)) ? 1 : 0;
    const int on_end = Geometry::is_angle_on_arc(vol(1.0), vol(0.0), vol(1.0)) ? 1 : 0;
    const int full = Geometry::is_angle_on_arc(vol(4.0), vol(0.0), vol(0.0)) ? 1 : 0;
    std::printf("ang on_mid=%d off_far=%d on_wrap=%d off_wrap=%d on_start=%d on_end=%d full=%d\n",
                on_mid, off_far, on_wrap, off_wrap, on_start, on_end, full);

    const double n0 = Geometry::normalize_angle(vol(0.0));
    const double n05 = Geometry::normalize_angle(vol(0.5));
    const double n1 = Geometry::normalize_angle(vol(1.0));
    const double n2 = Geometry::normalize_angle(vol(2.0));
    const double n5 = Geometry::normalize_angle(vol(5.0));
    const double n3 = Geometry::normalize_angle(vol(3.0));
    const double n4 = Geometry::normalize_angle(vol(4.0));
    std::printf("norm n0=");
    print_num(n0);
    std::printf(" n05=");
    print_num(n05);
    std::printf(" n1=");
    print_num(n1);
    std::printf(" n2=");
    print_num(n2);
    std::printf(" n5=");
    print_num(n5);
    std::printf(" n3=");
    print_num(n3);
    std::printf(" n4=");
    print_num(n4);
    std::printf("\n");

    Point2D i1{};
    Point2D i2{};
    int count = 0;
    const bool lc_ok = Geometry::intersect_line_circle(
        pt(-2.0, 0.0), pt(2.0, 0.0), pt(0.0, 0.0), vol(1.0), i1, i2, count);
    std::printf("lc_ok=%d lc_count=%d ", lc_ok ? 1 : 0, count);
    print_pt("lc1", i1);
    std::printf(" ");
    print_pt("lc2", i2);
    std::printf("\n");

    Point2D t1{};
    Point2D t2{};
    int tcount = 0;
    const bool tan_ok = Geometry::intersect_line_circle(
        pt(-2.0, 1.0), pt(2.0, 1.0), pt(0.0, 0.0), vol(1.0), t1, t2, tcount);
    std::printf("tan_ok=%d tan_count=%d ", tan_ok ? 1 : 0, tcount);
    print_pt("tan1", t1);
    std::printf("\n");

    Point2D m1{};
    Point2D m2{};
    int mcount = 0;
    const bool miss_ok = Geometry::intersect_line_circle(
        pt(-2.0, 2.0), pt(2.0, 2.0), pt(0.0, 0.0), vol(1.0), m1, m2, mcount);
    std::printf("miss_ok=%d miss_count=%d\n", miss_ok ? 1 : 0, mcount);

    Point2D c1{};
    Point2D c2{};
    int ccount = 0;
    const bool cc_ok = Geometry::intersect_circle_circle(
        pt(0.0, 0.0), vol(1.0), pt(1.0, 0.0), vol(1.0), c1, c2, ccount);
    std::printf("cc_ok=%d cc_count=%d ", cc_ok ? 1 : 0, ccount);
    print_pt("cc1", c1);
    std::printf(" ");
    print_pt("cc2", c2);
    std::printf("\n");

    Point2D k1{};
    Point2D k2{};
    int kcount = 0;
    const bool ct_ok = Geometry::intersect_circle_circle(
        pt(0.0, 0.0), vol(1.0), pt(2.0, 0.0), vol(1.0), k1, k2, kcount);
    std::printf("ct_ok=%d ct_count=%d ", ct_ok ? 1 : 0, kcount);
    print_pt("ct1", k1);
    std::printf("\n");

    Point2D a1{};
    Point2D a2{};
    int acount = 0;
    const bool la_ok = Geometry::intersect_line_arc(
        pt(-2.0, 0.0), pt(2.0, 0.0), pt(0.0, 0.0), vol(1.0), vol(-1.5707963267948966),
        vol(1.5707963267948966), a1, a2, acount);
    std::printf("la_ok=%d la_count=%d ", la_ok ? 1 : 0, acount);
    print_pt("la1", a1);
    std::printf("\n");

    Point2D f1{};
    Point2D f2{};
    int fcount = 0;
    const bool lf_ok = Geometry::intersect_line_arc(
        pt(-2.0, 0.0), pt(2.0, 0.0), pt(0.0, 0.0), vol(1.0), vol(0.0), vol(0.0), f1,
        f2, fcount);
    std::printf("lf_ok=%d lf_count=%d ", lf_ok ? 1 : 0, fcount);
    print_pt("lf1", f1);
    std::printf(" ");
    print_pt("lf2", f2);
    std::printf("\n");

    return 0;
}
