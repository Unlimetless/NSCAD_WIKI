// NSCAD 2D CAD Kernel - L2 ellipse intersections (SRP: one file, one
// responsibility - document-free circle/arc/ellipse intersections and the
// degree-4 trigonometric root solver). Pure math, no database dependencies.
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/arc_angle.hpp"
#include "internal/ellipse_internal.hpp"
#include "internal/finite_point.hpp"
#include "internal/tolerance.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace nscad::kernel {

using ellipse::ccw_delta;
using ellipse::ellipse_span;
using ellipse::eval_point;
using ellipse::minor_vec_of;
using ellipse::on_partial_arc;
using ellipse::recover_param;
using ellipse::valid_ellipse;

namespace {

constexpr int kMaxHits = 4;

struct TrigPoly {
    double A{0.0};
    double B{0.0};
    double C{0.0};
    double D{0.0};
    double E{0.0};
};

[[nodiscard]] double trig_eval(const TrigPoly& p, double t) noexcept {
    double s = 0.0;
    double c = 0.0;
    double s2 = 0.0;
    double c2 = 0.0;
    detail::sincos_reduced(t, s, c);
    detail::sincos_reduced(2.0 * t, s2, c2);
    return p.A * c2 + p.B * s2 + p.C * c + p.D * s + p.E;
}

[[nodiscard]] double trig_deriv(const TrigPoly& p, double t) noexcept {
    double s = 0.0;
    double c = 0.0;
    double s2 = 0.0;
    double c2 = 0.0;
    detail::sincos_reduced(t, s, c);
    detail::sincos_reduced(2.0 * t, s2, c2);
    return -2.0 * p.A * s2 + 2.0 * p.B * c2 - p.C * s + p.D * c;
}

[[nodiscard]] double poly_scale(const TrigPoly& p) noexcept {
    return std::max({std::fabs(p.A), std::fabs(p.B), std::fabs(p.C), std::fabs(p.D), std::fabs(p.E),
                     1.0});
}

void push_root(double* roots, int& n, double t) noexcept {
    if (!std::isfinite(t) || n >= 8) {
        return;
    }
    double u = Geometry::normalize_angle(t);
    if (!std::isfinite(u)) {
        return;
    }
    for (int i = 0; i < n; ++i) {
        double d = std::fabs(roots[i] - u);
        if (d > PI) {
            d = TWO_PI - d;
        }
        if (d <= policy::DET_EPS) {
            return;
        }
    }
    roots[n++] = u;
}

[[nodiscard]] int solve_quadratic_real(double a, double b, double c, double out[2]) noexcept {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c)) {
        return 0;
    }
    if (std::fabs(a) <= policy::DENOM_EPS) {
        if (std::fabs(b) <= policy::DENOM_EPS) {
            return 0;
        }
        out[0] = -c / b;
        return std::isfinite(out[0]) ? 1 : 0;
    }
    const double disc = b * b - 4.0 * a * c;
    if (!std::isfinite(disc) || disc < 0.0) {
        return 0;
    }
    if (!(disc > 0.0)) {
        out[0] = -b / (2.0 * a);
        return std::isfinite(out[0]) ? 1 : 0;
    }
    const double s = std::sqrt(disc);
    const double q = -0.5 * (b + std::copysign(s, b));
    out[0] = q / a;
    out[1] = (q < 0.0 || q > 0.0) ? (c / q) : ((-b + s) / (2.0 * a));
    int n = 0;
    if (std::isfinite(out[0])) {
        ++n;
    }
    if (std::isfinite(out[1]) && (n == 0 || std::fabs(out[1] - out[0]) > 0.0)) {
        if (n == 0) {
            out[0] = out[1];
        }
        ++n;
    }
    return n;
}

[[nodiscard]] int solve_cubic_real(double a, double b, double c, double d, double out[3]) noexcept {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c) || !std::isfinite(d)) {
        return 0;
    }
    if (std::fabs(a) <= policy::DENOM_EPS) {
        return solve_quadratic_real(b, c, d, out);
    }
    const double inv = 1.0 / a;
    const double A = b * inv;
    const double B = c * inv;
    const double C = d * inv;
    const double p = B - A * A / 3.0;
    const double q = 2.0 * A * A * A / 27.0 - A * B / 3.0 + C;
    const double disc = 0.25 * q * q + (p * p * p) / 27.0;
    const double shift = A / 3.0;
    if (!std::isfinite(p) || !std::isfinite(q) || !std::isfinite(disc)) {
        return 0;
    }
    if (disc > 0.0) {
        const double sd = std::sqrt(disc);
        const double u = std::cbrt(-0.5 * q + sd);
        const double v = std::cbrt(-0.5 * q - sd);
        out[0] = u + v - shift;
        return std::isfinite(out[0]) ? 1 : 0;
    }
    if (!(disc < 0.0)) {
        const double u = std::cbrt(-0.5 * q);
        out[0] = 2.0 * u - shift;
        out[1] = -u - shift;
        int n = 0;
        if (std::isfinite(out[0])) {
            ++n;
        }
        if (std::isfinite(out[1]) && std::fabs(out[1] - out[0]) > policy::ANGLE_ABS) {
            out[n++] = out[1];
        }
        return n;
    }
    const double r = 2.0 * std::sqrt(-p / 3.0);
    double arg = (3.0 * q) / (2.0 * p) * std::sqrt(-3.0 / p);
    if (arg > 1.0) {
        arg = 1.0;
    } else if (arg < -1.0) {
        arg = -1.0;
    }
    const double phi = math::acos(arg) / 3.0;
    out[0] = r * math::cos(phi) - shift;
    out[1] = r * math::cos(phi - 2.0 * PI / 3.0) - shift;
    out[2] = r * math::cos(phi - 4.0 * PI / 3.0) - shift;
    int n = 0;
    for (int i = 0; i < 3; ++i) {
        if (std::isfinite(out[i])) {
            out[n++] = out[i];
        }
    }
    return n;
}

