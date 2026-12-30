// NSCAD 2D CAD Kernel - Geometry helpers (SRP: one file, one
// responsibility - pure geometric primitives on Point2D). Owns the
// Geometry namespace: distance, closest_point_on_segment, line_intersect,
// segment_intersect, normalize_angle, deg_to_rad, rad_to_deg. Pure math,
// no state, no database dependencies.
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/precision.hpp"
#include "internal/arc_angle.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include "math/TrigPayneHanek.hpp"
#include "math/TrigReduce.hpp"
#include <cstdint>

namespace nscad::kernel {

namespace {
// Finite-input predicate shared by the geometric predicates below:
// a single NaN/Inf coordinate must never turn into a "successful" result.
[[nodiscard]] bool finite_pt(const Point2D& p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y); }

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

[[nodiscard]] bool dd_negative(double hi, double lo) noexcept {
    return hi < 0.0 || (hi <= 0.0 && lo < 0.0);
}

[[nodiscard]] bool dd_zero(double hi, double lo) noexcept {
    return !(hi > 0.0 || lo > 0.0 || hi < 0.0 || lo < 0.0);
}

[[nodiscard]] double dd_to_double(double hi, double lo) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, lo, s, e);
    return s + e;
}

// An Arc segment in its chord frame: P(phi) = mid + t r sin(phi)
// + n (s - 2 r sin(phi / 2) squared) for phi in [-half, half], with t the
// unit chord direction, n the unit normal towards the arc, s the sagitta
// and half = 2 atan |bulge|; phi = 0 is the arc midpoint and -half is p1.
// Each term is of the size of the result. A point taken from the centre,
// centre + r (cos, sin), carries an error of about u r = u c c / (8 s) for
// the unit roundoff u, which exceeds 1e-6 at a sagitta of 1e-6 once the
// chord c passes about 268 m.
struct ChordFrame {
    Point2D mid;
    Point2D t;
    Point2D n;
    double r;
    double s;
    double half;

    [[nodiscard]] Point2D at(double phi) const noexcept {
        const double h = math::sin(0.5 * phi);
        return mid + t * (r * math::sin(phi)) + n * (s - 2.0 * r * h * h);
    }
};

[[nodiscard]] ChordFrame chord_frame(const Point2D& p1, const Point2D& p2, double bulge,
                                     const BulgeArc& arc) noexcept {
    const Point2D v = p2 - p1;
    const double c = v.length();
    const Point2D t = v / c;
    const double side = bulge > 0.0 ? 1.0 : -1.0;
    return ChordFrame{(p1 + p2) * 0.5, t, Point2D{side * t.y, -side * t.x}, arc.radius,
                      0.5 * std::abs(bulge) * c, 0.5 * std::abs(arc.sweep)};
}
} // namespace

double Geometry::distance(const Point2D& a, const Point2D& b) noexcept {
    return a.distance_to(b);
}

Point2D Geometry::closest_point_on_segment(const Point2D& pt, const Point2D& seg_a, const Point2D& seg_b) noexcept {
    if (!finite_pt(pt) || !finite_pt(seg_a) || !finite_pt(seg_b)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    const Point2D v = seg_b - seg_a;
    const Point2D w = pt - seg_a;

    const double c2 = v.dot(v);   // |v|^2
    if (c2 <= 0.0) {
        return seg_a;             // zero-length (degenerate) segment
    }

    const double c1 = w.dot(v);
    if (c1 <= 0.0) {
        return seg_a;
    }
    if (c1 >= c2) {
        return seg_b;
    }

    return seg_a + v * (c1 / c2);
}

double Geometry::distance_to_segment(const Point2D& pt, const Point2D& seg_a, const Point2D& seg_b) noexcept {
    if (!finite_pt(pt) || !finite_pt(seg_a) || !finite_pt(seg_b)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const Point2D closest = closest_point_on_segment(pt, seg_a, seg_b);
    return distance(pt, closest);
}

bool Geometry::intersect_lines(const Point2D& p1, const Point2D& p2,
                               const Point2D& p3, const Point2D& p4,
                               Point2D& out_intersection) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();

    // Relative parallel test (scale-aware at 8-digit coordinates).
    // !(abs(det) > rhs) rejects a NaN determinant or a NaN length product.
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > policy::PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }

    const Point2D d31 = p3 - p1;
    const double rhs = d31.cross(d2);
    if (!std::isfinite(rhs)) {
        return false;
    }
    const double t = rhs / det;
    if (!std::isfinite(t)) {
        return false;
    }
    const Point2D hit = p1 + d1 * t;
    if (!finite_pt(hit)) {
        return false;
    }
    out_intersection = hit;
    return true;
}

