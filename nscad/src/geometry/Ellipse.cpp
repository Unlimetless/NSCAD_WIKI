// NSCAD 2D CAD Kernel - L2 ellipse primitives (SRP: one file, one
// responsibility - document-free ellipse point, box, closest point,
// tessellation, and line hits). Pure math, no database dependencies.
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/tolerance.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace nscad::kernel {

namespace {

[[nodiscard]] bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

[[nodiscard]] Point2D nan_point() noexcept {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    return {nan, nan};
}

[[nodiscard]] Point2D minor_vec_of(const Point2D& major_axis, double axis_ratio) noexcept {
    return {-major_axis.y * axis_ratio, major_axis.x * axis_ratio};
}

[[nodiscard]] bool valid_ratio(double axis_ratio) noexcept {
    return std::isfinite(axis_ratio) && axis_ratio > 0.0 && axis_ratio <= 1.0;
}

[[nodiscard]] bool valid_ellipse(const Point2D& center, const Point2D& major_axis,
                                 double axis_ratio) noexcept {
    if (!finite_pt(center) || !finite_pt(major_axis) || !valid_ratio(axis_ratio)) {
        return false;
    }
    const double a_len = major_axis.length();
    return std::isfinite(a_len) && !policy::is_zero(a_len);
}

[[nodiscard]] Point2D eval_point(const Point2D& center, const Point2D& major_axis,
                                 const Point2D& minor_vec, double t) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(t, s, c);
    return center + major_axis * c + minor_vec * s;
}

void ellipse_span(double start_angle, double end_angle, double& ns, double& span,
                  bool& full) noexcept {
    ns = Geometry::normalize_angle(start_angle);
    const double ne = Geometry::normalize_angle(end_angle);
    span = ne - ns;
    if (span < 0.0) {
        span += TWO_PI;
    }
    full = span <= policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS;
}

[[nodiscard]] bool recover_param(const Point2D& hit, const Point2D& center,
                                 const Point2D& major_axis, const Point2D& minor_vec,
                                 double& t) noexcept {
    const double a2 = major_axis.length_sq();
    const double b2 = minor_vec.length_sq();
    if (!(a2 > 0.0) || !(b2 > 0.0)) {
        return false;
    }
    const Point2D rel = hit - center;
    const double c = rel.dot(major_axis) / a2;
    const double s = rel.dot(minor_vec) / b2;
    if (!std::isfinite(c) || !std::isfinite(s)) {
        return false;
    }
    t = math::atan2(s, c);
    return std::isfinite(t);
}

[[nodiscard]] bool on_partial_arc(const Point2D& hit, double t, const Point2D& start_pt,
                                  const Point2D& end_pt, double ns, double span) noexcept {
    if (hit.distance_to(start_pt) <= policy::GEOMETRIC_EPS ||
        hit.distance_to(end_pt) <= policy::GEOMETRIC_EPS) {
        return true;
    }
    double cur = Geometry::normalize_angle(t);
    if (!std::isfinite(cur)) {
        return false;
    }
    if (cur < ns) {
        cur += TWO_PI;
    }
    return cur >= ns && cur <= ns + span;
}

[[nodiscard]] double line_distance(const Point2D& pt, const Point2D& p1,
                                   const Point2D& u) noexcept {
    const Point2D foot = p1 + u * (pt - p1).dot(u);
    return pt.distance_to(foot);
}

[[nodiscard]] Point2D project_to_line(const Point2D& pt, const Point2D& p1,
                                      const Point2D& u) noexcept {
    return p1 + u * (pt - p1).dot(u);
}

[[nodiscard]] Point2D to_unit(const Point2D& p, const Point2D& center, const Point2D& u_hat,
                              const Point2D& v_hat, double a, double b) noexcept {
    const Point2D rel = p - center;
    return {rel.dot(u_hat) / a, rel.dot(v_hat) / b};
}

[[nodiscard]] Point2D from_unit(const Point2D& q, const Point2D& center,
                                const Point2D& major_axis, const Point2D& minor_vec) noexcept {
    return center + major_axis * q.x + minor_vec * q.y;
}

// Scaled Eberly closest point on the axis-aligned ellipse
// x^2/a^2 + y^2/b^2 = 1 for a query in the closed first quadrant, a >= b > 0.
// The iteration runs until the bisection interval collapses, so a tiny
// axis_ratio cannot leave a coarse residual. r0 = (a/b)^2 is never formed.
void closest_aligned(double a, double b, double y0, double y1, double& x0,
                     double& x1) noexcept {
    if (y1 > 0.0) {
        if (y0 > 0.0) {
            const double z0 = y0 / a;
            const double z1 = y1 / b;
            const double g = z0 * z0 + z1 * z1 - 1.0;
            if (g < 0.0 || g > 0.0) {
                const double rho = b / a;
                const double rho2 = rho * rho;
                auto f_of = [&](double s) noexcept {
                    const double d0 = s * rho2 + 1.0;
                    const double d1 = s + 1.0;
                    if (!(d0 > 0.0) || !(d1 > 0.0)) {
                        return std::numeric_limits<double>::quiet_NaN();
                    }
                    const double r0 = z0 / d0;
                    const double r1 = z1 / d1;
                    return r0 * r0 + r1 * r1 - 1.0;
                };
                double s0 = z1 - 1.0;
                double s1 = 0.0;
                if (g < 0.0) {
                    s1 = 0.0;
                } else {
                    const double n0 = (rho2 > 0.0) ? (z0 / rho2) : std::numeric_limits<double>::infinity();
                    s1 = math::hypot(n0, z1) - 1.0;
                    if (!std::isfinite(s1) || !(s1 > s0)) {
                        s1 = std::max(1.0, std::fabs(s0) + 1.0);
                        for (int k = 0; k < 64 && f_of(s1) > 0.0; ++k) {
                            s1 *= 2.0;
                            if (!std::isfinite(s1)) {
                                break;
                            }
                        }
                    }
                }
                double s = 0.0;
                for (int i = 0; i < 1074; ++i) {
                    s = 0.5 * (s0 + s1);
                    if (!(s > s0) || !(s < s1)) {
                        break;
                    }
                    const double gi = f_of(s);
                    if (!std::isfinite(gi)) {
                        break;
                    }
                    if (gi > 0.0) {
                        s0 = s;
                    } else {
                        s1 = s;
                    }
                }
                const double d0 = s * rho2 + 1.0;
                x0 = (d0 > 0.0) ? (y0 / d0) : y0;
                x1 = y1 / (s + 1.0);
            } else {
                x0 = y0;
                x1 = y1;
            }
        } else {
            x0 = 0.0;
            x1 = b;
        }
    } else {
        const double denom0 = a * a - b * b;
        const double numer0 = a * y0;
        if (numer0 < denom0) {
            const double xde0 = numer0 / denom0;
            x0 = a * xde0;
            const double inside = std::max(0.0, 1.0 - xde0 * xde0);
            x1 = b * std::sqrt(inside);
        } else {
            x0 = a;
            x1 = 0.0;
        }
    }
}

[[nodiscard]] double dist_deriv(double t, double a, double b, double qx, double qy) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(t, s, c);
    return (b * b - a * a) * s * c + a * qx * s - b * qy * c;
}

