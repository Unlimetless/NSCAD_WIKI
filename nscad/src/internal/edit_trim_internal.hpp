// NSCAD 2D CAD Kernel - INTERNAL trim/extend hit collection.
// Shared by EditTrim.cpp and EditExtend.cpp. Public API stays on CadDatabase.
#ifndef NSCAD_SRC_INTERNAL_EDIT_TRIM_INTERNAL_HPP
#define NSCAD_SRC_INTERNAL_EDIT_TRIM_INTERNAL_HPP

#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/arc_angle.hpp"
#include "internal/edit_guards.hpp"
#include "internal/edit_internal.hpp"
#include "internal/tolerance.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace nscad::kernel::edit_trim {

struct Hit {
    double t{0.0};
    Point2D point{0.0, 0.0};
};

inline double param_on(const Point2D& p1, const Point2D& p2, const Point2D& hit) noexcept {
    const Point2D d = p2 - p1;
    const double len2 = d.length_sq();
    if (detail::is_degenerate_length_sq(len2)) return 0.0;
    return (hit - p1).dot(d) / len2;
}

inline Point2D point_at(const Point2D& p1, const Point2D& p2, double t) noexcept {
    return p1 + (p2 - p1) * t;
}

inline void add_line_hit(const Point2D& a, const Point2D& b,
                         const Point2D& c, const Point2D& d,
                         bool clip_cutter, std::vector<Hit>& hits) {
    const Point2D d1 = b - a;
    const Point2D d2 = d - c;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > detail::segment_parallel_tol(len1, len2) * len1 * len2)) {
        return;
    }
    const Point2D d31 = c - a;
    const double t = d31.cross(d2) / det;
    const double s = d31.cross(d1) / det;
    if (clip_cutter && !detail::param_on_segment(s, len2)) {
        return;
    }
    hits.push_back(Hit{t, point_at(a, b, t)});
}

inline double arc_sweep(double start, double end) noexcept {
    double sweep = Geometry::normalize_angle(end) - Geometry::normalize_angle(start);
    if (sweep <= 0.0) sweep += TWO_PI;
    return sweep;
}

inline double angle_on_sweep(double start, double sweep, double angle, double r) noexcept {
    const double tol = detail::arc_angle_tol(r);
    if (std::isnan(tol)) return -1.0;
    double d = Geometry::normalize_angle(angle) - Geometry::normalize_angle(start);
    if (d < 0.0) d += TWO_PI;
    if (d > sweep + tol) return -1.0;
    return d / sweep;
}

inline double fraction_on_sweep(double start, double sweep, double angle, double r) noexcept {
    if (!(sweep < 0.0)) return angle_on_sweep(start, sweep, angle, r);
    const double tol = detail::arc_angle_tol(r);
    if (std::isnan(tol)) return -1.0;
    double d = Geometry::normalize_angle(angle) - Geometry::normalize_angle(start);
    if (d > tol) d -= TWO_PI;
    else if (d > 0.0) d = 0.0;
    if (d < sweep - tol) return -1.0;
    return d / sweep;
}

struct Query {
    bool arc{false};
    Point2D a{0.0, 0.0};
    Point2D b{0.0, 0.0};
    Point2D center{0.0, 0.0};
    double radius{0.0};
    double start{0.0};
    double sweep{0.0};
};

inline Query segment_query(const Point2D& a, const Point2D& b) noexcept {
    Query q;
    q.a = a;
    q.b = b;
    return q;
}

inline Query arc_query(const CadEntity& ent) noexcept {
    Query q;
    q.arc = true;
    q.center = ent.center_pt();
    q.radius = ent.radius();
    q.start = ent.start_angle();
    q.sweep = arc_sweep(ent.start_angle(), ent.end_angle());
    return q;
}

inline void push_arc_hit(const Query& target, const Point2D& p, std::vector<Hit>& hits) {
    const double s = fraction_on_sweep(target.start, target.sweep,
                                       math::atan2(p.y - target.center.y, p.x - target.center.x),
                                       target.radius);
    if (s < 0.0) return;
    hits.push_back(Hit{s, p});
}

inline void cut_by_segment(const Query& target, const Point2D& c, const Point2D& d,
                           std::vector<Hit>& hits) {
    if (!target.arc) {
        add_line_hit(target.a, target.b, c, d, true, hits);
        return;
    }
    Point2D i1;
    Point2D i2;
    int count = 0;
    if (!Geometry::intersect_line_circle(c, d, target.center, target.radius, i1, i2, count)) return;
    const double clen = (d - c).length();
    auto take = [&](const Point2D& p) {
        if (!detail::param_on_segment(param_on(c, d, p), clen)) return;
        push_arc_hit(target, p, hits);
    };
    if (count >= 1) take(i1);
    if (count >= 2) take(i2);
}

