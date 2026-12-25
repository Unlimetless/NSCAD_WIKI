#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"
#include "math/TrigPayneHanek.hpp"
#include "math/TrigReduce.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <utility>

using namespace nscad::kernel;

namespace {

bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

void add_chunk(double& hi, double& lo, double c) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, c, s, e);
    hi = s;
    lo += e;
}

void add_pio2_q(int q, double r_hi, double r_lo, double& hi, double& lo) noexcept {
    hi = r_hi;
    lo = r_lo;
    const double qn = static_cast<double>(q);
    add_chunk(hi, lo, qn * math::detail::PIO2_1);
    add_chunk(hi, lo, qn * math::detail::PIO2_2);
    add_chunk(hi, lo, qn * math::detail::PIO2_3);
    add_chunk(hi, lo, qn * math::detail::PIO2_3T);
    math::detail::two_sum(hi, lo, hi, lo);
}

bool dd_negative(double hi, double lo) noexcept {
    return hi < 0.0 || (hi <= 0.0 && lo < 0.0);
}

bool dd_zero(double hi, double lo) noexcept {
    return !(hi > 0.0 || lo > 0.0 || hi < 0.0 || lo < 0.0);
}

double dd_to_double(double hi, double lo) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, lo, s, e);
    return s + e;
}

double proposed_normalize(double rad) noexcept {
    if (!std::isfinite(rad)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (rad >= 0.0 && rad < TWO_PI) {
        return rad;
    }
    if (rad < 0.0 && rad > -TWO_PI) {
        double r = rad + TWO_PI;
        if (r >= TWO_PI) {
            r = 0.0;
        }
        return r;
    }
    const bool neg = rad < 0.0;
    const double ax = std::fabs(rad);
    double r_hi = 0.0;
    double r_lo = 0.0;
    std::int64_t n = 0;
    if (ax > 1048576.0) {
        n = static_cast<std::int64_t>(math::detail::reduce_pio2_large(ax, r_hi, r_lo));
    } else {
        n = math::detail::reduce_pio2(ax, r_hi, r_lo);
    }
    const int q = static_cast<int>(n % 4);
    double hi = 0.0;
    double lo = 0.0;
    add_pio2_q(q, r_hi, r_lo, hi, lo);
    double out = 0.0;
    if (!neg) {
        if (dd_negative(hi, lo)) {
            add_pio2_q(4, hi, lo, hi, lo);
        }
        out = dd_to_double(hi, lo);
    } else if (dd_zero(hi, lo)) {
        out = 0.0;
    } else if (dd_negative(hi, lo)) {
        double nhi = 0.0;
        double nlo = 0.0;
        math::detail::two_sum(-hi, -lo, nhi, nlo);
        out = dd_to_double(nhi, nlo);
    } else {
        double thi = 0.0;
        double tlo = 0.0;
        add_pio2_q(4, 0.0, 0.0, thi, tlo);
        double s1 = 0.0;
        double e1 = 0.0;
        math::detail::two_sum(thi, -hi, s1, e1);
        double s2 = 0.0;
        double e2 = 0.0;
        math::detail::two_sum(tlo, -lo, s2, e2);
        double s3 = 0.0;
        double e3 = 0.0;
        math::detail::two_sum(s1, s2, s3, e3);
        double mhi = 0.0;
        double mlo = 0.0;
        math::detail::two_sum(s3, e1 + e2 + e3, mhi, mlo);
        out = dd_to_double(mhi, mlo);
    }
    if (out >= TWO_PI) {
        out = 0.0;
    }
    if (out < 0.0) {
        out = 0.0;
    }
    return out;
}

Geometry::ClipLineResult proposed_clip(const Point2D& p1, const Point2D& p2, const Bounds2D& box) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(box.min_pt) || !finite_pt(box.max_pt)) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    if (box.is_empty()) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }

    const double xmin = box.min_pt.x;
    const double xmax = box.max_pt.x;
    const double ymin = box.min_pt.y;
    const double ymax = box.max_pt.y;
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    double t0 = 0.0;
    double t1 = 1.0;

    auto clip_edge = [&](double p, double q) noexcept -> bool {
        if (policy::is_zero(p)) {
            if (q < 0.0) {
                return false;
            }
        } else if (p < 0.0) {
            const double t = q / p;
            if (t > t1) {
                return false;
            }
            if (t > t0) {
                t0 = t;
            }
        } else {
            const double t = q / p;
            if (t < t0) {
                return false;
            }
            if (t < t1) {
                t1 = t;
            }
        }
        return true;
    };

    if (!clip_edge(-dx, p1.x - xmin)) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    if (!clip_edge(dx, xmax - p1.x)) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    if (!clip_edge(-dy, p1.y - ymin)) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    if (!clip_edge(dy, ymax - p1.y)) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }

    Point2D enter{p1.x + t0 * dx, p1.y + t0 * dy};
    Point2D exit{p1.x + t1 * dx, p1.y + t1 * dy};
    enter.x = std::clamp(enter.x, xmin, xmax);
    enter.y = std::clamp(enter.y, ymin, ymax);
    exit.x = std::clamp(exit.x, xmin, xmax);
    exit.y = std::clamp(exit.y, ymin, ymax);
    if (!finite_pt(enter) || !finite_pt(exit)) {
        return Geometry::ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    return Geometry::ClipLineResult{true, enter, exit};
}