void consider_closest(const Point2D& query, const Point2D& cand, Point2D& best,
                      double& best_d) noexcept {
    if (!finite_pt(cand)) {
        return;
    }
    const double d = query.distance_to(cand);
    if (!std::isfinite(d)) {
        return;
    }
    if (d < best_d) {
        best_d = d;
        best = cand;
    }
}

[[nodiscard]] double ccw_delta(double t0, double t1) noexcept {
    double d = t1 - t0;
    if (d < 0.0) {
        d += TWO_PI;
    }
    return d;
}

[[nodiscard]] double sagitta(const Point2D& a, const Point2D& b, const Point2D& mid) noexcept {
    return Geometry::distance_to_segment(mid, a, b);
}

} // namespace

Point2D Geometry::ellipse_point(const Point2D& center, const Point2D& major_axis,
                                double axis_ratio, double t) noexcept {
    if (!std::isfinite(t) || !valid_ellipse(center, major_axis, axis_ratio)) {
        return nan_point();
    }
    const Point2D p = eval_point(center, major_axis, minor_vec_of(major_axis, axis_ratio), t);
    if (!finite_pt(p)) {
        return nan_point();
    }
    return p;
}

Bounds2D Geometry::ellipse_bounds(const Point2D& center, const Point2D& major_axis,
                                  double axis_ratio, double start_angle,
                                  double end_angle) noexcept {
    Bounds2D b;
    if (!finite_pt(center) || !finite_pt(major_axis) || !valid_ratio(axis_ratio) ||
        !std::isfinite(start_angle) || !std::isfinite(end_angle)) {
        return b;
    }
    const double a_len = major_axis.length();
    if (!std::isfinite(a_len)) {
        return b;
    }
    if (policy::is_zero(a_len)) {
        b.expand(center);
        return b;
    }

    const double b_len = a_len * axis_ratio;
    const Point2D minor_vec = minor_vec_of(major_axis, axis_ratio);

    const double phi = math::atan2(major_axis.y, major_axis.x);
    double ss = 0.0;
    double cc = 0.0;
    math::sincos(phi, ss, cc);
    const double hw = std::sqrt(a_len * a_len * cc * cc + b_len * b_len * ss * ss);
    const double hh = std::sqrt(a_len * a_len * ss * ss + b_len * b_len * cc * cc);
    if (!std::isfinite(hw) || !std::isfinite(hh) || !std::isfinite(b_len) ||
        !finite_pt(minor_vec)) {
        return b;
    }

    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(start_angle, end_angle, ns, span, full);
    if (!std::isfinite(ns) || !std::isfinite(span)) {
        return b;
    }

    if (full) {
        b.expand(Point2D{center.x - hw, center.y - hh});
        b.expand(Point2D{center.x + hw, center.y + hh});
        return b;
    }

    double sin_s = 0.0;
    double cos_s = 0.0;
    detail::sincos_reduced(start_angle, sin_s, cos_s);
    double sin_e = 0.0;
    double cos_e = 0.0;
    detail::sincos_reduced(end_angle, sin_e, cos_e);
    const Point2D ps = center + major_axis * cos_s + minor_vec * sin_s;
    const Point2D pe = center + major_axis * cos_e + minor_vec * sin_e;
    b.expand(ps);
    b.expand(pe);

    const double tx1 = math::atan2(minor_vec.x, major_axis.x);
    const double tx2 = tx1 + PI;
    const double ty1 = math::atan2(minor_vec.y, major_axis.y);
    const double ty2 = ty1 + PI;
    const double candidates[4] = {tx1, tx2, ty1, ty2};
    for (double c : candidates) {
        double test_c = normalize_angle(c);
        if (test_c < ns) {
            test_c += TWO_PI;
        }
        if (test_c >= ns && test_c <= ns + span) {
            double sin_c = 0.0;
            double cos_c = 0.0;
            math::sincos(c, sin_c, cos_c);
            b.expand(center + major_axis * cos_c + minor_vec * sin_c);
        }
    }
    if (b.is_empty() || !std::isfinite(b.min_pt.x) || !std::isfinite(b.min_pt.y) ||
        !std::isfinite(b.max_pt.x) || !std::isfinite(b.max_pt.y)) {
        return {};
    }
    return b;
}

