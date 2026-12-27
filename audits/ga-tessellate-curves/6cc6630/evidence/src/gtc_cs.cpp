// Copy-sweep probe for ga-tessellate-curves: measure each sweep candidate
// on the wave-1 NaN, Inf, overflow, excess-span and out-parameter inputs.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"
#include "internal/refint.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::KernelError;
using nscad::kernel::PI;
using nscad::kernel::Point2D;
using nscad::kernel::PolygonWithHoles;
using nscad::kernel::SNAP_INTERSECTION;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;

namespace {

volatile double g_sink = 0.0;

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

CadEntity open_poly(const std::vector<Point2D>& pts, const std::vector<double>& bulges) {
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = pts;
    e.bulges() = bulges;
    e.is_closed() = false;
    return e;
}

CadEntity closed_poly(const std::vector<Point2D>& pts, const std::vector<double>& bulges) {
    CadEntity e = open_poly(pts, bulges);
    e.is_closed() = true;
    return e;
}

CadEntity make_line(const Point2D& a, const Point2D& b) {
    CadEntity e;
    e.become(EntityType::Line);
    e.start_pt() = a;
    e.end_pt() = b;
    return e;
}

CadEntity make_circle(const Point2D& c, double r) {
    CadEntity e;
    e.become(EntityType::Circle);
    e.center_pt() = c;
    e.radius() = r;
    return e;
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const Point2D seed1 = pt(7.0, 7.0);
    const Point2D seed2 = pt(8.0, 8.0);

    // Unit functions: remeasure the wave-1 defect inputs.
    {
        const std::vector<Point2D> nan_pts{pt(nan, 0.0), p2};
        const std::vector<double> one_b{vol(1.0)};
        const std::vector<Point2D> open_pts{p1, p2};
        const std::vector<double> nan_b{vol(nan)};
        const std::vector<double> inf_b{vol(pinf)};
        const auto tp_nan_pt = Geometry::tessellate_polyline(nan_pts, one_b, false);
        const auto tp_nan_b = Geometry::tessellate_polyline(open_pts, nan_b, false);
        const auto tp_inf_b = Geometry::tessellate_polyline(open_pts, inf_b, false);
        const std::vector<Point2D> sq{
            pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
        const std::vector<double> sq_b{vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
        const std::vector<double> sq_ex{vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(nan)};
        const auto tp_sq = Geometry::tessellate_polyline(sq, sq_b, true);
        const auto tp_ex = Geometry::tessellate_polyline(sq, sq_ex, true);
        std::printf("tp nan_pt_n=%zu nan_pt0x=", tp_nan_pt.size());
        print_num(tp_nan_pt.empty() ? 0.0 : tp_nan_pt[0].x);
        std::printf(" nan_b_n=%zu nan_b0x=", tp_nan_b.size());
        print_num(tp_nan_b.empty() ? 0.0 : tp_nan_b[0].x);
        std::printf(" nan_b1x=");
        print_num(tp_nan_b.size() < 2 ? 0.0 : tp_nan_b[1].x);
        std::printf(" inf_b_n=%zu sq_n=%zu ex_n=%zu\n", tp_inf_b.size(), tp_sq.size(),
                    tp_ex.size());
    }
    {
        const auto tb_nan_p = Geometry::tessellate_bulge(pt(nan, 0.0), p2, vol(1.0));
        const auto tb_nan_b = Geometry::tessellate_bulge(p1, p2, vol(nan));
        const auto tb_ok = Geometry::tessellate_bulge(p1, p2, vol(1.0));
        std::printf("tb nan_p_n=%zu nan_p0x=", tb_nan_p.size());
        print_num(tb_nan_p.empty() ? 0.0 : tb_nan_p[0].x);
        std::printf(" nan_b_n=%zu nan_b1x=", tb_nan_b.size());
        print_num(tb_nan_b.size() < 2 ? 0.0 : tb_nan_b[1].x);
        std::printf(" ok_n=%zu\n", tb_ok.size());
    }
    {
        const Bounds2D box_nan = Geometry::arc_segment_bounds(p1, p2, vol(nan));
        const Bounds2D box_inf = Geometry::arc_segment_bounds(p1, p2, vol(pinf));
        const Bounds2D box_ok = Geometry::arc_segment_bounds(p1, p2, vol(1.0));
        const Bounds2D box_dmax = Geometry::arc_segment_bounds(p1, pt(dmax, 0.0), vol(1.0));
        std::printf("box nan_empty=%d nan_miny=", box_nan.is_empty() ? 1 : 0);
        print_num(box_nan.min_pt.y);
        std::printf(" nan_maxx=");
        print_num(box_nan.max_pt.x);
        std::printf(" inf_empty=%d ok_miny=", box_inf.is_empty() ? 1 : 0);
        print_num(box_ok.min_pt.y);
        std::printf(" dmax_empty=%d dmax_maxx=", box_dmax.is_empty() ? 1 : 0);
        print_num(box_dmax.max_pt.x);
        std::printf("\n");
    }
    {
        Point2D i1 = seed1;
        Point2D i2 = seed2;
        int count = 9;
        const bool lc_ok =
            Geometry::intersect_line_circle(pt(-dmax, 0.0), pt(dmax, 0.0), pt(0.0, 0.0),
                                            vol(1.0), i1, i2, count);
        std::printf("lc_ov ok=%d count=%d i1x=", lc_ok ? 1 : 0, count);
        print_num(i1.x);
        std::printf(" i1y=");
        print_num(i1.y);
        std::printf(" i2x=");
        print_num(i2.x);
        std::printf(" i2y=");
        print_num(i2.y);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = 9;
        const bool cc_ok = Geometry::intersect_circle_circle(pt(0.0, 0.0), vol(dmax),
                                                             pt(1.0, 0.0), vol(dmax), i1, i2,
                                                             count);
        std::printf("cc_ov ok=%d count=%d i1x=", cc_ok ? 1 : 0, count);
        print_num(i1.x);
        std::printf(" i1y=");
        print_num(i1.y);
        std::printf(" i2x=");
        print_num(i2.x);
        std::printf(" i2y=");
        print_num(i2.y);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = 9;
        const bool la_ok = Geometry::intersect_line_arc(
            pt(-dmax, 0.0), pt(dmax, 0.0), pt(0.0, 0.0), vol(1.0), vol(0.0), vol(PI), i1, i2,
            count);
        std::printf("la_ov ok=%d count=%d i1x=", la_ok ? 1 : 0, count);
        print_num(i1.x);
        std::printf(" i1y=");
        print_num(i1.y);
        std::printf(" i2x=");
        print_num(i2.x);
        std::printf(" i2y=");
        print_num(i2.y);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = 9;
        const bool lc_hit = Geometry::intersect_line_circle(pt(-2.0, 0.0), pt(2.0, 0.0),
                                                            pt(0.0, 0.0), vol(1.0), i1, i2,
                                                            count);
        std::printf("lc_hit ok=%d count=%d i1x=", lc_hit ? 1 : 0, count);
        print_num(i1.x);
        std::printf(" i2x=");
        print_num(i2.x);
        std::printf("\n");
        i1 = seed1;
        i2 = seed2;
        count = 9;
        const bool la_hit = Geometry::intersect_line_arc(pt(-2.0, 0.0), pt(2.0, 0.0),
                                                         pt(0.0, 0.0), vol(1.0), vol(-PI),
                                                         vol(0.0), i1, i2, count);
        std::printf("la_hit ok=%d count=%d i1x=", la_hit ? 1 : 0, count);
        print_num(i1.x);
        std::printf(" i1y=");
        print_num(i1.y);
        std::printf("\n");
    }

    // False pattern hits and helpers.
    {
        const auto ext0 = Geometry::extend_segment(p1, p1, vol(1.0), vol(1.0));
        const auto ext_nan = Geometry::extend_segment(pt(nan, 0.0), p2, vol(1.0), vol(1.0));
        std::printf("ext0 x0=");
        print_num(ext0.first.x);
        std::printf(" x1=");
        print_num(ext0.second.x);
        std::printf(" nan_x0=");
        print_num(ext_nan.first.x);
        std::printf("\n");
    }
    {
        const double area_nan = Geometry::bulge_segment_area(p1, p2, vol(nan));
        const double area_ok = Geometry::bulge_segment_area(p1, p2, vol(1.0));
        Point2D c{};
        double r = 7.0;
        double sa = 7.0;
        double ea = 7.0;
        const bool bta_nan = Geometry::bulge_to_arc(p1, p2, vol(nan), c, r, sa, ea);
        const bool bta_ok = Geometry::bulge_to_arc(p1, p2, vol(1.0), c, r, sa, ea);
        std::printf("area_nan=");
        print_num(area_nan);
        std::printf(" area_ok=");
        print_num(area_ok);
        std::printf(" bta_nan=%d bta_r_seed_kept=%d bta_ok=%d r=", bta_nan ? 1 : 0,
                    (!bta_nan && r == 7.0) ? 0 : 1, bta_ok ? 1 : 0);
        print_num(r);
        std::printf("\n");
        // Re-run bulge_to_arc NaN with a fresh seed after the success call.
        r = 7.0;
        sa = 7.0;
        ea = 7.0;
        c = seed1;
        const bool bta_nan2 = Geometry::bulge_to_arc(p1, p2, vol(nan), c, r, sa, ea);
        std::printf("bta_nan2=%d r=", bta_nan2 ? 1 : 0);
        print_num(r);
        std::printf(" cx=");
        print_num(c.x);
        std::printf("\n");
    }
    {
        const bool lr_eq = nscad::kernel::detail::length_reaches(vol(1.0), vol(1.0));
        const bool lr_half =
            nscad::kernel::detail::length_reaches(vol(1.0), vol(1.0 + 0.5e-6));
        const bool lr_two =
            nscad::kernel::detail::length_reaches(vol(1.0), vol(1.0 + 2.0e-6));
        std::printf("lr eq=%d half=%d two=%d rad_to_deg_pi=", lr_eq ? 1 : 0, lr_half ? 1 : 0,
                    lr_two ? 1 : 0);
        print_num(Geometry::rad_to_deg(vol(PI)));
        std::printf("\n");
    }

    // Callers: bounds, hatch_loops, snap, database gates, trim, fillet.
    {
        const CadEntity nan_b = open_poly({p1, p2}, {vol(nan)});
        const CadEntity semi = open_poly({p1, p2}, {vol(1.0)});
        const CadEntity dmax_p = open_poly({p1, pt(dmax, 0.0)}, {vol(1.0)});
        const Bounds2D bn = nan_b.bounds();
        const Bounds2D bs = semi.bounds();
        const Bounds2D bd = dmax_p.bounds();
        std::printf("bounds nan_empty=%d nan_miny=", bn.is_empty() ? 1 : 0);
        print_num(bn.min_pt.y);
        std::printf(" semi_miny=");
        print_num(bs.min_pt.y);
        std::printf(" dmax_empty=%d dmax_maxx=", bd.is_empty() ? 1 : 0);
        print_num(bd.max_pt.x);
        std::printf("\n");
    }
    {
        const CadEntity sq = closed_poly(
            {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
            {vol(1.0), vol(0.0), vol(0.0), vol(0.0)});
        const CadEntity sq_ex = closed_poly(
            {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
            {vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(nan)});
        const CadEntity sq_nanb = closed_poly(
            {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
            {vol(nan), vol(0.0), vol(0.0), vol(0.0)});
        const CadEntity sq_nanp = closed_poly(
            {pt(nan, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
            {vol(1.0), vol(0.0), vol(0.0), vol(0.0)});
        std::vector<PolygonWithHoles> loops;
        const CadEntity* one_ok[] = {&sq};
        const KernelError e_ok =
            nscad::kernel::detail::hatch_loops(std::vector<const CadEntity*>{one_ok[0]}, loops);
        const std::size_t n_ok = loops.empty() ? 0 : loops[0].outer.vertices.size();
        loops.clear();
        const KernelError e_ex = nscad::kernel::detail::hatch_loops(
            std::vector<const CadEntity*>{&sq_ex}, loops);
        const std::size_t n_ex = loops.empty() ? 0 : loops[0].outer.vertices.size();
        loops.clear();
        const KernelError e_nanb = nscad::kernel::detail::hatch_loops(
            std::vector<const CadEntity*>{&sq_nanb}, loops);
        const std::size_t n_nanb = loops.empty() ? 0 : loops[0].outer.vertices.size();
        loops.clear();
        const KernelError e_nanp = nscad::kernel::detail::hatch_loops(
            std::vector<const CadEntity*>{&sq_nanp}, loops);
        std::printf("hatch ok_err=%d ok_n=%zu ex_err=%d ex_n=%zu nanb_err=%d nanb_n=%zu nanp_err=%d\n",
                    static_cast<int>(e_ok), n_ok, static_cast<int>(e_ex), n_ex,
                    static_cast<int>(e_nanb), n_nanb, static_cast<int>(e_nanp));
    }
    {
        CadEntity line = make_line(pt(-2.0, 0.0), pt(2.0, 0.0));
        CadEntity circ = make_circle(pt(0.0, 0.0), vol(1.0));
        const CadEntity* pair[] = {&line, &circ};
        SnapEngine eng(SNAP_INTERSECTION, 10.0);
        const SnapResult hit = eng.snap(pt(-1.0, 0.0), std::span<const CadEntity* const>(pair, 2));
        CadEntity dline = make_line(pt(-dmax, 0.0), pt(dmax, 0.0));
        const CadEntity* ov[] = {&dline, &circ};
        const SnapResult ovhit =
            eng.snap(pt(-1.0, 0.0), std::span<const CadEntity* const>(ov, 2));
        std::printf("snap hit=%d hx=", hit.snapped ? 1 : 0);
        print_num(hit.point.x);
        std::printf(" hy=");
        print_num(hit.point.y);
        std::printf(" ov_hit=%d ov_x=", ovhit.snapped ? 1 : 0);
        print_num(ovhit.point.x);
        std::printf(" ov_y=");
        print_num(ovhit.point.y);
        std::printf("\n");
        CadEntity c2 = make_circle(pt(1.0, 0.0), vol(1.0));
        const CadEntity* cc[] = {&circ, &c2};
        const SnapResult cchit =
            eng.snap(pt(0.5, 0.9), std::span<const CadEntity* const>(cc, 2));
        std::printf("snap_cc hit=%d hx=", cchit.snapped ? 1 : 0);
        print_num(cchit.point.x);
        std::printf(" hy=");
        print_num(cchit.point.y);
        std::printf("\n");
    }
    {
        CadDatabase db;
        const uint64_t nan_id =
            db.add_polyline({p1, p2}, {vol(nan)}, false);
        const int nan_err = static_cast<int>(db.last_error());
        const uint64_t inf_id =
            db.add_polyline({p1, p2}, {vol(pinf)}, false);
        const int inf_err = static_cast<int>(db.last_error());
        const uint64_t ex_id = db.add_polyline(
            {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
            {vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(nan)}, true);
        const int ex_err = static_cast<int>(db.last_error());
        const uint64_t ok_id =
            db.add_polyline({p1, p2}, {vol(1.0)}, false);
        const uint64_t dmax_id =
            db.add_polyline({p1, pt(dmax, 0.0)}, {vol(1.0)}, false);
        const int dmax_err = static_cast<int>(db.last_error());
        std::printf("db nan_id=%llu nan_err=%d inf_id=%llu inf_err=%d ex_id=%llu ex_err=%d ok_id=%llu dmax_id=%llu dmax_err=%d\n",
                    static_cast<unsigned long long>(nan_id), nan_err,
                    static_cast<unsigned long long>(inf_id), inf_err,
                    static_cast<unsigned long long>(ex_id), ex_err,
                    static_cast<unsigned long long>(ok_id),
                    static_cast<unsigned long long>(dmax_id), dmax_err);
        const uint64_t line_id = db.add_line(pt(-2.0, 0.0), pt(2.0, 0.0));
        const uint64_t circ_id = db.add_circle(pt(0.0, 0.0), vol(1.0));
        const bool trimmed = db.trim_entity(line_id, {circ_id}, pt(0.0, 0.0));
        const uint64_t dmax_line = db.add_line(pt(-dmax, 0.0), pt(dmax, 0.0));
        const int dmax_line_err = static_cast<int>(db.last_error());
        const uint64_t dmax_circ = db.add_circle(pt(0.0, 0.0), vol(dmax));
        const int dmax_circ_err = static_cast<int>(db.last_error());
        std::printf("trim line=%llu circ=%llu trimmed=%d dmax_line=%llu dmax_line_err=%d dmax_circ=%llu dmax_circ_err=%d\n",
                    static_cast<unsigned long long>(line_id),
                    static_cast<unsigned long long>(circ_id), trimmed ? 1 : 0,
                    static_cast<unsigned long long>(dmax_line), dmax_line_err,
                    static_cast<unsigned long long>(dmax_circ), dmax_circ_err);
        const uint64_t a = db.add_line(pt(0.0, 0.0), pt(10.0, 0.0));
        const uint64_t b = db.add_line(pt(10.0, 0.0), pt(10.0, 10.0));
        const uint64_t fil_ok = db.fillet_lines(a, b, vol(1.0));
        const uint64_t a2 = db.add_line(pt(0.0, 20.0), pt(10.0, 20.0));
        const uint64_t b2 = db.add_line(pt(10.0, 20.0), pt(10.0, 30.0));
        const uint64_t fil_far = db.fillet_lines(a2, b2, vol(20.0));
        const int fil_err = static_cast<int>(db.last_error());
        std::printf("fillet ok=%llu far=%llu far_err=%d\n",
                    static_cast<unsigned long long>(fil_ok),
                    static_cast<unsigned long long>(fil_far), fil_err);
    }

    g_sink = 1.0;
    return 0;
}