[[nodiscard]] int solve_quartic_real(double a, double b, double c, double d, double e,
                                     double out[4]) noexcept {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c) || !std::isfinite(d) ||
        !std::isfinite(e)) {
        return 0;
    }
    const double scale = std::max({std::fabs(a), std::fabs(b), std::fabs(c), std::fabs(d),
                                   std::fabs(e), 1.0});
    if (std::fabs(a) <= policy::ANGLE_ABS * scale) {
        return solve_cubic_real(b, c, d, e, out);
    }
    const double inv = 1.0 / a;
    const double A = b * inv;
    const double B = c * inv;
    const double C = d * inv;
    const double D = e * inv;
    const double p = B - 0.375 * A * A;
    const double q = 0.125 * A * A * A - 0.5 * A * B + C;
    const double r =
        -(3.0 / 256.0) * A * A * A * A + (1.0 / 16.0) * A * A * B - 0.25 * A * C + D;
    const double shift = 0.25 * A;
    if (!std::isfinite(p) || !std::isfinite(q) || !std::isfinite(r)) {
        return 0;
    }
    if (std::fabs(q) <= policy::ANGLE_ABS * scale) {
        double z[2];
        const int nz = solve_quadratic_real(1.0, p, r, z);
        int n = 0;
        for (int i = 0; i < nz; ++i) {
            if (!(z[i] < 0.0)) {
                const double s = std::sqrt(std::max(0.0, z[i]));
                if (std::isfinite(s)) {
                    out[n++] = s - shift;
                    if (s > 0.0 && n < 4) {
                        out[n++] = -s - shift;
                    }
                }
            }
        }
        return n;
    }
    double cubic[3];
    const int nc =
        solve_cubic_real(8.0, -4.0 * p, -8.0 * r, 4.0 * p * r - q * q, cubic);
    double m = 0.0;
    bool found = false;
    for (int i = 0; i < nc; ++i) {
        if (std::isfinite(cubic[i]) && (2.0 * cubic[i] - p) > policy::DENOM_EPS) {
            m = cubic[i];
            found = true;
            break;
        }
    }
    if (!found) {
        for (int i = 0; i < nc; ++i) {
            if (std::isfinite(cubic[i]) && (2.0 * cubic[i] - p) >= 0.0) {
                m = cubic[i];
                found = true;
                break;
            }
        }
    }
    if (!found) {
        return 0;
    }
    const double rad = 2.0 * m - p;
    if (!(rad > 0.0) || !std::isfinite(rad)) {
        return 0;
    }
    const double sm = std::sqrt(rad);
    const double half_q = 0.5 * q / sm;
    int n = 0;
    double quad[2];
    int nq = solve_quadratic_real(1.0, -sm, m + half_q, quad);
    for (int i = 0; i < nq && n < 4; ++i) {
        out[n++] = quad[i] - shift;
    }
    nq = solve_quadratic_real(1.0, sm, m - half_q, quad);
    for (int i = 0; i < nq && n < 4; ++i) {
        out[n++] = quad[i] - shift;
    }
    return n;
}

