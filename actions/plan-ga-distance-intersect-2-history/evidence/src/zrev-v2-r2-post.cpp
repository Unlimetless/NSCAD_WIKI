#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
const double DMAX = std::numeric_limits<double>::max();
inline constexpr double PARALLEL_REL_TOL = policy::PARALLEL_REL_TOL;

bool finite_pt(const Point2D& p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y); }

// Planned post-fix bodies (plan-v2.md item 2 Edit 2, item 4 Edit 1, item 7 Q5).
bool il_new(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4, Point2D& out_intersection) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) return false;
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }
    const Point2D d31 = p3 - p1;
    const double rhs = d31.cross(d2);
    if (!std::isfinite(rhs)) return false;
    const double t = rhs / det;
    if (!std::isfinite(t)) return false;
    const Point2D hit = p1 + d1 * t;
    if (!finite_pt(hit)) return false;
    out_intersection = hit;
    return true;
}

bool is_new(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4, Point2D& out_intersection) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) return false;
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }
    const Point2D d31 = p3 - p1;
    const double rhs_t = d31.cross(d2);
    const double rhs_u = d31.cross(d1);
    if (!std::isfinite(rhs_t) || !std::isfinite(rhs_u)) return false;
    const double t = rhs_t / det;
    const double u = rhs_u / det;
    if (!std::isfinite(t) || !std::isfinite(u)) return false;
    if (detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)) {
        const double clamped_t = std::clamp(t, 0.0, 1.0);
        const Point2D hit = p1 + d1 * clamped_t;
        if (!finite_pt(hit)) return false;
        out_intersection = hit;
        return true;
    }
    return false;
}

bool so_new(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) return false;
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(len1) || !std::isfinite(len2)) return false;
    if (policy::is_zero(len1) || policy::is_zero(len2)) return false;
    const double cross = d1.cross(d2);
    if (!std::isfinite(cross) || !(std::abs(cross) <= PARALLEL_REL_TOL * len1 * len2)) return false;
    const double dist3 = std::abs((p3 - p1).cross(d1)) / len1;
    const double dist4 = std::abs((p4 - p1).cross(d1)) / len1;
    const double dist1 = std::abs((p1 - p3).cross(d2)) / len2;
    const double dist2 = std::abs((p2 - p3).cross(d2)) / len2;
    if (!std::isfinite(dist3) || !std::isfinite(dist4) || !std::isfinite(dist1) || !std::isfinite(dist2)) return false;
    if (dist3 > GEOMETRIC_TOLERANCE || dist4 > GEOMETRIC_TOLERANCE || dist1 > GEOMETRIC_TOLERANCE || dist2 > GEOMETRIC_TOLERANCE) return false;
    const double t3 = (p3 - p1).dot(d1) / (len1 * len1);
    const double t4 = (p4 - p1).dot(d1) / (len1 * len1);
    const double u1 = (p1 - p3).dot(d2) / (len2 * len2);
    const double u2 = (p2 - p3).dot(d2) / (len2 * len2);
    if (!std::isfinite(t3) || !std::isfinite(t4) || !std::isfinite(u1) || !std::isfinite(u2)) return false;
    const double tlo = std::min(t3, t4);
    const double thi = std::max(t3, t4);
    const double ulo = std::min(u1, u2);
    const double uhi = std::max(u1, u2);
    const double tol1 = GEOMETRIC_TOLERANCE / len1;
    const double tol2 = GEOMETRIC_TOLERANCE / len2;
    if (!std::isfinite(tol1) || !std::isfinite(tol2)) return false;
    const bool on1 = tlo <= 1.0 + tol1 && thi >= -tol1;
    const bool on2 = ulo <= 1.0 + tol2 && uhi >= -tol2;
    return on1 && on2;
}

double line_distance(const Point2D& p, const Point2D& a1, const Point2D& da, double len_a) {
    return std::abs((p - a1).cross(da)) / len_a;
}

void chk(const char* tag, bool cond) { std::printf("%s %s\n", tag, cond ? "OK" : "FAIL"); }
} // namespace

