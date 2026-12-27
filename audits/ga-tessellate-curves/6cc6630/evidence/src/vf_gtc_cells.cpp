// Verifier probe, unit ga-tessellate-curves: the remaining probe-matrix cell
// variants, measured on the exact Phase 1 inputs (excess bulge on the open
// two-point span, y-coordinate poisoning, envelope and denormal endpoints).
// Written by the Phase 2 verifier; it shares no source with the internal auditor.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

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

void emit_tp(const char* tag, const std::vector<Point2D>& pts, const std::vector<double>& bulges,
             bool closed) {
    const std::vector<Point2D> v = Geometry::tessellate_polyline(
        pts, bulges, closed, nscad::kernel::policy::TESSELLATION_CHORD_ERROR);
    std::printf("%s", tag);
    std::printf(" n=%zu", v.size());
    if (!v.empty()) {
        put("p0x", v.front().x);
        put("p0y", v.front().y);
        put("pLx", v.back().x);
        put("pLy", v.back().y);
    }
    std::printf("\n");
}

void emit_tb(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const std::vector<Point2D> v =
        Geometry::tessellate_bulge(p1, p2, bulge, nscad::kernel::policy::TESSELLATION_CHORD_ERROR);
    std::printf("%s", tag);
    std::printf(" n=%zu", v.size());
    if (!v.empty()) {
        put("p0x", v.front().x);
        put("p0y", v.front().y);
        put("pLx", v.back().x);
        put("pLy", v.back().y);
    }
    std::printf("\n");
}

void emit_box(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, bulge);
    std::printf("%s empty=%d", tag, b.is_empty() ? 1 : 0);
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
    const double denorm = std::numeric_limits<double>::denorm_min();

    const std::vector<Point2D> span{mk(0.0, 0.0), mk(2.0, 0.0)};

    std::printf("V1 excess bulge on the open two-point span, base_n=2\n");
    emit_tp("c11_base", span, {rd(1.0), rd(0.0)}, false);
    emit_tp("c11_over_nan", span, {rd(1.0), rd(0.0), rd(qnan)}, false);
    emit_tp("c11_over_pinf", span, {rd(1.0), rd(0.0), rd(pinf)}, false);
    emit_tp("c11_over_ninf", span, {rd(1.0), rd(0.0), rd(ninf)}, false);

    std::printf("V2 poisoned y coordinates of the two-point span\n");
    emit_tp("pts_nan_y0", {mk(0.0, qnan), mk(2.0, 0.0)}, {rd(1.0)}, false);
    emit_tp("pts_nan_y1", {mk(0.0, 0.0), mk(2.0, qnan)}, {rd(1.0)}, false);
    emit_tp("pts_pinf_y0", {mk(0.0, pinf), mk(2.0, 0.0)}, {rd(1.0)}, false);
    emit_tp("pts_ninf_y1", {mk(0.0, 0.0), mk(2.0, ninf)}, {rd(1.0)}, false);
    emit_tb("tb_nan_y0", mk(0.0, qnan), mk(2.0, 0.0), rd(1.0));
    emit_tb("tb_nan_y1", mk(0.0, 0.0), mk(2.0, qnan), rd(1.0));
    emit_tb("tb_pinf_y0", mk(0.0, pinf), mk(2.0, 0.0), rd(1.0));
    emit_tb("tb_ninf_y1", mk(0.0, 0.0), mk(2.0, ninf), rd(1.0));

    std::printf("V3 arc_segment_bounds scale ends\n");
    emit_box("box_env_p2", mk(0.0, 0.0), mk(1e8, 0.0), rd(1.0));
    emit_box("box_dmax_p2", mk(0.0, 0.0), mk(dmax, 0.0), rd(1.0));
    emit_box("box_denorm_p2", mk(0.0, 0.0), mk(denorm, 0.0), rd(1.0));

    g_hold = 0.0;
    return 0;
}
