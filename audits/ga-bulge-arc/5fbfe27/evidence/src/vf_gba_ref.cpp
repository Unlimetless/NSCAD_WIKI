// Verifier reference probe for ga-bulge-arc: prints the kernel values that
// scripts/ref_oracle.py compares, and the closed-form differences for the
// quantities the oracle does not list (segment area, arc length, ring area).
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_acc = 0.0;

double hold(double v) {
    volatile double t = v;
    return t;
}

Point2D P(double x, double y) { return Point2D{hold(x), hold(y)}; }

void put(double v) {
    if (std::isnan(v)) {
        std::printf("nan");
    } else if (std::isinf(v)) {
        std::printf(v > 0.0 ? "+inf" : "-inf");
    } else {
        std::printf("%.17g", v);
    }
}

void kv(const char* k, double v) {
    std::printf(" %s=", k);
    put(v);
}

}  // namespace

int main() {
    // Closed-form constants of the chosen inputs, written as literals.
    const double pi_cf = 3.141592653589793238462643383279502884197;
    const double half_pi_cf = 1.570796326794896619231321691639751442098;

    const Point2D o = P(0.0, 0.0);
    const Point2D two = P(2.0, 0.0);

    BulgeArc semi;
    const bool semi_ok = Geometry::bulge_arc(o, two, hold(1.0), semi);
    std::printf("ORC semi ok=%d", semi_ok ? 1 : 0);
    kv("radius", semi.radius);
    kv("cx", semi.center.x);
    kv("cy", semi.center.y);
    kv("mid_x", semi.midpoint.x);
    kv("mid_y", semi.midpoint.y);
    kv("chord", Geometry::distance(o, two));
    kv("start", semi.start_angle);
    kv("sweep", semi.sweep);
    kv("end", Geometry::normalize_angle(semi.start_angle + semi.sweep));
    std::printf("\n");

    BulgeArc half;
    const bool half_ok = Geometry::bulge_arc(o, two, hold(0.5), half);
    std::printf("ORC half ok=%d", half_ok ? 1 : 0);
    kv("radius", half.radius);
    kv("cx", half.center.x);
    kv("cy", half.center.y);
    kv("mid_x", half.midpoint.x);
    kv("mid_y", half.midpoint.y);
    kv("chord", Geometry::distance(o, two));
    kv("start", half.start_angle);
    kv("sweep", half.sweep);
    kv("end", Geometry::normalize_angle(half.start_angle + half.sweep));
    std::printf("\n");

    const std::vector<Point2D> square{P(0.0, 0.0), P(2.0, 0.0), P(2.0, 2.0), P(0.0, 2.0)};
    const std::vector<double> zero_b{0.0, 0.0, 0.0, 0.0};
    const std::vector<double> semi_b{1.0, 0.0, 0.0, 0.0};
    const std::vector<Point2D> donut{P(0.0, 0.0), P(2.0, 0.0)};
    const std::vector<double> donut_b{1.0, 1.0};
    const double sq_area = Geometry::signed_area(square);
    const double sq_ring = Geometry::bulge_ring_signed_area(square, semi_b);
    const double dn_ring = Geometry::bulge_ring_signed_area(donut, donut_b);
    std::printf("ORC square");
    kv("signed_area", sq_area);
    kv("zero_ring", Geometry::bulge_ring_signed_area(square, zero_b));
    kv("semi_ring", sq_ring);
    kv("donut_ring", dn_ring);
    std::printf("\n");

    // Closed-form differences (exact for these inputs, no kernel formula).
    const double semi_area = Geometry::bulge_segment_area(o, two, hold(1.0));
    const double semi_len = Geometry::bulge_segment_length(o, two, hold(1.0));
    std::printf("EXACT semi_area=");
    put(semi_area);
    kv("cf_area", half_pi_cf);
    kv("abs_area", std::fabs(semi_area - half_pi_cf));
    kv("semi_length", semi_len);
    kv("cf_length", pi_cf);
    kv("abs_length", std::fabs(semi_len - pi_cf));
    std::printf("\n");

    std::printf("EXACT donut_ring=");
    put(dn_ring);
    kv("cf_donut", pi_cf);
    kv("abs_donut", std::fabs(dn_ring - pi_cf));
    kv("semi_ring", sq_ring);
    kv("cf_semi_ring", 4.0 + half_pi_cf);
    kv("abs_semi_ring", std::fabs(sq_ring - (4.0 + half_pi_cf)));
    std::printf("\n");

    g_acc += semi.radius + half.radius + sq_area + sq_ring + dn_ring + semi_area + semi_len;
    std::printf("SINK ");
    put(g_acc);
    std::printf("\n");
    return 0;
}
