// Verifier probe: core unit functions of ga-angle-clip-offset (independent driver).
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/policy.hpp"
#include "internal/angle_reduce.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::TWO_PI;

namespace {

double keep(double x) {
    volatile double slot = x;
    return slot;
}

Point2D mkpt(double x, double y) {
    return Point2D{keep(x), keep(y)};
}

void show(const char* key, double v) {
    std::printf(" %s=", key);
    if (std::isnan(v)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(v)) {
        std::fputs(v > 0.0 ? "+inf" : "-inf", stdout);
    } else if (v <= 0.0 && v >= 0.0 && std::signbit(v)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", v);
    }
}

void showi(const char* key, int v) {
    std::printf(" %s=%d", key, v);
}

void showz(const char* key, std::size_t v) {
    std::printf(" %s=%zu", key, v);
}

Bounds2D raw_box(double x0, double y0, double x1, double y1) {
    Bounds2D b;
    b.min_pt = mkpt(x0, y0);
    b.max_pt = mkpt(x1, y1);
    b.empty = false;
    return b;
}

void clip_case(const char* tag, const Point2D& a, const Point2D& b, const Bounds2D& box) {
    const Geometry::ClipLineResult r = Geometry::clip_line_to_box(a, b, box);
    std::printf("V2 %s", tag);
    showi("hit", r.intersects ? 1 : 0);
    show("enter_x", r.enter.x);
    show("enter_y", r.enter.y);
    show("exit_x", r.exit.x);
    show("exit_y", r.exit.y);
    std::fputc(10, stdout);
}

void box_probe(const char* tag, const Bounds2D& box) {
    const Bounds2D other = raw_box(0.0, 0.0, 10.0, 10.0);
    std::printf("V2B %s", tag);
    showi("empty", box.is_empty() ? 1 : 0);
    showi("contains", box.contains(mkpt(5.0, 5.0)) ? 1 : 0);
    showi("intersects", box.intersects(other) ? 1 : 0);
    std::fputc(10, stdout);
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();

    // ---- F03 normalize_angle and the internal reducer ----
    std::fputs("V1", stdout);
    show("n_zero", Geometry::normalize_angle(keep(0.0)));
    show("n_neg_zero", Geometry::normalize_angle(keep(-0.0)));
    show("n_two_pi", Geometry::normalize_angle(keep(TWO_PI)));
    show("n_neg_two_pi", Geometry::normalize_angle(keep(-TWO_PI)));
    show("n_large", Geometry::normalize_angle(keep(1.0e7)));
    show("n_nan", Geometry::normalize_angle(keep(nan)));
    show("n_pinf", Geometry::normalize_angle(keep(pinf)));
    show("n_ninf", Geometry::normalize_angle(keep(ninf)));
    show("r_large", nscad::kernel::detail::reduce_large_angle(keep(1.0e7)));
    show("r_nan", nscad::kernel::detail::reduce_large_angle(keep(nan)));
    std::fputc(10, stdout);

    // ---- F04 clip_line_to_box ----
    const Point2D a = mkpt(-1.0, 5.0);
    const Point2D b = mkpt(11.0, 5.0);
    clip_case("finite", a, b, raw_box(0.0, 0.0, 10.0, 10.0));
    clip_case("nan_minx", a, b, raw_box(nan, 0.0, 10.0, 10.0));
    clip_case("nan_miny", a, b, raw_box(0.0, nan, 10.0, 10.0));
    clip_case("nan_maxx", a, b, raw_box(0.0, 0.0, nan, 10.0));
    clip_case("nan_maxy", a, b, raw_box(0.0, 0.0, 10.0, nan));
    clip_case("pinf_minx", a, b, raw_box(pinf, 0.0, 10.0, 10.0));
    clip_case("ninf_minx", a, b, raw_box(ninf, 0.0, 10.0, 10.0));
    clip_case("pinf_miny", a, b, raw_box(0.0, pinf, 10.0, 10.0));
    clip_case("ninf_miny", a, b, raw_box(0.0, ninf, 10.0, 10.0));
    clip_case("pinf_maxx", a, b, raw_box(0.0, 0.0, pinf, 10.0));
    clip_case("ninf_maxx", a, b, raw_box(0.0, 0.0, ninf, 10.0));
    clip_case("pinf_maxy", a, b, raw_box(0.0, 0.0, 10.0, pinf));
    clip_case("ninf_maxy", a, b, raw_box(0.0, 0.0, 10.0, ninf));
    clip_case("dmax_span", mkpt(-dmax, 0.0), mkpt(dmax, 0.0), raw_box(-1.0, -1.0, 1.0, 1.0));
    clip_case("dmax_span_reversed", mkpt(dmax, 0.0), mkpt(-dmax, 0.0), raw_box(-1.0, -1.0, 1.0, 1.0));
    box_probe("finite", raw_box(0.0, 0.0, 10.0, 10.0));
    box_probe("nan_minx", raw_box(nan, 0.0, 10.0, 10.0));
    box_probe("ninf_minx", raw_box(ninf, 0.0, 10.0, 10.0));
    box_probe("pinf_maxx", raw_box(0.0, 0.0, pinf, 10.0));

    // ---- F05 extend_segment ----
    const Point2D e0 = mkpt(0.0, 0.0);
    const Point2D e1 = mkpt(dmax, 0.0);
    const std::pair<Point2D, Point2D> ext = Geometry::extend_segment(e0, e1, keep(1.0), keep(1.0));
    const Point2D dv = e1 - e0;
    const Point2D nrm = mkpt(dmax, 0.0).normalized();
    std::fputs("V3", stdout);
    show("len_dmax", dv.length());
    show("dmax_out0x", ext.first.x);
    show("dmax_out0y", ext.first.y);
    show("dmax_out1x", ext.second.x);
    show("dmax_out1y", ext.second.y);
    show("nrm_dmax_x", nrm.x);
    show("nrm_dmax_y", nrm.y);
    const std::pair<Point2D, Point2D> ok = Geometry::extend_segment(mkpt(0.0, 0.0), mkpt(10.0, 0.0), keep(1.0), keep(1.0));
    show("ok_out0x", ok.first.x);
    show("ok_out1x", ok.second.x);
    const std::pair<Point2D, Point2D> sh = Geometry::extend_segment(mkpt(0.0, 0.0), mkpt(5.0e-7, 0.0), keep(1.0), keep(1.0));
    show("short_out0x", sh.first.x);
    show("short_out1x", sh.second.x);
    std::fputc(10, stdout);

    // ---- F06 offset_polygon_variable and offset_edges ----
    const std::vector<Point2D> square = {mkpt(0.0, 0.0), mkpt(10.0, 0.0), mkpt(10.0, 10.0), mkpt(0.0, 10.0)};
    const std::vector<double> base = {1.0, 1.0, 1.0, 1.0};
    const std::vector<double> over_nan = {1.0, 1.0, 1.0, 1.0, nan};
    const std::vector<double> over_pinf = {1.0, 1.0, 1.0, 1.0, pinf};
    const std::vector<double> over_ninf = {1.0, 1.0, 1.0, 1.0, ninf};
    const std::vector<double> first_nan = {nan, 1.0, 1.0, 1.0};
    const std::vector<Point2D> ov_base = Geometry::offset_polygon_variable(square, base);
    const std::vector<Point2D> ov_nan = Geometry::offset_polygon_variable(square, over_nan);
    const std::vector<Point2D> ov_pinf = Geometry::offset_polygon_variable(square, over_pinf);
    const std::vector<Point2D> ov_ninf = Geometry::offset_polygon_variable(square, over_ninf);
    const std::vector<Point2D> ov_first = Geometry::offset_polygon_variable(square, first_nan);
    const Polygon2D ring(square);
    const Polygon2D oe_base = nscad::kernel::offset_edges(ring, base);
    const Polygon2D oe_nan = nscad::kernel::offset_edges(ring, over_nan);
    const Polygon2D oe_pinf = nscad::kernel::offset_edges(ring, over_pinf);
    const Polygon2D oe_first = nscad::kernel::offset_edges(ring, first_nan);
    std::fputs("V4", stdout);
    showz("ov_base_n", ov_base.size());
    show("ov_base_v0x", ov_base.empty() ? nan : ov_base.front().x);
    show("ov_base_v0y", ov_base.empty() ? nan : ov_base.front().y);
    showz("ov_nan_n", ov_nan.size());
    show("ov_nan_v0x", ov_nan.empty() ? nan : ov_nan.front().x);
    showz("ov_pinf_n", ov_pinf.size());
    showz("ov_ninf_n", ov_ninf.size());
    showz("ov_first_n", ov_first.size());
    showz("oe_base_n", oe_base.size());
    show("oe_base_v0x", oe_base.empty() ? nan : oe_base.vertices.front().x);
    showz("oe_nan_n", oe_nan.size());
    showz("oe_pinf_n", oe_pinf.size());
    showz("oe_first_n", oe_first.size());
    std::fputc(10, stdout);

    // ---- copy-sweep neighbour: sincos_deg ----
    double s90 = 0.0;
    double c90 = 0.0;
    nscad::kernel::math::sincos_deg(keep(90.0), s90, c90);
    std::fputs("V5", stdout);
    show("s90", s90);
    show("c90", c90);
    std::fputc(10, stdout);

    // ---- CELL lines for the cells re-measured with the Phase 1 inputs ----
    {
        const Geometry::ClipLineResult r1 = Geometry::clip_line_to_box(a, b, raw_box(nan, 0.0, 10.0, 10.0));
        const Geometry::ClipLineResult r2 = Geometry::clip_line_to_box(a, b, raw_box(0.0, nan, 10.0, 10.0));
        const Geometry::ClipLineResult r3 = Geometry::clip_line_to_box(a, b, raw_box(0.0, 0.0, nan, 10.0));
        const Geometry::ClipLineResult r4 = Geometry::clip_line_to_box(a, b, raw_box(0.0, 0.0, 10.0, nan));
        std::fputs("CELL F04.box.C1", stdout);
        std::fputs(" nan_min_pt_x_in=[nan,0,10,10]", stdout);
        showi("nan_min_pt_x_hit", r1.intersects ? 1 : 0);
        show("nan_min_pt_x_out_enter_x", r1.enter.x);
        std::fputs(" nan_min_pt_y_in=[0,nan,10,10]", stdout);
        showi("nan_min_pt_y_hit", r2.intersects ? 1 : 0);
        show("nan_min_pt_y_out_enter_x", r2.enter.x);
        std::fputs(" nan_max_pt_x_in=[0,0,nan,10]", stdout);
        showi("nan_max_pt_x_hit", r3.intersects ? 1 : 0);
        show("nan_max_pt_x_out_enter_x", r3.enter.x);
        std::fputs(" nan_max_pt_y_in=[0,0,10,nan]", stdout);
        showi("nan_max_pt_y_hit", r4.intersects ? 1 : 0);
        show("nan_max_pt_y_out_enter_x", r4.enter.x);
        std::fputc(10, stdout);
    }
    {
        const Geometry::ClipLineResult r1 = Geometry::clip_line_to_box(a, b, raw_box(pinf, 0.0, 10.0, 10.0));
        const Geometry::ClipLineResult r2 = Geometry::clip_line_to_box(a, b, raw_box(ninf, 0.0, 10.0, 10.0));
        const Geometry::ClipLineResult r3 = Geometry::clip_line_to_box(a, b, raw_box(0.0, 0.0, pinf, 10.0));
        const Geometry::ClipLineResult r4 = Geometry::clip_line_to_box(a, b, raw_box(0.0, 0.0, 10.0, ninf));
        std::fputs("CELL F04.box.C2", stdout);
        std::fputs(" pinf_min_pt_x_in=[+inf,0,10,10]", stdout);
        showi("pinf_min_pt_x_hit", r1.intersects ? 1 : 0);
        std::fputs(" ninf_min_pt_x_in=[-inf,0,10,10]", stdout);
        showi("ninf_min_pt_x_hit", r2.intersects ? 1 : 0);
        show("ninf_min_pt_x_out_enter_x", r2.enter.x);
        std::fputs(" pinf_max_pt_x_in=[0,0,+inf,10]", stdout);
        showi("pinf_max_pt_x_hit", r3.intersects ? 1 : 0);
        show("pinf_max_pt_x_out_enter_x", r3.enter.x);
        std::fputs(" ninf_max_pt_y_in=[0,0,10,-inf]", stdout);
        showi("ninf_max_pt_y_hit", r4.intersects ? 1 : 0);
        std::fputc(10, stdout);
    }
    {
        const Geometry::ClipLineResult r = Geometry::clip_line_to_box(mkpt(-dmax, 0.0), mkpt(dmax, 0.0), raw_box(-1.0, -1.0, 1.0, 1.0));
        std::fputs("CELL F04.p1.C5", stdout);
        std::fputs(" p1_in=[-1.7976931348623157e+308,0] p2_in=[1.7976931348623157e+308,0] box_in=[-1,-1,1,1]", stdout);
        showi("dmax_hit", r.intersects ? 1 : 0);
        show("dmax_out_enter_x", r.enter.x);
        show("dmax_out_exit_x", r.exit.x);
        std::fputc(10, stdout);
    }
    {
        std::fputs("CELL F05.p2.C5", stdout);
        std::fputs(" p1_in=[0,0] p2_in=[1.7976931348623157e+308,0] d1_in=1 d2_in=1", stdout);
        show("dmax_out0x", ext.first.x);
        show("dmax_out0y", ext.first.y);
        show("dmax_out1x", ext.second.x);
        show("dmax_out1y", ext.second.y);
        std::fputc(10, stdout);
    }
    {
        std::fputs("CELL F06.C11", stdout);
        std::fputs(" base_n=4", stdout);
        std::fputs(" over_nan_in=[1,1,1,1,nan]", stdout);
        showi("over_nan_empty", ov_nan.empty() ? 1 : 0);
        showz("over_nan_outn", ov_nan.size());
        std::fputs(" over_pinf_in=[1,1,1,1,+inf]", stdout);
        showi("over_pinf_empty", ov_pinf.empty() ? 1 : 0);
        showz("over_pinf_outn", ov_pinf.size());
        std::fputs(" over_ninf_in=[1,1,1,1,-inf]", stdout);
        showi("over_ninf_empty", ov_ninf.empty() ? 1 : 0);
        showz("over_ninf_outn", ov_ninf.size());
        std::fputc(10, stdout);
    }
    return 0;
}