[[nodiscard]] int solve_trig_roots(const TrigPoly& p, double roots[8]) noexcept {
    const double scale = poly_scale(p);
    if (std::fabs(p.A) <= policy::ANGLE_ABS * scale && std::fabs(p.B) <= policy::ANGLE_ABS * scale &&
        std::fabs(p.C) <= policy::ANGLE_ABS * scale && std::fabs(p.D) <= policy::ANGLE_ABS * scale &&
        std::fabs(p.E) <= policy::ANGLE_ABS * scale) {
        return -1;
    }
    int n = 0;
    const double lead = p.A - p.C + p.E;
    if (std::fabs(trig_eval(p, PI)) <= policy::DET_EPS * scale ||
        std::fabs(lead) <= policy::DET_EPS * scale) {
        push_root(roots, n, PI);
    }
    const double c4 = p.A - p.C + p.E;
    const double c3 = -4.0 * p.B + 2.0 * p.D;
    const double c2 = -6.0 * p.A + 2.0 * p.E;
    const double c1 = 4.0 * p.B + 2.0 * p.D;
    const double c0 = p.A + p.C + p.E;
    double us[4];
    const int nu = solve_quartic_real(c4, c3, c2, c1, c0, us);
    for (int i = 0; i < nu; ++i) {
        if (!std::isfinite(us[i])) {
            continue;
        }
        double t = 2.0 * math::atan(us[i]);
        for (int k = 0; k < 12; ++k) {
            const double f = trig_eval(p, t);
            const double df = trig_deriv(p, t);
            if (!std::isfinite(f) || !std::isfinite(df) || std::fabs(df) <= policy::DENOM_EPS) {
                break;
            }
            const double step = f / df;
            t -= step;
            if (std::fabs(step) <= policy::DENOM_EPS) {
                break;
            }
        }
        if (std::fabs(trig_eval(p, t)) <= policy::REL_TOL * scale) {
            push_root(roots, n, t);
        }
    }
    constexpr int kScan = 64;
    double prev_t = 0.0;
    double prev_f = trig_eval(p, prev_t);
    for (int i = 1; i <= kScan; ++i) {
        const double t = TWO_PI * (static_cast<double>(i) / static_cast<double>(kScan));
        const double f = trig_eval(p, t);
        if (std::isfinite(f) && std::fabs(f) <= policy::DET_EPS * scale) {
            push_root(roots, n, t);
        } else if (std::isfinite(prev_f) && std::isfinite(f) &&
                   ((prev_f < 0.0 && f > 0.0) || (prev_f > 0.0 && f < 0.0))) {
            double lo = prev_t;
            double hi = t;
            double flo = prev_f;
            for (int k = 0; k < 80; ++k) {
                const double mid = 0.5 * (lo + hi);
                if (!(mid > lo) || !(mid < hi)) {
                    break;
                }
                const double fm = trig_eval(p, mid);
                if (!std::isfinite(fm)) {
                    break;
                }
                if (std::fabs(fm) <= policy::ANGLE_ABS * scale) {
                    lo = mid;
                    hi = mid;
                    break;
                }
                if ((flo < 0.0 && fm > 0.0) || (flo > 0.0 && fm < 0.0)) {
                    hi = mid;
                } else {
                    lo = mid;
                    flo = fm;
                }
            }
            push_root(roots, n, 0.5 * (lo + hi));
        }
        prev_t = t;
        prev_f = f;
    }
    return n;
}

[[nodiscard]] bool circle_ok(double radius) noexcept {
    return std::isfinite(radius) && radius >= 0.0;
}

[[nodiscard]] double circle_gap(const Point2D& p, const Point2D& center, double radius) noexcept {
    return std::fabs(p.distance_to(center) - radius);
}

[[nodiscard]] bool on_circle(const Point2D& p, const Point2D& center, double radius) noexcept {
    const double g = circle_gap(p, center, radius);
    return std::isfinite(g) && g <= policy::GEOMETRIC_EPS;
}

[[nodiscard]] bool on_ellipse_curve(const Point2D& p, const Point2D& center, const Point2D& major,
                                    double ratio, double start, double end) noexcept {
    const Point2D q = Geometry::closest_point_on_ellipse(p, center, major, ratio, start, end);
    if (!finite_pt(q)) {
        return false;
    }
    const double d = p.distance_to(q);
    return std::isfinite(d) && d <= policy::GEOMETRIC_EPS;
}

[[nodiscard]] bool majors_parallel(const Point2D& m1, const Point2D& m2) noexcept {
    const double a1 = m1.length();
    const double a2 = m2.length();
    if (!(a1 > 0.0) || !(a2 > 0.0)) {
        return false;
    }
    const double c = (m1.x * m2.x + m1.y * m2.y) / (a1 * a2);
    return std::isfinite(c) && std::fabs(std::fabs(c) - 1.0) <= policy::DET_EPS;
}

[[nodiscard]] bool coincident_circle_ellipse(const Point2D& cc, double radius, const Point2D& ec,
                                             const Point2D& major, double ratio) noexcept {
    if (!(ratio >= 1.0)) {
        return false;
    }
    if (cc.distance_to(ec) > policy::GEOMETRIC_EPS) {
        return false;
    }
    return std::fabs(major.length() - radius) <= policy::GEOMETRIC_EPS;
}

[[nodiscard]] bool coincident_ellipses(const Point2D& c1, const Point2D& major1, double ratio1,
                                       const Point2D& c2, const Point2D& major2,
                                       double ratio2) noexcept {
    if (c1.distance_to(c2) > policy::GEOMETRIC_EPS) {
        return false;
    }
    const double a1 = major1.length();
    const double a2 = major2.length();
    if (ratio1 >= 1.0 && ratio2 >= 1.0) {
        return std::fabs(a1 - a2) <= policy::GEOMETRIC_EPS;
    }
    if (std::fabs(a1 - a2) > policy::GEOMETRIC_EPS) {
        return false;
    }
    if (std::fabs(a1 * ratio1 - a2 * ratio2) > policy::GEOMETRIC_EPS) {
        return false;
    }
    return majors_parallel(major1, major2);
}

[[nodiscard]] double ccw_overlap_span(double ns1, double span1, double ns2, double span2) noexcept {
    const double d = ccw_delta(ns1, ns2);
    const auto clip = [](double lo, double hi, double a, double b) noexcept {
        const double left = std::max(lo, a);
        const double right = std::min(hi, b);
        return (right > left) ? (right - left) : 0.0;
    };
    if (d + span2 <= TWO_PI) {
        return clip(0.0, span1, d, d + span2);
    }
    return clip(0.0, span1, d, TWO_PI) + clip(0.0, span1, 0.0, d + span2 - TWO_PI);
}

