// Verifier probe, unit ga-tessellate-curves: the two direct callers that
// publish a wave 1 result, detail::hatch_loops and CadEntity::bounds.
// Written by the Phase 2 verifier; it shares no source with the internal auditor.
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/refint.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::PolygonWithHoles;

namespace {

volatile double g_hold = 0.0;

double rd(double v) {
    volatile double t = v;
    g_hold = t;
    return t;
}

Point2D mk(double x, double y) { return Point2D{rd(x), rd(y)}; }

void put(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
        return;
    }
    if (std::isinf(v)) {
        std::printf(" %s=%cinf", key, v > 0.0 ? '+' : '-');
        return;
    }
    std::printf(" %s=%.17g", key, v);
}

CadEntity polyline(const std::vector<Point2D>& pts, const std::vector<double>& bulges, bool closed) {
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = pts;
    e.bulges() = bulges;
    e.is_closed() = closed;
    return e;
}

// One boundary through detail::hatch_loops: the error and the outer loop size.
void measure_hatch(const char* tag, const CadEntity& boundary) {
    std::vector<PolygonWithHoles> loops;
    const KernelError err =
        nscad::kernel::detail::hatch_loops(std::vector<const CadEntity*>{&boundary}, loops);
    const std::size_t n = loops.empty() ? 0 : loops.front().outer.vertices.size();
    std::printf("%s err=%d loops=%zu outer_n=%zu", tag, static_cast<int>(err), loops.size(), n);
    std::printf("\n");
}

void measure_bounds(const char* tag, const CadEntity& e) {
    const Bounds2D b = e.bounds();
    std::printf("%s", tag);
    std::printf(" empty=%d", b.is_empty() ? 1 : 0);
    put("minx", b.min_pt.x);
    put("miny", b.min_pt.y);
    put("maxx", b.max_pt.x);
    put("maxy", b.max_pt.y);
    std::printf("\n");
}

}  // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double dmax = std::numeric_limits<double>::max();

    const std::vector<Point2D> sq{mk(0.0, 0.0), mk(2.0, 0.0), mk(2.0, 2.0), mk(0.0, 2.0)};
    const std::vector<Point2D> sq_nan_first{mk(qnan, 0.0), mk(2.0, 0.0), mk(2.0, 2.0), mk(0.0, 2.0)};

    std::printf("C1 hatch_loops on the closed square with one unit semicircle\n");
    measure_hatch("hatch_ok", polyline(sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0)}, true));
    measure_hatch("hatch_excess_nan",
                  polyline(sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0), rd(qnan)}, true));
    measure_hatch("hatch_excess_pinf",
                  polyline(sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0), rd(pinf)}, true));
    measure_hatch("hatch_excess_ninf",
                  polyline(sq, {rd(1.0), rd(0.0), rd(0.0), rd(0.0), rd(ninf)}, true));
    measure_hatch("hatch_first_nan", polyline(sq, {rd(qnan), rd(0.0), rd(0.0), rd(0.0)}, true));
    measure_hatch("hatch_first_pinf", polyline(sq, {rd(pinf), rd(0.0), rd(0.0), rd(0.0)}, true));
    measure_hatch("hatch_nan_vertex",
                  polyline(sq_nan_first, {rd(1.0), rd(0.0), rd(0.0), rd(0.0)}, true));

    std::printf("C2 CadEntity::bounds on the open two-point span\n");
    const std::vector<Point2D> span{mk(0.0, 0.0), mk(2.0, 0.0)};
    measure_bounds("cb_semi", polyline(span, {rd(1.0)}, false));
    measure_bounds("cb_nan_bulge", polyline(span, {rd(qnan)}, false));
    measure_bounds("cb_pinf_bulge", polyline(span, {rd(pinf)}, false));
    measure_bounds("cb_ninf_bulge", polyline(span, {rd(ninf)}, false));
    measure_bounds("cb_dmax_p2", polyline({mk(0.0, 0.0), mk(dmax, 0.0)}, {rd(1.0)}, false));
    measure_bounds("cb_nan_p1", polyline({mk(qnan, 0.0), mk(2.0, 0.0)}, {rd(1.0)}, false));

    g_hold = 0.0;
    return 0;
}