Point2D Geometry::closest_point_on_ellipse(const Point2D& pt, const Point2D& center,
                                           const Point2D& major_axis, double axis_ratio,
                                           double start_angle, double end_angle) noexcept {
    if (!finite_pt(pt) || !std::isfinite(start_angle) || !std::isfinite(end_angle) ||
        !valid_ellipse(center, major_axis, axis_ratio)) {
        return nan_point();
    }

    const double a = major_axis.length();
    const double b = a * axis_ratio;
    const Point2D u_hat = major_axis / a;
    const Point2D v_hat{-u_hat.y, u_hat.x};
    const Point2D rel = pt - center;
    const double qx = rel.dot(u_hat);
    const double qy = rel.dot(v_hat);
    if (!std::isfinite(qx) || !std::isfinite(qy) || !std::isfinite(b) || !(b > 0.0)) {
        return nan_point();
    }

    const double y0 = std::fabs(qx);
    const double y1 = std::fabs(qy);
    double x0 = 0.0;
    double x1 = 0.0;
    closest_aligned(a, b, y0, y1, x0, x1);
    if (qx < 0.0) {
        x0 = -x0;
    }
    if (qy < 0.0) {
        x1 = -x1;
    }
    const Point2D full_hit = center + u_hat * x0 + v_hat * x1;
    if (!finite_pt(full_hit)) {
        return nan_point();
    }

    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(start_angle, end_angle, ns, span, full);
    if (full) {
        return full_hit;
    }

    const Point2D minor_vec = minor_vec_of(major_axis, axis_ratio);
    const Point2D start_pt = eval_point(center, major_axis, minor_vec, start_angle);
    const Point2D end_pt = eval_point(center, major_axis, minor_vec, end_angle);
    if (!finite_pt(start_pt) || !finite_pt(end_pt)) {
        return nan_point();
    }

    Point2D best = start_pt;
    double best_d = pt.distance_to(start_pt);
    consider_closest(pt, end_pt, best, best_d);

    double t_full = 0.0;
    if (recover_param(full_hit, center, major_axis, minor_vec, t_full) &&
        on_partial_arc(full_hit, t_full, start_pt, end_pt, ns, span)) {
        consider_closest(pt, full_hit, best, best_d);
    }

    constexpr int kSamples = 64;
    double prev_t = ns;
    double prev_f = dist_deriv(prev_t, a, b, qx, qy);
    if (std::isfinite(prev_f) && !(prev_f < 0.0 || prev_f > 0.0)) {
        consider_closest(pt, eval_point(center, major_axis, minor_vec, prev_t), best, best_d);
    }
    for (int i = 1; i <= kSamples; ++i) {
        const double t = ns + span * (static_cast<double>(i) / static_cast<double>(kSamples));
        const double f = dist_deriv(t, a, b, qx, qy);
        if (std::isfinite(f) && !(f < 0.0 || f > 0.0)) {
            consider_closest(pt, eval_point(center, major_axis, minor_vec, t), best, best_d);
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
                const double fm = dist_deriv(mid, a, b, qx, qy);
                if (!std::isfinite(fm)) {
                    break;
                }
                if (!(fm < 0.0 || fm > 0.0)) {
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
            const double root = 0.5 * (lo + hi);
            consider_closest(pt, eval_point(center, major_axis, minor_vec, root), best, best_d);
        }
        prev_t = t;
        prev_f = f;
    }
    return best;
}

std::vector<Point2D> Geometry::tessellate_ellipse(const Point2D& center,
                                                  const Point2D& major_axis, double axis_ratio,
                                                  double start_angle, double end_angle,
                                                  double max_chord_error) noexcept {
    if (!std::isfinite(start_angle) || !std::isfinite(end_angle) ||
        !std::isfinite(max_chord_error) || max_chord_error <= 0.0 ||
        !valid_ellipse(center, major_axis, axis_ratio)) {
        return {};
    }

    const Point2D minor_vec = minor_vec_of(major_axis, axis_ratio);
    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(start_angle, end_angle, ns, span, full);

    std::vector<double> ts;
    std::vector<Point2D> pts;
    if (full) {
        ts.reserve(256);
        pts.reserve(256);
        for (int i = 0; i < 4; ++i) {
            const double t = static_cast<double>(i) * (TWO_PI * 0.25);
            const Point2D p = eval_point(center, major_axis, minor_vec, t);
            if (!finite_pt(p)) {
                return {};
            }
            ts.push_back(t);
            pts.push_back(p);
        }
    } else {
        ts.reserve(257);
        pts.reserve(257);
        const double t0 = ns;
        const double t1 = ns + span;
        const double tm = ns + 0.5 * span;
        const Point2D p0 = eval_point(center, major_axis, minor_vec, start_angle);
        const Point2D pm = eval_point(center, major_axis, minor_vec, tm);
        const Point2D p1 = eval_point(center, major_axis, minor_vec, end_angle);
        if (!finite_pt(p0) || !finite_pt(pm) || !finite_pt(p1)) {
            return {};
        }
        ts.push_back(t0);
        ts.push_back(tm);
        ts.push_back(t1);
        pts.push_back(p0);
        pts.push_back(pm);
        pts.push_back(p1);
    }

    const std::size_t cap = full ? std::size_t{256} : std::size_t{257};
    while (pts.size() < cap) {
        double worst = 0.0;
        std::size_t worst_i = 0;
        const std::size_t nseg = full ? pts.size() : (pts.size() - 1);
        for (std::size_t i = 0; i < nseg; ++i) {
            const std::size_t j = full ? ((i + 1) % pts.size()) : (i + 1);
            const double t_mid = ts[i] + 0.5 * ccw_delta(ts[i], ts[j]);
            const Point2D mid = eval_point(center, major_axis, minor_vec, t_mid);
            if (!finite_pt(mid)) {
                return {};
            }
            const double sag = sagitta(pts[i], pts[j], mid);
            if (!std::isfinite(sag)) {
                return {};
            }
            if (sag > worst) {
                worst = sag;
                worst_i = i;
            }
        }
        if (!(worst > max_chord_error)) {
            break;
        }
        const std::size_t j = full ? ((worst_i + 1) % pts.size()) : (worst_i + 1);
        double t_j = ts[j];
        if (full && t_j < ts[worst_i]) {
            t_j += TWO_PI;
        }
        const double t_mid = ts[worst_i] + 0.5 * (t_j - ts[worst_i]);
        const Point2D mid = eval_point(center, major_axis, minor_vec, t_mid);
        if (!finite_pt(mid)) {
            return {};
        }
        ts.insert(ts.begin() + static_cast<std::ptrdiff_t>(worst_i + 1), t_mid);
        pts.insert(pts.begin() + static_cast<std::ptrdiff_t>(worst_i + 1), mid);
    }
    return pts;
}

bool Geometry::intersect_line_ellipse(const Point2D& p1, const Point2D& p2,
                                      const Point2D& center, const Point2D& major_axis,
                                      double axis_ratio, double start_angle, double end_angle,
                                      Point2D& out_i1, Point2D& out_i2, int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(start_angle) ||
        !std::isfinite(end_angle) || !valid_ellipse(center, major_axis, axis_ratio)) {
        return false;
    }
    const Point2D d = p2 - p1;
    const double len_sq = d.dot(d);
    if (detail::is_degenerate_length_sq(len_sq)) {
        return false;
    }
    const double len = std::sqrt(len_sq);
    if (!std::isfinite(len) || !(len > 0.0)) {
        return false;
    }
    const Point2D u = d * (1.0 / len);

    const double a = major_axis.length();
    const double b = a * axis_ratio;
    const Point2D minor_vec = minor_vec_of(major_axis, axis_ratio);
    const Point2D u_hat = major_axis / a;
    const Point2D v_hat{-u_hat.y, u_hat.x};
    if (!std::isfinite(a) || !std::isfinite(b) || !(a > 0.0) || !(b > 0.0)) {
        return false;
    }

    const Point2D p0 = project_to_line(center, p1, u);
    const Point2D q0 = to_unit(p0, center, u_hat, v_hat, a, b);
    if (!finite_pt(p0) || !finite_pt(q0)) {
        return false;
    }
    const Point2D du{u.dot(u_hat) / a, u.dot(v_hat) / b};
    const double dlen = math::hypot(du.x, du.y);
    if (!finite_pt(du) || !std::isfinite(dlen) || !(dlen > 0.0)) {
        return false;
    }
    const Point2D ud = du * (1.0 / dlen);
    const Point2D foot = q0 + ud * (Point2D{0.0, 0.0} - q0).dot(ud);
    const double h = foot.length();
    if (!finite_pt(foot) || !std::isfinite(h)) {
        return false;
    }

    Point2D hits[2];
    int n_hits = 0;
    if (h > 1.0) {
        const Point2D nrm{-u.y, u.x};
        const double t_sup = math::atan2(minor_vec.dot(nrm), major_axis.dot(nrm));
        if (!std::isfinite(t_sup)) {
            return false;
        }
        const Point2D c1 = eval_point(center, major_axis, minor_vec, t_sup);
        const Point2D c2 = eval_point(center, major_axis, minor_vec, t_sup + PI);
        if (!finite_pt(c1) || !finite_pt(c2)) {
            return false;
        }
        const double d1 = line_distance(c1, p1, u);
        const double d2 = line_distance(c2, p1, u);
        if (!std::isfinite(d1) || !std::isfinite(d2)) {
            return false;
        }
        const Point2D nearer = (d1 <= d2) ? c1 : c2;
        const double best = (d1 <= d2) ? d1 : d2;
        if (best > policy::GEOMETRIC_EPS) {
            return false;
        }
        hits[0] = project_to_line(nearer, p1, u);
        n_hits = 1;
    } else {
        const double w = (h < 1.0) ? std::sqrt((1.0 - h) * (1.0 + h)) : 0.0;
        if (!std::isfinite(w)) {
            return false;
        }
        if (2.0 * w <= 0.0 || h >= 1.0) {
            hits[0] = from_unit(foot, center, major_axis, minor_vec);
            n_hits = 1;
        } else {
            const Point2D uhit1 = foot - ud * w;
            const Point2D uhit2 = foot + ud * w;
            hits[0] = from_unit(uhit1, center, major_axis, minor_vec);
            hits[1] = from_unit(uhit2, center, major_axis, minor_vec);
            n_hits = 2;
            const double s0 = (hits[0] - p1).dot(u);
            const double s1 = (hits[1] - p1).dot(u);
            if (s1 < s0) {
                const Point2D tmp = hits[0];
                hits[0] = hits[1];
                hits[1] = tmp;
            }
            if (hits[0].distance_to(hits[1]) <= policy::GEOMETRIC_EPS) {
                hits[0] = Point2D{(hits[0].x + hits[1].x) * 0.5, (hits[0].y + hits[1].y) * 0.5};
                n_hits = 1;
            }
        }
    }
    if ((n_hits >= 1 && !finite_pt(hits[0])) || (n_hits == 2 && !finite_pt(hits[1]))) {
        return false;
    }

    double ns = 0.0;
    double span = 0.0;
    bool full = false;
    ellipse_span(start_angle, end_angle, ns, span, full);
    if (!full) {
        const Point2D start_pt = eval_point(center, major_axis, minor_vec, start_angle);
        const Point2D end_pt = eval_point(center, major_axis, minor_vec, end_angle);
        if (!finite_pt(start_pt) || !finite_pt(end_pt)) {
            return false;
        }
        Point2D kept[2];
        int n_kept = 0;
        for (int i = 0; i < n_hits; ++i) {
            double t = 0.0;
            if (!recover_param(hits[i], center, major_axis, minor_vec, t)) {
                return false;
            }
            if (on_partial_arc(hits[i], t, start_pt, end_pt, ns, span)) {
                kept[n_kept++] = hits[i];
            }
        }
        if (n_kept == 0) {
            return false;
        }
        hits[0] = kept[0];
        if (n_kept == 2) {
            hits[1] = kept[1];
        }
        n_hits = n_kept;
    }

    out_i1 = hits[0];
    if (n_hits == 2) {
        out_i2 = hits[1];
    }
    out_count = n_hits;
    return true;
}

} // namespace nscad::kernel
