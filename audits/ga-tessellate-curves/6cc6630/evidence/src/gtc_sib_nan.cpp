// Follow-up siblings probe: print out-parameter coordinates on NaN inputs.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

double nanv() { return vol(std::numeric_limits<double>::quiet_NaN()); }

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

}  // namespace

int main() {
    const Point2D lp2 = pt(2.0, 0.0);
    const Point2D ctr = pt(0.0, 0.0);
    const double rad = vol(1.0);
    const double a0 = vol(0.0);
    const double a1 = vol(1.0);

    Point2D n1 = pt(7.0, 7.0);
    Point2D n2 = pt(8.0, 8.0);
    int ncnt = 99;
    const bool lc_nan =
        Geometry::intersect_line_circle(pt(nanv(), 0.0), lp2, ctr, rad, n1, n2, ncnt);
    std::printf("N_lc ok=%d count=%d ", lc_nan ? 1 : 0, ncnt);
    print_pt("i1", n1);
    std::printf(" ");
    print_pt("i2", n2);
    std::printf("\n");

    Point2D m1 = pt(7.0, 7.0);
    Point2D m2 = pt(8.0, 8.0);
    int mcnt = 99;
    const bool cc_nan =
        Geometry::intersect_circle_circle(pt(nanv(), 0.0), rad, pt(1.0, 0.0), rad, m1, m2, mcnt);
    std::printf("N_cc ok=%d count=%d ", cc_nan ? 1 : 0, mcnt);
    print_pt("i1", m1);
    std::printf(" ");
    print_pt("i2", m2);
    std::printf("\n");

    Point2D q1 = pt(7.0, 7.0);
    Point2D q2 = pt(8.0, 8.0);
    int qcnt = 99;
    const bool la_nan =
        Geometry::intersect_line_arc(pt(nanv(), 0.0), lp2, ctr, rad, a0, a1, q1, q2, qcnt);
    std::printf("N_la ok=%d count=%d ", la_nan ? 1 : 0, qcnt);
    print_pt("i1", q1);
    std::printf(" ");
    print_pt("i2", q2);
    std::printf("\n");

    Point2D hit = pt(7.0, 7.0);
    const bool lines_nan =
        Geometry::intersect_lines(pt(nanv(), 0.0), lp2, pt(0.0, -2.0), pt(0.0, 2.0), hit);
    std::printf("N_lines ok=%d ", lines_nan ? 1 : 0);
    print_pt("hit", hit);
    std::printf("\n");

    return 0;
}
