// Independent Phase 3 reviewer post-fix probe, unit ga-bulge-arc batch 1.
// Linked against the Q5-applied kernel (run_probe.py --plan plan-v1.md).
// Every value below comes from the real patched Geometry entry points;
// no changed function body is copied or reimplemented here.
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {

void pt(const char* label, const Point2D& p) {
    std::printf("%s x=%.17g y=%.17g nan_flag=%d inf_flag=%d\n", label, p.x, p.y,
                (std::isnan(p.x) || std::isnan(p.y)) ? 1 : 0,
                (std::isinf(p.x) || std::isinf(p.y)) ? 1 : 0);
}

void len(const char* label, double v) {
    std::printf("%s v=%.17g nan_flag=%d inf_flag=%d\n", label, v,
                std::isnan(v) ? 1 : 0, std::isinf(v) ? 1 : 0);
}

void kind(const char* label, BulgeKind k) {
    const char* name = (k == BulgeKind::Straight) ? "Straight"
                     : (k == BulgeKind::Arc) ? "Arc" : "Degenerate";
    std::printf("%s kind=%s\n", label, name);
}

void arc_flag(const char* label, bool ok) {
    std::printf("%s bulge_arc=%s\n", label, ok ? "true" : "false");
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const Point2D o{0.0, 0.0};
    const Point2D two{2.0, 0.0};

    // --- non-finite bulge (ACT-GEOMETRY-060 / 061 invalid contract) ---
    pt("nan_bulge_mid", Geometry::bulge_midpoint(o, two, nan));
    len("nan_bulge_len", Geometry::bulge_segment_length(o, two, nan));
    pt("pinf_bulge_mid", Geometry::bulge_midpoint(o, two, inf));
    len("pinf_bulge_len", Geometry::bulge_segment_length(o, two, inf));
    pt("ninf_bulge_mid", Geometry::bulge_midpoint(o, two, -inf));
    len("ninf_bulge_len", Geometry::bulge_segment_length(o, two, -inf));

    // --- non-finite coordinates ---
    pt("nan_p1x_mid", Geometry::bulge_midpoint(Point2D{nan, 0.0}, two, 1.0));
    len("nan_p1x_len", Geometry::bulge_segment_length(Point2D{nan, 0.0}, two, 1.0));
    pt("inf_p1x_mid", Geometry::bulge_midpoint(Point2D{inf, 0.0}, two, 1.0));
    len("inf_p1x_len", Geometry::bulge_segment_length(Point2D{inf, 0.0}, two, 1.0));
    pt("nan_p2y_mid", Geometry::bulge_midpoint(o, Point2D{2.0, nan}, 1.0));
    len("nan_p2y_len", Geometry::bulge_segment_length(o, Point2D{2.0, nan}, 1.0));
    pt("ninf_p2y_mid", Geometry::bulge_midpoint(o, Point2D{2.0, -inf}, 1.0));
    len("ninf_p2y_len", Geometry::bulge_segment_length(o, Point2D{2.0, -inf}, 1.0));

    // --- overflowing chord and Arc formula overflow ---
    const Point2D west{1.0e308, 0.0};
    const Point2D east{-1.0e308, 0.0};
    pt("ovf_chord_mid", Geometry::bulge_midpoint(west, east, 1.0));
    len("ovf_chord_len", Geometry::bulge_segment_length(west, east, 1.0));
    pt("dbl_max_p2_mid", Geometry::bulge_midpoint(o, Point2D{dmax, 0.0}, 1.0));
    len("dbl_max_p2_len", Geometry::bulge_segment_length(o, Point2D{dmax, 0.0}, 1.0));
    pt("arc_ovf_1e300_mid", Geometry::bulge_midpoint(o, two, 1.0e300));
    len("arc_ovf_1e300_len", Geometry::bulge_segment_length(o, two, 1.0e300));
    pt("arc_ovf_dbl_max_mid", Geometry::bulge_midpoint(o, two, dmax));
    len("arc_ovf_dbl_max_len", Geometry::bulge_segment_length(o, two, dmax));

    // --- finite inputs that must keep the chord fallback / the arc ---
    pt("straight_mid", Geometry::bulge_midpoint(o, two, 0.0));
    len("straight_len", Geometry::bulge_segment_length(o, two, 0.0));
    pt("tiny_diag_mid", Geometry::bulge_midpoint(o, Point2D{2.0, 4.0}, 1.0e-13));
    len("tiny_diag_len", Geometry::bulge_segment_length(o, Point2D{2.0, 4.0}, 1.0e-13));
    pt("short_degenerate_mid", Geometry::bulge_midpoint(o, Point2D{1.0e-6, 0.0}, 3.0));
    len("short_degenerate_len", Geometry::bulge_segment_length(o, Point2D{1.0e-6, 0.0}, 3.0));
    pt("semi_mid", Geometry::bulge_midpoint(o, two, 1.0));
    len("semi_len", Geometry::bulge_segment_length(o, two, 1.0));
    pt("semi_neg_mid", Geometry::bulge_midpoint(o, two, -1.0));
    len("semi_neg_len", Geometry::bulge_segment_length(o, two, -1.0));
    pt("arc05_mid", Geometry::bulge_midpoint(o, two, 0.5));
    len("arc05_len", Geometry::bulge_segment_length(o, two, 0.5));
    pt("env_semi_mid", Geometry::bulge_midpoint(Point2D{-1.0e8, 0.0}, Point2D{1.0e8, 0.0}, 1.0));
    len("env_semi_len", Geometry::bulge_segment_length(Point2D{-1.0e8, 0.0}, Point2D{1.0e8, 0.0}, 1.0));

    // --- pins of the Q5 test edits ---
    len("area_straight_pin", Geometry::bulge_segment_area(o, two, 0.0));
    BulgeArc keep;
    keep.radius = 7.0;
    arc_flag("keep_nan_bulge", Geometry::bulge_arc(o, two, nan, keep));
    arc_flag("keep_1e300", Geometry::bulge_arc(o, two, 1.0e300, keep));
    std::printf("keep_radius_pin v=%.17g\n", keep.radius);

    // --- bulge_kind / is_arc_bulge pins of Bulge_IsArcBulgeMatchesKind ---
    kind("kind_straight", Geometry::bulge_kind(o, two, 0.0));
    kind("kind_eps", Geometry::bulge_kind(o, two, 1.0e-6));
    kind("kind_arc", Geometry::bulge_kind(o, two, 1.0));
    kind("kind_short_degenerate", Geometry::bulge_kind(o, Point2D{1.0e-6, 0.0}, 3.0));
    kind("kind_ovf_chord", Geometry::bulge_kind(west, east, 1.0));
    kind("kind_nan_bulge", Geometry::bulge_kind(o, two, nan));
    std::printf("is_arc_0 is_arc_bulge=%s\n", Geometry::is_arc_bulge(o, two, 0.0) ? "true" : "false");
    std::printf("is_arc_eps is_arc_bulge=%s\n", Geometry::is_arc_bulge(o, two, 1.0e-6) ? "true" : "false");
    std::printf("is_arc_1 is_arc_bulge=%s\n", Geometry::is_arc_bulge(o, two, 1.0) ? "true" : "false");
    std::printf("is_arc_2e6 is_arc_bulge=%s\n", Geometry::is_arc_bulge(o, two, 2.0e-6) ? "true" : "false");

    // --- 1e-6 threshold context (sagitta = 0.5 |bulge| chord on chord 2) ---
    pt("eps_below_mid", Geometry::bulge_midpoint(o, two, 5.0e-7));
    len("eps_below_len", Geometry::bulge_segment_length(o, two, 5.0e-7));
    kind("eps_below", Geometry::bulge_kind(o, two, 5.0e-7));
    pt("eps_straddle_at_mid", Geometry::bulge_midpoint(o, two, 1.0e-6));
    len("eps_straddle_at_len", Geometry::bulge_segment_length(o, two, 1.0e-6));
    kind("eps_straddle_at", Geometry::bulge_kind(o, two, 1.0e-6));
    pt("eps_above_mid", Geometry::bulge_midpoint(o, two, 2.0e-6));
    len("eps_above_len", Geometry::bulge_segment_length(o, two, 2.0e-6));
    kind("eps_above", Geometry::bulge_kind(o, two, 2.0e-6));
    pt("eps_above_far_mid", Geometry::bulge_midpoint(o, two, 1.0e-4));
    len("eps_above_far_len", Geometry::bulge_segment_length(o, two, 1.0e-4));
    kind("eps_above_far", Geometry::bulge_kind(o, two, 1.0e-4));

    // --- reviewer overflow probes: finite inputs, documented as finite ---
    // (1) finite Straight whose endpoint sum overflows the chord midpoint
    const Point2D big{1.5e308, 0.0};
    kind("sum_ovf_kind", Geometry::bulge_kind(big, big, 0.0));
    pt("sum_ovf_straight_mid", Geometry::bulge_midpoint(big, big, 0.0));
    len("sum_ovf_straight_len", Geometry::bulge_segment_length(big, big, 0.0));
    // (2) finite Arc whose arc length radius * |sweep| overflows
    const Point2D far_pt{1.3e154, 0.0};
    const double huge_bulge = 1.34e154;
    BulgeArc huge;
    arc_flag("len_ovf", Geometry::bulge_arc(o, far_pt, huge_bulge, huge));
    kind("len_ovf_kind", Geometry::bulge_kind(o, far_pt, huge_bulge));
    std::printf("len_ovf_radius v=%.17g\n", huge.radius);
    std::printf("len_ovf_sweep v=%.17g\n", huge.sweep);
    pt("len_ovf_mid", Geometry::bulge_midpoint(o, far_pt, huge_bulge));
    len("len_ovf_len", Geometry::bulge_segment_length(o, far_pt, huge_bulge));
    return 0;
}
