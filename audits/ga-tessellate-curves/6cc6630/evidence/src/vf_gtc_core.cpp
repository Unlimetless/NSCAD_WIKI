// Verifier probe, unit ga-tessellate-curves: independent re-measurement of the
// wave 1 and wave 2 findings on the unit functions and their bulge siblings.
// Written by the Phase 2 verifier; it shares no source with the internal auditor.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::PI;
using nscad::kernel::Point2D;

namespace {

volatile double g_hold = 0.0;

// Every input goes through a volatile slot, so no case is constant folded.
double rd(double v) {
    volatile double t = v;
    g_hold = t;
    return t;
}

Point2D mk(double x, double y) { return Point2D{rd(x), rd(y)}; }

void put(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
        return;
    }
    if (std::isinf(v)) {
        std::printf(" %s=%cinf", key, v > 0.0 ? '+' : '-');
        return;
    }
    std::printf(" %s=%.17g", key, v);
}

void puti(const char* key, long long v) { std::printf(" %s=%lld", key, v); }

void putb(const char* key, bool v) { std::printf(" %s=%d", key, v ? 1 : 0); }

void emit_vec(const char* tag, const std::vector<Point2D>& v) {
    std::printf("%s", tag);
    puti("n", static_cast<long long>(v.size()));
    if (!v.empty()) {
        put("p0x", v.front().x);
        put("p0y", v.front().y);
        put("pLx", v.back().x);
        put("pLy", v.back().y);
    }
    std::printf("\n");
}

void emit_box(const char* tag, const Bounds2D& b) {
    std::printf("%s", tag);
    putb("empty", b.is_empty());
    put("minx", b.min_pt.x);
    put("miny", b.min_pt.y);
    put("maxx", b.max_pt.x);
    put("maxy", b.max_pt.y);
    std::printf("\n");
}

// One bulge segment measured through the whole sibling family.
void emit_family(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    std::printf("%s", tag);
    const BulgeKind kind = Geometry::bulge_kind(p1, p2, bulge);
    puti("kind", static_cast<long long>(kind));
    BulgeArc arc{};
    putb("arc_ok", Geometry::bulge_arc(p1, p2, bulge, arc));
    const Point2D mid = Geometry::bulge_midpoint(p1, p2, bulge);
    put("mid_x", mid.x);
    put("mid_y", mid.y);
    put("len", Geometry::bulge_segment_length(p1, p2, bulge));
    const Bounds2D box = Geometry::arc_segment_bounds(p1, p2, bulge);
    putb("box_empty", box.is_empty());
    put("box_minx", box.min_pt.x);
    put("box_miny", box.min_pt.y);
    put("box_maxx", box.max_pt.x);
    put("box_maxy", box.max_pt.y);
    const std::vector<Point2D> tb =
        Geometry::tessellate_bulge(p1, p2, bulge, nscad::kernel::policy::TESSELLATION_CHORD_ERROR);
    puti("tb_n", static_cast<long long>(tb.size()));
    if (!tb.empty()) {
        put("tb0x", tb.front().x);
        put("tb0y", tb.front().y);
        put("tbLx", tb.back().x);
        put("tbLy", tb.back().y);
    }
    std::printf("\n");
}

void emit_ring(const char* tag, const std::vector<Point2D>& pts, const std::vector<double>& bulges) {
    const std::vector<Point2D> tp = Geometry::tessellate_polyline(
        pts, bulges, true, nscad::kernel::policy::TESSELLATION_CHORD_ERROR);
    std::printf("%s", tag);
    puti("tp_n", static_cast<long long>(tp.size()));
    put("ring_area", Geometry::bulge_ring_signed_area(pts, bulges));
    std::printf("\n");
}

void emit_lc(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& c, double r) {
    Point2D i1 = mk(7.0, 7.0);
    Point2D i2 = mk(8.0, 8.0);
    int count = 5;
    const bool ok = Geometry::intersect_line_circle(p1, p2, c, r, i1, i2, count);
    std::printf("%s", tag);
    putb("ok", ok);
    puti("count", count);
    put("i1x", i1.x);
    put("i1y", i1.y);
    put("i2x", i2.x);
    put("i2y", i2.y);
    std::printf("\n");
}