int main() {
    // Test 1: IntersectLines_PreserveOutputOnFailure (planned assertions)
    {
        Point2D hit{7.0, 7.0};
        bool ok = il_new(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit);
        chk("t1_a_false", !ok);
        chk("t1_a_preserved", hit.x == 7.0 && hit.y == 7.0);
        hit = Point2D{7.0, 7.0};
        ok = il_new(Point2D{1e308, 0.0}, Point2D{1e308, 1.0}, Point2D{0.0, 0.0}, Point2D{1.0, 2.0}, hit);
        chk("t1_b_false", !ok);
        chk("t1_b_preserved", hit.x == 7.0 && hit.y == 7.0);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit);
        chk("t1_c_false", !ok);
        chk("t1_c_preserved", hit.x == 7.0 && hit.y == 7.0);
        hit = Point2D{7.0, 7.0};
        ok = il_new(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit);
        chk("t1_d_true", ok);
        chk("t1_d_hit", std::abs(hit.x - 1.0) <= 1e-9 && std::abs(hit.y - 1.0) <= 1e-9);
    }
    // Test 2: IntersectSegments_LengthScaledWindow
    {
        Point2D hit{7.0, 7.0};
        bool ok = is_new(Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, hit);
        chk("t2_1e6_start_false", !ok);
        chk("t2_1e6_start_preserved", hit.x == 7.0 && hit.y == 7.0);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, hit);
        chk("t2_1e6_end_false", !ok);
        chk("t2_1e6_end_preserved", hit.x == 7.0);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE + 0.5, -1.0}, Point2D{MAX_COORDINATE + 0.5, 1.0}, hit);
        chk("t2_1e8_end_false", !ok);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, hit);
        chk("t2_10km_false", !ok);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{0.0, 0.0}, Point2D{0.1, 0.0}, Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0}, hit);
        chk("t2_0p1_true", ok);
        std::printf("t2_0p1_hit x=%.17g y=%.17g\n", hit.x, hit.y);
        chk("t2_0p1_clamp", std::abs(hit.x - 0.1) <= 1e-9 && std::abs(hit.y) <= 1e-9);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}, hit);
        chk("t2_1m_true", ok);
        std::printf("t2_1m_hit x=%.17g y=%.17g\n", hit.x, hit.y);
        chk("t2_1m_clamp", std::abs(hit.x) <= 1e-9 && std::abs(hit.y) <= 1e-9);
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, hit);
        chk("t2_unit_true", ok);
        chk("t2_unit_hit", std::abs(hit.x - 5.0) <= 1e-9 && std::abs(hit.y - 5.0) <= 1e-9);
        // regression: degeneracies and short crossing unchanged
        hit = Point2D{7.0, 7.0};
        chk("t2_zero_on_seg_false", !is_new(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, hit));
        hit = Point2D{7.0, 7.0};
        ok = is_new(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}, hit);
        chk("t2_short_true", ok);
        std::printf("t2_short_hit x=%.17g\n", hit.x);
        hit = Point2D{7.0, 7.0};
        chk("t2_collinear_false", !is_new(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0}, hit));
    }
    // Test 3: SegmentsOverlap_NonFiniteReturnsFalse
    {
        const Point2D a1{0.0, 0.0}, a2{4.0, 0.0}, b1{2.0, 0.0}, b2{3.0, 0.0};
        const double NaN = std::numeric_limits<double>::quiet_NaN();
        const double Inf = std::numeric_limits<double>::infinity();
        const double ninf = -Inf;
        chk("t3_finite_true", so_new(a1, a2, b1, b2));
        chk("t3_nan_p1x", !so_new(Point2D{NaN, 0.0}, a2, b1, b2));
        chk("t3_nan_p1y", !so_new(Point2D{0.0, NaN}, a2, b1, b2));
        chk("t3_nan_p2x", !so_new(a1, Point2D{NaN, 0.0}, b1, b2));
        chk("t3_nan_p2y", !so_new(a1, Point2D{4.0, NaN}, b1, b2));
        chk("t3_nan_p3x", !so_new(a1, a2, Point2D{NaN, 0.0}, b2));
        chk("t3_nan_p3y", !so_new(a1, a2, Point2D{2.0, NaN}, b2));
        chk("t3_nan_p4x", !so_new(a1, a2, b1, Point2D{NaN, 0.0}));
        chk("t3_nan_p4y", !so_new(a1, a2, b1, Point2D{3.0, NaN}));
        chk("t3_inf_p1x", !so_new(Point2D{Inf, 0.0}, a2, b1, b2));
        chk("t3_ninf_p1x", !so_new(Point2D{ninf, 0.0}, a2, b1, b2));
        chk("t3_inf_p2x", !so_new(a1, Point2D{Inf, 0.0}, b1, b2));
        chk("t3_ninf_p2x", !so_new(a1, Point2D{ninf, 0.0}, b1, b2));
        chk("t3_inf_p3x", !so_new(a1, a2, Point2D{Inf, 0.0}, b2));
        chk("t3_ninf_p3x", !so_new(a1, a2, Point2D{ninf, 0.0}, b2));
        chk("t3_inf_p4x", !so_new(a1, a2, b1, Point2D{Inf, 0.0}));
        chk("t3_ninf_p4x", !so_new(a1, a2, b1, Point2D{ninf, 0.0}));
        chk("t3_inf_p1y", !so_new(Point2D{0.0, Inf}, a2, b1, b2));
        chk("t3_inf_p2y", !so_new(a1, Point2D{4.0, Inf}, b1, b2));
        chk("t3_inf_p3y", !so_new(a1, a2, Point2D{2.0, Inf}, b2));
        chk("t3_inf_p4y", !so_new(a1, a2, b1, Point2D{3.0, Inf}));
    }
    // Test 4: SegmentsOverlap_SwapSymmetric
    {
        chk("t4_100_ab", !so_new(Point2D{0.0, 0.0}, Point2D{100.0, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
        chk("t4_100_ba", !so_new(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
        chk("t4_1e6_ab", !so_new(Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
        chk("t4_1e6_ba", !so_new(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
        chk("t4_collinear_ab", so_new(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0}));
        chk("t4_collinear_ba", so_new(Point2D{5.0, 0.0}, Point2D{15.0, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
        chk("t4_touch", so_new(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{10.0, 0.0}, Point2D{20.0, 0.0}));
        chk("t4_disjoint", !so_new(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{12.0, 0.0}, Point2D{20.0, 0.0}));
    }
    // Test 5: SegmentsOverlap_DmaxIntermediateRejected
    {
        chk("t5_dmax_end_false", !so_new(Point2D{-1.0, 0.0}, Point2D{DMAX, 0.0}, Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
        chk("t5_opp_dmax_false", !so_new(Point2D{-DMAX, 0.0}, Point2D{DMAX, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
        chk("t5_env_true", so_new(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    }
    // Test 6: rewritten near-collinear contract, classify rule
    {
        const double eps = policy::GEOMETRIC_EPS;
        const double rise = 10.0 * 1e-9;
        const Point2D a1{10.0, 0.0};
        const Point2D a2{0.0, 0.0};
        const Point2D da = a2 - a1;
        const double len_a = da.length();
        auto classify = [&](const char* tag, double y0, double y1) {
            const Point2D b1{0.0, y0};
            const Point2D b2{10.0, y1};
            const Point2D db = b2 - b1;
            const double len_b = db.length();
            const double db1 = line_distance(b1, a1, da, len_a);
            const double db2 = line_distance(b2, a1, da, len_a);
            const double da1 = line_distance(a1, b1, db, len_b);
            const double da2 = line_distance(a2, b1, db, len_b);
            const bool collinear = db1 <= eps && db2 <= eps && da1 <= eps && da2 <= eps;
            const bool ov = so_new(a1, a2, b1, b2);
            const bool ov_rev = so_new(b1, b2, a1, a2);
            std::printf("t6_%s collinear=%d overlap=%d overlap_rev=%d far=%.17g\n", tag, collinear ? 1 : 0, ov ? 1 : 0, ov_rev ? 1 : 0, db2);
            chk("t6_match_fwd", ov == collinear);
            chk("t6_match_rev", ov_rev == collinear);
        };
        classify("below", 0.5 * eps, 0.5 * eps + rise);
        classify("exact", eps - rise, eps);
        classify("above", std::nextafter(eps, 1.0), std::nextafter(eps, 1.0) + rise);
        classify("cross", 0.5 * rise, -0.5 * rise);
        chk("t6_100_ab", !so_new(Point2D{0.0, 0.0}, Point2D{100.0, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
        chk("t6_100_ba", !so_new(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    }
    // Plan post-fix claims about existing behaviour
    {
        Point2D hit{7.0, 7.0};
        const bool ok = is_new(Point2D{0.0, 0.0}, Point2D{1e6, 0.0}, Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, hit);
        std::printf("post_hatch_0p5_cross ok=%d\n", ok ? 1 : 0);
        hit = Point2D{7.0, 7.0};
        const bool ok2 = is_new(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{20.0, 1.0}, Point2D{10.0, 5e-7}, hit);
        std::printf("post_hatch_end_only_cross ok=%d hit=(%.17g,%.17g)\n", ok2 ? 1 : 0, hit.x, hit.y);
        std::printf("post_ov_gap_half_um %d\n", so_new(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.0000005, 0.0}, Point2D{20000.0, 0.0}) ? 1 : 0);
        std::printf("post_ov_gap_5mm %d\n", so_new(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0}, Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0}) ? 1 : 0);
        std::printf("post_ov_corner %d\n", so_new(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{0.0, 0.0}, Point2D{0.0, 10.0}) ? 1 : 0);
        std::printf("post_ov_short_5e7 %d\n", so_new(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}) ? 1 : 0);
        std::printf("post_ov_10m_near_ab %d\n", so_new(Point2D{10.0, 0.0}, Point2D{0.0, 0.0}, Point2D{0.0, 5e-7}, Point2D{10.0, 5e-7 + 1e-8}) ? 1 : 0);
        std::printf("post_ov_10m_near_ba %d\n", so_new(Point2D{0.0, 5e-7}, Point2D{10.0, 5e-7 + 1e-8}, Point2D{10.0, 0.0}, Point2D{0.0, 0.0}) ? 1 : 0);
    }
    return 0;
}
