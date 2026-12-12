// Verifier end-to-end probe for audits/mod-policy/c1d496b/internal.md.
// Links the real nscad kernel library (out-of-tree build in /tmp).
#include "kernel.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

using namespace nscad::kernel;
namespace P = nscad::kernel::policy;

namespace {

double sagitta(const Point2D& a, const Point2D& b, double r) {
    const double half = 0.5 * std::hypot(b.x - a.x, b.y - a.y);
    return (half * half) / (r + std::sqrt(r * r - half * half));
}

void arc_report(const char* name, double r, double sweep) {
    const Point2D p1{r, 0.0};
    const Point2D p2{r * std::cos(sweep), r * std::sin(sweep)};
    const double bulge = std::tan(sweep / 4.0);
    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, bulge);
    double worst = 0.0;
    double worst_center = 0.0;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const double s = sagitta(pts[i], pts[i + 1], r);
        if (s > worst) worst = s;
        const double mx = 0.5 * (pts[i].x + pts[i + 1].x);
        const double my = 0.5 * (pts[i].y + pts[i + 1].y);
        const double sc = r - std::hypot(mx, my);
        if (sc > worst_center) worst_center = sc;
    }
    std::printf("%s r=%.17g sweep=%.17g points=%zu max_sagitta_chord=%.17g max_sagitta_center=%.17g\n", name, r,
                sweep, pts.size(), worst, worst_center);
}

} // namespace