bool Geometry::intersect_segments(const Point2D& p1, const Point2D& p2,
                                  const Point2D& p3, const Point2D& p4,
                                  Point2D& out_intersection) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }

    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();

    // Length-scaled relative parallel test (detail::segment_parallel_tol).
    // Zero-length segments fail this test. !(abs(det) > rhs) rejects NaN.
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > detail::segment_parallel_tol(len1, len2) * len1 * len2)) {
        return false;
    }

    const Point2D d31 = p3 - p1;
    const double rhs_t = d31.cross(d2);
    const double rhs_u = d31.cross(d1);
    if (!std::isfinite(rhs_t) || !std::isfinite(rhs_u)) {
        return false;
    }
    const double t = rhs_t / det;
    const double u = rhs_u / det;
    if (!std::isfinite(t) || !std::isfinite(u)) {
        return false;
    }
    // Length-scaled GEOMETRIC_EPS window on both segments.
    if (detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)) {
        const double clamped_t = std::clamp(t, 0.0, 1.0);
        const Point2D hit = p1 + d1 * clamped_t;
        if (!finite_pt(hit)) {
            return false;
        }
        out_intersection = hit;
        return true;
    }

    return false;
}

bool Geometry::segments_overlap(const Point2D& p1, const Point2D& p2,
                                const Point2D& p3, const Point2D& p4) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(len1) || !std::isfinite(len2)) {
        return false;
    }
    if (policy::is_zero(len1) || policy::is_zero(len2)) {
        return false;   // degenerate (near-zero) segment
    }

    // Must be (nearly) parallel. !(abs(cross) <= rhs) rejects NaN.
    const double cross = d1.cross(d2);
    if (!std::isfinite(cross) ||
        !(std::abs(cross) <= policy::PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }

    // Both endpoints of each segment must lie on the other supporting line.
    const double dist3 = std::abs((p3 - p1).cross(d1)) / len1;
    const double dist4 = std::abs((p4 - p1).cross(d1)) / len1;
    const double dist1 = std::abs((p1 - p3).cross(d2)) / len2;
    const double dist2 = std::abs((p2 - p3).cross(d2)) / len2;
    if (!std::isfinite(dist3) || !std::isfinite(dist4) ||
        !std::isfinite(dist1) || !std::isfinite(dist2)) {
        return false;
    }
    if (dist3 > policy::GEOMETRIC_EPS || dist4 > policy::GEOMETRIC_EPS ||
        dist1 > policy::GEOMETRIC_EPS || dist2 > policy::GEOMETRIC_EPS) {
        return false;
    }

    // 1D interval overlap on both axes, each with length-scaled slack.
    const double t3 = (p3 - p1).dot(d1) / (len1 * len1);
    const double t4 = (p4 - p1).dot(d1) / (len1 * len1);
    const double u1 = (p1 - p3).dot(d2) / (len2 * len2);
    const double u2 = (p2 - p3).dot(d2) / (len2 * len2);
    if (!std::isfinite(t3) || !std::isfinite(t4) ||
        !std::isfinite(u1) || !std::isfinite(u2)) {
        return false;
    }
    const double tlo = std::min(t3, t4);
    const double thi = std::max(t3, t4);
    const double ulo = std::min(u1, u2);
    const double uhi = std::max(u1, u2);
    const bool on1 = !detail::param_after_end(tlo, len1) && !detail::param_before_start(thi, len1);
    const bool on2 = !detail::param_after_end(ulo, len2) && !detail::param_before_start(uhi, len2);
    return on1 && on2;
}

