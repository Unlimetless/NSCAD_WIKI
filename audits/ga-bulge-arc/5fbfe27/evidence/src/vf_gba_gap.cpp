// Verifier coverage-gap probe for ga-bulge-arc: the span parameters of
// bulge_ring_signed_area carry a null data pointer with size 0, which cells.tsv
// marks NA_SCRIPT under class 7.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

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
    const std::vector<Point2D> donut{P(0.0, 0.0), P(2.0, 0.0)};
    const std::vector<double> donut_b{1.0, 1.0};
    const std::vector<Point2D> empty_pts;
    const std::vector<double> empty_b;

    const Point2D* null_pts = nullptr;
    const double* null_b = nullptr;

    const std::span<const Point2D> null_pt_span(null_pts, static_cast<std::size_t>(0));
    const std::span<const double> null_b_span(null_b, static_cast<std::size_t>(0));

    const double a_null_pts = Geometry::bulge_ring_signed_area(null_pt_span, donut_b);
    const double a_empty_pts = Geometry::bulge_ring_signed_area(empty_pts, donut_b);
    const double a_null_b = Geometry::bulge_ring_signed_area(donut, null_b_span);
    const double a_empty_b = Geometry::bulge_ring_signed_area(donut, empty_b);
    const double a_both_null = Geometry::bulge_ring_signed_area(null_pt_span, null_b_span);

    std::printf("CELL F08.pts.C7 null_span_n=0");
    kv("null_out", a_null_pts);
    kv("empty_out", a_empty_pts);
    std::printf("\n");

    std::printf("CELL F08.bulges.C7 null_span_n=0");
    kv("null_out", a_null_b);
    kv("empty_out", a_empty_b);
    kv("both_null_out", a_both_null);
    std::printf("\n");

    g_acc += a_null_pts + a_empty_pts + a_null_b + a_empty_b + a_both_null;
    std::printf("SINK ");
    put(g_acc);
    std::printf("\n");
    return 0;
}
