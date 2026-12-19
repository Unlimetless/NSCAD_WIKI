// Follow-up copy-sweep measurements for snap window, chord underflow, and trim.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "nscad/simplify.hpp"
#include "nscad/snap_engine.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::SNAP_INTERSECTION;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::simplify_dp;

static volatile double g_sink = 0.0;

static double vol(double x) {
    g_sink = x;
    return g_sink;
}

static Point2D vp(double x, double y) {
    return Point2D{vol(x), vol(y)};
}

static CadEntity make_line(uint64_t id, Point2D a, Point2D b) {
    CadEntity e;
    e.id = id;
    e.become(EntityType::Line);
    e.start_pt() = a;
    e.end_pt() = b;
    return e;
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
    const double dmin = std::numeric_limits<double>::min();
    const double dmax = std::numeric_limits<double>::max();

    // Control: two crossing unit lines snap at the origin.
    {
        CadEntity a = make_line(1, vp(0.0, 0.0), vp(2.0, 0.0));
        CadEntity b = make_line(2, vp(1.0, -1.0), vp(1.0, 1.0));
        const CadEntity* cands[] = {&a, &b};
        SnapEngine ix(SNAP_INTERSECTION, 2.0);
        const SnapResult hit = ix.snap(vp(1.0, 0.0), cands);
        Point2D out{vol(9.0), vol(9.0)};
        const bool lines = Geometry::intersect_lines(a.start_pt(), a.end_pt(), b.start_pt(), b.end_pt(), out);
        std::printf("snap_ix_control snapped=%d lines=%d", hit.snapped ? 1 : 0, lines ? 1 : 0);
        print_p("pt", hit.point);
        print_p("hit", out);
        std::printf("\n");
    }

    // Long segment, 0.5 m past the end: AABB of point_on_segment uses GEOMETRIC_EPS.
    {
        CadEntity a = make_line(11, vp(0.0, 0.0), vp(1.0e6, 0.0));
        CadEntity b = make_line(12, vp(1.0e6 + 0.5, -1.0), vp(1.0e6 + 0.5, 1.0));
        const CadEntity* cands[] = {&a, &b};
        SnapEngine ix(SNAP_INTERSECTION, 2.0);
        const SnapResult hit = ix.snap(vp(1.0e6, 0.0), cands);
        Point2D out{vol(9.0), vol(9.0)};
        const bool lines = Geometry::intersect_lines(a.start_pt(), a.end_pt(), b.start_pt(), b.end_pt(), out);
        std::printf("snap_ix_long_0p5m snapped=%d lines=%d", hit.snapped ? 1 : 0, lines ? 1 : 0);
        print_p("pt", hit.point);
        print_p("hit", out);
        std::printf("\n");
    }

    // Long segment, 0.5 um past the end: inside GEOMETRIC_EPS AABB.
    {
        CadEntity a = make_line(21, vp(0.0, 0.0), vp(1.0e6, 0.0));
        CadEntity b = make_line(22, vp(1.0e6 + 5.0e-7, -1.0), vp(1.0e6 + 5.0e-7, 1.0));
        const CadEntity* cands[] = {&a, &b};
        SnapEngine ix(SNAP_INTERSECTION, 2.0);
        const SnapResult hit = ix.snap(vp(1.0e6, 0.0), cands);
        Point2D out{vol(9.0), vol(9.0)};
        const bool lines = Geometry::intersect_lines(a.start_pt(), a.end_pt(), b.start_pt(), b.end_pt(), out);
        std::printf("snap_ix_long_0p5um snapped=%d lines=%d", hit.snapped ? 1 : 0, lines ? 1 : 0);
        print_p("pt", hit.point);
        print_p("hit", out);
        std::printf("\n");
    }

    // DBL_MAX cross observed through intersection snap.
    {
        CadEntity a = make_line(31, vp(-dmax, 0.0), vp(dmax, 0.0));
        CadEntity b = make_line(32, vp(0.0, -1.0), vp(0.0, 1.0));
        const CadEntity* cands[] = {&a, &b};
        SnapEngine ix(SNAP_INTERSECTION, 2.0);
        const SnapResult hit = ix.snap(vp(0.0, 0.0), cands);
        Point2D out{vol(9.0), vol(9.0)};
        const bool lines = Geometry::intersect_lines(a.start_pt(), a.end_pt(), b.start_pt(), b.end_pt(), out);
        std::printf("snap_ix_dmax snapped=%d lines=%d err=%d",
                    hit.snapped ? 1 : 0, lines ? 1 : 0, static_cast<int>(hit.error));
        print_p("pt", hit.point);
        std::printf("\n");
    }

    // chord_distance F-1 underflow: middle point DBL_MIN off a 1 m chord, epsilon 0.
    {
        const std::vector<Point2D> pts = {vp(0.0, 0.0), vp(0.5, dmin), vp(1.0, 0.0)};
        const auto r = simplify_dp(pts, 0.0);
        std::printf("chord_dmin_off err=%d n=%zu\n", static_cast<int>(r.error), r.points.size());
    }

    // chord_distance F-3 tiny segment, epsilon 0: middle is 1e-3 above a DBL_MIN chord.
    {
        const std::vector<Point2D> pts = {vp(0.0, 0.0), vp(dmin, 1.0e-3), vp(dmin * 2.0, 0.0)};
        const auto r = simplify_dp(pts, 0.0);
        std::printf("chord_tiny_eps0 err=%d n=%zu\n", static_cast<int>(r.error), r.points.size());
    }

    // Trim control already measured; 0.5 um past a 1 m line.
    {
        CadDatabase db;
        const uint64_t target = db.add_line(vp(0.0, 0.0), vp(1.0, 0.0));
        const uint64_t cutter = db.add_line(vp(1.0 + 5.0e-7, -1.0), vp(1.0 + 5.0e-7, 1.0));
        const bool trimmed = db.trim_entity(target, {cutter}, vp(1.0, 0.0));
        std::printf("trim_1m_0p5um ids=%llu %llu trim=%d err=%d\n",
                    static_cast<unsigned long long>(target),
                    static_cast<unsigned long long>(cutter),
                    trimmed ? 1 : 0, static_cast<int>(db.last_error()));
    }

    // Envelope MAX_COORDINATE cross through trim (inside add_line envelope).
    {
        CadDatabase db;
        const double maxc = nscad::kernel::policy::MAX_COORDINATE;
        const uint64_t target = db.add_line(vp(-maxc, 0.0), vp(maxc, 0.0));
        const uint64_t cutter = db.add_line(vp(0.0, -1.0), vp(0.0, 1.0));
        const bool trimmed = db.trim_entity(target, {cutter}, vp(maxc, 0.0));
        const CadEntity* after = db.get_entity(target);
        std::printf("trim_maxc ids=%llu %llu trim=%d err=%d",
                    static_cast<unsigned long long>(target),
                    static_cast<unsigned long long>(cutter),
                    trimmed ? 1 : 0, static_cast<int>(db.last_error()));
        if (after != nullptr) {
            print_p("end", after->end_pt());
        }
        std::printf("\n");
        Point2D out{vol(9.0), vol(9.0)};
        const bool lines = Geometry::intersect_lines(
            vp(-maxc, 0.0), vp(maxc, 0.0), vp(0.0, -1.0), vp(0.0, 1.0), out);
        std::printf("lines_maxc ok=%d", lines ? 1 : 0);
        print_p("hit", out);
        std::printf("\n");
    }

    return 0;
}
