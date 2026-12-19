// Independent oracle-math probe for ga-distance-intersect.
// Closed-form checks use axis-aligned geometry and std::isfinite, not the
// kernel projection or determinant formulas.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

static double V(double x) {
    volatile double t = x;
    return t;
}

static Point2D P(double x, double y) { return Point2D{V(x), V(y)}; }

static void pd(const char* key, double v) { std::printf("%s %.17g\n", key, v); }

static void pi(const char* key, int v) { std::printf("%s %d\n", key, v); }

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    // F01 closed form: both coordinates finite. finite_pt is file-local, so
    // the public gate Geometry::intersect_lines is the observable.
    {
        const Point2D a = P(0.0, 0.0);
        const Point2D b = P(2.0, 2.0);
        const Point2D c = P(0.0, 2.0);
        const Point2D d = P(2.0, 0.0);
        Point2D hit{V(-9.0), V(-9.0)};
        const int closed_finite = (std::isfinite(a.x) && std::isfinite(a.y) &&
                                   std::isfinite(b.x) && std::isfinite(b.y) &&
                                   std::isfinite(c.x) && std::isfinite(c.y) &&
                                   std::isfinite(d.x) && std::isfinite(d.y))
                                      ? 1
                                      : 0;
        const int ok_finite = Geometry::intersect_lines(a, b, c, d, hit) ? 1 : 0;
        pi("F01_closed_finite", closed_finite);
        pi("F01_ok_finite", ok_finite);

        const Point2D nan_p = P(nan, 0.0);
        const int closed_nan = (std::isfinite(nan_p.x) && std::isfinite(nan_p.y)) ? 1 : 0;
        hit = Point2D{V(-9.0), V(-9.0)};
        const int ok_nan = Geometry::intersect_lines(nan_p, b, c, d, hit) ? 1 : 0;
        pi("F01_closed_nan", closed_nan);
        pi("F01_ok_nan", ok_nan);

        const Point2D inf_p = P(inf, 0.0);
        const int closed_inf = (std::isfinite(inf_p.x) && std::isfinite(inf_p.y)) ? 1 : 0;
        hit = Point2D{V(-9.0), V(-9.0)};
        const int ok_inf = Geometry::intersect_lines(a, b, inf_p, d, hit) ? 1 : 0;
        pi("F01_closed_inf", closed_inf);
        pi("F01_ok_inf", ok_inf);
    }

    // F02 distance: 3-4-5 triangle, exact.
    {
        const double d = Geometry::distance(P(0.0, 0.0), P(3.0, 4.0));
        pd("F02_d", d);
        const double d2 = Geometry::distance(P(1.5, -2.5), P(4.5, 1.5));
        pd("F02_d2", d2);
        const double d3 = Geometry::distance(P(0.0, 0.0), P(1.0e8, 0.0));
        pd("F02_d3", d3);
    }

    // F03 closest point on a horizontal segment: clamp x, keep y of the line.
    {
        const Point2D a = P(0.0, 0.0);
        const Point2D b = P(4.0, 0.0);
        const Point2D pt = P(2.0, 3.0);
        const Point2D q = Geometry::closest_point_on_segment(pt, a, b);
        const double closed_x = (pt.x < a.x) ? a.x : ((pt.x > b.x) ? b.x : pt.x);
        const double closed_y = a.y;
        pd("F03_x", q.x);
        pd("F03_y", q.y);
        pd("F03_closed_x", closed_x);
        pd("F03_closed_y", closed_y);

        const Point2D pt2 = P(-1.0, 5.0);
        const Point2D q2 = Geometry::closest_point_on_segment(pt2, a, b);
        const double closed2_x = (pt2.x < a.x) ? a.x : ((pt2.x > b.x) ? b.x : pt2.x);
        pd("F03_end_x", q2.x);
        pd("F03_end_y", q2.y);
        pd("F03_end_closed_x", closed2_x);
        pd("F03_end_closed_y", a.y);

        const Point2D deg = Geometry::closest_point_on_segment(P(9.0, 9.0), a, a);
        pd("F03_deg_x", deg.x);
        pd("F03_deg_y", deg.y);
    }

    // F04 distance to a horizontal segment: |dy| when the foot is inside,
    // else distance to the nearer endpoint. Closed form uses hypot of the
    // axis-aligned offsets, not the kernel closest-point helper.
    {
        const Point2D a = P(0.0, 0.0);
        const Point2D b = P(4.0, 0.0);
        const Point2D pt = P(2.0, 3.0);
        const double d = Geometry::distance_to_segment(pt, a, b);
        const double closed = std::fabs(pt.y - a.y);
        pd("F04_d", d);
        pd("F04_closed", closed);

        const Point2D pt2 = P(-3.0, 4.0);
        const double d2 = Geometry::distance_to_segment(pt2, a, b);
        const double dx = a.x - pt2.x;
        const double dy = a.y - pt2.y;
        const double closed2 = std::sqrt(dx * dx + dy * dy);
        pd("F04_d2", d2);
        pd("F04_closed2", closed2);
    }

    // F05 infinite-line intersection of the diagonals of the square [0,2]^2.
    {
        Point2D hit{V(-9.0), V(-9.0)};
        const int ok = Geometry::intersect_lines(P(0.0, 0.0), P(2.0, 2.0), P(0.0, 2.0),
                                                 P(2.0, 0.0), hit)
                           ? 1
                           : 0;
        pi("F05_ok", ok);
        pd("F05_x", hit.x);
        pd("F05_y", hit.y);

        Point2D hit2{V(-9.0), V(-9.0)};
        const int ok2 = Geometry::intersect_lines(P(0.0, 0.0), P(1.0, 0.0), P(2.0, -1.0),
                                                  P(2.0, 1.0), hit2)
                            ? 1
                            : 0;
        pi("F05_ext_ok", ok2);
        pd("F05_ext_x", hit2.x);
        pd("F05_ext_y", hit2.y);
    }

    // F06 segment intersection of the same diagonals.
    {
        Point2D hit{V(-9.0), V(-9.0)};
        const int ok = Geometry::intersect_segments(P(0.0, 0.0), P(2.0, 2.0), P(0.0, 2.0),
                                                    P(2.0, 0.0), hit)
                           ? 1
                           : 0;
        pi("F06_ok", ok);
        pd("F06_x", hit.x);
        pd("F06_y", hit.y);

        Point2D hit2{V(-9.0), V(-9.0)};
        const int ok2 = Geometry::intersect_segments(P(0.0, 0.0), P(1.0, 0.0), P(2.0, 0.0),
                                                     P(3.0, 0.0), hit2)
                            ? 1
                            : 0;
        pi("F06_disjoint_ok", ok2);
    }

    // F07 collinear overlap on the x axis, then a disjoint pair.
    {
        const int ov = Geometry::segments_overlap(P(0.0, 0.0), P(4.0, 0.0), P(2.0, 0.0),
                                                  P(6.0, 0.0))
                           ? 1
                           : 0;
        pi("F07_overlap", ov);
        const int ov2 = Geometry::segments_overlap(P(0.0, 0.0), P(1.0, 0.0), P(2.0, 0.0),
                                                   P(3.0, 0.0))
                            ? 1
                            : 0;
        pi("F07_disjoint", ov2);
        const int ov3 = Geometry::segments_overlap(P(0.0, 0.0), P(4.0, 0.0), P(4.0, 0.0),
                                                   P(6.0, 0.0))
                            ? 1
                            : 0;
        pi("F07_touch", ov3);
    }

    return 0;
}
