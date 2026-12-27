// Lessons probe for ga-tessellate-curves.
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

int kept(const Point2D& a, const Point2D& seed) {
    return (!(a.x < seed.x) && !(seed.x < a.x) && !(a.y < seed.y) && !(seed.y < a.y)) ? 1 : 0;
}

double step_sagitta(double radius, double sweep, std::size_t steps) {
    const double s = nscad::kernel::math::sin(sweep / (4.0 * static_cast<double>(steps)));
    return 2.0 * radius * s * s;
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
    const double nan = nanv();
    const double inf = pinf();
    const double mx = dmax();
    const Point2D seed1 = pt(7.0, 7.0);
    const Point2D seed2 = pt(8.0, 8.0);

    // LES-POLICY-006 / LES-POLICY-007 / LES-POLICY-009: tessellation regimes.
    {
        const double radius = vol(1000.0);
        const double sweep = vol(nscad::kernel::PI / 2.0);
        const double half = radius / std::sqrt(2.0);
        const Point2D p1 = pt(-half, 0.0);
        const Point2D p2 = pt(half, 0.0);
        const double bulge = vol(std::tan(sweep / 4.0));
        Point2D center;
        double got_r = 0.0;
        double a0 = 0.0;
        double a1 = 0.0;
        const bool arc_ok = Geometry::bulge_to_arc(p1, p2, bulge, center, got_r, a0, a1);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, vol(0.01));
        const double sag = (pts.size() >= 2) ? step_sagitta(got_r, sweep, pts.size() - 1) : nan;
        std::printf("P006_r1000 arc_ok=%d r=", arc_ok ? 1 : 0);
        print_num(got_r);
        std::printf(" n=%zu sag=", pts.size());
        print_num(sag);
        std::printf("\n");
    }
    {
        const double radius = vol(1e8);
        const double sweep = vol(0.005);
        const double half = radius * std::sin(sweep / 2.0);
        const Point2D p1 = pt(-half, 0.0);
        const Point2D p2 = pt(half, 0.0);
        const double bulge = vol(std::tan(sweep / 4.0));
        Point2D center;
        double got_r = 0.0;
        double a0 = 0.0;
        double a1 = 0.0;
        const bool arc_ok = Geometry::bulge_to_arc(p1, p2, bulge, center, got_r, a0, a1);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, vol(0.01));
        const double sag = (pts.size() >= 2) ? step_sagitta(got_r, sweep, pts.size() - 1) : nan;
        std::printf("P006_short arc_ok=%d r=", arc_ok ? 1 : 0);
        print_num(got_r);
        std::printf(" n=%zu sag=", pts.size());
        print_num(sag);
        std::printf("\n");
    }
    {
        const double radius = vol(1e8);
        const double sweep = vol(nscad::kernel::PI / 2.0);
        const double half = radius / std::sqrt(2.0);
        const Point2D p1 = pt(-half, 0.0);
        const Point2D p2 = pt(half, 0.0);
        const double bulge = vol(std::tan(sweep / 4.0));
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, vol(0.01));
        std::printf("P006_cap n=%zu\n", pts.size());
    }
    {
        const Point2D p1 = pt(0.0, 0.0);
        const Point2D p2 = pt(2.0, 0.0);
        const auto tb = Geometry::tessellate_bulge(p1, p2, vol(1.0), vol(0.01));
        const Point2D pts[2] = {p1, p2};
        const double bulges[1] = {vol(1.0)};
        const auto tp = Geometry::tessellate_polyline(std::span<const Point2D>(pts, 2),
                                                      std::span<const double>(bulges, 1), false,
                                                      vol(0.01));
        std::printf("P007 tb_n=%zu tp_n=%zu tb0_eq=%d tblast_eq=%d\n", tb.size(), tp.size(),
                    kept(tb.front(), p1), kept(tb.back(), p2));
    }
    {
        const auto huge = Geometry::tessellate_bulge(pt(0.0, 0.0), pt(1.0, 0.0), vol(1e6), vol(1e-9));
        std::printf("P009_huge n=%zu\n", huge.size());
        const auto bad_tol = Geometry::tessellate_bulge(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(0.0));
        std::printf("P009_tol0 n=%zu\n", bad_tol.size());
    }

    // LES-POLICY-004 / LES-POLICY-005: MIN_LEN_SQ and GEOMETRIC_EPS.
    {
        Point2D i1 = seed1;
        Point2D i2 = seed2;
        int count = -1;
        const double len_eq = vol(1e-6);
        const bool ok_eq = Geometry::intersect_line_circle(pt(0.0, 0.0), pt(len_eq, 0.0), pt(0.0, 0.0),
                                                           vol(1.0), i1, i2, count);
        std::printf("P004_eq ok=%d count=%d a=", ok_eq ? 1 : 0, count);
        print_num(len_eq * len_eq);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const double len_lo = vol(std::nextafter(1e-6, 0.0));
        const bool ok_lo = Geometry::intersect_line_circle(pt(0.0, 0.0), pt(len_lo, 0.0), pt(0.0, 0.0),
                                                           vol(1.0), i1, i2, count);
        std::printf("P004_lo ok=%d count=%d kept1=%d a=", ok_lo ? 1 : 0, count, kept(i1, seed1));
        print_num(len_lo * len_lo);
        std::printf("\n");
    }
    {
        Point2D i1 = seed1;
        Point2D i2 = seed2;
        int count = -1;
        const bool touch = Geometry::intersect_line_circle(pt(-2.0, 1.0 + 0.5e-6), pt(2.0, 1.0 + 0.5e-6),
                                                           pt(0.0, 0.0), vol(1.0), i1, i2, count);
        std::printf("P005_touch ok=%d count=%d\n", touch ? 1 : 0, count);
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const bool miss = Geometry::intersect_line_circle(pt(-2.0, 1.0 + 2e-6), pt(2.0, 1.0 + 2e-6),
                                                          pt(0.0, 0.0), vol(1.0), i1, i2, count);
        std::printf("P005_miss ok=%d count=%d kept1=%d\n", miss ? 1 : 0, count, kept(i1, seed1));
    }
    {
        Point2D i1 = seed1;
        Point2D i2 = seed2;
        int count = -1;
        const bool ok = Geometry::intersect_line_circle(pt(1e8 - 2.0, 0.0), pt(1e8 + 2.0, 0.0),
                                                        pt(1e8, 0.0), vol(1.0), i1, i2, count);
        std::printf("P010_env ok=%d count=%d ", ok ? 1 : 0, count);
        print_pt("i1", i1);
        std::printf(" ");
        print_pt("i2", i2);
        std::printf("\n");
    }

    // LES-GEOMETRY-009: out-parameter preservation.
    {
        Point2D i1 = seed1;
        Point2D i2 = seed2;
        int count = -1;
        const bool nan_ok = Geometry::intersect_line_circle(pt(nan, 0.0), pt(2.0, 0.0), pt(0.0, 0.0),
                                                            vol(1.0), i1, i2, count);
        std::printf("G009_lc_nan ok=%d count=%d kept1=%d kept2=%d\n", nan_ok ? 1 : 0, count,
                    kept(i1, seed1), kept(i2, seed2));
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const bool ov_ok = Geometry::intersect_line_circle(pt(-mx, 0.0), pt(mx, 0.0), pt(0.0, 0.0),
                                                           vol(1.0), i1, i2, count);
        std::printf("G009_lc_ov ok=%d count=%d kept1=%d kept2=%d ", ov_ok ? 1 : 0, count, kept(i1, seed1),
                    kept(i2, seed2));
        print_pt("o1", i1);
        std::printf(" ");
        print_pt("o2", i2);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const bool cc_nan = Geometry::intersect_circle_circle(pt(nan, 0.0), vol(1.0), pt(1.0, 0.0),
                                                              vol(1.0), i1, i2, count);
        std::printf("G009_cc_nan ok=%d count=%d kept1=%d kept2=%d\n", cc_nan ? 1 : 0, count,
                    kept(i1, seed1), kept(i2, seed2));
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const bool cc_ov = Geometry::intersect_circle_circle(pt(0.0, 0.0), mx, pt(1.0, 0.0), mx, i1, i2,
                                                             count);
        std::printf("G009_cc_ov ok=%d count=%d kept1=%d kept2=%d ", cc_ov ? 1 : 0, count, kept(i1, seed1),
                    kept(i2, seed2));
        print_pt("r1", i1);
        std::printf(" ");
        print_pt("r2", i2);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const bool la_ov = Geometry::intersect_line_arc(pt(-mx, 0.0), pt(mx, 0.0), pt(0.0, 0.0), vol(1.0),
                                                        vol(0.0), vol(nscad::kernel::PI), i1, i2, count);
        std::printf("G009_la_ov ok=%d count=%d kept1=%d kept2=%d\n", la_ov ? 1 : 0, count, kept(i1, seed1),
                    kept(i2, seed2));
    }

    // LES-GEOMETRY-013 / 016: angle wrap and NaN.
    {
        const double nrm = Geometry::normalize_angle(vol(1e7));
        const bool on = Geometry::is_angle_on_arc(vol(1e7), vol(1e7 - 0.1), vol(1e7 + 0.1));
        const bool nan_on = Geometry::is_angle_on_arc(nan, vol(0.0), vol(1.0));
        const bool inf_on = Geometry::is_angle_on_arc(inf, vol(0.0), vol(1.0));
        std::printf("G013 nrm_1e7=");
        print_num(nrm);
        std::printf(" on_1e7=%d nan_on=%d inf_on=%d nrm_nan=", on ? 1 : 0, nan_on ? 1 : 0, inf_on ? 1 : 0);
        print_num(Geometry::normalize_angle(nan));
        std::printf("\n");
    }

    // LES-GEOMETRY-017 / 021 / 022 / 019: bulge consumers.
    {
        const Point2D square[4] = {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
        const double base_b[4] = {vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
        const double excess_nan[5] = {vol(1.0), vol(0.0), vol(0.0), vol(0.0), nan};
        const double excess_inf[5] = {vol(1.0), vol(0.0), vol(0.0), vol(0.0), inf};
        const auto base = Geometry::tessellate_polyline(std::span<const Point2D>(square, 4),
                                                        std::span<const double>(base_b, 4), true,
                                                        vol(0.01));
        const auto exn = Geometry::tessellate_polyline(std::span<const Point2D>(square, 4),
                                                       std::span<const double>(excess_nan, 5), true,
                                                       vol(0.01));
        const auto exi = Geometry::tessellate_polyline(std::span<const Point2D>(square, 4),
                                                       std::span<const double>(excess_inf, 5), true,
                                                       vol(0.01));
        const double ring = Geometry::bulge_ring_signed_area(std::span<const Point2D>(square, 4),
                                                             std::span<const double>(base_b, 4));
        const double ring_ex = Geometry::bulge_ring_signed_area(std::span<const Point2D>(square, 4),
                                                                std::span<const double>(excess_nan, 5));
        std::printf("G017 base_n=%zu excess_nan_n=%zu excess_inf_n=%zu ring=", base.size(), exn.size(),
                    exi.size());
        print_num(ring);
        std::printf(" ring_ex=");
        print_num(ring_ex);
        std::printf("\n");
    }
    {
        const Point2D p1 = pt(0.0, 0.0);
        const Point2D p2 = pt(2.0, 0.0);
        const BulgeKind k_nan = Geometry::bulge_kind(p1, p2, nan);
        const auto tb_nan = Geometry::tessellate_bulge(p1, p2, nan, vol(0.01));
        const Bounds2D box_nan = Geometry::arc_segment_bounds(p1, p2, nan);
        const Bounds2D box_arc = Geometry::arc_segment_bounds(p1, p2, vol(1.0));
        const Point2D mid = Geometry::bulge_midpoint(p1, p2, nan);
        std::printf("G019 kind=%s tb_n=%zu box_empty=%d min_y=", kind_name(k_nan), tb_nan.size(),
                    box_nan.empty ? 1 : 0);
        print_num(box_nan.min_pt.y);
        std::printf(" max_y=");
        print_num(box_nan.max_pt.y);
        std::printf(" arc_min_y=");
        print_num(box_arc.min_pt.y);
        std::printf(" mid_x=");
        print_num(mid.x);
        std::printf("\n");
        const BulgeKind k_tiny = Geometry::bulge_kind(p1, p2, vol(1e-7));
        const auto tb_tiny = Geometry::tessellate_bulge(p1, p2, vol(1e-7), vol(0.01));
        const Bounds2D box_tiny = Geometry::arc_segment_bounds(p1, p2, vol(1e-7));
        std::printf("G022 tiny_kind=%s is_arc=%d tb_n=%zu box_min_y=", kind_name(k_tiny),
                    Geometry::is_arc_bulge(p1, p2, vol(1e-7)) ? 1 : 0, tb_tiny.size());
        print_num(box_tiny.min_pt.y);
        std::printf("\n");
    }

    // LES-GEOMETRY-005 / LES-MATH-008: chord_frame divide and ChordFrame::at.
    {
        const Point2D p1 = pt(0.0, 0.0);
        const Point2D p2 = pt(2.0, 0.0);
        BulgeArc arc;
        const bool ok = Geometry::bulge_arc(p1, p2, vol(1.0), arc);
        const ChordFrame f = chord_frame(p1, p2, vol(1.0), arc);
        const Point2D at0 = f.at(0.0);
        std::printf("G005 arc_ok=%d r=", ok ? 1 : 0);
        print_num(f.r);
        std::printf(" ");
        print_pt("at0", at0);
        std::printf("\n");
        const auto same = Geometry::tessellate_bulge(p1, p1, vol(1.0), vol(0.01));
        const Bounds2D same_box = Geometry::arc_segment_bounds(p1, p1, vol(1.0));
        std::printf("G005_same tb_n=%zu box_empty=%d kind=%s\n", same.size(), same_box.empty ? 1 : 0,
                    kind_name(Geometry::bulge_kind(p1, p1, vol(1.0))));
        const Point2D q = f.at(f.half);
        std::printf("M008 half=");
        print_num(f.half);
        std::printf(" ");
        print_pt("at_half", q);
        std::printf(" sin_half=");
        print_num(nscad::kernel::math::sin(f.half));
        std::printf("\n");
    }

    // Circle swap for LES-GEOMETRY-011 applicability check.
    {
        Point2D i1 = seed1;
        Point2D i2 = seed2;
        int count = -1;
        const bool fwd = Geometry::intersect_circle_circle(pt(0.0, 0.0), vol(1.0), pt(1.0, 0.0), vol(1.0),
                                                           i1, i2, count);
        const int fwd_count = count;
        const Point2D f1 = i1;
        const Point2D f2 = i2;
        i1 = seed1;
        i2 = seed2;
        count = -1;
        const bool rev = Geometry::intersect_circle_circle(pt(1.0, 0.0), vol(1.0), pt(0.0, 0.0), vol(1.0),
                                                           i1, i2, count);
        std::printf("G011_swap fwd=%d rev=%d fwd_n=%d rev_n=%d same_pts=%d\n", fwd ? 1 : 0, rev ? 1 : 0,
                    fwd_count, count,
                    ((kept(f1, i1) && kept(f2, i2)) || (kept(f1, i2) && kept(f2, i1))) ? 1 : 0);
    }

    return 0;
}
