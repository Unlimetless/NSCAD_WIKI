#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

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

void la(const char* arg, const char* cls, const Point2D& a, const Point2D& b, const Point2D& c, double r) {
    Point2D i1{7.25, -7.25};
    Point2D i2{8.25, -8.25};
    int n = 9;
    const int ok = Geometry::intersect_line_arc(a, b, c, r, 0.0, 3.141592653589793, i1, i2, n) ? 1 : 0;
    const int fin = (std::isfinite(i1.x) && std::isfinite(i1.y)) ? 1 : 0;
    std::printf("intersect_line_arc %s %s b %d %d %.17g %.17g %d\n", arg, cls, ok, n, i1.x, i1.y, fin);
}

void poly(const char* cls, double err) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}};
    const std::vector<double> bul{1.0, 0.0};
    const auto r = Geometry::tessellate_polyline(pts, bul, false, err);
    std::printf("tessellate_polyline err %s n %zu\n", cls, r.size());
}

}  // namespace

int main() {
    const Point2D o{0.0, 0.0};
    const Point2D a{-2.0, 0.5};
    const double pi = 3.141592653589793;
    (void)pi;
    const Point2D pcs[] = {
        {qnan(), 0.0}, {pinf(), 0.0}, {ninf(), 0.0}, {0.0, 0.0}, {neg0(), neg0()}, {-1.0, -2.0}, {1e8, 0.0}, {1e-9, 0.0},
    };
    const char* pn[] = {"nan", "pinf", "ninf", "p0", "n0", "neg", "max", "sub"};
    for (int i = 0; i < 8; ++i) {
        la("p2", pn[i], a, pcs[i], o, 1.0);
        la("center", pn[i], a, Point2D{2.0, 0.5}, pcs[i], 1.0);
    }
    const double ds[] = {qnan(), pinf(), ninf(), 0.0, neg0(), -1.0, 1.0, 1e8, 1e-9};
    const char* dn[] = {"nan", "pinf", "ninf", "p0", "n0", "neg", "pos", "max", "sub"};
    for (int i = 0; i < 9; ++i) {
        poly(dn[i], ds[i]);
    }
    return 0;
}
