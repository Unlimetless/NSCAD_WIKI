#include "kernel.h"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
volatile double vmax = std::numeric_limits<double>::max();
}

int main() {
    const double dmax = vmax;
    const Point2D p1{-1.0, 0.0};
    const Point2D p2{dmax, 0.0};
    const Point2D p3{0.0, 0.0};
    const Point2D p4{0.5, 0.0};
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double len1 = d1.length();
    const double len2 = d2.length();
    std::printf("dmax_end len1=%.17g isfinite_len1=%d len2=%.17g\n",
                len1, std::isfinite(len1) ? 1 : 0, len2);
    std::printf("dmax_end len1*len1=%.17g\n", len1 * len1);
    std::printf("dmax_end t3=%.17g t4=%.17g\n",
                (p3 - p1).dot(d1) / (len1 * len1), (p4 - p1).dot(d1) / (len1 * len1));
    std::printf("dmax_end u1=%.17g u2=%.17g\n",
                (p1 - p3).dot(d2) / (len2 * len2), (p2 - p3).dot(d2) / (len2 * len2));
    const Point2D q1{-dmax, 0.0};
    const Point2D q2{dmax, 0.0};
    std::printf("dmax_opposite len1=%.17g isfinite_len1=%d\n",
                (q2 - q1).length(), std::isfinite((q2 - q1).length()) ? 1 : 0);
    return 0;
}