void emit_lc_alias(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& c, double r) {
    Point2D both = mk(7.0, 7.0);
    int count = 5;
    const bool ok = Geometry::intersect_line_circle(p1, p2, c, r, both, both, count);
    std::printf("%s", tag);
    putb("ok", ok);
    puti("count", count);
    put("bothx", both.x);
    put("bothy", both.y);
    std::printf("\n");
}

void emit_cc(const char* tag, const Point2D& c1, double r1, const Point2D& c2, double r2) {
    Point2D i1 = mk(7.0, 7.0);
    Point2D i2 = mk(8.0, 8.0);
    int count = 5;
    const bool ok = Geometry::intersect_circle_circle(c1, r1, c2, r2, i1, i2, count);
    std::printf("%s", tag);
    putb("ok", ok);
    puti("count", count);
    put("i1x", i1.x);
    put("i1y", i1.y);
    put("i2x", i2.x);
    put("i2y", i2.y);
    std::printf("\n");
}

void emit_cc_alias(const char* tag, const Point2D& c1, double r1, const Point2D& c2, double r2) {
    Point2D both = mk(7.0, 7.0);
    int count = 5;
    const bool ok = Geometry::intersect_circle_circle(c1, r1, c2, r2, both, both, count);
    std::printf("%s", tag);
    putb("ok", ok);
    puti("count", count);
    put("bothx", both.x);
    put("bothy", both.y);
    std::printf("\n");
}