std::pair<Point2D, Point2D> proposed_extend(const Point2D& p1, const Point2D& p2, double d1, double d2) noexcept {
    const Point2D v = p2 - p1;
    const double len = v.length();
    if (!std::isfinite(len)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {Point2D{nan, nan}, Point2D{nan, nan}};
    }
    if (policy::is_zero(len)) {
        return {p1, p2};
    }
    const Point2D u = v / len;
    return {p1 - u * d1, p2 + u * d2};
}

void dump_na(const char* tag, double x) {
    const double b = Geometry::normalize_angle(x);
    const double p = proposed_normalize(x);
    std::printf("na %s base=%.17g prop=%.17g same=%d\n", tag, b, p,
                (std::bit_cast<std::uint64_t>(b) == std::bit_cast<std::uint64_t>(p)) ? 1 : 0);
}

Bounds2D poisoned_box(double minx, double miny, double maxx, double maxy) {
    Bounds2D box(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
    box.empty = false;
    box.min_pt = Point2D{minx, miny};
    box.max_pt = Point2D{maxx, maxy};
    return box;
}

void dump_clip(const char* tag, const Bounds2D& box, Point2D a, Point2D b) {
    const auto base = Geometry::clip_line_to_box(a, b, box);
    const auto prop = proposed_clip(a, b, box);
    std::printf("clip %s base_hit=%d prop_hit=%d base_enterx=%.17g prop_enterx=%.17g prop_exitx=%.17g\n",
                tag, base.intersects ? 1 : 0, prop.intersects ? 1 : 0, base.enter.x, prop.enter.x, prop.exit.x);
}

void measure_fillet(Point2D a0, Point2D a1, Point2D b0, Point2D b1, const char* tag) {
    Point2D corner;
    if (!Geometry::intersect_lines(a0, a1, b0, b1, corner)) {
        std::printf("fillet %s no_intersect\n", tag);
        return;
    }
    Point2D u = ((a0 + a1) * 0.5) - corner;
    Point2D v = ((b0 + b1) * 0.5) - corner;
    if (u.length_sq() < policy::MIN_LEN_SQ || v.length_sq() < policy::MIN_LEN_SQ) {
        std::printf("fillet %s midpoint_gate\n", tag);
        return;
    }
    u = u / u.length();
    v = v / v.length();
    const double dot = std::clamp(u.dot(v), -1.0, 1.0);
    const double phi = math::acos(dot);
    const int gated = (phi < policy::ANGLE_EPS || phi > PI - policy::ANGLE_EPS) ? 1 : 0;
    std::printf("fillet %s phi=%.17g gated=%d\n", tag, phi, gated);
    if (gated) {
        return;
    }
    const double radius = 1.0;
    const double tlen = radius / math::tan(phi * 0.5);
    const Point2D pa = corner + u * tlen;
    const Point2D pb = corner + v * tlen;
    const Point2D sum = u + v;
    const double sl = sum.length();
    if (!(sl > 0.0) || !std::isfinite(tlen) || !std::isfinite(sl)) {
        std::printf("fillet %s bad_frame\n", tag);
        return;
    }
    const Point2D cen = corner + (sum / sl) * (radius / math::sin(phi * 0.5));
    const double aa1 = math::atan2(pa.y - cen.y, pa.x - cen.x);
    const double aa2 = math::atan2(pb.y - cen.y, pb.x - cen.x);
    const double diff = aa2 - aa1;
    const double gap = std::fabs(std::fabs(diff) - TWO_PI);
    std::printf("fillet %s a2_a1=%.17g gap_twopi=%.17g base_norm=%.17g prop_norm=%.17g\n",
                tag, diff, gap, Geometry::normalize_angle(diff), proposed_normalize(diff));
}

}  // namespace