double Geometry::signed_area(std::span<const Point2D> pts) noexcept {
    for (const Point2D& p : pts) {
        if (!finite_pt(p)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    const std::size_t n = pts.size();
    if (n < 3) {
        return 0.0;
    }

    // Translation-invariant shoelace (fan around vertex 0): subtracting the
    // anchor keeps intermediate magnitudes at the polygon EXTENT scale, so
    // accuracy is preserved even at large coordinate magnitudes inside the envelope.
    const Point2D& o = pts[0];
    double sum = 0.0;
    for (std::size_t i = 1; i + 1 < n; ++i) {
        sum += (pts[i] - o).cross(pts[i + 1] - o);
    }
    return 0.5 * sum;
}

double Geometry::angle(const Point2D& from, const Point2D& to) noexcept {
    if (!finite_pt(from) || !finite_pt(to)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return math::atan2(to.y - from.y, to.x - from.x);
}

double Geometry::normalize_angle(double rad) noexcept {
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

Geometry::ClipLineResult Geometry::clip_line_to_box(const Point2D& p1, const Point2D& p2, const Bounds2D& box) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(box.min_pt) || !finite_pt(box.max_pt)) {
        return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    if (box.is_empty()) {
        return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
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
            if (q < 0.0) return false;
        } else if (p < 0.0) {
            const double t = q / p;
            if (t > t1) return false;
            if (t > t0) t0 = t;
        } else {
            const double t = q / p;
            if (t < t0) return false;
            if (t < t1) t1 = t;
        }
        return true;
    };

    if (!clip_edge(-dx, p1.x - xmin)) return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    if (!clip_edge(dx, xmax - p1.x))  return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    if (!clip_edge(-dy, p1.y - ymin)) return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    if (!clip_edge(dy, ymax - p1.y))  return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};

    Point2D enter{p1.x + t0 * dx, p1.y + t0 * dy};
    Point2D exit{p1.x + t1 * dx, p1.y + t1 * dy};

    enter.x = std::clamp(enter.x, xmin, xmax);
    enter.y = std::clamp(enter.y, ymin, ymax);
    exit.x = std::clamp(exit.x, xmin, xmax);
    exit.y = std::clamp(exit.y, ymin, ymax);

    if (!finite_pt(enter) || !finite_pt(exit)) {
        return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    return ClipLineResult{true, enter, exit};
}

std::pair<Point2D, Point2D> Geometry::extend_segment(const Point2D& p1, const Point2D& p2,
                                                     double d1, double d2) noexcept {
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

std::vector<Point2D> Geometry::offset_polygon_variable(
    const std::vector<Point2D>& polygon,
    std::span<const double> edge_insets) noexcept {
    const std::size_t n = polygon.size();
    if (n < 3 || edge_insets.size() < n) {
        return {};
    }
    // non-finite input or overflow -> failure, never a NaN success
    for (const double inset : edge_insets) {
        if (!std::isfinite(inset)) {
            return {};
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (!finite_pt(polygon[i])) {
            return {};
        }
    }
    Polygon2D poly(polygon);
    Polygon2D result = offset_edges(poly, edge_insets);
    for (const Point2D& v : result.vertices) {
        if (!finite_pt(v)) {
            return {};
        }
    }
    return result.vertices;
}

// The one bulge rule (see BulgeKind). It used to be |bulge|
// against BULGE_EPS = 1e-12 in six places with three operators; a bulge
// alone does not say whether a segment is curved, its chord does as well.
BulgeKind Geometry::bulge_kind(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return BulgeKind::Degenerate;
    }
    const double chord = (p2 - p1).length();
    if (!std::isfinite(chord)) {
        return BulgeKind::Degenerate;
    }
    const double sagitta = 0.5 * std::abs(bulge) * chord;
    if (sagitta <= policy::GEOMETRIC_EPS) {
        return BulgeKind::Straight;
    }
    if (chord <= policy::GEOMETRIC_EPS) {
        return BulgeKind::Degenerate;
    }
    return BulgeKind::Arc;
}

bool Geometry::is_arc_bulge(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    return bulge_kind(p1, p2, bulge) == BulgeKind::Arc;
}

bool Geometry::bulge_arc(const Point2D& p1, const Point2D& p2, double bulge,
                         BulgeArc& out) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    // Only an Arc segment has an arc.
    if (bulge_kind(p1, p2, bulge) != BulgeKind::Arc) {
        return false;
    }
    const Point2D v = p2 - p1;
    const double chord_sq = v.length_sq();
    if (!std::isfinite(chord_sq)) {
        return false;
    }

    // A positive bulge turns counter-clockwise from p1 to p2, so
    // its arc lies on the right of p1 to p2 and the centre of an arc under
    // a semicircle lies on the left. right is the right normal of p1 to p2
    // with the chord length. The centre used to be placed on the right: for
    // |bulge| other than 1 the arc did not end at p2 and bounds and
    // tessellation followed a wrong circle.
    const double b = bulge;
    const double chord = std::sqrt(chord_sq);
    const Point2D right{v.y, -v.x};
    const Point2D mid = (p1 + p2) * 0.5;
    BulgeArc arc;
    arc.radius = chord * (1.0 + b * b) / (4.0 * std::abs(b));
    arc.center = mid - right * ((1.0 - b * b) / (4.0 * b));
    arc.midpoint = mid + right * (0.5 * b);
    arc.sweep = 4.0 * math::atan(b);
    arc.start_angle = normalize_angle(math::atan2(p1.y - arc.center.y, p1.x - arc.center.x));

    // non-finite input or overflow -> failure, never a NaN success
    if (!std::isfinite(arc.radius) || !finite_pt(arc.center) || !finite_pt(arc.midpoint) ||
        !std::isfinite(arc.start_angle)) {
        return false;
    }
    out = arc;
    return true;
}

bool Geometry::bulge_to_arc(const Point2D& p1, const Point2D& p2, double bulge,
                            Point2D& out_center, double& out_radius,
                            double& out_start_angle, double& out_end_angle) noexcept {
    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        return false;
    }
    out_center = arc.center;
    out_radius = arc.radius;
    out_start_angle = arc.start_angle;
    out_end_angle = normalize_angle(arc.start_angle + arc.sweep);
    return true;
}

Point2D Geometry::bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // Non-finite input stays first: a NaN or Inf coordinate or bulge is not a chord.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    BulgeArc arc;
    if (bulge_arc(p1, p2, bulge, arc)) {
        return arc.midpoint;
    }
    const double chord = (p2 - p1).length();
    // Overflowing chord, or an Arc whose formula overflowed: quiet NaN.
    // Finite Straight and finite short-chord Degenerate keep the chord midpoint
    // unless (p1 + p2) * 0.5 itself overflows.
    if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    const Point2D mid = (p1 + p2) * 0.5;
    if (!finite_pt(mid)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    return mid;
}

double Geometry::bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // Non-finite input stays first: a NaN or Inf coordinate or bulge is not a chord.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    BulgeArc arc;
    if (bulge_arc(p1, p2, bulge, arc)) {
        return arc.radius * std::abs(arc.sweep);
    }
    const double chord = (p2 - p1).length();
    // Overflowing chord, or an Arc whose formula overflowed: quiet NaN.
    // Finite Straight and finite short-chord Degenerate keep the chord length.
    if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return chord;
}

