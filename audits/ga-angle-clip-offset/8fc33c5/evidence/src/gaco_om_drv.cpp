// Independent oracle-math probe for ga-angle-clip-offset F01-F06.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::MAX_COORDINATE;
using nscad::kernel::PI;
using nscad::kernel::Point2D;
using nscad::kernel::TWO_PI;

namespace {

double V(double x) {
    volatile double t = x;
    return t;
}

Point2D P(double x, double y) { return Point2D{V(x), V(y)}; }

void putd(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
    } else if (std::isinf(v)) {
        std::printf(" %s=%sinf", key, std::signbit(v) ? "-" : "+");
    } else {
        std::printf(" %s=%.17g", key, v);
    }
}

void puti(const char* key, int v) { std::printf(" %s=%d", key, v); }

void putn(const char* key, std::size_t v) {
    std::printf(" %s=%zu", key, v);
}

double area_of(const std::vector<Point2D>& pts) {
    return Geometry::signed_area(std::span<const Point2D>(pts.data(), pts.size()));
}

}  // namespace

int main() {
    const double dmax = std::numeric_limits<double>::max();

    // F01 signed_area: 1/2 * sum_i (x_i * y_{i+1} - x_{i+1} * y_i)
    {
        const std::vector<Point2D> rect{P(0.0, 0.0), P(2.0, 0.0), P(2.0, 5.0), P(0.0, 5.0)};
        const std::vector<Point2D> cw{P(0.0, 0.0), P(0.0, 5.0), P(2.0, 5.0), P(2.0, 0.0)};
        const std::vector<Point2D> tri{P(1.0, 1.0), P(5.0, 1.0), P(1.0, 4.0)};
        const std::vector<Point2D> env{P(0.0, 0.0), P(V(MAX_COORDINATE), 0.0),
                                       P(V(MAX_COORDINATE), V(MAX_COORDINATE)),
                                       P(0.0, V(MAX_COORDINATE))};
        const std::vector<Point2D> two{P(0.0, 0.0), P(1.0, 0.0)};
        std::printf("F01");
        putd("rect", area_of(rect));
        putd("cw", area_of(cw));
        putd("tri", area_of(tri));
        putd("env", area_of(env));
        putd("n2", area_of(two));
        std::printf("\n");
    }

    // F02 angle: atan2(to.y - from.y, to.x - from.x)
    {
        const Point2D o = P(0.0, 0.0);
        std::printf("F02");
        putd("east", Geometry::angle(o, P(2.0, 0.0)));
        putd("north", Geometry::angle(o, P(0.0, 3.0)));
        putd("west", Geometry::angle(o, P(-4.0, 0.0)));
        putd("south", Geometry::angle(o, P(0.0, -5.0)));
        putd("ne", Geometry::angle(o, P(2.0, 2.0)));
        putd("shift", Geometry::angle(P(2.0, 3.0), P(5.0, 7.0)));
        putd("coincide", Geometry::angle(P(1.0, 1.0), P(1.0, 1.0)));
        std::printf("\n");
    }

    // F03 normalize_angle: remainder into [0, 2*pi)
    {
        std::printf("F03");
        putd("zero", Geometry::normalize_angle(V(0.0)));
        putd("pi", Geometry::normalize_angle(V(PI)));
        putd("neg_half", Geometry::normalize_angle(V(-0.5 * PI)));
        putd("three_pi", Geometry::normalize_angle(V(3.0 * PI)));
        putd("two_pi", Geometry::normalize_angle(V(TWO_PI)));
        putd("neg_two_pi", Geometry::normalize_angle(V(-TWO_PI)));
        putd("large", Geometry::normalize_angle(V(1.0e7)));
        std::printf("\n");
    }

    // F04 clip_line_to_box: segment clip against an axis-aligned box
    {
        const Bounds2D box(P(1.0, 1.0), P(4.0, 3.0));
        const Geometry::ClipLineResult inside =
            Geometry::clip_line_to_box(P(1.5, 1.5), P(3.5, 2.5), box);
        const Geometry::ClipLineResult horiz =
            Geometry::clip_line_to_box(P(0.0, 2.0), P(5.0, 2.0), box);
        const Geometry::ClipLineResult diag =
            Geometry::clip_line_to_box(P(0.0, 0.0), P(5.0, 5.0), box);
        const Geometry::ClipLineResult miss =
            Geometry::clip_line_to_box(P(5.0, 5.0), P(6.0, 6.0), box);
        const Bounds2D unit(P(-1.0, -1.0), P(1.0, 1.0));
        const Geometry::ClipLineResult huge =
            Geometry::clip_line_to_box(P(-dmax, 0.0), P(dmax, 0.0), unit);
        std::printf("F04");
        puti("in_hit", inside.intersects ? 1 : 0);
        putd("in_ex", inside.enter.x);
        putd("in_ey", inside.enter.y);
        putd("in_xx", inside.exit.x);
        putd("in_xy", inside.exit.y);
        puti("hz_hit", horiz.intersects ? 1 : 0);
        putd("hz_ex", horiz.enter.x);
        putd("hz_ey", horiz.enter.y);
        putd("hz_xx", horiz.exit.x);
        putd("hz_xy", horiz.exit.y);
        puti("dg_hit", diag.intersects ? 1 : 0);
        putd("dg_ex", diag.enter.x);
        putd("dg_ey", diag.enter.y);
        putd("dg_xx", diag.exit.x);
        putd("dg_xy", diag.exit.y);
        puti("ms_hit", miss.intersects ? 1 : 0);
        puti("hg_hit", huge.intersects ? 1 : 0);
        putd("hg_ex", huge.enter.x);
        putd("hg_ey", huge.enter.y);
        putd("hg_xx", huge.exit.x);
        putd("hg_xy", huge.exit.y);
        std::printf("\n");
    }

    // F05 extend_segment: p1 - d1 * u, p2 + d2 * u, u = unit(p2-p1)
    {
        const auto axis = Geometry::extend_segment(P(1.0, 1.0), P(5.0, 1.0), V(2.0), V(3.0));
        const auto tri = Geometry::extend_segment(P(0.0, 0.0), P(5.0, 12.0), V(13.0), V(26.0));
        const auto deg = Geometry::extend_segment(P(2.0, 3.0), P(2.0, 3.0), V(1.0), V(1.0));
        const auto huge = Geometry::extend_segment(P(0.0, 0.0), P(dmax, 0.0), V(1.0), V(1.0));
        std::printf("F05");
        putd("ax1x", axis.first.x);
        putd("ax1y", axis.first.y);
        putd("ax2x", axis.second.x);
        putd("ax2y", axis.second.y);
        putd("t1x", tri.first.x);
        putd("t1y", tri.first.y);
        putd("t2x", tri.second.x);
        putd("t2y", tri.second.y);
        putd("dg1x", deg.first.x);
        putd("dg1y", deg.first.y);
        putd("dg2x", deg.second.x);
        putd("dg2y", deg.second.y);
        putd("hg1x", huge.first.x);
        putd("hg1y", huge.first.y);
        putd("hg2x", huge.second.x);
        putd("hg2y", huge.second.y);
        std::printf("\n");
    }

    // F06 offset_polygon_variable: per-edge miter of a closed ring
    {
        const std::vector<Point2D> rect{P(0.0, 0.0), P(4.0, 0.0), P(4.0, 2.0), P(0.0, 2.0)};
        const double in4[4] = {V(0.5), V(0.5), V(0.5), V(0.5)};
        const double out4[4] = {V(-0.5), V(-0.5), V(-0.5), V(-0.5)};
        const double var4[4] = {V(0.25), V(0.5), V(0.75), V(0.4)};
        const std::vector<Point2D> inn =
            Geometry::offset_polygon_variable(rect, std::span<const double>(in4, 4));
        const std::vector<Point2D> out =
            Geometry::offset_polygon_variable(rect, std::span<const double>(out4, 4));
        const std::vector<Point2D> var =
            Geometry::offset_polygon_variable(rect, std::span<const double>(var4, 4));
        std::printf("F06");
        putn("in_n", inn.size());
        for (std::size_t i = 0; i < inn.size(); ++i) {
            char kx[16];
            char ky[16];
            std::snprintf(kx, sizeof(kx), "in%zu_x", i);
            std::snprintf(ky, sizeof(ky), "in%zu_y", i);
            putd(kx, inn[i].x);
            putd(ky, inn[i].y);
        }
        putn("out_n", out.size());
        for (std::size_t i = 0; i < out.size(); ++i) {
            char kx[16];
            char ky[16];
            std::snprintf(kx, sizeof(kx), "out%zu_x", i);
            std::snprintf(ky, sizeof(ky), "out%zu_y", i);
            putd(kx, out[i].x);
            putd(ky, out[i].y);
        }
        putn("var_n", var.size());
        for (std::size_t i = 0; i < var.size(); ++i) {
            char kx[16];
            char ky[16];
            std::snprintf(kx, sizeof(kx), "var%zu_x", i);
            std::snprintf(ky, sizeof(ky), "var%zu_y", i);
            putd(kx, var[i].x);
            putd(ky, var[i].y);
        }
        std::printf("\n");
    }

    return 0;
}
