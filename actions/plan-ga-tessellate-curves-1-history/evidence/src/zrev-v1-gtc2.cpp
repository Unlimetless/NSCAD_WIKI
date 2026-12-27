#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <limits>
#include <vector>

using namespace nscad::kernel;

int main() {
    const double bulges[6] = {1e-6, 0.5, 1.0, 1e3, 1e15, -1e15};
    const double chords[4] = {1e-3, 1.0, 1e6, 1e7};
    const double tolerances[4] = {1e-300, 1e-12, 1e-3, 1.0};

    std::size_t min_size = 1000000;
    std::size_t max_size = 0;
    std::size_t empty_cases = 0;
    std::size_t total = 0;
    for (const double b : bulges) {
        for (const double c : chords) {
            for (const double tol : tolerances) {
                const auto pts = Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{c, 0.0}, b, tol);
                ++total;
                if (pts.empty()) {
                    ++empty_cases;
                    std::printf("rv_grid_empty bulge=%.17g chord=%.17g tol=%.17g\n", b, c, tol);
                }
                if (pts.size() < min_size) min_size = pts.size();
                if (pts.size() > max_size) max_size = pts.size();
            }
        }
    }
    std::printf("rv_grid_summary total=%zu empty=%zu min=%zu max=%zu\n", total, empty_cases, min_size, max_size);

    const auto sag = Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 2e-6, 1e-9);
    std::printf("rv_sagitta_2e6_tol1e9 n=%zu\n", sag.size());

    const auto big = Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1e15, 1.0);
    std::printf("rv_bulge_1e15_chord1_tol1 n=%zu\n", big.size());

    const auto fine = Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1e6, 1e-9);
    std::printf("rv_bulge_1e6_chord1_tol1e9 n=%zu\n", fine.size());

    const auto dmax_case = Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                     std::numeric_limits<double>::max(), 1.0);
    std::printf("rv_bulge_dbl_max_chord1 n=%zu\n", dmax_case.size());

    return 0;
}
