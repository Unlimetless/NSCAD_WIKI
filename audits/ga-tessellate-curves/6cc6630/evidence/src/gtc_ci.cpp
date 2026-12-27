// Caller-impact probe for ga-tessellate-curves: reach each CALLER on the
// wave-1 NaN, Inf, overflow, excess-span and finite-hit inputs.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/snap_engine.hpp"
#include "internal/refint.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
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

CadEntity make_arc(const Point2D& c, double r, double sa, double ea) {
    CadEntity e;
    e.become(EntityType::Arc);
    e.center_pt() = c;
    e.radius() = r;
    e.start_angle() = sa;
    e.end_angle() = ea;
    return e;
}

KernelError hatch_one(const CadEntity& e, std::size_t& n) {
    std::vector<PolygonWithHoles> loops;
    const KernelError err =
        nscad::kernel::detail::hatch_loops(std::vector<const CadEntity*>{&e}, loops);
    n = (loops.empty() ? 0 : loops[0].outer.vertices.size());
    return err;
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const std::vector<Point2D> sq{
        pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};

    // hatch_loops reaches tessellate_polyline.
    const CadEntity sq_ok = closed_poly(sq, {vol(1.0), vol(0.0), vol(0.0), vol(0.0)});
    const CadEntity sq_ex =
        closed_poly(sq, {vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(nan)});
    const CadEntity sq_exi =
        closed_poly(sq, {vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(pinf)});
    const CadEntity sq_nanb = closed_poly(sq, {vol(nan), vol(0.0), vol(0.0), vol(0.0)});
    const CadEntity sq_infb = closed_poly(sq, {vol(pinf), vol(0.0), vol(0.0), vol(0.0)});
    const CadEntity sq_nanp = closed_poly(
        {pt(nan, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
        {vol(1.0), vol(0.0), vol(0.0), vol(0.0)});
    std::size_t n_ok = 0;
    std::size_t n_ex = 0;
    std::size_t n_exi = 0;
    std::size_t n_nanb = 0;
    std::size_t n_infb = 0;
    std::size_t n_nanp = 0;
    const KernelError e_ok = hatch_one(sq_ok, n_ok);
    const KernelError e_ex = hatch_one(sq_ex, n_ex);
    const KernelError e_exi = hatch_one(sq_exi, n_exi);
    const KernelError e_nanb = hatch_one(sq_nanb, n_nanb);
    const KernelError e_infb = hatch_one(sq_infb, n_infb);
    const KernelError e_nanp = hatch_one(sq_nanp, n_nanp);
    std::printf("hatch ok_err=%d ok_n=%zu ex_err=%d ex_n=%zu exi_err=%d exi_n=%zu "
                "nanb_err=%d nanb_n=%zu infb_err=%d infb_n=%zu nanp_err=%d nanp_n=%zu\n",
                static_cast<int>(e_ok), n_ok, static_cast<int>(e_ex), n_ex,
                static_cast<int>(e_exi), n_exi, static_cast<int>(e_nanb), n_nanb,
                static_cast<int>(e_infb), n_infb, static_cast<int>(e_nanp), n_nanp);
    std::printf("CELL F03.C11 caller=hatch_loops base_n=4 ok_err=%d ok_n=%zu "
                "ex_err=%d ex_n=%zu exi_err=%d exi_n=%zu\n",
                static_cast<int>(e_ok), n_ok, static_cast<int>(e_ex), n_ex,
                static_cast<int>(e_exi), n_exi);
    std::printf("CELL F03.bulges.C1 caller=hatch_loops nanb_err=%d nanb_n=%zu ok_n=%zu\n",
                static_cast<int>(e_nanb), n_nanb, n_ok);
    std::printf("CELL F03.bulges.C2 caller=hatch_loops infb_err=%d infb_n=%zu ok_n=%zu\n",
                static_cast<int>(e_infb), n_infb, n_ok);
    std::printf("CELL F03.pts.C1 caller=hatch_loops nanp_err=%d nanp_n=%zu\n",
                static_cast<int>(e_nanp), n_nanp);

    // CadEntity::bounds reaches arc_segment_bounds.
    const CadEntity nan_b = open_poly({p1, p2}, {vol(nan)});
    const CadEntity inf_b = open_poly({p1, p2}, {vol(pinf)});
    const CadEntity semi = open_poly({p1, p2}, {vol(1.0)});
    const CadEntity dmax_p = open_poly({p1, pt(dmax, 0.0)}, {vol(1.0)});
    const CadEntity nan_p = open_poly({pt(nan, 0.0), p2}, {vol(1.0)});
    const Bounds2D bn = nan_b.bounds();
    const Bounds2D bi = inf_b.bounds();
    const Bounds2D bs = semi.bounds();
    const Bounds2D bd = dmax_p.bounds();
    const Bounds2D bp = nan_p.bounds();
    std::printf("bounds nan_empty=%d nan_miny=", bn.is_empty() ? 1 : 0);
    print_num(bn.min_pt.y);
    std::printf(" inf_empty=%d inf_miny=", bi.is_empty() ? 1 : 0);
    print_num(bi.min_pt.y);
    std::printf(" semi_miny=");
    print_num(bs.min_pt.y);
    std::printf(" dmax_empty=%d dmax_maxx=", bd.is_empty() ? 1 : 0);
    print_num(bd.max_pt.x);
    std::printf(" nanp_empty=%d nanp_minx=", bp.is_empty() ? 1 : 0);
    print_num(bp.min_pt.x);
    std::printf("\n");
    std::printf("CELL F04.bulge.C1 caller=bounds nan_empty=%d nan_miny=", bn.is_empty() ? 1 : 0);
    print_num(bn.min_pt.y);
    std::printf(" nan_maxx=");
    print_num(bn.max_pt.x);
    std::printf(" semi_miny=");
    print_num(bs.min_pt.y);
    std::printf("\n");
    std::printf("CELL F04.bulge.C2 caller=bounds inf_empty=%d inf_miny=", bi.is_empty() ? 1 : 0);
    print_num(bi.min_pt.y);
    std::printf(" inf_maxx=");
    print_num(bi.max_pt.x);
    std::printf(" semi_miny=");
    print_num(bs.min_pt.y);
    std::printf("\n");
    std::printf("CELL F04.p2.C5 caller=bounds dmax_empty=%d dmax_maxx=", bd.is_empty() ? 1 : 0);
    print_num(bd.max_pt.x);
    std::printf("\n");

    // snap reaches intersect_line_circle, intersect_circle_circle, intersect_line_arc.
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
        CadEntity c2 = make_circle(pt(1.0, 0.0), vol(1.0));
        const CadEntity* cc[] = {&circ, &c2};
        const SnapResult cchit =
            eng.snap(pt(0.5, 0.9), std::span<const CadEntity* const>(cc, 2));
        CadEntity dc1 = make_circle(pt(0.0, 0.0), vol(dmax));
        CadEntity dc2 = make_circle(pt(1.0, 0.0), vol(dmax));
        const CadEntity* ccov[] = {&dc1, &dc2};
        const SnapResult ccovhit =
            eng.snap(pt(0.5, 0.0), std::span<const CadEntity* const>(ccov, 2));
        CadEntity arc = make_arc(pt(0.0, 0.0), vol(1.0), vol(-PI), vol(0.0));
        const CadEntity* la[] = {&line, &arc};
        const SnapResult lahit =
            eng.snap(pt(-1.0, 0.0), std::span<const CadEntity* const>(la, 2));
        std::printf("snap hit=%d hx=", hit.snapped ? 1 : 0);
        print_num(hit.point.x);
        std::printf(" hy=");
        print_num(hit.point.y);
        std::printf(" ov_hit=%d ov_x=", ovhit.snapped ? 1 : 0);
        print_num(ovhit.point.x);
        std::printf(" ov_y=");
        print_num(ovhit.point.y);
        std::printf(" cc_hit=%d cc_x=", cchit.snapped ? 1 : 0);
        print_num(cchit.point.x);
        std::printf(" cc_y=");
        print_num(cchit.point.y);
        std::printf(" ccov_hit=%d la_hit=%d la_x=", ccovhit.snapped ? 1 : 0,
                    lahit.snapped ? 1 : 0);
        print_num(lahit.point.x);
        std::printf(" la_y=");
        print_num(lahit.point.y);
        std::printf("\n");
        std::printf("CELL F07.C12 caller=snap hit=%d hx=", hit.snapped ? 1 : 0);
        print_num(hit.point.x);
        std::printf(" ov_hit=%d ov_x=", ovhit.snapped ? 1 : 0);
        print_num(ovhit.point.x);
        std::printf("\n");
        std::printf("CELL F08.C12 caller=snap cc_hit=%d cc_x=", cchit.snapped ? 1 : 0);
        print_num(cchit.point.x);
        std::printf(" cc_y=");
        print_num(cchit.point.y);
        std::printf(" ccov_hit=%d ccov_x=", ccovhit.snapped ? 1 : 0);
        print_num(ccovhit.point.x);
        std::printf("\n");
        std::printf("CELL F09.C12 caller=snap la_hit=%d la_x=", lahit.snapped ? 1 : 0);
        print_num(lahit.point.x);
        std::printf(" la_y=");
        print_num(lahit.point.y);
        std::printf("\n");
    }

    // polyline_bulge_error is reached through add_polyline after the finite gates.
    {
        CadDatabase db;
        const uint64_t nan_id = db.add_polyline({p1, p2}, {vol(nan)}, false);
        const int nan_err = static_cast<int>(db.last_error());
        const uint64_t inf_id = db.add_polyline({p1, p2}, {vol(pinf)}, false);
        const int inf_err = static_cast<int>(db.last_error());
        const uint64_t ex_id = db.add_polyline(sq, {vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(nan)},
                                               true);
        const int ex_err = static_cast<int>(db.last_error());
        const uint64_t exf_id =
            db.add_polyline(sq, {vol(1.0), vol(0.0), vol(0.0), vol(0.0), vol(0.0)}, true);
        const int exf_err = static_cast<int>(db.last_error());
        const uint64_t ok_id =
            db.add_polyline({p1, p2}, {vol(1.0), vol(1.0)}, true);
        const int ok_err = static_cast<int>(db.last_error());
        const uint64_t dmax_id = db.add_polyline({p1, pt(dmax, 0.0)}, {vol(1.0)}, false);
        const int dmax_err = static_cast<int>(db.last_error());
        const uint64_t nanp_id = db.add_polyline({pt(nan, 0.0), p2}, {vol(1.0)}, false);
        const int nanp_err = static_cast<int>(db.last_error());
        std::printf("db nan_id=%llu nan_err=%d inf_id=%llu inf_err=%d ex_id=%llu ex_err=%d "
                    "exf_id=%llu exf_err=%d ok_id=%llu ok_err=%d dmax_id=%llu dmax_err=%d "
                    "nanp_id=%llu nanp_err=%d\n",
                    static_cast<unsigned long long>(nan_id), nan_err,
                    static_cast<unsigned long long>(inf_id), inf_err,
                    static_cast<unsigned long long>(ex_id), ex_err,
                    static_cast<unsigned long long>(exf_id), exf_err,
                    static_cast<unsigned long long>(ok_id), ok_err,
                    static_cast<unsigned long long>(dmax_id), dmax_err,
                    static_cast<unsigned long long>(nanp_id), nanp_err);
        std::printf("CELL F04.bulge.C1b caller=polyline_bulge_error nan_id=%llu nan_err=%d "
                    "ok_id=%llu\n",
                    static_cast<unsigned long long>(nan_id), nan_err,
                    static_cast<unsigned long long>(ok_id));
    }

    // cut_by_round and cut_by_segment are reached through trim_entity.
    {
        CadDatabase db;
        const uint64_t line_id = db.add_line(pt(-2.0, 0.0), pt(2.0, 0.0));
        const uint64_t circ_id = db.add_circle(pt(0.0, 0.0), vol(1.0));
        const bool line_circ = db.trim_entity(line_id, {circ_id}, pt(0.0, 0.0));
        const CadEntity* kept_line = db.get_entity(line_id);
        const double kept_x = (kept_line == nullptr) ? 0.0 : kept_line->end_pt().x;
        const uint64_t dmax_line = db.add_line(pt(-dmax, 0.0), pt(dmax, 0.0));
        const int dmax_line_err = static_cast<int>(db.last_error());
        const uint64_t dmax_circ = db.add_circle(pt(0.0, 0.0), vol(dmax));
        const int dmax_circ_err = static_cast<int>(db.last_error());

        CadDatabase db2;
        const uint64_t cir = db2.add_circle(pt(0.0, 0.0), vol(1.0));
        const uint64_t cut = db2.add_line(pt(-2.0, 0.0), pt(2.0, 0.0));
        const bool circ_line = db2.trim_entity(cir, {cut}, pt(0.0, 1.0));
        const CadEntity* kept_arc = db2.get_entity(cir);
        const int kept_type = (kept_arc == nullptr) ? -1 : static_cast<int>(kept_arc->type());

        CadDatabase db3;
        const uint64_t arc = db3.add_arc(pt(0.0, 0.0), vol(10.0), vol(0.0), vol(PI * 0.5));
        const uint64_t acut = db3.add_line(pt(5.0, -2.0), pt(5.0, 12.0));
        const double pick_ang = PI / 18.0;
        const bool arc_line =
            db3.trim_entity(arc, {acut}, pt(10.0 * std::cos(pick_ang), 10.0 * std::sin(pick_ang)));
        const CadEntity* kept_a = db3.get_entity(arc);
        const double kept_sa = (kept_a == nullptr) ? 0.0 : kept_a->start_angle();

        CadDatabase db4;
        const uint64_t c1 = db4.add_circle(pt(0.0, 0.0), vol(1.0));
        const uint64_t c2 = db4.add_circle(pt(1.0, 0.0), vol(1.0));
        const bool circ_circ = db4.trim_entity(c1, {c2}, pt(-1.0, 0.0));
        const int circ_circ_err = static_cast<int>(db4.last_error());
        const CadEntity* kept_c = db4.get_entity(c1);
        const int kept_ct = (kept_c == nullptr) ? -1 : static_cast<int>(kept_c->type());

        CadDatabase db5;
        const uint64_t ln = db5.add_line(pt(-2.0, 0.0), pt(2.0, 0.0));
        const uint64_t ar = db5.add_arc(pt(0.0, 0.0), vol(1.0), vol(-PI), vol(0.0));
        const bool line_arc = db5.trim_entity(ln, {ar}, pt(0.0, 0.0));
        const int line_arc_err = static_cast<int>(db5.last_error());

        std::printf("trim line_circ=%d kept_x=", line_circ ? 1 : 0);
        print_num(kept_x);
        std::printf(" dmax_line=%llu dmax_line_err=%d dmax_circ=%llu dmax_circ_err=%d "
                    "circ_line=%d kept_type=%d arc_line=%d kept_sa=",
                    static_cast<unsigned long long>(dmax_line), dmax_line_err,
                    static_cast<unsigned long long>(dmax_circ), dmax_circ_err,
                    circ_line ? 1 : 0, kept_type, arc_line ? 1 : 0);
        print_num(kept_sa);
        std::printf(" circ_circ=%d circ_circ_err=%d kept_ct=%d line_arc=%d line_arc_err=%d\n",
                    circ_circ ? 1 : 0, circ_circ_err, kept_ct, line_arc ? 1 : 0, line_arc_err);
        std::printf("CELL F07.C13 caller=cut_by_round,cut_by_segment line_circ=%d circ_line=%d "
                    "arc_line=%d dmax_line=%llu dmax_circ=%llu\n",
                    line_circ ? 1 : 0, circ_line ? 1 : 0, arc_line ? 1 : 0,
                    static_cast<unsigned long long>(dmax_line),
                    static_cast<unsigned long long>(dmax_circ));
        std::printf("CELL F08.C13 caller=cut_by_round circ_circ=%d circ_circ_err=%d kept_ct=%d\n",
                    circ_circ ? 1 : 0, circ_circ_err, kept_ct);
    }

    g_sink = 1.0;
    return 0;
}