void circle_arc_span(double start_angle, double end_angle, double& ns, double& span,
                     bool& full) noexcept {
    ns = Geometry::normalize_angle(start_angle);
    const double ne = Geometry::normalize_angle(end_angle);
    span = ne - ns;
    if (span <= 0.0) {
        span += TWO_PI;
    }
    full = span >= TWO_PI - policy::ANGLE_EPS;
}

[[nodiscard]] bool positive_angle_overlap(double span, double scale) noexcept {
    return std::isfinite(span) && std::isfinite(scale) && scale > 0.0 &&
           span * scale > policy::GEOMETRIC_EPS;
}

[[nodiscard]] bool positive_coincident_overlap_ellipses(
    const Point2D& m1, double r1, double s1, double e1, const Point2D& m2, double r2, double s2,
    double e2) noexcept {
    double ns1 = 0.0;
    double span1 = 0.0;
    bool full1 = false;
    ellipse_span(s1, e1, ns1, span1, full1);
    double ns2 = 0.0;
    double span2 = 0.0;
    bool full2 = false;
    ellipse_span(s2, e2, ns2, span2, full2);
    if (r1 >= 1.0 && r2 >= 1.0) {
        ns1 = Geometry::normalize_angle(math::atan2(m1.y, m1.x) + ns1);
        ns2 = Geometry::normalize_angle(math::atan2(m2.y, m2.x) + ns2);
    } else if (m1.dot(m2) < 0.0) {
        ns2 = Geometry::normalize_angle(ns2 + PI);
    }
    const double scale = m1.length() * r1;
    if (full1 && full2) {
        return true;
    }
    if (full1) {
        return positive_angle_overlap(span2, scale);
    }
    if (full2) {
        return positive_angle_overlap(span1, scale);
    }
    return positive_angle_overlap(ccw_overlap_span(ns1, span1, ns2, span2), scale);
}

[[nodiscard]] bool positive_coincident_overlap_arc_ellipse(double radius, double arc_start,
                                                          double arc_end, const Point2D& major,
                                                          double ellipse_start,
                                                          double ellipse_end) noexcept {
    double ns_a = 0.0;
    double span_a = 0.0;
    bool full_a = false;
    circle_arc_span(arc_start, arc_end, ns_a, span_a, full_a);
    double ns_e = 0.0;
    double span_e = 0.0;
    bool full_e = false;
    ellipse_span(ellipse_start, ellipse_end, ns_e, span_e, full_e);
    ns_e = Geometry::normalize_angle(math::atan2(major.y, major.x) + ns_e);
    if (full_a && full_e) {
        return true;
    }
    if (full_a) {
        return positive_angle_overlap(span_e, radius);
    }
    if (full_e) {
        return positive_angle_overlap(span_a, radius);
    }
    return positive_angle_overlap(ccw_overlap_span(ns_a, span_a, ns_e, span_e), radius);
}

void add_hit(Point2D* hits, int& n, const Point2D& p) noexcept {
    if (!finite_pt(p) || n >= kMaxHits) {
        return;
    }
    for (int i = 0; i < n; ++i) {
        if (hits[i].distance_to(p) <= policy::GEOMETRIC_EPS) {
            hits[i] = Point2D{(hits[i].x + p.x) * 0.5, (hits[i].y + p.y) * 0.5};
            return;
        }
    }
    hits[n++] = p;
}

void sort_hits_by_circle(Point2D* hits, int n, const Point2D& center) noexcept {
    for (int i = 1; i < n; ++i) {
        const Point2D key = hits[i];
        const double ak = math::atan2(key.y - center.y, key.x - center.x);
        int j = i - 1;
        while (j >= 0) {
            const double aj = math::atan2(hits[j].y - center.y, hits[j].x - center.x);
            if (aj <= ak) {
                break;
            }
            hits[j + 1] = hits[j];
            --j;
        }
        hits[j + 1] = key;
    }
}

void sort_hits_by_ellipse(Point2D* hits, int n, const Point2D& center, const Point2D& major,
                          double ratio) noexcept {
    const Point2D minor = minor_vec_of(major, ratio);
    for (int i = 1; i < n; ++i) {
        const Point2D key = hits[i];
        double tk = 0.0;
        if (!recover_param(key, center, major, minor, tk)) {
            continue;
        }
        tk = Geometry::normalize_angle(tk);
        int j = i - 1;
        while (j >= 0) {
            double tj = 0.0;
            if (!recover_param(hits[j], center, major, minor, tj)) {
                break;
            }
            tj = Geometry::normalize_angle(tj);
            if (tj <= tk) {
                break;
            }
            hits[j + 1] = hits[j];
            --j;
        }
        hits[j + 1] = key;
    }
}

[[nodiscard]] bool commit_hits(const Point2D* hits, int n, Point2D (&out_hits)[4],
                               int& out_count) noexcept {
    if (n <= 0) {
        return false;
    }
    for (int i = 0; i < n; ++i) {
        if (!finite_pt(hits[i])) {
            return false;
        }
        out_hits[i] = hits[i];
    }
    out_count = n;
    return true;
}

[[nodiscard]] TrigPoly circle_ellipse_poly(const Point2D& cc, double radius, const Point2D& ec,
                                           const Point2D& major, double ratio) noexcept {
    const Point2D minor = minor_vec_of(major, ratio);
    const Point2D q = ec - cc;
    const double a2 = major.length_sq();
    const double b2 = minor.length_sq();
    TrigPoly p;
    p.A = 0.5 * (a2 - b2);
    p.B = 0.0;
    p.C = 2.0 * q.dot(major);
    p.D = 2.0 * q.dot(minor);
    p.E = q.dot(q) - radius * radius + 0.5 * (a2 + b2);
    return p;
}