void emit_la(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& c, double r,
             double sa, double ea) {
    Point2D i1 = mk(7.0, 7.0);
    Point2D i2 = mk(8.0, 8.0);
    int count = 5;
    const bool ok = Geometry::intersect_line_arc(p1, p2, c, r, sa, ea, i1, i2, count);
    std::printf("%s", tag);
    putb("ok", ok);
    puti("count", count);
    put("i1x", i1.x);
    put("i1y", i1.y);
    put("i2x", i2.x);
    put("i2y", i2.y);
    std::printf("\n");
}

}  // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double dmax = std::numeric_limits<double>::max();
    const double eps = nscad::kernel::policy::GEOMETRIC_EPS;
    const double tol = nscad::kernel::policy::TESSELLATION_CHORD_ERROR;

    const Point2D origin = mk(0.0, 0.0);
    const Point2D two = mk(2.0, 0.0);

    std::printf("S1 bulge family on the open unit semicircle and its poisoned variants\n");
    emit_family("fam_semi", origin, two, rd(1.0));
    emit_family("fam_nan_v0x", mk(qnan, 0.0), two, rd(1.0));
    emit_family("fam_pinf_v0x", mk(pinf, 0.0), two, rd(1.0));
    emit_family("fam_ninf_v0x", mk(ninf, 0.0), two, rd(1.0));
    emit_family("fam_nan_v1x", origin, mk(qnan, 0.0), rd(1.0));
    emit_family("fam_pinf_v1x", origin, mk(pinf, 0.0), rd(1.0));
    emit_family("fam_nan_bulge", origin, two, rd(qnan));
    emit_family("fam_pinf_bulge", origin, two, rd(pinf));
    emit_family("fam_ninf_bulge", origin, two, rd(ninf));
    emit_family("fam_dmax_v1", origin, mk(dmax, 0.0), rd(1.0));
    emit_family("fam_neg_bulge", origin, two, rd(-1.0));
    emit_family("fam_tiny_bulge", origin, two, rd(1e-7));

    std::printf("S2 tessellate_polyline open span\n");
    const std::vector<Point2D> open_semi{origin, two};
    const std::vector<double> bulge_one{rd(1.0)};
    emit_vec("tp_open_semi", Geometry::tessellate_polyline(open_semi, bulge_one, false, tol));
    emit_vec("tp_open_nan_v0",
             Geometry::tessellate_polyline(std::vector<Point2D>{mk(qnan, 0.0), two}, bulge_one,
                                           false, tol));
    emit_vec("tp_open_pinf_v0",
             Geometry::tessellate_polyline(std::vector<Point2D>{mk(pinf, 0.0), two}, bulge_one,
                                           false, tol));
    emit_vec("tp_open_ninf_v0",
             Geometry::tessellate_polyline(std::vector<Point2D>{mk(ninf, 0.0), two}, bulge_one,
                                           false, tol));
    emit_vec("tp_open_nan_v1",
             Geometry::tessellate_polyline(std::vector<Point2D>{origin, mk(qnan, 0.0)}, bulge_one,
                                           false, tol));
    emit_vec("tp_open_nan_bulge",
             Geometry::tessellate_polyline(open_semi, std::vector<double>{rd(qnan)}, false, tol));
    emit_vec("tp_open_pinf_bulge",
             Geometry::tessellate_polyline(open_semi, std::vector<double>{rd(pinf)}, false, tol));
    emit_vec("tp_open_ninf_bulge",
             Geometry::tessellate_polyline(open_semi, std::vector<double>{rd(ninf)}, false, tol));

    std::printf("S3 tessellate_polyline closed square and the ring sibling\n");
    const std::vector<Point2D> sq{mk(0.0, 0.0), mk(2.0, 0.0), mk(2.0, 2.0), mk(0.0, 2.0)};
    emit_ring("ring_ok", sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0)});
    emit_ring("ring_missing", sq, {rd(1.0), rd(0.0), rd(0.0)});
    emit_ring("ring_none", sq, {});
    emit_ring("ring_excess_nan", sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0), rd(qnan)});
    emit_ring("ring_excess_pinf", sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0), rd(pinf)});
    emit_ring("ring_excess_ninf", sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0), rd(ninf)});
    emit_ring("ring_first_nan", sq, {rd(qnan), rd(0.0), rd(0.0), rd(0.0)});
    emit_ring("ring_first_pinf", sq, {rd(pinf), rd(0.0), rd(0.0), rd(0.0)});
    emit_ring("ring_nan_vertex",
              {mk(qnan, 0.0), mk(2.0, 0.0), mk(2.0, 2.0), mk(0.0, 2.0)},
              {rd(1.0), rd(0.0), rd(0.0), rd(0.0)});

    std::printf("S4 arc_segment_bounds direct\n");
    emit_box("box_semi", Geometry::arc_segment_bounds(origin, two, rd(1.0)));
    emit_box("box_nan_bulge", Geometry::arc_segment_bounds(origin, two, rd(qnan)));
    emit_box("box_pinf_bulge", Geometry::arc_segment_bounds(origin, two, rd(pinf)));
    emit_box("box_ninf_bulge", Geometry::arc_segment_bounds(origin, two, rd(ninf)));
    emit_box("box_nan_p1", Geometry::arc_segment_bounds(mk(qnan, 0.0), two, rd(1.0)));
    emit_box("box_nan_p2", Geometry::arc_segment_bounds(origin, mk(qnan, 0.0), rd(1.0)));
    emit_box("box_dmax_p2", Geometry::arc_segment_bounds(origin, mk(dmax, 0.0), rd(1.0)));

    std::printf("S5 intersect_line_circle\n");
    const Point2D left = mk(-2.0, 0.0);
    const Point2D right = mk(2.0, 0.0);
    emit_lc("lc_unit", left, right, origin, rd(1.0));
    emit_lc("lc_nan_p1", mk(qnan, 0.0), right, origin, rd(1.0));
    emit_lc("lc_nan_center", left, right, mk(qnan, 0.0), rd(1.0));
    emit_lc("lc_dmax", mk(-dmax, 0.0), mk(dmax, 0.0), origin, rd(1.0));
    emit_lc("lc_miss", mk(-2.0, 3.0), mk(2.0, 3.0), origin, rd(1.0));
    emit_lc_alias("lc_alias_unit", left, right, origin, rd(1.0));

    std::printf("S6 reach windows against detail::length_reaches\n");
    {
        const double h_in = 1.0 + 0.5 * eps;
        const double h_out = 1.0 + 2.0 * eps;
        emit_lc("lc_reach_in", mk(-2.0, h_in), mk(2.0, h_in), origin, rd(1.0));
        emit_lc("lc_reach_out", mk(-2.0, h_out), mk(2.0, h_out), origin, rd(1.0));
        std::printf("lr_line");
        putb("in", nscad::kernel::detail::length_reaches(rd(1.0), rd(h_in)));
        putb("out", nscad::kernel::detail::length_reaches(rd(1.0), rd(h_out)));
        std::printf("\n");
        const double d_in = 2.0 + 0.5 * eps;
        const double d_out = 2.0 + 2.0 * eps;
        emit_cc("cc_ext_in", origin, rd(1.0), mk(d_in, 0.0), rd(1.0));
        emit_cc("cc_ext_out", origin, rd(1.0), mk(d_out, 0.0), rd(1.0));
        std::printf("lr_ext");
        putb("in", nscad::kernel::detail::length_reaches(rd(2.0), rd(d_in)));
        putb("out", nscad::kernel::detail::length_reaches(rd(2.0), rd(d_out)));
        std::printf("\n");
        const double i_in = 1.0 - 0.5 * eps;
        const double i_out = 1.0 - 2.0 * eps;
        emit_cc("cc_int_in", origin, rd(2.0), mk(i_in, 0.0), rd(1.0));
        emit_cc("cc_int_out", origin, rd(2.0), mk(i_out, 0.0), rd(1.0));
        std::printf("lr_int");
        putb("in", nscad::kernel::detail::length_reaches(rd(i_in), rd(1.0)));
        putb("out", nscad::kernel::detail::length_reaches(rd(i_out), rd(1.0)));
        std::printf("\n");
    }

    std::printf("S7 intersect_circle_circle\n");
    const Point2D one = mk(1.0, 0.0);
    emit_cc("cc_unit", origin, rd(1.0), one, rd(1.0));
    emit_cc("cc_nan_c1", mk(qnan, 0.0), rd(1.0), one, rd(1.0));
    emit_cc("cc_dmax_radii", origin, rd(dmax), one, rd(dmax));
    emit_cc("cc_touch", origin, rd(1.0), mk(2.0, 0.0), rd(1.0));
    emit_cc_alias("cc_alias_unit", origin, rd(1.0), one, rd(1.0));

    std::printf("S8 intersect_line_arc\n");
    const double half_pi = 0.5 * PI;
    emit_la("la_right_semi", left, right, origin, rd(1.0), rd(-half_pi), rd(half_pi));
    emit_la("la_dmax", mk(-dmax, 0.0), mk(dmax, 0.0), origin, rd(1.0), rd(-half_pi), rd(half_pi));
    emit_la("la_nan_p1", mk(qnan, 0.0), right, origin, rd(1.0), rd(-half_pi), rd(half_pi));

    std::printf("S9 is_angle_on_arc\n");
    std::printf("ang");
    putb("mid", Geometry::is_angle_on_arc(rd(0.5), rd(0.0), rd(1.0)));
    putb("far", Geometry::is_angle_on_arc(rd(2.0), rd(0.0), rd(1.0)));
    putb("nan", Geometry::is_angle_on_arc(rd(qnan), rd(0.0), rd(1.0)));
    putb("pinf", Geometry::is_angle_on_arc(rd(pinf), rd(0.0), rd(1.0)));
    std::printf("\n");

    std::printf("S10 reference inputs for the oracle\n");
    {
        Point2D i1 = mk(7.0, 7.0);
        Point2D i2 = mk(8.0, 8.0);
        int count = 5;
        const bool ok = Geometry::intersect_circle_circle(origin, rd(1.0), one, rd(1.0), i1, i2, count);
        std::printf("ref_cc ok=%d count=%d left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n",
                    ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
        BulgeArc arc{};
        const bool aok = Geometry::bulge_arc(origin, two, rd(1.0), arc);
        std::printf("ref_arc ok=%d radius=%.17g center_x=%.17g center_y=%.17g arc_mid_x=%.17g arc_mid_y=%.17g\n",
                    aok ? 1 : 0, arc.radius, arc.center.x, arc.center.y, arc.midpoint.x,
                    arc.midpoint.y);
    }

    g_hold = 0.0;
    return 0;
}