inline void cut_by_round(const Query& target, const CadEntity& cutter, std::vector<Hit>& hits) {
    if (!target.arc) {
        Point2D i1;
        Point2D i2;
        int count = 0;
        const bool ok = (cutter.type() == EntityType::Circle)
            ? Geometry::intersect_line_circle(target.a, target.b, cutter.center_pt(), cutter.radius(), i1, i2, count)
            : Geometry::intersect_line_arc(target.a, target.b, cutter.center_pt(), cutter.radius(),
                                           cutter.start_angle(), cutter.end_angle(), i1, i2, count);
        if (!ok) return;
        if (count >= 1) hits.push_back(Hit{param_on(target.a, target.b, i1), i1});
        if (count >= 2) hits.push_back(Hit{param_on(target.a, target.b, i2), i2});
        return;
    }
    Point2D i1;
    Point2D i2;
    int count = 0;
    if (!Geometry::intersect_circle_circle(target.center, target.radius, cutter.center_pt(), cutter.radius(),
                                           i1, i2, count)) {
        return;
    }
    auto take = [&](const Point2D& p) {
        if (cutter.type() == EntityType::Arc) {
            const double ang = math::atan2(p.y - cutter.center_pt().y, p.x - cutter.center_pt().x);
            if (!detail::angle_on_arc(ang, cutter.start_angle(), cutter.end_angle(), cutter.radius())) return;
        }
        push_arc_hit(target, p, hits);
    };
    if (count >= 1) take(i1);
    if (count >= 2) take(i2);
}

inline void cut_by_ellipse(const Query& target, const CadEntity& cutter, std::vector<Hit>& hits) {
    if (!target.arc) {
        Point2D i1;
        Point2D i2;
        int count = 0;
        if (!Geometry::intersect_line_ellipse(
                target.a, target.b, cutter.center_pt(), cutter.major_axis(), cutter.axis_ratio(),
                cutter.start_angle(), cutter.end_angle(), i1, i2, count)) {
            return;
        }
        if (count >= 1) hits.push_back(Hit{param_on(target.a, target.b, i1), i1});
        if (count >= 2) hits.push_back(Hit{param_on(target.a, target.b, i2), i2});
        return;
    }
    Point2D found[4];
    int count = 0;
    const bool full_circle = target.sweep >= TWO_PI - policy::ANGLE_EPS;
    bool ok = false;
    if (full_circle) {
        ok = Geometry::intersect_circle_ellipse(
            target.center, target.radius, cutter.center_pt(), cutter.major_axis(),
            cutter.axis_ratio(), cutter.start_angle(), cutter.end_angle(), found, count);
    } else if (target.sweep < 0.0) {
        ok = Geometry::intersect_arc_ellipse(
            target.center, target.radius, target.start + target.sweep, target.start,
            cutter.center_pt(), cutter.major_axis(), cutter.axis_ratio(),
            cutter.start_angle(), cutter.end_angle(), found, count);
    } else {
        ok = Geometry::intersect_arc_ellipse(
            target.center, target.radius, target.start, target.start + target.sweep,
            cutter.center_pt(), cutter.major_axis(), cutter.axis_ratio(),
            cutter.start_angle(), cutter.end_angle(), found, count);
    }
    if (!ok) return;
    for (int k = 0; k < count; ++k) {
        push_arc_hit(target, found[k], hits);
    }
}

inline void hits_against(const Query& target, const CadEntity& cutter, std::vector<Hit>& hits) {
    switch (cutter.type()) {
        case EntityType::Line:
            cut_by_segment(target, cutter.start_pt(), cutter.end_pt(), hits);
            break;
        case EntityType::Polyline: {
            const std::size_t n = cutter.points().size();
            if (n < 2) break;
            const std::size_t edges = cutter.is_closed() ? n : n - 1;
            for (std::size_t i = 0; i < edges; ++i) {
                cut_by_segment(target, cutter.points()[i], cutter.points()[(i + 1) % n], hits);
            }
            break;
        }
        case EntityType::Circle:
        case EntityType::Arc:
            cut_by_round(target, cutter, hits);
            break;
        case EntityType::Ellipse:
            cut_by_ellipse(target, cutter, hits);
            break;
        default:
            break;
    }
}

inline std::vector<Hit> collect_hits(const CadDatabase& db, const Query& target,
                                     uint64_t self, const std::vector<uint64_t>& cutters) {
    std::vector<Hit> hits;
    for (uint64_t cid : cutters) {
        if (cid == self) continue;
        const CadEntity* cutter = db.get_entity(cid);
        if (cutter == nullptr) continue;
        if (!internal::editable(cutter->type()) && cutter->type() != EntityType::Ellipse) continue;
        if (detail::edit_shape_error(*cutter) != KernelError::None) continue;
        hits_against(target, *cutter, hits);
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) { return p.t < q.t; });
    const double len = target.arc ? target.radius * std::abs(target.sweep) : (target.b - target.a).length();
    hits.erase(std::unique(hits.begin(), hits.end(), [len](const Hit& p, const Hit& q) {
        return detail::same_param(p.t, q.t, len);
    }), hits.end());
    return hits;
}

} // namespace nscad::kernel::edit_trim

#endif // NSCAD_SRC_INTERNAL_EDIT_TRIM_INTERNAL_HPP