[[nodiscard]] TrigPoly ellipse_ellipse_poly(const Point2D& c1, const Point2D& m1, double r1,
                                            const Point2D& c2, const Point2D& m2,
                                            double r2) noexcept {
    const Point2D n1 = minor_vec_of(m1, r1);
    const double a2 = m2.length();
    const double b2 = a2 * r2;
    const Point2D u2 = m2 / a2;
    const Point2D v2{-u2.y, u2.x};
    const Point2D q = c1 - c2;
    const double ac = m1.dot(u2) / a2;
    const double as = n1.dot(u2) / a2;
    const double a0 = q.dot(u2) / a2;
    const double bc = m1.dot(v2) / b2;
    const double bs = n1.dot(v2) / b2;
    const double b0 = q.dot(v2) / b2;
    TrigPoly p;
    p.A = 0.5 * (ac * ac - as * as + bc * bc - bs * bs);
    p.B = ac * as + bc * bs;
    p.C = 2.0 * (a0 * ac + b0 * bc);
    p.D = 2.0 * (a0 * as + b0 * bs);
    p.E = a0 * a0 + b0 * b0 + 0.5 * (ac * ac + as * as + bc * bc + bs * bs) - 1.0;
    return p;
}

[[nodiscard]] bool near_circle_ellipse(const Point2D& cc, double radius, const Point2D& ec,
                                       const Point2D& major, double ratio, double start, double end,
                                       Point2D& hit) noexcept {
    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(start, end, ns, span, full);
    const double t0 = full ? 0.0 : ns;
    const double tspan = full ? TWO_PI : span;
    constexpr int kScan = 128;
    double best_t = t0;
    double best_g = std::numeric_limits<double>::infinity();
    for (int i = 0; i <= kScan; ++i) {
        const double t = t0 + tspan * (static_cast<double>(i) / static_cast<double>(kScan));
        const Point2D p = eval_point(ec, major, minor_vec_of(major, ratio), t);
        const double g = circle_gap(p, cc, radius);
        if (std::isfinite(g) && g < best_g) {
            best_g = g;
            best_t = t;
        }
    }
    double lo = best_t - tspan / static_cast<double>(kScan);
    double hi = best_t + tspan / static_cast<double>(kScan);
    if (!full) {
        lo = std::max(t0, lo);
        hi = std::min(t0 + tspan, hi);
    }
    for (int k = 0; k < 60; ++k) {
        const double m1 = lo + (hi - lo) / 3.0;
        const double m2 = hi - (hi - lo) / 3.0;
        const double g1 = circle_gap(eval_point(ec, major, minor_vec_of(major, ratio), m1), cc, radius);
        const double g2 = circle_gap(eval_point(ec, major, minor_vec_of(major, ratio), m2), cc, radius);
        if (g1 < g2) {
            hi = m2;
        } else {
            lo = m1;
        }
    }
    const double t = 0.5 * (lo + hi);
    hit = eval_point(ec, major, minor_vec_of(major, ratio), t);
    const double g = circle_gap(hit, cc, radius);
    return finite_pt(hit) && std::isfinite(g) && g <= policy::GEOMETRIC_EPS;
}

[[nodiscard]] bool near_ellipse_ellipse(const Point2D& c1, const Point2D& m1, double r1, double s1,
                                        double e1, const Point2D& c2, const Point2D& m2, double r2,
                                        double s2, double e2, Point2D& hit) noexcept {
    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(s1, e1, ns, span, full);
    const double t0 = full ? 0.0 : ns;
    const double tspan = full ? TWO_PI : span;
    constexpr int kScan = 128;
    double best_t = t0;
    double best_g = std::numeric_limits<double>::infinity();
    Point2D best{};
    for (int i = 0; i <= kScan; ++i) {
        const double t = t0 + tspan * (static_cast<double>(i) / static_cast<double>(kScan));
        const Point2D p = eval_point(c1, m1, minor_vec_of(m1, r1), t);
        const Point2D q = Geometry::closest_point_on_ellipse(p, c2, m2, r2, s2, e2);
        if (!finite_pt(p) || !finite_pt(q)) {
            continue;
        }
        const double g = p.distance_to(q);
        if (std::isfinite(g) && g < best_g) {
            best_g = g;
            best_t = t;
            best = p;
        }
    }
    double lo = best_t - tspan / static_cast<double>(kScan);
    double hi = best_t + tspan / static_cast<double>(kScan);
    if (!full) {
        lo = std::max(t0, lo);
        hi = std::min(t0 + tspan, hi);
    }
    for (int k = 0; k < 50; ++k) {
        const double u1 = lo + (hi - lo) / 3.0;
        const double u2 = hi - (hi - lo) / 3.0;
        const Point2D p1 = eval_point(c1, m1, minor_vec_of(m1, r1), u1);
        const Point2D p2 = eval_point(c1, m1, minor_vec_of(m1, r1), u2);
        const Point2D q1 = Geometry::closest_point_on_ellipse(p1, c2, m2, r2, s2, e2);
        const Point2D q2 = Geometry::closest_point_on_ellipse(p2, c2, m2, r2, s2, e2);
        const double g1 = p1.distance_to(q1);
        const double g2 = p2.distance_to(q2);
        if (g1 < g2) {
            hi = u2;
        } else {
            lo = u1;
        }
    }
    const double t = 0.5 * (lo + hi);
    hit = eval_point(c1, m1, minor_vec_of(m1, r1), t);
    const Point2D q = Geometry::closest_point_on_ellipse(hit, c2, m2, r2, s2, e2);
    const double g = hit.distance_to(q);
    (void)best;
    return finite_pt(hit) && finite_pt(q) && std::isfinite(g) && g <= policy::GEOMETRIC_EPS;
}

