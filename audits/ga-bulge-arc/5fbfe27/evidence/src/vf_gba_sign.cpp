// Verifier sign/scale probe for ga-bulge-arc: the bulge-sign claim of the
// segment area and the sibling comparison on a DBL_MAX-scale endpoint.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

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
    const double dmax = std::numeric_limits<double>::max();
    const Point2D o = P(0.0, 0.0);
    const Point2D two = P(2.0, 0.0);

    const double pos_semi = Geometry::bulge_segment_area(o, two, hold(1.0));
    const double neg_semi = Geometry::bulge_segment_area(o, two, hold(-1.0));
    const double pos_half = Geometry::bulge_segment_area(o, two, hold(0.5));
    const double neg_half = Geometry::bulge_segment_area(o, two, hold(-0.5));
    std::printf("SIGN");
    kv("pos_semi", pos_semi);
    kv("neg_semi", neg_semi);
    kv("pos_half", pos_half);
    kv("neg_half", neg_half);
    std::printf(" opp_semi=%d opp_half=%d\n",
                (std::fabs(pos_semi + neg_semi) == 0.0) ? 1 : 0,
                (std::fabs(pos_half + neg_half) == 0.0) ? 1 : 0);

    const Point2D big = P(dmax, 0.0);
    const Point2D mid = Geometry::bulge_midpoint(big, two, hold(1.0));
    const double len = Geometry::bulge_segment_length(big, two, hold(1.0));
    const double area = Geometry::bulge_segment_area(big, two, hold(1.0));
    std::printf("DMAXPT");
    kv("mid_x", mid.x);
    kv("mid_y", mid.y);
    kv("length", len);
    kv("area", area);
    std::printf(" mid_finite=%d len_finite=%d\n", std::isfinite(mid.x) ? 1 : 0, std::isfinite(len) ? 1 : 0);

    // Asymmetric sibling inputs: a much larger than b, and the swapped order.
    const Point2D far_pt = P(1.0e8, 0.0);
    const Point2D m_fwd = Geometry::bulge_midpoint(o, far_pt, hold(1.0));
    const Point2D m_rev = Geometry::bulge_midpoint(far_pt, o, hold(-1.0));
    std::printf("ASYM2");
    kv("fwd_mid_x", m_fwd.x);
    kv("fwd_mid_y", m_fwd.y);
    kv("rev_mid_x", m_rev.x);
    kv("rev_mid_y", m_rev.y);
    kv("fwd_length", Geometry::bulge_segment_length(o, far_pt, hold(1.0)));
    kv("rev_length", Geometry::bulge_segment_length(far_pt, o, hold(-1.0)));
    kv("fwd_area", Geometry::bulge_segment_area(o, far_pt, hold(1.0)));
    kv("rev_area", Geometry::bulge_segment_area(far_pt, o, hold(-1.0)));
    std::printf("\n");

    g_acc += pos_semi + neg_semi + pos_half + neg_half + mid.x + len + area + m_fwd.x + m_rev.x;
    std::printf("SINK ");
    put(g_acc);
    std::printf("\n");
    return 0;
}
