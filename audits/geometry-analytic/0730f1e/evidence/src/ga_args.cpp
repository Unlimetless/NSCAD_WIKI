#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

double vol(double v) {
    volatile double x = v;
    return x;
}

double qnan() { return vol(std::numeric_limits<double>::quiet_NaN()); }
double pinf() { return vol(std::numeric_limits<double>::infinity()); }
double ninf() { return -pinf(); }
double neg0() {
    volatile double z = 0.0;
    return -z;
}

int finp(const Point2D& p) {
    return (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0;
}

int find(double v) { return std::isfinite(v) ? 1 : 0; }

struct PC {
    const char* n;
    Point2D p;
};

struct DC {
    const char* n;
    double v;
};

void load_p(PC* a) {
    a[0] = {"nan", Point2D{qnan(), 0.0}};
    a[1] = {"pinf", Point2D{pinf(), 0.0}};
    a[2] = {"ninf", Point2D{ninf(), 0.0}};
    a[3] = {"p0", Point2D{0.0, 0.0}};
    a[4] = {"n0", Point2D{neg0(), neg0()}};
    a[5] = {"neg", Point2D{-1.0, -2.0}};
    a[6] = {"max", Point2D{1e8, 0.0}};
    a[7] = {"sub", Point2D{1e-9, 0.0}};
}

void load_d(DC* a) {
    a[0] = {"nan", qnan()};
    a[1] = {"pinf", pinf()};
    a[2] = {"ninf", ninf()};
    a[3] = {"p0", 0.0};
    a[4] = {"n0", neg0()};
    a[5] = {"neg", -1.0};
    a[6] = {"pos", 1.0};
    a[7] = {"max", 1e8};
    a[8] = {"sub", 1e-9};
}

void pd(const char* fn, const char* arg, const char* cls, double v) {
    std::printf("%s %s %s d %.17g %d\n", fn, arg, cls, v, find(v));
}

void pp(const char* fn, const char* arg, const char* cls, const Point2D& p) {
    std::printf("%s %s %s p %.17g %.17g %d\n", fn, arg, cls, p.x, p.y, finp(p));
}

void pb(const char* fn, const char* arg, const char* cls, int v) {
    std::printf("%s %s %s b %d\n", fn, arg, cls, v);
}

const Point2D kO{0.0, 0.0};
const Point2D kU{1.0, 0.0};
const Point2D kV{0.0, 1.0};
const Point2D kX{1.0, 1.0};

void point_pair_d(const char* fn, auto call) {
    PC pcs[8];
    load_p(pcs);
    for (const PC& c : pcs) {
        pd(fn, "a", c.n, call(c.p, kU));
    }
    for (const PC& c : pcs) {
        pd(fn, "b", c.n, call(kO, c.p));
    }
    pd(fn, "swap", "swap", call(kO, Point2D{3.0, 4.0}));
    pd(fn, "swap", "rev", call(Point2D{3.0, 4.0}, kO));
}

void three_point(const char* fn, auto call) {
    PC pcs[8];
    load_p(pcs);
    const char* args[3] = {"pt", "a", "b"};
    for (int slot = 0; slot < 3; ++slot) {
        for (const PC& c : pcs) {
            Point2D p[3] = {Point2D{0.5, 1.0}, kO, kU};
            p[slot] = c.p;
            pp(fn, args[slot], c.n, call(p[0], p[1], p[2]));
        }
    }
    pp(fn, "swap", "ab", call(Point2D{0.5, 1.0}, kO, kU));
    pp(fn, "swap", "ba", call(Point2D{0.5, 1.0}, kU, kO));
}

void three_dist(const char* fn, auto call) {
    PC pcs[8];
    load_p(pcs);
    const char* args[3] = {"pt", "a", "b"};
    for (int slot = 0; slot < 3; ++slot) {
        for (const PC& c : pcs) {
            Point2D p[3] = {Point2D{0.5, 1.0}, kO, kU};
            p[slot] = c.p;
            pd(fn, args[slot], c.n, call(p[0], p[1], p[2]));
        }
    }
    pd(fn, "swap", "ab", call(Point2D{0.5, 1.0}, kO, kU));
    pd(fn, "swap", "ba", call(Point2D{0.5, 1.0}, kU, kO));
}

void four_bool(const char* fn, auto call) {
    PC pcs[8];
    load_p(pcs);
    const Point2D base[4] = {kO, kX, kV, Point2D{1.0, 0.0}};
    const char* args[4] = {"p1", "p2", "p3", "p4"};
    for (int slot = 0; slot < 4; ++slot) {
        for (const PC& c : pcs) {
            Point2D p[4] = {base[0], base[1], base[2], base[3]};
            p[slot] = c.p;
            Point2D out{7.25, -7.25};
            const int ok = call(p[0], p[1], p[2], p[3], out) ? 1 : 0;
            std::printf("%s %s %s b %d %.17g %.17g %d\n", fn, args[slot], c.n, ok, out.x, out.y, finp(out));
        }
    }
    Point2D out{7.25, -7.25};
    const int ok = call(base[0], base[1], base[2], base[3], out) ? 1 : 0;
    Point2D rev{7.25, -7.25};
    const int okr = call(base[1], base[0], base[3], base[2], rev) ? 1 : 0;
    std::printf("%s swap swap b %d %.17g %.17g %d %.17g %.17g\n", fn, ok, out.x, out.y, okr, rev.x, rev.y);
}

void four_flag(const char* fn, auto call) {
    PC pcs[8];
    load_p(pcs);
    const Point2D base[4] = {kO, Point2D{10.0, 0.0}, Point2D{4.0, 0.0}, Point2D{12.0, 0.0}};
    const char* args[4] = {"p1", "p2", "p3", "p4"};
    for (int slot = 0; slot < 4; ++slot) {
        for (const PC& c : pcs) {
            Point2D p[4] = {base[0], base[1], base[2], base[3]};
            p[slot] = c.p;
            pb(fn, args[slot], c.n, call(p[0], p[1], p[2], p[3]) ? 1 : 0);
        }
    }
    pb(fn, "swap", "fwd", call(base[0], base[1], base[2], base[3]) ? 1 : 0);
    pb(fn, "swap", "rev", call(base[2], base[3], base[0], base[1]) ? 1 : 0);
}

void bulge_point(auto on_point, auto on_bulge) {
    PC pcs[8];
    load_p(pcs);
    DC dcs[9];
    load_d(dcs);
    for (const PC& c : pcs) {
        on_point("p1", c.n, c.p, kU, 1.0);
    }
    for (const PC& c : pcs) {
        on_point("p2", c.n, kO, c.p, 1.0);
    }
    for (const DC& c : dcs) {
        on_bulge("bulge", c.n, kO, kU, c.v);
    }
    on_point("swap", "fwd", kO, kU, 1.0);
    on_point("swap", "rev", kU, kO, 1.0);
    on_bulge("bulge", "neg1", kO, kU, -1.0);
}

void emit_kind(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    pb("bulge_kind", arg, cls, static_cast<int>(Geometry::bulge_kind(a, b, g)));
    pb("is_arc_bulge", arg, cls, Geometry::is_arc_bulge(a, b, g) ? 1 : 0);
}

void emit_mid(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    pp("bulge_midpoint", arg, cls, Geometry::bulge_midpoint(a, b, g));
}

void emit_len(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    pd("bulge_segment_length", arg, cls, Geometry::bulge_segment_length(a, b, g));
}

void emit_area(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    pd("bulge_segment_area", arg, cls, Geometry::bulge_segment_area(a, b, g));
}

void emit_bounds(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    const Bounds2D box = Geometry::arc_segment_bounds(a, b, g);
    std::printf("arc_segment_bounds %s %s b %d %.17g %.17g %.17g %.17g %d\n", arg, cls, box.is_empty() ? 1 : 0,
                box.min_pt.x, box.min_pt.y, box.max_pt.x, box.max_pt.y, finp(box.min_pt) && finp(box.max_pt));
}

void emit_barc(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    BulgeArc arc;
    arc.center = {7.25, -7.25};
    arc.radius = 7.25;
    const int ok = Geometry::bulge_arc(a, b, g, arc) ? 1 : 0;
    std::printf("bulge_arc %s %s b %d %.17g %.17g %.17g %d\n", arg, cls, ok, arc.center.x, arc.center.y, arc.radius,
                find(arc.radius) && finp(arc.center));
}

void emit_b2a(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
    Point2D c{7.25, -7.25};
    double r = 7.25;
    double a0 = 7.25;
    double a1 = -7.25;
    const int ok = Geometry::bulge_to_arc(a, b, g, c, r, a0, a1) ? 1 : 0;
    std::printf("bulge_to_arc %s %s b %d %.17g %.17g %.17g %.17g %.17g %d\n", arg, cls, ok, c.x, c.y, r, a0, a1,
                finp(c) && find(r) && find(a0) && find(a1));
}

void emit_tess(const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g, double err) {
    const std::vector<Point2D> pts = Geometry::tessellate_bulge(a, b, g, err);
    const int ends = (!pts.empty() && pts.front().exact_equal(a) && pts.back().exact_equal(b)) ? 1 : 0;
    std::printf("tessellate_bulge %s %s n %zu %d\n", arg, cls, pts.size(), ends);
}

}  // namespace

