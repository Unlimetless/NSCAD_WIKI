// Siblings probe for ga-bulge-arc F01-F08: same-family contract comparison.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

bool same_d(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

bool same_pt(const Point2D& a, const Point2D& b) { return same_d(a.x, b.x) && same_d(a.y, b.y); }

bool finite_pt(const Point2D& p) { return std::isfinite(p.x) && std::isfinite(p.y); }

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

const char* kind_name(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return "straight";
    }
    if (k == BulgeKind::Arc) {
        return "arc";
    }
    return "degenerate";
}

struct Family {
    BulgeKind kind;
    bool is_arc;
    bool arc_hit;
    bool to_hit;
    BulgeArc arc;
    Point2D to_c;
    double to_r;
    double to_start;
    double to_end;
    Point2D mid;
    double length;
    double area;
    Point2D chord_mid;
    double chord;
};

Family eval(const Point2D& p1, const Point2D& p2, double bulge) {
    Family f{};
    f.kind = Geometry::bulge_kind(p1, p2, bulge);
    f.is_arc = Geometry::is_arc_bulge(p1, p2, bulge);
    f.arc = BulgeArc{};
    f.arc.center = Point2D{vol(9.0), vol(8.0)};
    f.arc.radius = vol(7.0);
    f.arc.start_angle = vol(0.25);
    f.arc.sweep = vol(0.5);
    f.arc.midpoint = Point2D{vol(6.0), vol(5.0)};
    f.arc_hit = Geometry::bulge_arc(p1, p2, bulge, f.arc);
    f.to_c = Point2D{vol(3.0), vol(4.0)};
    f.to_r = vol(5.0);
    f.to_start = vol(0.25);
    f.to_end = vol(0.75);
    f.to_hit = Geometry::bulge_to_arc(p1, p2, bulge, f.to_c, f.to_r, f.to_start, f.to_end);
    f.mid = Geometry::bulge_midpoint(p1, p2, bulge);
    f.length = Geometry::bulge_segment_length(p1, p2, bulge);
    f.area = Geometry::bulge_segment_area(p1, p2, bulge);
    f.chord_mid = (p1 + p2) * 0.5;
    f.chord = p1.distance_to(p2);
    g_sink = g_sink + f.length + f.area + f.mid.x;
    return f;
}

void dump_family(const char* id, const Point2D& p1, const Point2D& p2, double bulge) {
    const Family f = eval(p1, p2, bulge);
    const int kind_arc = (f.kind == BulgeKind::Arc) ? 1 : 0;
    const int is_arc_agree = (f.is_arc == (f.kind == BulgeKind::Arc)) ? 1 : 0;
    const int hit_agree = (f.arc_hit == f.is_arc) ? 1 : 0;
    const int to_agree = (f.to_hit == f.arc_hit) ? 1 : 0;
    const int to_fields = (f.to_hit && f.arc_hit && same_pt(f.to_c, f.arc.center) &&
                           same_d(f.to_r, f.arc.radius) && same_d(f.to_start, f.arc.start_angle))
                              ? 1
                              : ((f.to_hit || f.arc_hit) ? 0 : 1);
    const int mid_from_arc = (f.arc_hit && same_pt(f.mid, f.arc.midpoint)) ? 1 : 0;
    const int mid_from_chord = ((!f.arc_hit) && same_pt(f.mid, f.chord_mid)) ? 1 : 0;
    const int len_from_arc =
        (f.arc_hit && same_d(f.length, f.arc.radius * std::abs(f.arc.sweep))) ? 1 : 0;
    const int len_from_chord = ((!f.arc_hit) && same_d(f.length, f.chord)) ? 1 : 0;
    const int area_zero_nonarc = ((!f.arc_hit) && same_d(f.area, 0.0)) ? 1 : 0;
    const int area_sign_ok =
        (f.arc_hit && ((bulge > 0.0 && f.area > 0.0) || (bulge < 0.0 && f.area < 0.0))) ? 1 : 0;
    std::printf(
        "CASE %s kind=%s is_arc=%d arc_hit=%d to_hit=%d is_arc_agree=%d hit_agree=%d to_agree=%d "
        "to_fields=%d mid_from_arc=%d mid_from_chord=%d len_from_arc=%d len_from_chord=%d "
        "area_zero_nonarc=%d area_sign_ok=%d kind_arc=%d radius=",
        id, kind_name(f.kind), f.is_arc ? 1 : 0, f.arc_hit ? 1 : 0, f.to_hit ? 1 : 0, is_arc_agree,
        hit_agree, to_agree, to_fields, mid_from_arc, mid_from_chord, len_from_arc, len_from_chord,
        area_zero_nonarc, area_sign_ok, kind_arc);
    print_num(f.arc.radius);
    std::printf(" cx=");
    print_num(f.arc.center.x);
    std::printf(" cy=");
    print_num(f.arc.center.y);
    std::printf(" start=");
    print_num(f.arc.start_angle);
    std::printf(" sweep=");
    print_num(f.arc.sweep);
    std::printf(" to_end=");
    print_num(f.to_end);
    std::printf(" mid_x=");
    print_num(f.mid.x);
    std::printf(" mid_y=");
    print_num(f.mid.y);
    std::printf(" length=");
    print_num(f.length);
    std::printf(" area=");
    print_num(f.area);
    std::printf(" chord=");
    print_num(f.chord);
    std::printf(" mid_finite=%d len_finite=%d area_finite=%d\n", finite_pt(f.mid) ? 1 : 0,
                std::isfinite(f.length) ? 1 : 0, std::isfinite(f.area) ? 1 : 0);
}

}  // namespace