int main() {
    // Defect 1: determinant boundary through the real out-of-line inverse().
    {
        const double ds[3] = {std::nextafter(P::DET_EPS, 0.0), P::DET_EPS, std::nextafter(P::DET_EPS, 1.0)};
        const char* names[3] = {"below", "on", "above"};
        for (int k = 0; k < 3; ++k) {
            const Transform2D m(ds[k], 0.0, 0.0, 0.0, 1.0, 0.0);
            bool ok = false;
            const Transform2D inv = m.inverse(&ok);
            std::printf("det_%s det=%.17g is_invertible=%d validate=%d inverse_ok=%d inv_m00=%.17g inv_is_identity=%d\n",
                        names[k], m.determinant(), m.is_invertible() ? 1 : 0, static_cast<int>(m.validate()),
                        ok ? 1 : 0, inv.m00(), inv.is_identity() ? 1 : 0);
        }
        std::printf("kernel_error_none=%d kernel_error_singular=%d\n", static_cast<int>(KernelError::None),
                    static_cast<int>(KernelError::SingularTransform));
    }

    // Defect 2: FixedDistance through the real ConstraintSolver::solve().
    {
        const Point2D bs[4] = {{0.0, 0.0}, {P::GEOMETRIC_EPS, 0.0}, {2.0 * P::GEOMETRIC_EPS, 0.0},
                               {std::nextafter(P::GEOMETRIC_EPS, 1.0), 0.0}};
        const char* names[4] = {"zero", "one_um", "two_um", "one_um_plus_ulp"};
        for (int k = 0; k < 4; ++k) {
            ConstraintSolver solver;
            Constraint c;
            c.kind = ConstraintKind::FixedDistance;
            c.anchor_a = {0.0, 0.0};
            c.anchor_b = bs[k];
            c.distance = 5.0;
            const bool added = solver.add(c);
            const bool solved = solver.solve();
            const Point2D b = solver.constraints().front().anchor_b;
            std::printf("fixed_distance_%s added=%d solved=%d anchor_b=(%.17g, %.17g)\n", names[k], added ? 1 : 0,
                        solved ? 1 : 0, b.x, b.y);
        }
        // Window of x values (vector (x, 0)) where x*x >= MIN_LEN_SQ but normalized() is (0, 0).
        int window = 0;
        double first = 0.0, last = 0.0;
        double x = std::nextafter(P::GEOMETRIC_EPS, 0.0);
        for (int i = 0; i < 8; ++i) x = std::nextafter(x, 0.0);
        for (int i = 0; i < 24; ++i) {
            const Point2D v{x, 0.0};
            const bool strict_ok = !(v.length_sq() < P::MIN_LEN_SQ);
            const Point2D n = v.normalized();
            if (strict_ok && n.x == 0.0 && n.y == 0.0) {
                if (window == 0) first = x;
                last = x;
                ++window;
            }
            x = std::nextafter(x, 1.0);
        }
        std::printf("collapse_window_count=%d first=%.17g last=%.17g first_is_eps=%d\n", window, first, last,
                    first == P::GEOMETRIC_EPS ? 1 : 0);
        // Diagonal vector of length about 1 um.
        int diag = 0;
        double dx = P::GEOMETRIC_EPS / std::sqrt(2.0);
        for (int i = 0; i < 4; ++i) dx = std::nextafter(dx, 0.0);
        for (int i = 0; i < 9; ++i) {
            const Point2D v{dx, dx};
            if (!(v.length_sq() < P::MIN_LEN_SQ) && v.normalized().x == 0.0) ++diag;
            dx = std::nextafter(dx, 1.0);
        }
        std::printf("collapse_diagonal_hits=%d\n", diag);
    }

    // Defect 3: trapezoid through Polygon2D.
    {
        const double h = 2.0 * P::GEOMETRIC_EPS;
        const Polygon2D poly(std::vector<Point2D>{{0.0, 0.0}, {0.5, 0.0}, {0.5, h}, {0.25, h}});
        const Point2D c = poly.centroid();
        std::printf("trap signed_area=%.17g is_ccw=%d centroid=(%.17g, %.17g) exact_cx=%.17g cx_minus_exact=%.17g "
                    "exact_cy=%.17g\n",
                    poly.signed_area(), poly.is_ccw() ? 1 : 0, c.x, c.y, 11.0 / 36.0, c.x - 11.0 / 36.0,
                    4.0 * h / 9.0);
        // Same shape scaled to h = 4 um: area 1.5e-6 > GEOMETRIC_EPS takes the area centroid path.
        const double h2 = 4.0 * P::GEOMETRIC_EPS;
        const Polygon2D poly2(std::vector<Point2D>{{0.0, 0.0}, {0.5, 0.0}, {0.5, h2}, {0.25, h2}});
        const Point2D c2 = poly2.centroid();
        std::printf("trap_h4um signed_area=%.17g is_ccw=%d centroid_x=%.17g\n", poly2.signed_area(),
                    poly2.is_ccw() ? 1 : 0, c2.x);
    }

    // Defect 4: realised chord error of tessellate_bulge with the default tolerance.
    arc_report("quarter_max", P::MAX_COORDINATE, std::acos(-1.0) / 2.0);
    arc_report("quarter_r799", 799.0, std::acos(-1.0) / 2.0);
    arc_report("quarter_r801", 801.0, std::acos(-1.0) / 2.0);
    arc_report("quarter_r1000", 1000.0, std::acos(-1.0) / 2.0);
    arc_report("small_sweep_r1e8", P::MAX_COORDINATE, 0.0105);
    arc_report("near_full_r1e8", P::MAX_COORDINATE, 6.0);

    // Defect 5: tessellate_bulge emits 257, tessellate_polyline adds 256 per arc.
    {
        const std::vector<Point2D> fine = Geometry::tessellate_bulge({0.0, 0.0}, {1.0, 0.0}, 1e6, 1e-9);
        std::printf("tessellate_bulge_fine_points=%zu\n", fine.size());
        const std::vector<Point2D> ring{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
        const std::vector<double> no_arc{0.0, 0.0, 0.0, 0.0};
        const std::vector<double> mid_arc{0.0, 1e6, 0.0, 0.0};
        const std::vector<double> last_arc{0.0, 0.0, 0.0, 1e6};
        const std::vector<double> two_arcs{1e6, 0.0, 1e6, 0.0};
        const std::size_t base = Geometry::tessellate_polyline(ring, no_arc, true, 1e-9).size();
        const std::size_t mid = Geometry::tessellate_polyline(ring, mid_arc, true, 1e-9).size();
        const std::size_t lst = Geometry::tessellate_polyline(ring, last_arc, true, 1e-9).size();
        const std::size_t two = Geometry::tessellate_polyline(ring, two_arcs, true, 1e-9).size();
        const std::vector<Point2D> mid_pts = Geometry::tessellate_polyline(ring, mid_arc, true, 1e-9);
        int dup = 0;
        for (std::size_t i = 0; i + 1 < mid_pts.size(); ++i)
            if (mid_pts[i].exact_equal(mid_pts[i + 1])) ++dup;
        std::printf("polyline_closed base=%zu one_mid_arc=%zu (added %zu) one_closing_arc=%zu (added %zu) "
                    "two_arcs=%zu (added %zu) consecutive_duplicates=%d\n",
                    base, mid, mid - base, lst, lst - base, two, two - base, dup);
        const std::vector<Point2D> open{{0.0, 0.0}, {1.0, 0.0}};
        const std::vector<double> open_b{1e6};
        std::printf("polyline_open_one_arc=%zu\n", Geometry::tessellate_polyline(open, open_b, false, 1e-9).size());
    }
    return 0;
}