int main() {
    point_pair_d("distance", [](const Point2D& a, const Point2D& b) { return Geometry::distance(a, b); });
    three_point("closest_point_on_segment", [](const Point2D& p, const Point2D& a, const Point2D& b) {
        return Geometry::closest_point_on_segment(p, a, b);
    });
    three_dist("distance_to_segment", [](const Point2D& p, const Point2D& a, const Point2D& b) {
        return Geometry::distance_to_segment(p, a, b);
    });
    four_bool("intersect_lines", [](const Point2D& a, const Point2D& b, const Point2D& c, const Point2D& d, Point2D& o) {
        return Geometry::intersect_lines(a, b, c, d, o);
    });
    four_bool("intersect_segments", [](const Point2D& a, const Point2D& b, const Point2D& c, const Point2D& d, Point2D& o) {
        return Geometry::intersect_segments(a, b, c, d, o);
    });
    four_flag("segments_overlap", [](const Point2D& a, const Point2D& b, const Point2D& c, const Point2D& d) {
        return Geometry::segments_overlap(a, b, c, d);
    });

    PC pcs[8];
    load_p(pcs);
    DC dcs[9];
    load_d(dcs);
    Bounds2D unit(kO, kX);
    for (const PC& c : pcs) {
        const auto r = Geometry::clip_line_to_box(c.p, Point2D{2.0, 0.5}, unit);
        std::printf("clip_line_to_box p1 %s b %d %.17g %.17g %.17g %.17g %d\n", c.n, r.intersects ? 1 : 0, r.enter.x,
                    r.enter.y, r.exit.x, r.exit.y, finp(r.enter) && finp(r.exit));
    }
    for (const PC& c : pcs) {
        const auto r = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, c.p, unit);
        std::printf("clip_line_to_box p2 %s b %d %.17g %.17g %.17g %.17g %d\n", c.n, r.intersects ? 1 : 0, r.enter.x,
                    r.enter.y, r.exit.x, r.exit.y, finp(r.enter) && finp(r.exit));
    }
    const auto clip_fwd = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, unit);
    const auto clip_rev = Geometry::clip_line_to_box(Point2D{2.0, 0.5}, Point2D{-1.0, 0.5}, unit);
    std::printf("clip_line_to_box swap fwd b %d %.17g %.17g\n", clip_fwd.intersects ? 1 : 0, clip_fwd.enter.x, clip_fwd.exit.x);
    std::printf("clip_line_to_box swap rev b %d %.17g %.17g\n", clip_rev.intersects ? 1 : 0, clip_rev.enter.x, clip_rev.exit.x);
    Bounds2D nbox;
    nbox.empty = false;
    nbox.min_pt = kO;
    nbox.max_pt = {qnan(), 1.0};
    const auto cnan = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, nbox);
    std::printf("clip_line_to_box box nan b %d %.17g %.17g %d\n", cnan.intersects ? 1 : 0, cnan.exit.x, cnan.exit.y,
                finp(cnan.enter) && finp(cnan.exit));
    nbox.max_pt = {pinf(), 1.0};
    const auto cpi = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, nbox);
    std::printf("clip_line_to_box box pinf b %d %.17g %.17g %d\n", cpi.intersects ? 1 : 0, cpi.exit.x, cpi.exit.y, finp(cpi.exit));
    nbox.max_pt = {1.0, ninf()};
    const auto cni = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, nbox);
    std::printf("clip_line_to_box box ninf b %d %.17g %.17g %d\n", cni.intersects ? 1 : 0, cni.enter.x, cni.enter.y, finp(cni.enter));
    Bounds2D zbox(kO, kO);
    const auto cz = Geometry::clip_line_to_box(Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}, zbox);
    std::printf("clip_line_to_box box p0 b %d %.17g %.17g\n", cz.intersects ? 1 : 0, cz.enter.x, cz.exit.x);
    Bounds2D negb(Point2D{-2.0, -2.0}, Point2D{-0.5, 1.0});
    const auto cneg = Geometry::clip_line_to_box(Point2D{-3.0, 0.0}, Point2D{0.0, 0.0}, negb);
    std::printf("clip_line_to_box box neg b %d %.17g %.17g\n", cneg.intersects ? 1 : 0, cneg.enter.x, cneg.exit.x);
    Bounds2D sw(kX, kO);
    const auto csw = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, sw);
    std::printf("clip_line_to_box box swap b %d %.17g %.17g\n", csw.intersects ? 1 : 0, csw.enter.x, csw.exit.x);
    Bounds2D big(kO, Point2D{1e8, 1e8});
    const auto cmax = Geometry::clip_line_to_box(kO, Point2D{1e8, 0.5}, big);
    std::printf("clip_line_to_box box max b %d %.17g %.17g\n", cmax.intersects ? 1 : 0, cmax.enter.x, cmax.exit.x);
    Bounds2D tiny(kO, Point2D{1e-9, 1e-9});
    const auto csub = Geometry::clip_line_to_box(Point2D{-1.0, 0.0}, kU, tiny);
    std::printf("clip_line_to_box box sub b %d %.17g %.17g\n", csub.intersects ? 1 : 0, csub.enter.x, csub.exit.x);
    const auto cempty = Geometry::clip_line_to_box(kO, kU, Bounds2D{});
    std::printf("clip_line_to_box box empty b %d\n", cempty.intersects ? 1 : 0);

    for (const PC& c : pcs) {
        const auto r = Geometry::extend_segment(c.p, kU, 1.0, 1.0);
        std::printf("extend_segment p1 %s p %.17g %.17g %.17g %.17g %d\n", c.n, r.first.x, r.first.y, r.second.x, r.second.y,
                    finp(r.first) && finp(r.second));
    }
    for (const PC& c : pcs) {
        const auto r = Geometry::extend_segment(kO, c.p, 1.0, 1.0);
        std::printf("extend_segment p2 %s p %.17g %.17g %.17g %.17g %d\n", c.n, r.first.x, r.first.y, r.second.x, r.second.y,
                    finp(r.first) && finp(r.second));
    }
    for (const DC& c : dcs) {
        const auto r = Geometry::extend_segment(kO, kU, c.v, 0.0);
        std::printf("extend_segment d1 %s p %.17g %.17g %d\n", c.n, r.first.x, r.first.y, finp(r.first));
    }
    for (const DC& c : dcs) {
        const auto r = Geometry::extend_segment(kO, kU, 0.0, c.v);
        std::printf("extend_segment d2 %s p %.17g %.17g %d\n", c.n, r.second.x, r.second.y, finp(r.second));
    }
    const auto es = Geometry::extend_segment(kO, kU, 1.0, 2.0);
    const auto er = Geometry::extend_segment(kU, kO, 1.0, 2.0);
    std::printf("extend_segment swap fwd p %.17g %.17g\n", es.first.x, es.second.x);
    std::printf("extend_segment swap rev p %.17g %.17g\n", er.first.x, er.second.x);

    for (const PC& c : pcs) {
        pd("angle", "from", c.n, Geometry::angle(c.p, kU));
    }
    for (const PC& c : pcs) {
        pd("angle", "to", c.n, Geometry::angle(kO, c.p));
    }
    pd("angle", "swap", "fwd", Geometry::angle(kO, kV));
    pd("angle", "swap", "rev", Geometry::angle(kV, kO));
    for (const DC& c : dcs) {
        pd("normalize_angle", "rad", c.n, Geometry::normalize_angle(c.v));
    }
    for (const DC& c : dcs) {
        pd("deg_to_rad", "deg", c.n, Geometry::deg_to_rad(c.v));
        pd("rad_to_deg", "rad", c.n, Geometry::rad_to_deg(c.v));
    }

    const Point2D tri[3] = {kO, Point2D{4.0, 0.0}, Point2D{0.0, 3.0}};
    pd("signed_area", "pts", "n3", Geometry::signed_area(tri));
    pd("signed_area", "pts", "empty", Geometry::signed_area({}));
    const Point2D one[1] = {kU};
    pd("signed_area", "pts", "one", Geometry::signed_area(one));
    const Point2D two[2] = {kO, kU};
    pd("signed_area", "pts", "two", Geometry::signed_area(two));
    for (const PC& c : pcs) {
        const Point2D t[3] = {kO, Point2D{4.0, 0.0}, c.p};
        pd("signed_area", "pts", c.n, Geometry::signed_area(t));
    }
    const Point2D cw[4] = {kO, kV, kX, kU};
    pd("signed_area", "pts", "cw", Geometry::signed_area(cw));

    const std::vector<Point2D> ring{kO, kU, kX, kV};
    const std::vector<double> ins{0.1, 0.1, 0.1, 0.1};
    auto emit_off = [](const char* arg, const char* cls, const std::vector<Point2D>& poly, const std::vector<double>& in) {
        const auto r = Geometry::offset_polygon_variable(poly, in);
        const double x = r.empty() ? 0.0 : r[0].x;
        const double y = r.empty() ? 0.0 : r[0].y;
        std::printf("offset_polygon_variable %s %s n %zu %.17g %.17g %d\n", arg, cls, r.size(), x, y,
                    r.empty() ? 1 : finp(r[0]));
    };
    emit_off("polygon", "empty", {}, ins);
    emit_off("polygon", "one", {kO}, ins);
    emit_off("polygon", "two", {kO, kU}, ins);
    emit_off("polygon", "n3", {kO, kU, kV}, std::vector<double>{0.1, 0.1, 0.1});
    emit_off("polygon", "n4", ring, ins);
    emit_off("insets", "short", ring, std::vector<double>{0.1, 0.1});
    emit_off("insets", "exact", ring, ins);
    emit_off("insets", "extra", ring, std::vector<double>{0.1, 0.1, 0.1, 0.1, 0.5});
    std::vector<Point2D> nr = ring;
    nr[0] = Point2D{qnan(), 0.0};
    emit_off("polygon", "nan", nr, ins);
    nr[0] = Point2D{pinf(), 0.0};
    emit_off("polygon", "pinf", nr, ins);
    nr[0] = Point2D{ninf(), 0.0};
    emit_off("polygon", "ninf", nr, ins);
    emit_off("insets", "nan", ring, std::vector<double>{qnan(), 0.1, 0.1, 0.1});
    emit_off("insets", "neg", ring, std::vector<double>{-0.1, -0.1, -0.1, -0.1});
    emit_off("insets", "pos", ring, ins);
    emit_off("insets", "p0", ring, std::vector<double>{0.0, 0.0, 0.0, 0.0});
    emit_off("polygon", "max", {Point2D{1e8, 1e8}, Point2D{1e8 + 1.0, 1e8}, Point2D{1e8 + 1.0, 1e8 + 1.0}},
             std::vector<double>{0.1, 0.1, 0.1});
    emit_off("polygon", "sub", {kO, Point2D{1e-9, 0.0}, Point2D{0.0, 1e-9}}, std::vector<double>{1e-12, 1e-12, 1e-12});

    auto emit_cc = [](const char* arg, const char* cls, const Point2D& c1, double r1, const Point2D& c2, double r2) {
        Point2D i1{7.25, -7.25};
        Point2D i2{8.25, -8.25};
        int n = 9;
        const int ok = Geometry::intersect_circle_circle(c1, r1, c2, r2, i1, i2, n) ? 1 : 0;
        std::printf("intersect_circle_circle %s %s b %d %d %.17g %.17g %d\n", arg, cls, ok, n, i1.x, i1.y, finp(i1));
    };
    for (const PC& c : pcs) {
        emit_cc("c1", c.n, c.p, 1.0, kU, 1.0);
    }
    for (const PC& c : pcs) {
        emit_cc("c2", c.n, kO, 1.0, c.p, 1.0);
    }
    for (const DC& c : dcs) {
        emit_cc("r1", c.n, kO, c.v, kU, 1.0);
    }
    for (const DC& c : dcs) {
        emit_cc("r2", c.n, kO, 1.0, kU, c.v);
    }
    emit_cc("swap", "fwd", kO, 1.0, kU, 1.0);
    emit_cc("swap", "rev", kU, 1.0, kO, 1.0);

    auto emit_lc = [](const char* arg, const char* cls, const Point2D& a, const Point2D& b, const Point2D& c, double r) {
        Point2D i1{7.25, -7.25};
        Point2D i2{8.25, -8.25};
        int n = 9;
        const int ok = Geometry::intersect_line_circle(a, b, c, r, i1, i2, n) ? 1 : 0;
        std::printf("intersect_line_circle %s %s b %d %d %.17g %.17g %d\n", arg, cls, ok, n, i1.x, i1.y, finp(i1));
    };
    for (const PC& c : pcs) {
        emit_lc("p1", c.n, c.p, Point2D{2.0, 0.0}, kO, 1.0);
    }
    for (const PC& c : pcs) {
        emit_lc("p2", c.n, Point2D{-2.0, 0.0}, c.p, kO, 1.0);
    }
    for (const PC& c : pcs) {
        emit_lc("center", c.n, Point2D{-2.0, 0.0}, Point2D{2.0, 0.0}, c.p, 1.0);
    }
    for (const DC& c : dcs) {
        emit_lc("radius", c.n, Point2D{-2.0, 0.0}, Point2D{2.0, 0.0}, kO, c.v);
    }
    emit_lc("swap", "fwd", Point2D{-2.0, 0.0}, Point2D{2.0, 0.0}, kO, 1.0);
    emit_lc("swap", "rev", Point2D{2.0, 0.0}, Point2D{-2.0, 0.0}, kO, 1.0);

    auto emit_la = [](const char* arg, const char* cls, const Point2D& a, const Point2D& b, const Point2D& c, double r,
                       double s, double e) {
        Point2D i1{7.25, -7.25};
        Point2D i2{8.25, -8.25};
        int n = 9;
        const int ok = Geometry::intersect_line_arc(a, b, c, r, s, e, i1, i2, n) ? 1 : 0;
        std::printf("intersect_line_arc %s %s b %d %d %.17g %.17g %d\n", arg, cls, ok, n, i1.x, i1.y, finp(i1));
    };
    for (const PC& c : pcs) {
        emit_la("p1", c.n, c.p, Point2D{2.0, 0.5}, kO, 1.0, 0.0, 3.141592653589793);
    }
    for (const DC& c : dcs) {
        emit_la("radius", c.n, Point2D{-2.0, 0.5}, Point2D{2.0, 0.5}, kO, c.v, 0.0, 3.141592653589793);
        emit_la("start", c.n, Point2D{-2.0, 0.5}, Point2D{2.0, 0.5}, kO, 1.0, c.v, 3.141592653589793);
        emit_la("end", c.n, Point2D{-2.0, 0.5}, Point2D{2.0, 0.5}, kO, 1.0, 0.0, c.v);
    }
    emit_la("swap", "fwd", Point2D{-2.0, 0.5}, Point2D{2.0, 0.5}, kO, 1.0, 0.0, 1.0);
    emit_la("swap", "revang", Point2D{-2.0, 0.5}, Point2D{2.0, 0.5}, kO, 1.0, 1.0, 0.0);

    for (const DC& c : dcs) {
        pb("is_angle_on_arc", "angle", c.n, Geometry::is_angle_on_arc(c.v, 0.0, 1.5707963267948966) ? 1 : 0);
        pb("is_angle_on_arc", "start", c.n, Geometry::is_angle_on_arc(0.7, c.v, 2.0) ? 1 : 0);
        pb("is_angle_on_arc", "end", c.n, Geometry::is_angle_on_arc(0.7, 0.0, c.v) ? 1 : 0);
    }
    pb("is_angle_on_arc", "swap", "fwd", Geometry::is_angle_on_arc(0.5, 0.0, 1.0) ? 1 : 0);
    pb("is_angle_on_arc", "swap", "rev", Geometry::is_angle_on_arc(0.5, 1.0, 0.0) ? 1 : 0);

    bulge_point(
                [](const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
                    emit_kind(arg, cls, a, b, g);
                    emit_mid(arg, cls, a, b, g);
                    emit_len(arg, cls, a, b, g);
                    emit_area(arg, cls, a, b, g);
                    emit_bounds(arg, cls, a, b, g);
                    emit_barc(arg, cls, a, b, g);
                    emit_b2a(arg, cls, a, b, g);
                    emit_tess(arg, cls, a, b, g, 0.01);
                },
                [](const char* arg, const char* cls, const Point2D& a, const Point2D& b, double g) {
                    emit_kind(arg, cls, a, b, g);
                    emit_mid(arg, cls, a, b, g);
                    emit_len(arg, cls, a, b, g);
                    emit_area(arg, cls, a, b, g);
                    emit_bounds(arg, cls, a, b, g);
                    emit_barc(arg, cls, a, b, g);
                    emit_b2a(arg, cls, a, b, g);
                    emit_tess(arg, cls, a, b, g, 0.01);
                });
    for (const DC& c : dcs) {
        emit_tess("err", c.n, kO, kU, 1.0, c.v);
    }

    const Point2D ring3[3] = {kO, kU, kV};
    const double zb[3] = {0.0, 0.0, 0.0};
    const double ob[3] = {1.0, 0.0, 0.0};
    pd("bulge_ring_signed_area", "pts", "empty", Geometry::bulge_ring_signed_area({}, {}));
    pd("bulge_ring_signed_area", "pts", "one", Geometry::bulge_ring_signed_area(one, zb));
    pd("bulge_ring_signed_area", "pts", "two", Geometry::bulge_ring_signed_area(two, zb));
    pd("bulge_ring_signed_area", "pts", "n3", Geometry::bulge_ring_signed_area(ring3, zb));
    pd("bulge_ring_signed_area", "bulges", "arc", Geometry::bulge_ring_signed_area(ring3, ob));
    pd("bulge_ring_signed_area", "bulges", "short", Geometry::bulge_ring_signed_area(ring3, std::vector<double>{1.0}));
    pd("bulge_ring_signed_area", "bulges", "extra",
       Geometry::bulge_ring_signed_area(ring3, std::vector<double>{0.0, 0.0, 0.0, 1.0}));
    pd("bulge_ring_signed_area", "bulges", "neg", Geometry::bulge_ring_signed_area(ring3, std::vector<double>{-1.0, 0.0, 0.0}));
    for (const DC& c : dcs) {
        pd("bulge_ring_signed_area", "bulges", c.n, Geometry::bulge_ring_signed_area(ring3, std::vector<double>{c.v, 0.0, 0.0}));
    }

    const std::vector<Point2D> poly{kO, Point2D{2.0, 0.0}, Point2D{2.0, 2.0}};
    const std::vector<double> bul{1.0, 0.0};
    auto emit_poly = [](const char* arg, const char* cls, const std::vector<Point2D>& p, const std::vector<double>& b,
                        int closed, double err) {
        const auto r = Geometry::tessellate_polyline(p, b, closed != 0, err);
        std::printf("tessellate_polyline %s %s n %zu %d\n", arg, cls, r.size(),
                    (r.size() >= 2 && r.front().exact_equal(r.back())) ? 1 : 0);
    };
    emit_poly("pts", "empty", {}, bul, 0, 0.01);
    emit_poly("pts", "one", {kO}, bul, 0, 0.01);
    emit_poly("pts", "two", {kO, Point2D{2.0, 0.0}}, std::vector<double>{1.0}, 0, 0.01);
    emit_poly("pts", "n3", poly, bul, 0, 0.01);
    emit_poly("closed", "false", poly, bul, 0, 0.01);
    emit_poly("closed", "true", poly, bul, 1, 0.01);
    emit_poly("bulges", "empty", poly, {}, 0, 0.01);
    emit_poly("bulges", "neg", poly, std::vector<double>{-1.0, 0.0}, 0, 0.01);
    emit_poly("err", "sub", poly, bul, 0, 1e-9);
    emit_poly("err", "neg", poly, bul, 0, -0.01);

    const double qb = vol(-(std::sqrt(2.0) - 1.0));
    pd("quarter", "bulge", "val", qb);
    BulgeArc qarc;
    pb("quarter", "arc", "ok", Geometry::bulge_arc(kO, kU, qb, qarc) ? 1 : 0);
    pp("quarter", "mid", "p", qarc.midpoint);
    Point2D qc{7.25, -7.25};
    double qr = 7.25, qa0 = 7.25, qa1 = -7.25;
    pb("quarter", "b2a", "ok", Geometry::bulge_to_arc(kO, kU, qb, qc, qr, qa0, qa1) ? 1 : 0);
    pd("quarter", "a0", "d", qa0);
    pd("quarter", "a1", "d", qa1);
    const double qang = nscad::kernel::math::atan2(qarc.midpoint.y - qarc.center.y, qarc.midpoint.x - qarc.center.x);
    pd("quarter", "midang", "d", qang);
    pb("quarter", "onmid", "b", Geometry::is_angle_on_arc(qang, qa0, qa1) ? 1 : 0);
    return 0;
}
