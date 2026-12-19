// Copy-sweep probe for ga-distance-intersect wave-1 defect inputs.
#include "nscad/database.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/simplify.hpp"
#include "nscad/snap_engine.hpp"
#include "internal/polygon_boolean_internal.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::Dimension;
using nscad::kernel::DimStyle;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::PolygonBoolOp;
using nscad::kernel::SNAP_INTERSECTION;
using nscad::kernel::SNAP_NEAREST;
using nscad::kernel::SNAP_PERPENDICULAR;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::internal::closest_on_segment;
using nscad::kernel::internal::coincident;
using nscad::kernel::offset;
using nscad::kernel::polygon_boolean;
using nscad::kernel::simplify_dp;

static volatile double g_sink = 0.0;

static double vol(double x) {
    g_sink = x;
    return g_sink;
}

static Point2D vp(double x, double y) {
    return Point2D{vol(x), vol(y)};
}

static void print_d(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
    } else if (std::isinf(v)) {
        std::printf(" %s=%sinf", key, std::signbit(v) ? "-" : "+");
    } else {
        std::printf(" %s=%a", key, v);
    }
}

static void print_p(const char* key, const Point2D& p) {
    char kx[40];
    char ky[40];
    std::snprintf(kx, sizeof(kx), "%s_x", key);
    std::snprintf(ky, sizeof(ky), "%s_y", key);
    print_d(kx, p.x);
    print_d(ky, p.y);
}

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double two_dmin = dmin * 2.0;
    const DimStyle style{};

    // F-1: Geometry::distance and Point2D::distance_to on DBL_MAX and DBL_MIN.
    {
        const Point2D z = vp(0.0, 0.0);
        const Point2D amax = vp(dmax, 0.0);
        const Point2D amin = vp(dmin, 0.0);
        const double gdmax = Geometry::distance(amax, z);
        const double pdmax = amax.distance_to(z);
        const double gdmin = Geometry::distance(amin, z);
        const double pdmin = amin.distance_to(z);
        std::printf("unit_distance");
        print_d("dmax", gdmax);
        print_d("dmin", gdmin);
        std::printf("\n");
        std::printf("copy_distance_to");
        print_d("dmax", pdmax);
        print_d("dmin", pdmin);
        std::printf(" same_dmax=%d same_dmin=%d\n",
                    (std::isinf(gdmax) && std::isinf(pdmax)) ? 1 : 0,
                    (gdmin < 1.0e-300 && pdmin < 1.0e-300 && gdmin > -1.0 && pdmin > -1.0) ? 1 : 0);
    }

    // F-1 copies in Dimension: envelope gate vs DBL_MIN underflow.
    {
        const auto gmax = Dimension::calculate(vp(dmax, 0.0), vp(0.0, 0.0), 0.0, style);
        const auto gmin = Dimension::calculate(vp(dmin, 0.0), vp(0.0, 0.0), 0.0, style);
        const auto gok = Dimension::calculate(vp(3.0, 0.0), vp(0.0, 4.0), 0.0, style);
        std::printf("copy_calculate dmax_err=%d", static_cast<int>(gmax.error));
        print_d("dmax_len", gmax.measured_length);
        std::printf(" dmin_err=%d", static_cast<int>(gmin.error));
        print_d("dmin_len", gmin.measured_length);
        std::printf(" ok_err=%d", static_cast<int>(gok.error));
        print_d("ok_len", gok.measured_length);
        std::printf("\n");
    }
    {
        CadDatabase db;
        const uint64_t idmax = Dimension::measure_points(
            db, vp(dmax, 0.0), vp(0.0, 0.0), vp(0.0, 1.0), style);
        const KernelError emax = db.last_error();
        const uint64_t idmin = Dimension::measure_points(
            db, vp(dmin, 0.0), vp(0.0, 0.0), vp(0.0, 1.0), style);
        const KernelError emin = db.last_error();
        const uint64_t idok = Dimension::measure_points(
            db, vp(3.0, 0.0), vp(0.0, 4.0), vp(0.0, 1.0), style);
        std::printf("copy_measure_points dmax_id=%llu dmax_err=%d dmin_id=%llu dmin_err=%d ok_id=%llu ok_err=%d\n",
                    static_cast<unsigned long long>(idmax), static_cast<int>(emax),
                    static_cast<unsigned long long>(idmin), static_cast<int>(emin),
                    static_cast<unsigned long long>(idok), static_cast<int>(db.last_error()));
    }
    {
        CadDatabase db;
        const std::vector<Point2D> none;
        const auto tmax = Dimension::measure_stacked_tiers(
            db, vp(dmax, 0.0), vp(0.0, 0.0), none, 1.0, style);
        const KernelError emax = db.last_error();
        const auto tmin = Dimension::measure_stacked_tiers(
            db, vp(dmin, 0.0), vp(0.0, 0.0), none, 1.0, style);
        const KernelError emin = db.last_error();
        const auto tok = Dimension::measure_stacked_tiers(
            db, vp(0.0, 0.0), vp(4.0, 0.0), none, 1.0, style);
        std::printf("copy_measure_stacked_tiers dmax_n=%zu dmax_err=%d dmin_n=%zu dmin_err=%d ok_n=%zu ok_err=%d\n",
                    tmax.size(), static_cast<int>(emax),
                    tmin.size(), static_cast<int>(emin),
                    tok.size(), static_cast<int>(db.last_error()));
    }

    // F-2 / F-3: Geometry closest vs helper copies.
    {
        const Point2D tiny_q = vp(dmin, 1.0);
        const Point2D a = vp(0.0, 0.0);
        const Point2D btiny = vp(two_dmin, 0.0);
        const Point2D gtiny = Geometry::closest_point_on_segment(tiny_q, a, btiny);
        const Point2D htiny = closest_on_segment(tiny_q, a, btiny);
        const Point2D inf_q = vp(inf, 0.0);
        const Point2D b10 = vp(10.0, 0.0);
        const Point2D ginf = Geometry::closest_point_on_segment(inf_q, a, b10);
        const Point2D hinf = closest_on_segment(inf_q, a, b10);
        const Point2D nan_q = vp(nan, 0.0);
        const Point2D b1 = vp(1.0, 0.0);
        const Point2D gnan = Geometry::closest_point_on_segment(nan_q, a, b1);
        const Point2D hnan = closest_on_segment(nan_q, a, b1);
        const Point2D q = vp(1.0, 2.0);
        const Point2D b4 = vp(4.0, 0.0);
        const Point2D gok = Geometry::closest_point_on_segment(q, a, b4);
        const Point2D hok = closest_on_segment(q, a, b4);
        std::printf("unit_closest");
        print_p("tiny", gtiny);
        print_p("inf", ginf);
        print_p("nan", gnan);
        print_p("ok", gok);
        std::printf("\n");
        std::printf("copy_internal_closest");
        print_p("tiny", htiny);
        print_p("inf", hinf);
        print_p("nan", hnan);
        print_p("ok", hok);
        std::printf(" tiny_eq=%d inf_eq=%d\n",
                    gtiny.exact_equal(htiny) ? 1 : 0,
                    ginf.exact_equal(hinf) ? 1 : 0);
        const bool c_on = coincident(vp(0.0, 0.0), a, b1);
        const bool c_tiny = coincident(tiny_q, a, btiny);
        const bool c_inf = coincident(inf_q, a, b10);
        const bool c_nan = coincident(nan_q, a, b1);
        std::printf("copy_coincident on=%d tiny=%d inf=%d nan=%d\n",
                    c_on ? 1 : 0, c_tiny ? 1 : 0, c_inf ? 1 : 0, c_nan ? 1 : 0);
    }

    // F-4 / F-5: distance_to_segment composition.
    {
        const Point2D a = vp(0.0, 0.0);
        const Point2D b = vp(10.0, 0.0);
        const double dinf = Geometry::distance_to_segment(vp(inf, 0.0), a, b);
        const double dtiny = Geometry::distance_to_segment(vp(dmin, 1.0), a, vp(two_dmin, 0.0));
        const double ddmax = Geometry::distance_to_segment(vp(dmax, 0.0), a, vp(1.0, 0.0));
        const double dok = Geometry::distance_to_segment(vp(1.0, 2.0), a, vp(4.0, 0.0));
        std::printf("unit_distance_to_segment");
        print_d("inf", dinf);
        print_d("tiny", dtiny);
        print_d("dmax", ddmax);
        print_d("ok", dok);
        std::printf("\n");
    }

    // F-1 / F-3 / F-4 copies in chord_distance, observed through simplify_dp.
    {
        const std::vector<Point2D> tiny_pts = {vp(0.0, 0.0), vp(dmin, 1.0e-3), vp(two_dmin, 0.0)};
        const auto tiny = simplify_dp(tiny_pts, 0.5);
        const std::vector<Point2D> dmax_pts = {vp(0.0, 0.0), vp(dmax * 0.5, 1.0), vp(dmax, 0.0)};
        const auto dmax_s = simplify_dp(dmax_pts, 0.5);
        const std::vector<Point2D> dmin_pts = {vp(0.0, 0.0), vp(dmin, 0.0), vp(1.0, 0.0)};
        const auto dmin_s = simplify_dp(dmin_pts, 0.0);
        const std::vector<Point2D> inf_pts = {vp(0.0, 0.0), vp(inf, 1.0), vp(2.0, 0.0)};
        const auto inf_s = simplify_dp(inf_pts, 0.1);
        const std::vector<Point2D> ok_pts = {vp(0.0, 0.0), vp(1.0, 1.0), vp(2.0, 0.0)};
        const auto ok_s = simplify_dp(ok_pts, 0.1);
        std::printf("copy_chord_distance tiny_err=%d tiny_n=%zu dmax_err=%d dmax_n=%zu dmin_err=%d dmin_n=%zu inf_err=%d inf_n=%zu ok_err=%d ok_n=%zu\n",
                    static_cast<int>(tiny.error), tiny.points.size(),
                    static_cast<int>(dmax_s.error), dmax_s.points.size(),
                    static_cast<int>(dmin_s.error), dmin_s.points.size(),
                    static_cast<int>(inf_s.error), inf_s.points.size(),
                    static_cast<int>(ok_s.error), ok_s.points.size());
        if (!dmax_s.points.empty()) {
            std::printf("copy_chord_distance_dmax");
            print_p("p0", dmax_s.points.front());
            if (dmax_s.points.size() > 1) {
                print_p("p1", dmax_s.points[1]);
            }
            std::printf("\n");
        }
        if (!dmin_s.points.empty()) {
            std::printf("copy_chord_distance_dmin n=%zu", dmin_s.points.size());
            for (std::size_t i = 0; i < dmin_s.points.size(); ++i) {
                char key[16];
                std::snprintf(key, sizeof(key), "p%zu", i);
                print_p(key, dmin_s.points[i]);
            }
            std::printf("\n");
        }
    }

    // Snap copies: nearest / perpendicular / intersection window / snap caller.
    {
        CadEntity line;
        line.id = 1;
        line.become(EntityType::Line);
        line.start_pt() = vp(0.0, 0.0);
        line.end_pt() = vp(10.0, 0.0);
        const CadEntity* cands[] = {&line};
        SnapEngine nearest(SNAP_NEAREST, 20.0);
        SnapEngine perp(SNAP_PERPENDICULAR, 20.0);
        const SnapResult n_ok = nearest.snap(vp(5.0, 2.0), cands);
        const SnapResult n_inf = nearest.snap(vp(inf, 0.0), cands);
        const SnapResult p_ok = perp.snap(vp(5.0, 2.0), cands);
        const SnapResult p_inf = perp.snap(vp(inf, 0.0), cands);
        std::printf("copy_snap_nearest ok=%d", n_ok.snapped ? 1 : 0);
        print_p("ok", n_ok.point);
        std::printf(" inf_err=%d inf_snapped=%d\n",
                    static_cast<int>(n_inf.error), n_inf.snapped ? 1 : 0);
        std::printf("copy_snap_perp ok=%d", p_ok.snapped ? 1 : 0);
        print_p("ok", p_ok.point);
        std::printf(" inf_err=%d inf_snapped=%d\n",
                    static_cast<int>(p_inf.error), p_inf.snapped ? 1 : 0);

        CadEntity tiny;
        tiny.id = 2;
        tiny.become(EntityType::Line);
        tiny.start_pt() = vp(0.0, 0.0);
        tiny.end_pt() = vp(two_dmin, 0.0);
        const CadEntity* tcands[] = {&tiny};
        const SnapResult n_tiny = nearest.snap(vp(dmin, 1.0), tcands);
        std::printf("copy_snap_nearest_tiny snapped=%d", n_tiny.snapped ? 1 : 0);
        print_p("pt", n_tiny.point);
        print_d("dist", n_tiny.distance);
        std::printf("\n");

        CadEntity dmax_line;
        dmax_line.id = 3;
        dmax_line.become(EntityType::Line);
        dmax_line.start_pt() = vp(0.0, 0.0);
        dmax_line.end_pt() = vp(dmax, 0.0);
        const CadEntity* dcands[] = {&dmax_line};
        const SnapResult n_dmax = nearest.snap(vp(dmax, 0.0), dcands);
        std::printf("copy_snap_nearest_dmax snapped=%d", n_dmax.snapped ? 1 : 0);
        print_p("pt", n_dmax.point);
        print_d("dist", n_dmax.distance);
        std::printf("\n");
    }
    {
        CadEntity a;
        a.id = 11;
        a.become(EntityType::Line);
        a.start_pt() = vp(0.0, 0.0);
        a.end_pt() = vp(1.0e6, 0.0);
        CadEntity b;
        b.id = 12;
        b.become(EntityType::Line);
        b.start_pt() = vp(1.0e6 + 0.5, -1.0);
        b.end_pt() = vp(1.0e6 + 0.5, 1.0);
        const CadEntity* cands[] = {&a, &b};
        SnapEngine ix(SNAP_INTERSECTION, 2.0);
        const SnapResult hit = ix.snap(vp(1.0e6, 0.0), cands);
        std::printf("copy_point_on_segment long_miss snapped=%d", hit.snapped ? 1 : 0);
        print_p("pt", hit.point);
        std::printf(" mode=%d\n", static_cast<int>(hit.mode));

        CadEntity c;
        c.id = 13;
        c.become(EntityType::Line);
        c.start_pt() = vp(-dmax, 0.0);
        c.end_pt() = vp(dmax, 0.0);
        CadEntity d;
        d.id = 14;
        d.become(EntityType::Line);
        d.start_pt() = vp(0.0, -1.0);
        d.end_pt() = vp(0.0, 1.0);
        const CadEntity* dcands[] = {&c, &d};
        const SnapResult dhit = ix.snap(vp(0.0, 0.0), dcands);
        std::printf("copy_point_on_segment dmax_cross snapped=%d", dhit.snapped ? 1 : 0);
        print_p("pt", dhit.point);
        std::printf("\n");
    }

    // F-6 / F-7 / F-8 / F-10 unit functions and add_line_hit via trim.
    {
        Point2D out{vol(7.0), vol(6.0)};
        const bool lines_dmax = Geometry::intersect_lines(
            vp(-dmax, 0.0), vp(dmax, 0.0), vp(0.0, -1.0), vp(0.0, 1.0), out);
        std::printf("unit_intersect_lines dmax=%d", lines_dmax ? 1 : 0);
        print_p("out", out);
        std::printf("\n");
        Point2D out2{vol(7.0), vol(6.0)};
        const bool lines_ov = Geometry::intersect_lines(
            vp(0.0, 0.0), vp(dmax, 0.0), vp(0.0, 1.0), vp(dmax, -1.0), out2);
        std::printf("unit_intersect_lines overflow=%d", lines_ov ? 1 : 0);
        print_p("out", out2);
        std::printf("\n");
        Point2D out3{vol(7.0), vol(6.0)};
        const bool segs_long = Geometry::intersect_segments(
            vp(0.0, 0.0), vp(1.0e6, 0.0), vp(1.0e6 + 0.5, -1.0), vp(1.0e6 + 0.5, 1.0), out3);
        std::printf("unit_intersect_segments long_miss=%d", segs_long ? 1 : 0);
        print_p("out", out3);
        std::printf("\n");
        Point2D out4{vol(7.0), vol(6.0)};
        const bool segs_dmax = Geometry::intersect_segments(
            vp(-dmax, 0.0), vp(dmax, 0.0), vp(0.0, -1.0), vp(0.0, 1.0), out4);
        std::printf("unit_intersect_segments dmax=%d", segs_dmax ? 1 : 0);
        print_p("out", out4);
        std::printf("\n");
        const bool ov_nan = Geometry::segments_overlap(
            vp(0.0, 0.0), vp(4.0, 0.0), vp(2.0, 0.0), vp(nan, 0.0));
        const bool ov_inf = Geometry::segments_overlap(
            vp(0.0, 0.0), vp(4.0, 0.0), vp(2.0, 0.0), vp(inf, 0.0));
        const bool ov_ab = Geometry::segments_overlap(
            vp(0.0, 0.0), vp(1.0e6, 0.0), vp(1.0e6 - 1.0, 0.0), vp(1.0e6 + 1.0, 0.0));
        const bool ov_ba = Geometry::segments_overlap(
            vp(1.0e6 - 1.0, 0.0), vp(1.0e6 + 1.0, 0.0), vp(0.0, 0.0), vp(1.0e6, 0.0));
        std::printf("unit_segments_overlap nan_p4=%d inf_p4=%d long_short=%d short_long=%d\n",
                    ov_nan ? 1 : 0, ov_inf ? 1 : 0, ov_ab ? 1 : 0, ov_ba ? 1 : 0);
    }
    {
        CadDatabase db;
        const uint64_t t_dmax = db.add_line(vp(-dmax, 0.0), vp(dmax, 0.0));
        const KernelError e_dmax = db.last_error();
        const uint64_t target = db.add_line(vp(0.0, 0.0), vp(10.0, 0.0));
        const uint64_t cutter = db.add_line(vp(6.0, -5.0), vp(6.0, 5.0));
        const bool trimmed = db.trim_entity(target, {cutter}, vp(9.0, 0.0));
        const CadEntity* after = db.get_entity(target);
        std::printf("copy_add_line_hit dmax_id=%llu dmax_err=%d trim_ok=%d",
                    static_cast<unsigned long long>(t_dmax), static_cast<int>(e_dmax),
                    trimmed ? 1 : 0);
        if (after != nullptr) {
            print_p("end", after->end_pt());
        }
        std::printf("\n");

        CadDatabase db2;
        const uint64_t long_t = db2.add_line(vp(0.0, 0.0), vp(1.0e6, 0.0));
        const uint64_t long_c = db2.add_line(vp(1.0e6 + 0.5, -1.0), vp(1.0e6 + 0.5, 1.0));
        const bool long_trim = (long_t != 0 && long_c != 0)
            ? db2.trim_entity(long_t, {long_c}, vp(1.0e6, 0.0))
            : false;
        std::printf("copy_add_line_hit long_ids=%llu %llu trim=%d err=%d\n",
                    static_cast<unsigned long long>(long_t),
                    static_cast<unsigned long long>(long_c),
                    long_trim ? 1 : 0, static_cast<int>(db2.last_error()));
    }

    // edges_parallel copy via offset of a rectangle and a near-parallel notch.
    {
        const Polygon2D rect = {vp(0.0, 0.0), vp(4.0, 0.0), vp(4.0, 3.0), vp(0.0, 3.0)};
        const Polygon2D off = offset(rect, 0.5);
        std::printf("copy_edges_parallel rect_n=%zu\n", off.size());
        const Polygon2D env = {vp(-1.0e8, -1.0e8), vp(1.0e8, -1.0e8), vp(1.0e8, 1.0e8), vp(-1.0e8, 1.0e8)};
        const Polygon2D env_off = offset(env, 1.0);
        std::printf("copy_edges_parallel env_n=%zu\n", env_off.size());
        const Polygon2D dmax_poly = {vp(0.0, 0.0), vp(dmax, 0.0), vp(dmax, 1.0), vp(0.0, 1.0)};
        const Polygon2D dmax_off = offset(dmax_poly, 0.1);
        std::printf("copy_edges_parallel dmax_n=%zu\n", dmax_off.size());
    }

    // snapped_position via polygon_boolean of two overlapping squares.
    {
        const std::vector<Point2D> subj = {vp(0.0, 0.0), vp(2.0, 0.0), vp(2.0, 2.0), vp(0.0, 2.0)};
        const std::vector<Point2D> clip = {vp(1.0, 1.0), vp(3.0, 1.0), vp(3.0, 3.0), vp(1.0, 3.0)};
        const auto uni = polygon_boolean(subj, clip, PolygonBoolOp::Union);
        std::printf("copy_snapped_position union_err=%d loops=%zu\n",
                    static_cast<int>(uni.error), uni.polygons.size());
        const std::vector<Point2D> tiny_s = {vp(0.0, 0.0), vp(two_dmin, 0.0), vp(two_dmin, 1.0), vp(0.0, 1.0)};
        const std::vector<Point2D> tiny_c = {vp(dmin, 0.5), vp(1.0, 0.5), vp(1.0, 1.5), vp(dmin, 1.5)};
        const auto tiny_u = polygon_boolean(tiny_s, tiny_c, PolygonBoolOp::Union);
        std::printf("copy_snapped_position tiny_err=%d loops=%zu\n",
                    static_cast<int>(tiny_u.error), tiny_u.polygons.size());
        const std::vector<Point2D> inf_s = {vp(0.0, 0.0), vp(inf, 0.0), vp(1.0, 1.0)};
        const auto inf_u = polygon_boolean(inf_s, clip, PolygonBoolOp::Union);
        std::printf("copy_snapped_position inf_err=%d loops=%zu\n",
                    static_cast<int>(inf_u.error), inf_u.polygons.size());
    }

    return 0;
}
