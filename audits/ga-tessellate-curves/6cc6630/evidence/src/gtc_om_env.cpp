// Envelope oracle-math probe: semicircle of radius 1e8 and line-circle hits.
#include "geometry/Geometry.cpp"

#include <cmath>
#include <cstdio>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::ChordFrame;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::chord_frame;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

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

}  // namespace

int main() {
    const double R = vol(MAX_COORDINATE);
    const Point2D p1 = pt(-R, 0.0);
    const Point2D p2 = pt(R, 0.0);
    const double bulge = vol(1.0);

    BulgeArc arc{};
    const bool ok = Geometry::bulge_arc(p1, p2, bulge, arc);
    std::printf("env_ok=%d radius=", ok ? 1 : 0);
    print_num(arc.radius);
    std::printf(" cx=");
    print_num(arc.center.x);
    std::printf(" cy=");
    print_num(arc.center.y);
    std::printf(" mx=");
    print_num(arc.midpoint.x);
    std::printf(" my=");
    print_num(arc.midpoint.y);
    std::printf("\n");

    const ChordFrame f = chord_frame(p1, p2, bulge, arc);
    const Point2D mid = f.at(0.0);
    std::printf("env_cf r=");
    print_num(f.r);
    std::printf(" s=");
    print_num(f.s);
    std::printf(" mid_x=");
    print_num(f.mid.x);
    std::printf(" mid_y=");
    print_num(f.mid.y);
    std::printf(" at0_x=");
    print_num(mid.x);
    std::printf(" at0_y=");
    print_num(mid.y);
    std::printf("\n");

    const auto bb = Geometry::arc_segment_bounds(p1, p2, bulge);
    std::printf("env_bb min_x=");
    print_num(bb.min_pt.x);
    std::printf(" min_y=");
    print_num(bb.min_pt.y);
    std::printf(" max_x=");
    print_num(bb.max_pt.x);
    std::printf(" max_y=");
    print_num(bb.max_pt.y);
    std::printf("\n");

    const std::vector<Point2D> tb =
        Geometry::tessellate_bulge(p1, p2, bulge, vol(0.01));
    std::printf("env_tb_n=%zu first_x=", tb.size());
    print_num(tb.front().x);
    std::printf(" first_y=");
    print_num(tb.front().y);
    std::printf(" last_x=");
    print_num(tb.back().x);
    std::printf(" last_y=");
    print_num(tb.back().y);
    std::printf("\n");
    double max_abs = 0.0;
    for (std::size_t i = 0; i < tb.size(); ++i) {
        const double d = Geometry::distance(tb[i], arc.center);
        const double err = std::abs(d - arc.radius);
        if (err > max_abs) {
            max_abs = err;
        }
    }
    std::printf("env_tb_max_abs_dr=");
    print_num(max_abs);
    const Point2D sample = tb[tb.size() / 2];
    std::printf(" env_tb_mid_x=");
    print_num(sample.x);
    std::printf(" env_tb_mid_y=");
    print_num(sample.y);
    std::printf(" env_tb_mid_d=");
    print_num(Geometry::distance(sample, arc.center));
    std::printf("\n");

    Point2D i1{};
    Point2D i2{};
    int count = 0;
    const bool lc = Geometry::intersect_line_circle(
        pt(-R, 0.0), pt(R, 0.0), pt(0.0, 0.0), R, i1, i2, count);
    std::printf("env_lc ok=%d count=%d i1_x=", lc ? 1 : 0, count);
    print_num(i1.x);
    std::printf(" i1_y=");
    print_num(i1.y);
    std::printf(" i2_x=");
    print_num(i2.x);
    std::printf(" i2_y=");
    print_num(i2.y);
    std::printf("\n");

    Point2D c1{};
    Point2D c2{};
    int cc = 0;
    const bool cok = Geometry::intersect_circle_circle(
        pt(0.0, 0.0), R, pt(R, 0.0), R, c1, c2, cc);
    std::printf("env_cc ok=%d count=%d c1_x=", cok ? 1 : 0, cc);
    print_num(c1.x);
    std::printf(" c1_y=");
    print_num(c1.y);
    std::printf(" c2_x=");
    print_num(c2.x);
    std::printf(" c2_y=");
    print_num(c2.y);
    std::printf("\n");

    return 0;
}