[[nodiscard]] bool keep_ellipse_hit(const Point2D& hit, const Point2D& center, const Point2D& major,
                                    double ratio, double start, double end) noexcept {
    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(start, end, ns, span, full);
    if (full) {
        return true;
    }
    const Point2D minor = minor_vec_of(major, ratio);
    const Point2D start_pt = eval_point(center, major, minor, start);
    const Point2D end_pt = eval_point(center, major, minor, end);
    double t = 0.0;
    if (!finite_pt(start_pt) || !finite_pt(end_pt) ||
        !recover_param(hit, center, major, minor, t)) {
        return false;
    }
    return on_partial_arc(hit, t, start_pt, end_pt, ns, span);
}

[[nodiscard]] bool point_ellipse_hit(const Point2D& pt, const Point2D& center, const Point2D& major,
                                     double ratio, double start, double end, Point2D& hit) noexcept {
    const Point2D q = Geometry::closest_point_on_ellipse(pt, center, major, ratio, start, end);
    if (!finite_pt(q)) {
        return false;
    }
    const double d = pt.distance_to(q);
    if (!std::isfinite(d) || d > policy::GEOMETRIC_EPS) {
        return false;
    }
    hit = q;
    return true;
}

[[nodiscard]] bool point_on_circle_arc(const Point2D& p, const Point2D& center, double radius,
                                       double start, double end) noexcept {
    if (!(radius > 0.0)) {
        return p.distance_to(center) <= policy::GEOMETRIC_EPS;
    }
    const double ang = math::atan2(p.y - center.y, p.x - center.x);
    return detail::angle_on_arc(ang, start, end, radius);
}

[[nodiscard]] bool near_arc_ellipse(const Point2D& arc_center, double radius, double arc_start,
                                    double arc_end, const Point2D& ellipse_center,
                                    const Point2D& major, double ratio, double ellipse_start,
                                    double ellipse_end, Point2D& hit) noexcept {
    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(ellipse_start, ellipse_end, ns, span, full);
    const double t0 = full ? 0.0 : ns;
    const double tspan = full ? TWO_PI : span;
    constexpr int kScan = 128;
    double best_t = t0;
    double best_g = std::numeric_limits<double>::infinity();
    bool found = false;
    for (int i = 0; i <= kScan; ++i) {
        const double t = t0 + tspan * (static_cast<double>(i) / static_cast<double>(kScan));
        const Point2D p = eval_point(ellipse_center, major, minor_vec_of(major, ratio), t);
        if (!finite_pt(p) || !point_on_circle_arc(p, arc_center, radius, arc_start, arc_end)) {
            continue;
        }
        const double g = circle_gap(p, arc_center, radius);
        if (std::isfinite(g) && g < best_g) {
            best_g = g;
            best_t = t;
            found = true;
        }
    }
    if (!found) {
        return false;
    }
    double lo = best_t - tspan / static_cast<double>(kScan);
    double hi = best_t + tspan / static_cast<double>(kScan);
    if (!full) {
        lo = std::max(t0, lo);
        hi = std::min(t0 + tspan, hi);
    }
    for (int k = 0; k < 60; ++k) {
        const double m1 = lo + (hi - lo) / 3.0;
        const double m2 = hi - (hi - lo) / 3.0;
        const Point2D p1 = eval_point(ellipse_center, major, minor_vec_of(major, ratio), m1);
        const Point2D p2 = eval_point(ellipse_center, major, minor_vec_of(major, ratio), m2);
        const bool on1 = finite_pt(p1) && point_on_circle_arc(p1, arc_center, radius, arc_start, arc_end);
        const bool on2 = finite_pt(p2) && point_on_circle_arc(p2, arc_center, radius, arc_start, arc_end);
        const double g1 = on1 ? circle_gap(p1, arc_center, radius)
                              : std::numeric_limits<double>::infinity();
        const double g2 = on2 ? circle_gap(p2, arc_center, radius)
                              : std::numeric_limits<double>::infinity();
        if (g1 < g2) {
            hi = m2;
        } else {
            lo = m1;
        }
    }
    const double t = 0.5 * (lo + hi);
    hit = eval_point(ellipse_center, major, minor_vec_of(major, ratio), t);
    if (!finite_pt(hit) || !point_on_circle_arc(hit, arc_center, radius, arc_start, arc_end)) {
        hit = eval_point(ellipse_center, major, minor_vec_of(major, ratio), best_t);
    }
    const double g = circle_gap(hit, arc_center, radius);
    return finite_pt(hit) && point_on_circle_arc(hit, arc_center, radius, arc_start, arc_end) &&
           std::isfinite(g) && g <= policy::GEOMETRIC_EPS;
}

} // namespace