double Geometry::bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // Non-finite input stays first: a NaN or Inf coordinate or bulge is not a chord.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        const double chord = (p2 - p1).length();
        // Overflowing chord, or an Arc whose formula overflowed: quiet NaN.
        // Finite Straight and finite short-chord Degenerate keep area 0.
        if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        return 0.0;
    }
    // Circular segment r^2 (t - sin t) / 2 with t the included angle. For a
    // small t the difference cancels, so its series is used there.
    // Below the switch the series (terms to t^9) is cut at the
    // t^11 term, a relative error t^8 / 6652800, 1.5e-23 at t = 0.01; the
    // direct difference loses about 6 u / t^2 relative (u the unit roundoff),
    // 6.7e-12 at t = 0.01 and falling as t grows. The switch picks the
    // method; it is not a tolerance.
    constexpr double kSegmentSeriesMaxAngle = 1e-2;
    const double t = std::abs(arc.sweep);
    double t_minus_sin = t - math::sin(t);
    if (t < kSegmentSeriesMaxAngle) {
        const double t2 = t * t;
        t_minus_sin = t * t2 / 6.0 * (1.0 - t2 / 20.0 * (1.0 - t2 / 42.0 * (1.0 - t2 / 72.0)));
    }
    const double area = 0.5 * arc.radius * arc.radius * t_minus_sin;
    if (!std::isfinite(area)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return (bulge > 0.0) ? area : -area;
}