int main() {
    volatile double nan_in = std::numeric_limits<double>::quiet_NaN();
    volatile double inf_in = std::numeric_limits<double>::infinity();
    volatile double dmax_in = std::numeric_limits<double>::max();
    const double nan = nan_in;
    const double inf = inf_in;
    const double ninf = -inf;
    const double dmax = dmax_in;

    dump_na("two_pi", TWO_PI);
    dump_na("four_pi", 2.0 * TWO_PI);
    dump_na("neg_two_pi", -TWO_PI);
    dump_na("tiny_neg", -1e-17);
    dump_na("one_e7", 1e7);
    dump_na("neg_1e8", -1e8);
    dump_na("neg_1e7", -1e7);
    dump_na("one_e8", 1e8);
    dump_na("neg_four_pi", -2.0 * TWO_PI);
    dump_na("three_two_pi", 3.0 * TWO_PI);
    dump_na("two_half_pi", 2.5 * PI);
    dump_na("neg_pi", -PI);
    dump_na("zero", 0.0);
    dump_na("half_pi", 0.5 * PI);
    dump_na("nan", nan);
    dump_na("inf", inf);
    dump_na("ninf", ninf);
    dump_na("deg20", Geometry::deg_to_rad(20.0));
    dump_na("deg30", Geometry::deg_to_rad(30.0));
    dump_na("deg45", Geometry::deg_to_rad(45.0));
    dump_na("deg110", Geometry::deg_to_rad(110.0));
    dump_na("deg135", Geometry::deg_to_rad(135.0));
    dump_na("deg137", Geometry::deg_to_rad(137.0));
    dump_na("sum_20_45", Geometry::deg_to_rad(20.0) + Geometry::deg_to_rad(45.0));
    dump_na("sum_110_45", Geometry::deg_to_rad(110.0) + Geometry::deg_to_rad(45.0));
    dump_na("four_pi_plus_quarter", 4.0 * PI + PI * 0.25);
    dump_na("trim_quarter", PI * 0.25);

    Point2D center;
    double radius = 0.0;
    double start_ang = 0.0;
    double end_ang = 0.0;
    const bool ok = Geometry::bulge_to_arc(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 1.0,
                                           center, radius, start_ang, end_ang);
    std::printf("bulge_semi ok=%d end=%.17g\n", ok ? 1 : 0, end_ang);

    const Point2D a{-1.0, 5.0};
    const Point2D b{11.0, 5.0};
    dump_clip("nan_minx", poisoned_box(nan, 0.0, 10.0, 10.0), a, b);
    dump_clip("nan_miny", poisoned_box(0.0, nan, 10.0, 10.0), a, b);
    dump_clip("nan_maxx", poisoned_box(0.0, 0.0, nan, 10.0), a, b);
    dump_clip("nan_maxy", poisoned_box(0.0, 0.0, 10.0, nan), a, b);
    dump_clip("pinf_minx", poisoned_box(inf, 0.0, 10.0, 10.0), a, b);
    dump_clip("ninf_minx", poisoned_box(ninf, 0.0, 10.0, 10.0), a, b);
    dump_clip("pinf_miny", poisoned_box(0.0, inf, 10.0, 10.0), a, b);
    dump_clip("ninf_miny", poisoned_box(0.0, ninf, 10.0, 10.0), a, b);
    dump_clip("pinf_maxx", poisoned_box(0.0, 0.0, inf, 10.0), a, b);
    dump_clip("ninf_maxx", poisoned_box(0.0, 0.0, ninf, 10.0), a, b);
    dump_clip("pinf_maxy", poisoned_box(0.0, 0.0, 10.0, inf), a, b);
    dump_clip("ninf_maxy", poisoned_box(0.0, 0.0, 10.0, ninf), a, b);

    const Bounds2D unit(Point2D{-1.0, -1.0}, Point2D{1.0, 1.0});
    dump_clip("dmax", unit, Point2D{-dmax, 0.0}, Point2D{dmax, 0.0});
    dump_clip("finite", unit, Point2D{-2.0, 0.0}, Point2D{2.0, 0.0});
    const Bounds2D env(Point2D{-1e8, -1e8}, Point2D{1e8, 1e8});
    dump_clip("maxcoord", env, Point2D{-1e8, 0.0}, Point2D{1e8, 0.0});
    dump_clip("nan_p1", unit, Point2D{nan, 0.0}, Point2D{2.0, 0.0});

    const auto ed = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{dmax, 0.0}, 1.0, 1.0);
    const auto ep = proposed_extend(Point2D{0.0, 0.0}, Point2D{dmax, 0.0}, 1.0, 1.0);
    const Point2D nd = Point2D{dmax, 0.0}.normalized();
    std::printf("ext dmax base_ax=%.17g base_bx=%.17g prop_ax_nan=%d prop_bx_nan=%d norm_nan=%d\n",
                ed.first.x, ed.second.x, std::isnan(ep.first.x) ? 1 : 0, std::isnan(ep.second.x) ? 1 : 0,
                std::isnan(nd.x) ? 1 : 0);

    const auto es = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, 1.0, 1.0);
    const auto eps = proposed_extend(Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}, 1.0, 1.0);
    const Point2D ns = Point2D{5e-7, 0.0}.normalized();
    std::printf("ext short base_ax=%.17g prop_ax=%.17g prop_bx=%.17g norm_x=%.17g\n",
                es.first.x, eps.first.x, eps.second.x, ns.x);

    const auto eeps = proposed_extend(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 1.0, 1.0);
    const Point2D neps = Point2D{1e-6, 0.0}.normalized();
    std::printf("ext eps prop_ax=%.17g prop_bx=%.17g norm_x=%.17g\n", eeps.first.x, eeps.second.x, neps.x);

    const auto eab = proposed_extend(Point2D{0.0, 0.0}, Point2D{1.0000000000000002e-6, 0.0}, 1.0, 1.0);
    std::printf("ext above prop_ax=%.17g prop_bx=%.17g\n", eab.first.x, eab.second.x);

    const auto eok = proposed_extend(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 1.0, 2.0);
    std::printf("ext ok prop_ax=%.17g prop_bx=%.17g\n", eok.first.x, eok.second.x);

    const auto e1e8 = proposed_extend(Point2D{0.0, 0.0}, Point2D{1e8, 0.0}, 1.0, 1.0);
    std::printf("ext 1e8 prop_ax=%.17g prop_bx=%.17g\n", e1e8.first.x, e1e8.second.x);

    const auto enan = proposed_extend(Point2D{nan, 0.0}, Point2D{1.0, 0.0}, 1.0, 1.0);
    const auto einf = proposed_extend(Point2D{0.0, 0.0}, Point2D{inf, 0.0}, 1.0, 1.0);
    std::printf("ext nan_p1 prop_ax_nan=%d ext inf_p2 prop_ax_nan=%d\n",
                std::isnan(enan.first.x) ? 1 : 0, std::isnan(einf.first.x) ? 1 : 0);

    const double len = 100.0;
    const double epsa = policy::ANGLE_EPS;
    measure_fillet({0.0, 0.0}, {len * std::cos(PI), len * std::sin(PI)},
                   {0.0, 0.0}, {len * std::cos(PI + 2.0 * epsa), len * std::sin(PI + 2.0 * epsa)}, "phi_2eps");
    measure_fillet({0.0, 0.0}, {len * std::cos(PI), len * std::sin(PI)},
                   {0.0, 0.0}, {len * std::cos(PI + 1e-6), len * std::sin(PI + 1e-6)}, "phi_1e-6");
    measure_fillet({0.0, 0.0}, {len * std::cos(PI), len * std::sin(PI)},
                   {0.0, 0.0}, {len * std::cos(PI + PI - 1e-6), len * std::sin(PI + PI - 1e-6)}, "phi_pi_minus_1e-6");
    measure_fillet({0.0, 0.0}, {10.0, 0.0}, {0.0, 0.0}, {0.0, 10.0}, "90deg");
    measure_fillet({0.0, 0.0}, {10.0, 0.0}, {0.0, 0.0}, {7.0, 7.0}, "45deg");
    measure_fillet({0.0, 0.0}, {10.0, 0.0}, {0.0, 0.0}, {-7.0, 7.0}, "135deg");
    const double raw = math::atan2(-0.0, -1.0) - math::atan2(0.0, -1.0);
    std::printf("raw_branch diff=%.17g base_norm=%.17g prop_norm=%.17g\n",
                raw, Geometry::normalize_angle(raw), proposed_normalize(raw));
    return 0;
}