bool Geometry::intersect_circle_ellipse(const Point2D& circle_center, double radius,
                                        const Point2D& ellipse_center, const Point2D& major_axis,
                                        double axis_ratio, double ellipse_start, double ellipse_end,
                                        Point2D (&out_hits)[4], int& out_count) noexcept {
    out_count = 0;
    if (!finite_pt(circle_center) || !circle_ok(radius) || !std::isfinite(ellipse_start) ||
        !std::isfinite(ellipse_end) || !valid_ellipse(ellipse_center, major_axis, axis_ratio)) {
        return false;
    }
    if (coincident_circle_ellipse(circle_center, radius, ellipse_center, major_axis, axis_ratio)) {
        return false;
    }
    Point2D hits[4];
    int n = 0;
    if (!(radius > 0.0)) {
        Point2D hit;
        if (!point_ellipse_hit(circle_center, ellipse_center, major_axis, axis_ratio, ellipse_start,
                               ellipse_end, hit)) {
            return false;
        }
        hits[0] = hit;
        n = 1;
        return commit_hits(hits, n, out_hits, out_count);
    }

    const TrigPoly poly =
        circle_ellipse_poly(circle_center, radius, ellipse_center, major_axis, axis_ratio);
    double roots[8];
    const int nr = solve_trig_roots(poly, roots);
    if (nr < 0) {
        return false;
    }
    for (int i = 0; i < nr; ++i) {
        const Point2D hit =
            eval_point(ellipse_center, major_axis, minor_vec_of(major_axis, axis_ratio), roots[i]);
        if (!finite_pt(hit) || !on_circle(hit, circle_center, radius)) {
            continue;
        }
        if (!keep_ellipse_hit(hit, ellipse_center, major_axis, axis_ratio, ellipse_start,
                              ellipse_end)) {
            continue;
        }
        add_hit(hits, n, hit);
    }
    if (n == 0) {
        Point2D hit;
        if (near_circle_ellipse(circle_center, radius, ellipse_center, major_axis, axis_ratio,
                                ellipse_start, ellipse_end, hit) &&
            keep_ellipse_hit(hit, ellipse_center, major_axis, axis_ratio, ellipse_start,
                             ellipse_end)) {
            add_hit(hits, n, hit);
        }
    }
    if (n == 0) {
        return false;
    }
    sort_hits_by_circle(hits, n, circle_center);
    return commit_hits(hits, n, out_hits, out_count);
}

bool Geometry::intersect_arc_ellipse(const Point2D& arc_center, double radius, double arc_start,
                                     double arc_end, const Point2D& ellipse_center,
                                     const Point2D& major_axis, double axis_ratio,
                                     double ellipse_start, double ellipse_end,
                                     Point2D (&out_hits)[4], int& out_count) noexcept {
    out_count = 0;
    if (!std::isfinite(arc_start) || !std::isfinite(arc_end) || !finite_pt(arc_center) ||
        !circle_ok(radius) || !std::isfinite(ellipse_start) || !std::isfinite(ellipse_end) ||
        !valid_ellipse(ellipse_center, major_axis, axis_ratio)) {
        return false;
    }
    if (radius > 0.0 &&
        coincident_circle_ellipse(arc_center, radius, ellipse_center, major_axis, axis_ratio)) {
        if (positive_coincident_overlap_arc_ellipse(radius, arc_start, arc_end, major_axis,
                                                    ellipse_start, ellipse_end)) {
            return false;
        }
        Point2D hits[4];
        int n = 0;
        double sa = 0.0;
        double ca = 0.0;
        detail::sincos_reduced(arc_start, sa, ca);
        const Point2D arc_start_pt = arc_center + Point2D{ca * radius, sa * radius};
        detail::sincos_reduced(arc_end, sa, ca);
        const Point2D arc_end_pt = arc_center + Point2D{ca * radius, sa * radius};
        const Point2D ell_ends[2] = {
            eval_point(ellipse_center, major_axis, minor_vec_of(major_axis, axis_ratio), ellipse_start),
            eval_point(ellipse_center, major_axis, minor_vec_of(major_axis, axis_ratio), ellipse_end)};
        double ns_a = 0.0;
        double span_a = 0.0;
        bool full_a = false;
        circle_arc_span(arc_start, arc_end, ns_a, span_a, full_a);
        double ns_e = 0.0;
        double span_e = 0.0;
        bool full_e = false;
        ellipse_span(ellipse_start, ellipse_end, ns_e, span_e, full_e);
        if (!full_a) {
            if (keep_ellipse_hit(arc_start_pt, ellipse_center, major_axis, axis_ratio, ellipse_start,
                                 ellipse_end)) {
                add_hit(hits, n, arc_start_pt);
            }
            if (keep_ellipse_hit(arc_end_pt, ellipse_center, major_axis, axis_ratio, ellipse_start,
                                 ellipse_end)) {
                add_hit(hits, n, arc_end_pt);
            }
        }
        if (!full_e) {
            if (point_on_circle_arc(ell_ends[0], arc_center, radius, arc_start, arc_end)) {
                add_hit(hits, n, ell_ends[0]);
            }
            if (point_on_circle_arc(ell_ends[1], arc_center, radius, arc_start, arc_end)) {
                add_hit(hits, n, ell_ends[1]);
            }
        }
        if (n == 0) {
            return false;
        }
        sort_hits_by_circle(hits, n, arc_center);
        return commit_hits(hits, n, out_hits, out_count);
    }

    Point2D raw[4];
    int raw_n = 0;
    if (!intersect_circle_ellipse(arc_center, radius, ellipse_center, major_axis, axis_ratio,
                                  ellipse_start, ellipse_end, raw, raw_n)) {
        raw_n = 0;
    }
    Point2D hits[4];
    int n = 0;
    for (int i = 0; i < raw_n; ++i) {
        if (!(radius > 0.0)) {
            add_hit(hits, n, raw[i]);
            continue;
        }
        if (point_on_circle_arc(raw[i], arc_center, radius, arc_start, arc_end)) {
            add_hit(hits, n, raw[i]);
        }
    }
    if (radius > 0.0) {
        Point2D hit;
        if (near_arc_ellipse(arc_center, radius, arc_start, arc_end, ellipse_center, major_axis,
                             axis_ratio, ellipse_start, ellipse_end, hit) &&
            keep_ellipse_hit(hit, ellipse_center, major_axis, axis_ratio, ellipse_start,
                             ellipse_end)) {
            add_hit(hits, n, hit);
        }
    }
    if (n == 0) {
        return false;
    }
    sort_hits_by_circle(hits, n, arc_center);
    return commit_hits(hits, n, out_hits, out_count);
}

