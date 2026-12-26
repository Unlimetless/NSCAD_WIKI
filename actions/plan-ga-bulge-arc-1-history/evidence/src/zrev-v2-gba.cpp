// Independent Phase 3 Round 2 reviewer post-fix probe, unit ga-bulge-arc batch 1.
// Linked against the Q5-applied kernel (run_probe.py --plan plan-v2.md).
// Every printed value comes from the real patched Geometry entry points;
// no changed function body is copied or reimplemented in this file.
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {

const char* kind_text(BulgeKind k) noexcept {
    if (k == BulgeKind::Straight) { return "Straight"; }
    if (k == BulgeKind::Arc) { return "Arc"; }
    return "Degenerate";
}

void head(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    BulgeArc arc;
    const bool hit = Geometry::bulge_arc(p1, p2, bulge, arc);
    std::printf("%s kind=%s is_arc=%d arc_hit=%d\n", tag,
                kind_text(Geometry::bulge_kind(p1, p2, bulge)),
                Geometry::is_arc_bulge(p1, p2, bulge) ? 1 : 0, hit ? 1 : 0);
}

void mid(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const Point2D m = Geometry::bulge_midpoint(p1, p2, bulge);
    std::printf("%s x=%.17g y=%.17g isnan_x=%d isnan_y=%d\n", tag, m.x, m.y,
                std::isnan(m.x) ? 1 : 0, std::isnan(m.y) ? 1 : 0);
}

void len(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const double v = Geometry::bulge_segment_length(p1, p2, bulge);
    std::printf("%s v=%.17g isnan_v=%d isinf_v=%d\n", tag, v,
                std::isnan(v) ? 1 : 0, std::isinf(v) ? 1 : 0);
}

void row(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    char buf[160];
    head(tag, p1, p2, bulge);
    std::snprintf(buf, sizeof buf, "%s_mid", tag);
    mid(buf, p1, p2, bulge);
    std::snprintf(buf, sizeof buf, "%s_len", tag);
    len(buf, p1, p2, bulge);
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};

    // ---- pins of the rewritten BulgeArc_NoArcCases ----
    {
        BulgeArc arc;
        arc.radius = 7.0;
        const bool b0 = Geometry::bulge_arc(p1, p2, 0.0, arc);
        const bool b1 = Geometry::bulge_arc(p1, p2, 1e-13, arc);
        const bool b2 = Geometry::bulge_arc(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, 1.0, arc);
        const bool b3 = Geometry::bulge_arc(p1, p2, 1e300, arc);
        const bool b4 = Geometry::bulge_arc(p1, p2, nan, arc);
        std::printf("noarc_calls b0=%d b1=%d b2=%d b3=%d b4=%d\n",
                    b0 ? 1 : 0, b1 ? 1 : 0, b2 ? 1 : 0, b3 ? 1 : 0, b4 ? 1 : 0);
        std::printf("noarc_radius v=%.17g\n", arc.radius);
        std::printf("noarc_area v=%.17g\n", Geometry::bulge_segment_area(p1, p2, 0.0));
        mid("noarc_diag_1e13", Point2D{0.0, 0.0}, Point2D{2.0, 4.0}, 1e-13);
    }

    // ---- pins of BulgeMidpointLength_InvalidInputsReturnNaN ----
    row("nan_bulge", p1, p2, nan);
    row("pinf_bulge", p1, p2, inf);
    row("ninf_bulge", p1, p2, -inf);
    row("nan_p1x", Point2D{nan, 0.0}, p2, 1.0);
    row("inf_p1x", Point2D{inf, 0.0}, p2, 1.0);
    row("overflow_chord", Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);
    row("arc_ovf_1e300", p1, p2, 1e300);
    row("dbl_max_bulge", p1, p2, dmax);
    row("dbl_max_point", p1, Point2D{dmax, 0.0}, 1.0);
    row("straight_0", p1, p2, 0.0);
    row("short_deg_1e6", Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0);
    row("semicircle", p1, p2, 1.0);
    row("envelope_1e8", Point2D{-1.0e8, 0.0}, Point2D{1.0e8, 0.0}, 1.0);
    row("sum_ovf_straight", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0);
    row("sum_ovf_deg", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 5e-7}, 5.0);

    // ---- pins of Bulge_IsArcBulgeMatchesKind ----
    row("kind_0", p1, p2, 0.0);
    row("kind_1e6", p1, p2, 1e-6);
    row("kind_1", p1, p2, 1.0);
    row("kind_neg1", p1, p2, -1.0);
    row("kind_2e6", p1, p2, 2e-6);
    row("kind_short3", Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0);
    row("kind_ovf", Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);
    row("kind_nan", p1, p2, nan);
    row("kind_inf", p1, p2, inf);
    row("kind_ninf", p1, p2, -inf);
    row("kind_nan_p1", Point2D{nan, 0.0}, p2, 1.0);
    row("kind_inf_p2", p1, Point2D{2.0, inf}, 1.0);

    // ---- 1e-6 sagitta threshold straddle context ----
    row("straddle_eps_below_5e7", p1, p2, 5e-7);
    row("straddle_eps_at_1e6", p1, p2, 1e-6);
    row("straddle_eps_above_2e6", p1, p2, 2e-6);
    row("straddle_eps_above_1e4", p1, p2, 1e-4);

    // ---- frozen-pin regression context ----
    row("arc_05", p1, p2, 0.5);
    return 0;
}