double Geometry::bulge_ring_signed_area(std::span<const Point2D> pts,
                                        std::span<const double> bulges) noexcept {
    // Scan every vertex and the full bulges span before the n < 2 return.
    for (const Point2D& p : pts) {
        if (!finite_pt(p)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    for (const double b : bulges) {
        if (!std::isfinite(b)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    const std::size_t n = pts.size();
    if (n < 2) {
        return 0.0;
    }
    double area = signed_area(pts);
    if (!std::isfinite(area)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    for (std::size_t i = 0; i < n && i < bulges.size(); ++i) {
        const double seg = bulge_segment_area(pts[i], pts[(i + 1) % n], bulges[i]);
        if (!std::isfinite(seg)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        area += seg;
        if (!std::isfinite(area)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    return area;
}

std::vector<Point2D> Geometry::tessellate_polyline(std::span<const Point2D> pts,
                                                   std::span<const double> bulges,
                                                   bool closed, double max_chord_error) {
    const std::size_t n = pts.size();
    std::vector<Point2D> out;
    // Scan every vertex, the full bulges span, and max_chord_error before
    // any early return. A NaN or Inf input, or a non-positive chord error,
    // has no tessellation.
    if (!std::isfinite(max_chord_error) || max_chord_error <= 0.0) {
        return out;
    }
    for (const Point2D& p : pts) {
        if (!finite_pt(p)) {
            return out;
        }
    }
    for (const double b : bulges) {
        if (!std::isfinite(b)) {
            return out;
        }
    }
    if (n == 0) {
        return out;
    }
    if (n == 1) {
        out.push_back(pts[0]);
        return out;
    }
    const std::size_t segments = closed ? n : n - 1;
    out.reserve(n);
    out.push_back(pts[0]);
    for (std::size_t i = 0; i < segments; ++i) {
        const Point2D& p2 = pts[(i + 1) % n];
        const double b = (i < bulges.size()) ? bulges[i] : 0.0;
        const std::vector<Point2D> arc = tessellate_bulge(pts[i], p2, b, max_chord_error);
        if (arc.empty()) {
            return {};
        }
        // arc.front() is the point already in out; a closed ring ends at pts[0].
        const std::size_t last = (closed && i + 1 == segments) ? arc.size() - 1 : arc.size();
        out.insert(out.end(), arc.begin() + 1, arc.begin() + static_cast<std::ptrdiff_t>(last));
    }
    return out;
}

Bounds2D Geometry::arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return Bounds2D{};
    }
    Bounds2D b;
    b.expand(p1);
    b.expand(p2);

    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        const double chord = (p2 - p1).length();
        // Overflowing chord, or an Arc whose formula overflowed: empty.
        // Finite Straight and finite short-chord Degenerate keep the chord box.
        if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
            return Bounds2D{};
        }
        return b;
    }
    // The circle point facing the axis direction d is at
    // phi_d = atan2(d . t, d . n) in the chord frame; it is on the arc iff
    // |phi_d| < half. No angular slack: a direction just outside the arc
    // has its extreme at an endpoint, which is already in the box.
    const ChordFrame f = chord_frame(p1, p2, bulge, arc);
    const Point2D dirs[4] = {{1.0, 0.0}, {0.0, 1.0}, {-1.0, 0.0}, {0.0, -1.0}};
    for (const Point2D& d : dirs) {
        const double phi = math::atan2(d.dot(f.t), d.dot(f.n));
        // The sweep ends are the chord endpoints, already expanded. phi
        // equal to +/-half is that end. Reconstructing it with math::sin(phi)
        // is not guaranteed to hit the endpoint bit-for-bit, so it could fall
        // off the chord and grow the box.
        // An interior cardinal (strictly inside the open sweep) is the
        // only extra point. No angular slack is added.
        if (std::abs(phi) < f.half) {
            b.expand(f.at(phi));
        }
    }
    return b;
}

std::vector<Point2D> Geometry::tessellate_bulge(const Point2D& p1, const Point2D& p2,
                                                double bulge,
                                                double max_chord_error) noexcept {
    // Non-finite endpoints, bulge, or chord error, or a non-positive chord
    // error, have no tessellation.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge) ||
        !std::isfinite(max_chord_error) || max_chord_error <= 0.0) {
        return {};
    }
    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        const double chord = (p2 - p1).length();
        // Overflowing chord, or an Arc whose formula overflowed: empty.
        // Finite Straight and finite short-chord Degenerate keep {p1, p2}.
        if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
            return {};
        }
        return {p1, p2};
    }
    const double radius = arc.radius;
    const double sweep = arc.sweep;
    const ChordFrame f = chord_frame(p1, p2, bulge, arc);

    double dtheta = PI / 16.0;
    if (radius > max_chord_error) {
        // Half-angle form avoids catastrophic cancellation in 1 - e/r when
        // max_chord_error << radius, and 0.5 * (e / r) avoids 2*radius overflow.
        const double half_ratio = 0.5 * (max_chord_error / radius);
        if (half_ratio > 0.0) {
            dtheta = 4.0 * math::asin(std::sqrt(half_ratio));
        } else {
            // Underflow on max_chord_error / radius means max_chord_error << radius:
            // fall through to the 256-step cap rather than coarse PI / 16.
            dtheta = 0.0;
        }
    }

    // Controlled float -> size conversion: a non-finite or
    // unrepresentable step count must not be cast blindly (UB). The maximum
    // of 256 steps is used as the safe fallback.
    std::size_t steps = 256;
    std::size_t converted = 0;
    if (dtheta > 0.0 && policy::checked_ceil_to_size(std::abs(sweep) / dtheta, converted)) {
        steps = converted;
    }
    if (steps < 2) steps = 2;
    if (steps > 256) steps = 256;

    std::vector<Point2D> pts;
    pts.reserve(steps + 1);
    for (std::size_t i = 0; i <= steps; ++i) {
        // In the chord frame (see ChordFrame), not from the centre.
        const double t = static_cast<double>(i) / static_cast<double>(steps);
        pts.push_back(f.at(f.half * (2.0 * t - 1.0)));
    }

    // Endpoints are the caller's exact vertices, not recomputed
    // values, so consecutive segments join without a gap.
    pts.front() = p1;
    pts.back() = p2;

    return pts;
}

bool Geometry::is_angle_on_arc(double angle, double start_angle, double end_angle) noexcept {
    const double s = normalize_angle(start_angle);
    const double e = normalize_angle(end_angle);
    const double a = normalize_angle(angle);
    double span = e - s;
    if (span <= 0.0) span += TWO_PI;
    double cur = a - s;
    if (cur < 0.0) cur += TWO_PI;
    return cur <= span + policy::ANGLE_EPS || cur >= TWO_PI - policy::ANGLE_EPS;
}

bool Geometry::intersect_line_circle(const Point2D& p1, const Point2D& p2,
                                     const Point2D& center, double radius,
                                     Point2D& out_i1, Point2D& out_i2,
                                     int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(center)) return false;
    if (radius < 0.0 || !std::isfinite(radius)) return false;
    const Point2D d = p2 - p1;
    const double a = d.dot(d);
    if (detail::is_degenerate_length_sq(a)) return false;

    // Decided by distances, so the answer no longer depends on the
    // length of p1-p2: the discriminant compared with GEOMETRIC_EPS scaled
    // with the squared length. h is the distance from center to the line.
    // A miss by at most GEOMETRIC_EPS touches; two hits closer than that
    // are one point (D7). Otherwise the hits, in the order of p1 to p2.
    const Point2D u = d * (1.0 / std::sqrt(a));
    const Point2D foot = p1 + u * (center - p1).dot(u);
    const double h = (center - foot).length();
    if (!detail::length_reaches(radius, h)) {
        return false;
    }
    const double w = h < radius ? std::sqrt((radius - h) * (radius + h)) : 0.0;
    if (2.0 * w <= policy::GEOMETRIC_EPS) {
        const Point2D hit = foot;
        if (!finite_pt(hit)) {
            return false;
        }
        out_i1 = hit;
        out_count = 1;
        return true;
    }
    const Point2D hit1 = foot - u * w;
    const Point2D hit2 = foot + u * w;
    if (!finite_pt(hit1) || !finite_pt(hit2)) {
        return false;
    }
    out_i1 = hit1;
    out_i2 = hit2;
    out_count = 2;
    return true;
}

