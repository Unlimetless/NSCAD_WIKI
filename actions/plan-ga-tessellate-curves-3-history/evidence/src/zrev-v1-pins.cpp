// Reviewer bit-exact pin probe for ga-tessellate-curves batch 3 (plan-v1.md).
// Pure TEST_GAP batch: the Q5 kernel equals the base kernel ccc7519, so this
// driver links the live kernel library. It calls the patched kernel functions
// and prints, for every ASSERT_NEAR pin of the Q5 test edits, the measured
// value, the expected literal of the plan, the absolute difference and the
// IEEE-754 ULP distance. No kernel body is copied.
#include "kernel.h"
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

std::uint64_t bits_of(double v) { return std::bit_cast<std::uint64_t>(v); }

long long ordered(std::uint64_t u) {
    const std::uint64_t mag = u & 0x7FFFFFFFFFFFFFFFULL;
    if ((u >> 63U) != 0U) {
        return -static_cast<long long>(mag);
    }
    return static_cast<long long>(mag);
}

long long ulp_distance(double a, double b) {
    return ordered(bits_of(a)) - ordered(bits_of(b));
}

void print_value(double v) {
    // Integral values print as the plan writes them (-1.0, 0.0, 1.0).
    if (std::fabs(v - std::trunc(v)) <= 0.0 && std::fabs(v) < 1.0e15) {
        std::printf("%.1f", v);
    } else {
        std::printf("%.17g", v);
    }
}

void print_pin(const char* test, const char* expr, double measured, const char* expected_literal,
               double expected, double tol) {
    const double diff = std::fabs(measured - expected);
    std::printf("pin %s %s measured=", test, expr);
    print_value(measured);
    std::printf(" expected=%s tol=", expected_literal);
    print_value(tol);
    std::printf(" abs=");
    print_value(diff);
    std::printf(" ulp=%lld\n", ulp_distance(measured, expected));
}

} // namespace

int main() {
    // ---- IntersectLineCircle_InfReturnsFalse, four ASSERT_NEAR(..., 0.0) pins
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                       Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("case IntersectLineCircle_InfReturnsFalse ok=%d count=%d\n", ok ? 1 : 0, count);
        print_pin("IntersectLineCircle_InfReturnsFalse", "i1.x", i1.x, "-1.0", -1.0, 0.0);
        print_pin("IntersectLineCircle_InfReturnsFalse", "i1.y", i1.y, "0.0", 0.0, 0.0);
        print_pin("IntersectLineCircle_InfReturnsFalse", "i2.x", i2.x, "1.0", 1.0, 0.0);
        print_pin("IntersectLineCircle_InfReturnsFalse", "i2.y", i2.y, "0.0", 0.0, 0.0);
    }

    // ---- IntersectCircleCircle_InfAndPreserveOutputs, four ASSERT_NEAR(..., 1e-12) pins
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                         Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        std::printf("case IntersectCircleCircle_InfAndPreserveOutputs ok=%d count=%d\n", ok ? 1 : 0, count);
        print_pin("IntersectCircleCircle_InfAndPreserveOutputs", "i1.x", i1.x, "0.5", 0.5, 1e-12);
        print_pin("IntersectCircleCircle_InfAndPreserveOutputs", "i1.y", i1.y,
                  "0.8660254037844386", 0.8660254037844386, 1e-12);
        print_pin("IntersectCircleCircle_InfAndPreserveOutputs", "i2.x", i2.x, "0.5", 0.5, 1e-12);
        print_pin("IntersectCircleCircle_InfAndPreserveOutputs", "i2.y", i2.y,
                  "-0.8660254037844386", -0.8660254037844386, 1e-12);
    }

    // ---- IntersectLineArc_NonFiniteOverflowAndPreserve, four ASSERT_NEAR(..., 1e-12) pins
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        std::printf("case IntersectLineArc_NonFiniteOverflowAndPreserve ok=%d count=%d\n", ok ? 1 : 0, count);
        print_pin("IntersectLineArc_NonFiniteOverflowAndPreserve", "i1.x", i1.x,
                  "-0.8660254037844386", -0.8660254037844386, 1e-12);
        print_pin("IntersectLineArc_NonFiniteOverflowAndPreserve", "i1.y", i1.y, "-0.5", -0.5, 1e-12);
        print_pin("IntersectLineArc_NonFiniteOverflowAndPreserve", "i2.x", i2.x,
                  "0.8660254037844386", 0.8660254037844386, 1e-12);
        print_pin("IntersectLineArc_NonFiniteOverflowAndPreserve", "i2.y", i2.y, "-0.5", -0.5, 1e-12);
    }

    // ---- TessellatePolyline_NegativeAndInfToleranceReturnEmpty, size and empty pins
    {
        const double inf = std::numeric_limits<double>::infinity();
        const std::vector<Point2D> open_pts{{0.0, 0.0}, {2.0, 0.0}};
        const std::vector<Point2D> square_pts{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
        const std::vector<Point2D> neg1 =
            Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, -1.0);
        const std::vector<Point2D> neg_small =
            Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, -0.01);
        const std::vector<Point2D> pos_inf =
            Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, inf);
        const std::vector<Point2D> neg_inf =
            Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, -inf);
        const std::vector<Point2D> straight =
            Geometry::tessellate_polyline(square_pts, std::vector<double>{}, true, 0.01);
        const std::vector<Point2D> short_deg = Geometry::tessellate_polyline(
            std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}}, std::vector<double>{3.0}, false, 0.01);
        const std::vector<Point2D> semi = Geometry::tessellate_polyline(
            square_pts, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01);
        std::printf("case TessellatePolyline_NegativeAndInfToleranceReturnEmpty\n");
        std::printf("poly_neg_tol empty=%d n=%zu\n", neg1.empty() ? 1 : 0, neg1.size());
        std::printf("poly_neg_tol_small empty=%d n=%zu\n", neg_small.empty() ? 1 : 0, neg_small.size());
        std::printf("poly_posinf_tol empty=%d n=%zu\n", pos_inf.empty() ? 1 : 0, pos_inf.size());
        std::printf("poly_neginf_tol empty=%d n=%zu\n", neg_inf.empty() ? 1 : 0, neg_inf.size());
        std::printf("poly_straight size=%zu\n", straight.size());
        std::printf("poly_short_deg size=%zu\n", short_deg.size());
        std::printf("poly_semi size=%zu\n", semi.size());
    }

    return 0;
}