bool Geometry::intersect_ellipse_ellipse(const Point2D& c1, const Point2D& major1, double ratio1,
                                         double start1, double end1, const Point2D& c2,
                                         const Point2D& major2, double ratio2, double start2,
                                         double end2, Point2D (&out_hits)[4],
                                         int& out_count) noexcept {
    out_count = 0;
    if (!std::isfinite(start1) || !std::isfinite(end1) || !std::isfinite(start2) ||
        !std::isfinite(end2) || !valid_ellipse(c1, major1, ratio1) ||
        !valid_ellipse(c2, major2, ratio2)) {
        return false;
    }
    if (coincident_ellipses(c1, major1, ratio1, c2, major2, ratio2)) {
        if (positive_coincident_overlap_ellipses(major1, ratio1, start1, end1, major2, ratio2,
                                                 start2, end2)) {
            return false;
        }
        Point2D hits[4];
        int n = 0;
        const Point2D ends[4] = {eval_point(c1, major1, minor_vec_of(major1, ratio1), start1),
                                 eval_point(c1, major1, minor_vec_of(major1, ratio1), end1),
                                 eval_point(c2, major2, minor_vec_of(major2, ratio2), start2),
                                 eval_point(c2, major2, minor_vec_of(major2, ratio2), end2)};
        double ns1 = 0.0;
        double span1 = 0.0;
        bool full1 = false;
        ellipse_span(start1, end1, ns1, span1, full1);
        double ns2 = 0.0;
        double span2 = 0.0;
        bool full2 = false;
        ellipse_span(start2, end2, ns2, span2, full2);
        if (!full1) {
            if (keep_ellipse_hit(ends[0], c2, major2, ratio2, start2, end2)) {
                add_hit(hits, n, ends[0]);
            }
            if (keep_ellipse_hit(ends[1], c2, major2, ratio2, start2, end2)) {
                add_hit(hits, n, ends[1]);
            }
        }
        if (!full2) {
            if (keep_ellipse_hit(ends[2], c1, major1, ratio1, start1, end1)) {
                add_hit(hits, n, ends[2]);
            }
            if (keep_ellipse_hit(ends[3], c1, major1, ratio1, start1, end1)) {
                add_hit(hits, n, ends[3]);
            }
        }
        if (n == 0) {
            return false;
        }
        sort_hits_by_ellipse(hits, n, c1, major1, ratio1);
        return commit_hits(hits, n, out_hits, out_count);
    }

    const TrigPoly poly = ellipse_ellipse_poly(c1, major1, ratio1, c2, major2, ratio2);
    double roots[8];
    const int nr = solve_trig_roots(poly, roots);
    if (nr < 0) {
        return false;
    }
    Point2D hits[4];
    int n = 0;
    for (int i = 0; i < nr; ++i) {
        const Point2D hit = eval_point(c1, major1, minor_vec_of(major1, ratio1), roots[i]);
        if (!finite_pt(hit) || !on_ellipse_curve(hit, c2, major2, ratio2, 0.0, 0.0)) {
            continue;
        }
        if (!keep_ellipse_hit(hit, c1, major1, ratio1, start1, end1) ||
            !keep_ellipse_hit(hit, c2, major2, ratio2, start2, end2)) {
            continue;
        }
        add_hit(hits, n, hit);
    }
    if (n == 0) {
        Point2D hit;
        if (near_ellipse_ellipse(c1, major1, ratio1, start1, end1, c2, major2, ratio2, start2, end2,
                                 hit) &&
            keep_ellipse_hit(hit, c1, major1, ratio1, start1, end1) &&
            keep_ellipse_hit(hit, c2, major2, ratio2, start2, end2)) {
            add_hit(hits, n, hit);
        }
    }
    if (n == 0) {
        return false;
    }
    sort_hits_by_ellipse(hits, n, c1, major1, ratio1);
    return commit_hits(hits, n, out_hits, out_count);
}

} // namespace nscad::kernel