bool Geometry::intersect_circle_circle(const Point2D& c1, double r1,
                                       const Point2D& c2, double r2,
                                       Point2D& out_i1, Point2D& out_i2,
                                       int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(c1) || !finite_pt(c2)) return false;
    if (r1 < 0.0 || r2 < 0.0 || !std::isfinite(r1) || !std::isfinite(r2)) return false;
    const Point2D d = c2 - c1;
    const double dist = d.length();
    if (dist <= policy::GEOMETRIC_EPS) {
        return false;
    }
    if (!detail::length_reaches(r1 + r2, dist)) {
        return false;
    }
    if (!detail::length_reaches(dist, std::abs(r1 - r2))) {
        return false;
    }

    const double a = (r1 * r1 - r2 * r2 + dist * dist) / (2.0 * dist);
    const double h2 = r1 * r1 - a * a;
    const Point2D p0 = c1 + d * (a / dist);
    // h is half the distance between the hits: one point when they
    // are within GEOMETRIC_EPS (D7). h2 is a squared length and was compared
    // with GEOMETRIC_EPS, so hits up to 2 mm apart were one point.
    const double h = std::sqrt(std::max(0.0, h2));

    if (2.0 * h <= policy::GEOMETRIC_EPS) {
        const Point2D hit = p0;
        // non-finite output -> failure, never a NaN success
        if (!finite_pt(hit)) {
            return false;
        }
        out_i1 = hit;
        out_count = 1;
        return true;
    }

    const Point2D n{-d.y / dist, d.x / dist};
    const Point2D hit1 = p0 + n * h;
    const Point2D hit2 = p0 - n * h;
    // non-finite output -> failure, never a NaN success
    if (!finite_pt(hit1) || !finite_pt(hit2)) {
        return false;
    }
    out_i1 = hit1;
    out_i2 = hit2;
    out_count = 2;
    return true;
}

bool Geometry::intersect_line_arc(const Point2D& p1, const Point2D& p2,
                                  const Point2D& center, double radius,
                                  double start_angle, double end_angle,
                                  Point2D& out_i1, Point2D& out_i2,
                                  int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    Point2D c1, c2;
    int count = 0;
    if (!intersect_line_circle(p1, p2, center, radius, c1, c2, count)) {
        return false;
    }
    Point2D pts[2];
    int valid = 0;
    if (count >= 1) {
        const double a1 = math::atan2(c1.y - center.y, c1.x - center.x);
        if (detail::angle_on_arc(a1, start_angle, end_angle, radius)) {
            pts[valid++] = c1;
        }
    }
    if (count == 2) {
        const double a2 = math::atan2(c2.y - center.y, c2.x - center.x);
        if (detail::angle_on_arc(a2, start_angle, end_angle, radius)) {
            pts[valid++] = c2;
        }
    }
    if (valid == 0) return false;
    out_i1 = pts[0];
    if (valid >= 2) out_i2 = pts[1];
    out_count = valid;
    return true;
}

} // namespace nscad::kernel