int main() {
    const Point2D o = pt(0.0, 0.0);
    const Point2D two = pt(2.0, 0.0);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();

    dump_family("unit_semi", o, two, vol(1.0));
    dump_family("half", o, two, vol(0.5));
    dump_family("neg_semi", o, two, vol(-1.0));
    dump_family("straight0", o, two, vol(0.0));
    dump_family("tiny_sagitta", o, two, vol(1.0e-7));
    dump_family("above_eps", o, two, vol(2.0e-6));
    dump_family("short_chord", o, pt(1.0e-7, 0.0), vol(100.0));
    dump_family("coincident", pt(1.0, 2.0), pt(1.0, 2.0), vol(1.0));
    dump_family("envelope", pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), vol(1.0));
    dump_family("swap_fwd", o, two, vol(0.5));
    dump_family("swap_rev", two, o, vol(-0.5));
    dump_family("nan_p1x", pt(nan, 0.0), two, vol(1.0));
    dump_family("nan_p2y", o, pt(2.0, nan), vol(1.0));
    dump_family("pinf_p1x", pt(pinf, 0.0), two, vol(1.0));
    dump_family("ninf_p2y", o, pt(2.0, ninf), vol(1.0));
    dump_family("nan_bulge", o, two, nan);
    dump_family("pinf_bulge", o, two, pinf);
    dump_family("ninf_bulge", o, two, ninf);
    dump_family("dmax_p1", pt(dmax, 0.0), two, vol(1.0));
    dump_family("dmax_bulge", o, two, dmax);
    dump_family("huge_bulge", o, two, vol(1.0e300));

    const Family arc = eval(o, two, vol(1.0));
    const Family straight = eval(o, two, vol(0.0));
    const Family tiny = eval(o, two, vol(1.0e-7));
    const Family above = eval(o, two, vol(2.0e-6));
    const Family shortc = eval(o, pt(1.0e-7, 0.0), vol(100.0));
    const Family nanb = eval(o, two, nan);
    const Family infb = eval(o, two, pinf);
    const Family nanp = eval(pt(nan, 0.0), two, vol(1.0));
    const Family dmaxp = eval(pt(dmax, 0.0), two, vol(1.0));
    const Family hugeb = eval(o, two, vol(1.0e300));
    const Family fwd = eval(o, two, vol(0.5));
    const Family rev = eval(two, o, vol(-0.5));
    const Family env = eval(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), vol(1.0));

    std::printf("CELL F01.C8 fwd_kind=%s swap_kind=%s same=%d\n", kind_name(fwd.kind),
                kind_name(rev.kind), (fwd.kind == rev.kind) ? 1 : 0);
    std::printf("CELL F01.C10 eps_val=%.17g below_eps_in=%.17g below_kind=%s above_eps_in=%.17g "
                "above_kind=%s short_kind=%s\n",
                GEOMETRIC_EPS, 0.5 * 1.0e-7 * 2.0, kind_name(tiny.kind), 0.5 * 2.0e-6 * 2.0,
                kind_name(above.kind), kind_name(shortc.kind));
    std::printf("CELL F02.C8 unit_is_arc=%d unit_kind_arc=%d tiny_is_arc=%d tiny_kind_arc=%d "
                "nanb_is_arc=%d nanb_kind_arc=%d agree=%d\n",
                arc.is_arc ? 1 : 0, (arc.kind == BulgeKind::Arc) ? 1 : 0, tiny.is_arc ? 1 : 0,
                (tiny.kind == BulgeKind::Arc) ? 1 : 0, nanb.is_arc ? 1 : 0,
                (nanb.kind == BulgeKind::Arc) ? 1 : 0,
                ((arc.is_arc == (arc.kind == BulgeKind::Arc)) &&
                 (tiny.is_arc == (tiny.kind == BulgeKind::Arc)) &&
                 (nanb.is_arc == (nanb.kind == BulgeKind::Arc)) &&
                 (straight.is_arc == (straight.kind == BulgeKind::Arc)))
                    ? 1
                    : 0);
    std::printf("CELL F03.C12 nanb_hit=%d nanb_preserved=%d unit_hit=%d unit_radius=",
                nanb.arc_hit ? 1 : 0,
                (!nanb.arc_hit && same_d(nanb.arc.radius, 7.0) && same_pt(nanb.arc.center, pt(9.0, 8.0)))
                    ? 1
                    : 0,
                arc.arc_hit ? 1 : 0);
    print_num(arc.arc.radius);
    std::printf("\n");
    std::printf("CELL F04.C12 nanb_hit=%d nanb_preserved=%d unit_hit=%d unit_r=",
                nanb.to_hit ? 1 : 0,
                (!nanb.to_hit && same_d(nanb.to_r, 5.0) && same_pt(nanb.to_c, pt(3.0, 4.0)) &&
                 same_d(nanb.to_start, 0.25) && same_d(nanb.to_end, 0.75))
                    ? 1
                    : 0,
                arc.to_hit ? 1 : 0);
    print_num(arc.to_r);
    std::printf(" unit_end=");
    print_num(arc.to_end);
    std::printf("\n");
    std::printf("CELL F04.C8 unit_to_hit=%d unit_arc_hit=%d same_center=%d same_radius=%d "
                "same_start=%d\n",
                arc.to_hit ? 1 : 0, arc.arc_hit ? 1 : 0, same_pt(arc.to_c, arc.arc.center) ? 1 : 0,
                same_d(arc.to_r, arc.arc.radius) ? 1 : 0,
                same_d(arc.to_start, arc.arc.start_angle) ? 1 : 0);
    std::printf("CELL F05.bulge.C1 val_in=nan kind=%s is_arc=%d arc_hit=%d mid_x=",
                kind_name(nanb.kind), nanb.is_arc ? 1 : 0, nanb.arc_hit ? 1 : 0);
    print_num(nanb.mid.x);
    std::printf(" mid_y=");
    print_num(nanb.mid.y);
    std::printf(" mid_finite=%d chord_mid_x=", finite_pt(nanb.mid) ? 1 : 0);
    print_num(nanb.chord_mid.x);
    std::printf("\n");
    std::printf("CELL F05.bulge.C2 pinf_kind=%s pinf_mid_x=", kind_name(infb.kind));
    print_num(infb.mid.x);
    std::printf(" pinf_mid_y=");
    print_num(infb.mid.y);
    std::printf(" pinf_mid_finite=%d\n", finite_pt(infb.mid) ? 1 : 0);
    std::printf("CELL F05.C10 tiny_kind=%s tiny_mid_from_chord=%d above_kind=%s above_mid_from_arc=%d "
                "short_kind=%s short_mid_from_chord=%d\n",
                kind_name(tiny.kind), same_pt(tiny.mid, tiny.chord_mid) ? 1 : 0, kind_name(above.kind),
                (above.arc_hit && same_pt(above.mid, above.arc.midpoint)) ? 1 : 0,
                kind_name(shortc.kind), same_pt(shortc.mid, shortc.chord_mid) ? 1 : 0);
    std::printf("CELL F06.bulge.C1 val_in=nan kind=%s length=", kind_name(nanb.kind));
    print_num(nanb.length);
    std::printf(" length_finite=%d chord=", std::isfinite(nanb.length) ? 1 : 0);
    print_num(nanb.chord);
    std::printf("\n");
    std::printf("CELL F06.bulge.C2 pinf_kind=%s length=", kind_name(infb.kind));
    print_num(infb.length);
    std::printf(" length_finite=%d\n", std::isfinite(infb.length) ? 1 : 0);
    std::printf("CELL F06.C10 tiny_kind=%s tiny_len=", kind_name(tiny.kind));
    print_num(tiny.length);
    std::printf(" above_kind=%s above_len=", kind_name(above.kind));
    print_num(above.length);
    std::printf("\n");
    std::printf("CELL F07.p1.C1 nan_p1_kind=%s area=", kind_name(nanp.kind));
    print_num(nanp.area);
    std::printf(" area_finite=%d mid_x=", std::isfinite(nanp.area) ? 1 : 0);
    print_num(nanp.mid.x);
    std::printf(" length=");
    print_num(nanp.length);
    std::printf("\n");
    std::printf("CELL F07.bulge.C1 val_in=nan kind=%s area=", kind_name(nanb.kind));
    print_num(nanb.area);
    std::printf(" area_finite=%d\n", std::isfinite(nanb.area) ? 1 : 0);
    std::printf("CELL F07.p1.C5 dmax_kind=%s area=", kind_name(dmaxp.kind));
    print_num(dmaxp.area);
    std::printf(" length=");
    print_num(dmaxp.length);
    std::printf(" mid_x=");
    print_num(dmaxp.mid.x);
    std::printf(" mid_finite=%d\n", finite_pt(dmaxp.mid) ? 1 : 0);
    std::printf("CELL F07.C10 huge_kind=%s huge_area=", kind_name(hugeb.kind));
    print_num(hugeb.area);
    std::printf(" huge_length=");
    print_num(hugeb.length);
    std::printf(" huge_mid_x=");
    print_num(hugeb.mid.x);
    std::printf("\n");

    const std::vector<Point2D> square{pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const std::vector<double> z4{vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
    const std::vector<double> s4{vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
    const std::vector<double> nan4{nan, vol(0.0), vol(0.0), vol(0.0)};
    const std::vector<double> over_nan{vol(1.0), vol(0.0), vol(0.0), vol(0.0), nan};
    const std::vector<Point2D> one{pt(nan, 0.0)};
    const std::vector<Point2D> nan_sq{pt(nan, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const double ring_z = Geometry::bulge_ring_signed_area(square, z4);
    const double ring_s = Geometry::bulge_ring_signed_area(square, s4);
    const double ring_nanb = Geometry::bulge_ring_signed_area(square, nan4);
    const double ring_over = Geometry::bulge_ring_signed_area(square, over_nan);
    const double ring_one = Geometry::bulge_ring_signed_area(one, std::span<const double>{});
    const double ring_nanp = Geometry::bulge_ring_signed_area(nan_sq, z4);
    const double poly_z = Geometry::signed_area(square);
    const double poly_one = Geometry::signed_area(one);
    const double poly_nanp = Geometry::signed_area(nan_sq);
    const double seg0 = Geometry::bulge_segment_area(square[0], square[1], vol(1.0));
    std::printf("CELL F08.C8 square_zero_ring=");
    print_num(ring_z);
    std::printf(" signed_area=");
    print_num(poly_z);
    std::printf(" square_semi_ring=");
    print_num(ring_s);
    std::printf(" semi_plus_poly=");
    print_num(poly_z + seg0);
    std::printf("\n");
    std::printf("CELL F08.bulges.C1 nan_bulge_ring=");
    print_num(ring_nanb);
    std::printf(" zero_ring=");
    print_num(ring_z);
    std::printf(" nan_area=");
    print_num(Geometry::bulge_segment_area(square[0], square[1], nan));
    std::printf("\n");
    std::printf("CELL F08.pts.C1 nan_pt_ring=");
    print_num(ring_nanp);
    std::printf(" signed_area=");
    print_num(poly_nanp);
    std::printf("\n");
    std::printf("CELL F08.pts.C6 one_nan_ring=");
    print_num(ring_one);
    std::printf(" signed_area_one=");
    print_num(poly_one);
    std::printf("\n");
    std::printf("CELL F08.C11 base_n=4 over_nan_in=[1,0,0,0,nan] over_nan_out=");
    print_num(ring_over);
    std::printf(" base_out=");
    print_num(ring_s);
    std::printf("\n");
    std::printf("CELL F01.C11 env_kind=%s env_is_arc=%d env_arc_hit=%d env_to_hit=%d env_len=",
                kind_name(env.kind), env.is_arc ? 1 : 0, env.arc_hit ? 1 : 0, env.to_hit ? 1 : 0);
    print_num(env.length);
    std::printf(" env_area=");
    print_num(env.area);
    std::printf("\n");
    std::printf("SINK ");
    print_num(g_sink);
    std::printf("\n");
    return 0;
}
