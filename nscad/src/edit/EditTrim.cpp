// EditTrim.cpp - Trim and extend operations on Line, Polyline, Arc, Circle, and Ellipse entities.
//
// Public entry points:
//   CadDatabase::trim_entity    - trims target entity at intersections with cutter entities near pick
//   CadDatabase::extend_entity  - extends a Line or open Polyline endpoint to the nearest cutter intersection
//
// Internal steps / helpers (in file order):
//   internal::editable          - true for Line, Polyline, Arc, and Circle entities
//   internal::copy_style        - copies layer, color_rgb, line_weight, and line_type
//   Hit                         - intersection hit parameter and point
//   param_on                    - linear parameter of hit along segment p1->p2
//   point_at                    - interpolates point on segment p1->p2 at parameter t
//   add_line_hit                - intersects query segment a->b with cutter segment c->d
//   arc_sweep                   - CCW angular sweep from start to end
//   angle_on_sweep              - angular offset along CCW arc sweep within tolerance
//   pick_on_sweep               - picks arc angle closest to target sweep
//   ellipse_param_on_span       - maps a recovered ellipse angle onto the stored span
//   fraction_on_sweep           - appends arc hit as normalized sweep fraction in [0, 1]
//   Query                       - line segment or arc target query descriptor
//   segment_query               - builds a segment Query from endpoints a, b
//   arc_query                   - builds an arc Query from an Arc entity
//   push_arc_hit                - projects point onto arc Query and records Hit
//   cut_by_segment              - intersects Query target against a cutter segment
//   cut_by_round                - intersects Query target against an Arc or Circle cutter
//   hits_against                - dispatches Query target intersection against a cutter entity
//   collect_hits                - gathers all intersection Hits against cutter_ids
//   open_piece                  - constructs a Polyline piece preserving source style
//   ChainEdge                   - single line or bulge-arc edge of a polyline chain
//   Chain                       - flattened polyline chain with cumulative arc lengths
//   Bracket                     - indices of Hits immediately before and after pick
//   Written                     - result pieces produced by trimming a polyline chain
//   Sample                      - point and chain parameter sample along a trimmed span
//   build_chain                 - decomposes a Polyline into a Chain of ChainEdges
//   query_for                   - builds a Query for a single ChainEdge
//   snap_hit                    - snaps a Hit onto a ChainEdge parameter
//   dedupe_hits                 - sorts and deduplicates Hits along chain length
//   chain_hits                  - collects and deduplicates Hits along an entire Chain
//   pick_on_hit                 - true when pick lies within snap tolerance of a Hit
//   closed_pair                 - finds bracketing Hits on a closed chain or circle
//   project_pick                - projects pick point onto nearest Chain parameter
//   span_samples                - samples Chain vertices between s_lo and s_hi
//   join_samples                - concatenates two Sample spans across seam
//   edge_at                     - finds the ChainEdge containing parameter s
//   partial_bulge               - computes bulge for a sub-interval of an arc ChainEdge
//   piece_from                  - builds a trimmed Polyline entity from Sample span
//   closed_samples              - collects Sample span to keep on a closed Chain
//   trim_chain                  - trims an open or closed Polyline against cutter_ids
//   close_fraction_hits         - normalizes and deduplicates fractional Hits on closed circle
//   OpenCut                     - cut interval [lo, hi] for trimming an open entity
//   open_cut                    - selects the OpenCut interval around pick
//
// Shared with: EditOffset.cpp, EditFillet.cpp via src/internal/edit_internal.hpp
// Tests: tests/edit/edit_trim.cpp, tests/geometry/trim_span.cpp, tests/tolerance/arc_trim_cut_distance.cpp, tests/tolerance/extend_reach.cpp
// Contract: atomic via TransactionGuard; returns false with last_error() set on invalid/locked/missing input.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/arc_angle.hpp"
#include "internal/edit_guards.hpp"
#include "internal/partial_bulge.hpp"
#include "internal/edit_internal.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <vector>

namespace nscad::kernel {

namespace internal {

bool editable(EntityType type) noexcept {
    return type == EntityType::Line || type == EntityType::Polyline ||
           type == EntityType::Arc || type == EntityType::Circle;
}

void copy_style(CadEntity& dst, const CadEntity& src) {
    dst.layer = src.layer;
    dst.color_rgb = src.color_rgb;
    dst.line_weight = src.line_weight;
    dst.line_type = src.line_type;
}

} // namespace internal

namespace {

struct Hit {
    double t{0.0};
    Point2D point{0.0, 0.0};
};


double param_on(const Point2D& p1, const Point2D& p2, const Point2D& hit) noexcept {
    const Point2D d = p2 - p1;
    const double len2 = d.length_sq();
    if (detail::is_degenerate_length_sq(len2)) return 0.0;
    return (hit - p1).dot(d) / len2;
}

Point2D point_at(const Point2D& p1, const Point2D& p2, double t) noexcept {
    return p1 + (p2 - p1) * t;
}

void add_line_hit(const Point2D& a, const Point2D& b,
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
    // s is a parameter on the cutter: compared as a length on it.
    if (clip_cutter && !detail::param_on_segment(s, len2)) {
        return;
    }
    hits.push_back(Hit{t, point_at(a, b, t)});
}

// CCW sweep in (0, 2pi]. Stored ends are not folded into one
// turn, so they are folded before the difference: a raw end minus
// start of several turns still names the short forward sweep.
double arc_sweep(double start, double end) noexcept {
    double sweep = Geometry::normalize_angle(end) - Geometry::normalize_angle(start);
    if (sweep <= 0.0) sweep += TWO_PI;
    return sweep;
}

// r is the arc radius: a direction past the end by no more than
// the same-point distance along the arc is on the sweep.
double angle_on_sweep(double start, double sweep, double angle, double r) noexcept {
    const double tol = detail::arc_angle_tol(r);
    if (std::isnan(tol)) return -1.0;
    double d = Geometry::normalize_angle(angle) - Geometry::normalize_angle(start);
    if (d < 0.0) d += TWO_PI;
    if (d > sweep + tol) return -1.0;
    return d / sweep;
}

// The parameter of a trim pick: on the sweep as angle_on_sweep(),
// off it the nearer end by angle, as a line pick past an end is clamped.
// An off-sweep pick was always the start, so a pick just past the end
// removed the other side.
double pick_on_sweep(double start, double sweep, double angle, double r) noexcept {
    const double s = angle_on_sweep(start, sweep, angle, r);
    if (s >= 0.0) return s;
    double d = Geometry::normalize_angle(angle) - Geometry::normalize_angle(start);
    if (d < 0.0) d += TWO_PI;
    return (d - sweep < TWO_PI - d) ? 1.0 : 0.0;
}

// Fraction along a signed sweep. A positive sweep is angle_on_sweep(),
// so a stored arc is unchanged. A clockwise bulge (negative sweep) runs
// the other way: the fraction still grows from the start point toward
// the end point, and a direction off that sweep is rejected.
double fraction_on_sweep(double start, double sweep, double angle, double r) noexcept {
    if (!(sweep < 0.0)) return angle_on_sweep(start, sweep, angle, r);
    const double tol = detail::arc_angle_tol(r);
    if (std::isnan(tol)) return -1.0;
    double d = Geometry::normalize_angle(angle) - Geometry::normalize_angle(start);
    if (d > tol) d -= TWO_PI;
    else if (d > 0.0) d = 0.0;
    if (d < sweep - tol) return -1.0;
    return d / sweep;
}

// A segment target (a line, one polyline edge, or an extend)
// carries a and b. An arc target carries the circle and the sweep;
// Hit::t is then the fraction along that sweep, not along a chord.
struct Query {
    bool arc{false};
    Point2D a{0.0, 0.0};
    Point2D b{0.0, 0.0};
    Point2D center{0.0, 0.0};
    double radius{0.0};
    double start{0.0};
    double sweep{0.0};
};

Query segment_query(const Point2D& a, const Point2D& b) noexcept {
    Query q;
    q.a = a;
    q.b = b;
    return q;
}

Query arc_query(const CadEntity& ent) noexcept {
    Query q;
    q.arc = true;
    q.center = ent.center_pt();
    q.radius = ent.radius();
    q.start = ent.start_angle();
    q.sweep = arc_sweep(ent.start_angle(), ent.end_angle());
    return q;
}

void push_arc_hit(const Query& target, const Point2D& p, std::vector<Hit>& hits) {
    const double s = fraction_on_sweep(target.start, target.sweep,
                                       math::atan2(p.y - target.center.y, p.x - target.center.x),
                                       target.radius);
    if (s < 0.0) return;
    hits.push_back(Hit{s, p});
}

// One straight cutter span, clipped to that span. A segment
// target keeps the infinite-line parameter (extend wants hits past
// its ends). An arc target keeps a hit only on the cutter segment.
void cut_by_segment(const Query& target, const Point2D& c, const Point2D& d,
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

void cut_by_round(const Query& target, const CadEntity& cutter, std::vector<Hit>& hits) {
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

void cut_by_ellipse(const Query& target, const CadEntity& cutter, std::vector<Hit>& hits) {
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

void hits_against(const Query& target, const CadEntity& cutter, std::vector<Hit>& hits) {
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

std::vector<Hit> collect_hits(const CadDatabase& db, const Query& target,
                              uint64_t self, const std::vector<uint64_t>& cutters) {
    std::vector<Hit> hits;
    for (uint64_t cid : cutters) {
        if (cid == self) continue;
        const CadEntity* cutter = db.get_entity(cid);
        if (cutter == nullptr) continue;
        if (!internal::editable(cutter->type()) && cutter->type() != EntityType::Ellipse) continue;
        // A cutter is read like the edited entity.
        if (detail::edit_shape_error(*cutter) != KernelError::None) continue;
        hits_against(target, *cutter, hits);
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) { return p.t < q.t; });
    // Two hits are one when they are the same point along the target.
    // A clockwise bulge has a negative sweep; the length is still positive.
    const double len = target.arc ? target.radius * std::abs(target.sweep) : (target.b - target.a).length();
    hits.erase(std::unique(hits.begin(), hits.end(), [len](const Hit& p, const Hit& q) {
        return detail::same_param(p.t, q.t, len);
    }), hits.end());
    return hits;
}


CadEntity open_piece(const CadEntity& src, std::vector<Point2D> pts, std::vector<double> bgs) {
    CadEntity e;
    internal::copy_style(e, src);
    e.fields = src.fields;
    e.become(EntityType::Polyline);
    e.is_closed() = false;
    e.fill() = false;
    e.points() = std::move(pts);
    e.bulges() = std::move(bgs);
    return e;
}

// One polyline edge, measured by arc length from the chain start.
// A straight edge has length equal to its chord. A bulge edge has
// length radius * |sweep| and keeps the signed sweep.
struct ChainEdge {
    double s0{0.0};
    double s1{0.0};
    Point2D a{0.0, 0.0};
    Point2D b{0.0, 0.0};
    double bulge{0.0};
    bool curved{false};
    BulgeArc shape{};
};

struct Chain {
    std::vector<ChainEdge> edges;
    double total{0.0};
    bool closed{false};
    bool use_bulge{false};
    Point2D origin{0.0, 0.0};
    Point2D finish{0.0, 0.0};
};

// The two hits that bracket a pick. On an open curve either side
// may be missing: the cut then runs to that end of the curve.
struct Bracket {
    bool has_before{false};
    bool has_after{false};
    Hit before{};
    Hit after{};
};

struct Written {
    bool ok{false};
    KernelError error{KernelError::NoIntersection};
    CadEntity kept{};
    bool extra{false};
    CadEntity rest{};
};

struct Sample {
    double s{0.0};
    Point2D p{0.0, 0.0};
};

bool build_chain(const CadEntity& src, Chain& out) {
    const std::size_t n = src.points().size();
    const std::size_t nedges = src.is_closed() ? n : (n > 0 ? n - 1 : 0);
    if (nedges == 0) return false;
    out.closed = src.is_closed();
    out.use_bulge = !src.bulges().empty();
    out.origin = src.points().front();
    out.finish = src.is_closed() ? src.points().front() : src.points().back();
    double s = 0.0;
    for (std::size_t i = 0; i < nedges; ++i) {
        ChainEdge e;
        e.a = src.points()[i];
        e.b = src.points()[(i + 1) % n];
        e.bulge = (out.use_bulge && i < src.bulges().size()) ? src.bulges()[i] : 0.0;
        e.s0 = s;
        BulgeArc shape;
        if (Geometry::bulge_arc(e.a, e.b, e.bulge, shape)) {
            e.curved = true;
            e.shape = shape;
            s += shape.radius * std::abs(shape.sweep);
        } else {
            s += (e.b - e.a).length();
        }
        e.s1 = s;
        out.edges.push_back(e);
    }
    out.total = s;
    return s > policy::GEOMETRIC_EPS;
}

Query query_for(const ChainEdge& e) noexcept {
    if (!e.curved) return segment_query(e.a, e.b);
    Query q;
    q.arc = true;
    q.center = e.shape.center;
    q.radius = e.shape.radius;
    q.start = e.shape.start_angle;
    q.sweep = e.shape.sweep;
    return q;
}

// A hit within GEOMETRIC_EPS of a stored vertex becomes that vertex,
// so the stored coordinate stays exact and the two edges that meet
// there contribute one hit.
void snap_hit(Hit& h, const Chain& chain) {
    if (h.t <= policy::GEOMETRIC_EPS ||
        (chain.closed && chain.total - h.t <= policy::GEOMETRIC_EPS)) {
        h.t = 0.0;
        h.point = chain.origin;
        return;
    }
    if (!chain.closed && chain.total - h.t <= policy::GEOMETRIC_EPS) {
        h.t = chain.total;
        h.point = chain.finish;
        return;
    }
    for (const ChainEdge& e : chain.edges) {
        if (std::abs(h.t - e.s0) <= policy::GEOMETRIC_EPS) {
            h.t = e.s0;
            h.point = e.a;
            return;
        }
        if (std::abs(h.t - e.s1) <= policy::GEOMETRIC_EPS) {
            h.t = e.s1;
            h.point = e.b;
            return;
        }
    }
}

void dedupe_hits(std::vector<Hit>& hits, double total, bool closed) {
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) { return p.t < q.t; });
    hits.erase(std::unique(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) {
        return std::abs(p.t - q.t) <= policy::GEOMETRIC_EPS;
    }), hits.end());
    if (closed && hits.size() >= 2 &&
        hits.front().t + total - hits.back().t <= policy::GEOMETRIC_EPS) {
        hits.pop_back();
    }
    if (!closed) {
        hits.erase(std::remove_if(hits.begin(), hits.end(), [total](const Hit& h) {
            return h.t <= policy::GEOMETRIC_EPS || total - h.t <= policy::GEOMETRIC_EPS;
        }), hits.end());
    }
}

std::vector<Hit> chain_hits(const CadDatabase& db, uint64_t id,
                            const std::vector<uint64_t>& cutters, const Chain& chain) {
    std::vector<Hit> all;
    for (const ChainEdge& e : chain.edges) {
        const double elen = e.s1 - e.s0;
        if (!(elen > policy::GEOMETRIC_EPS)) continue;
        const std::vector<Hit> local = collect_hits(db, query_for(e), id, cutters);
        for (const Hit& h : local) {
            if (!detail::param_on_segment(h.t, elen)) continue;
            double f = h.t;
            if (f < 0.0) f = 0.0;
            if (f > 1.0) f = 1.0;
            Hit out;
            out.t = e.s0 + f * elen;
            out.point = h.point;
            snap_hit(out, chain);
            all.push_back(out);
        }
    }
    dedupe_hits(all, chain.total, chain.closed);
    return all;
}

// Distance along the curve from the pick to a hit. scale turns a
// parameter difference into a length. On a closed curve the shorter
// way may wrap the seam. A pick at most GEOMETRIC_EPS from a hit,
// including equality, sits on that hit: which stretch to remove is
// ambiguous.
bool pick_on_hit(const std::vector<Hit>& hits, double pick, double scale,
                 bool closed, double period) noexcept {
    for (const Hit& h : hits) {
        double gap = std::abs(pick - h.t);
        if (closed && period > gap) {
            const double wrap = period - gap;
            if (wrap < gap) gap = wrap;
        }
        if (gap * scale <= policy::GEOMETRIC_EPS) return true;
    }
    return false;
}

// scale turns a parameter difference into a length. A hit within
// GEOMETRIC_EPS of the pick is not a bracket: pick_on_hit() has
// already refused that pick.
Bracket bracket_at(const std::vector<Hit>& hits, double pick, double scale) {
    Bracket out;
    const Hit* lo = nullptr;
    const Hit* hi = nullptr;
    for (const Hit& h : hits) {
        const double before = (pick - h.t) * scale;
        const double after = (h.t - pick) * scale;
        if (before > policy::GEOMETRIC_EPS) {
            if (lo == nullptr || h.t > lo->t) lo = &h;
        } else if (after > policy::GEOMETRIC_EPS) {
            if (hi == nullptr || h.t < hi->t) hi = &h;
        }
    }
    if (lo != nullptr) {
        out.has_before = true;
        out.before = *lo;
    }
    if (hi != nullptr) {
        out.has_after = true;
        out.after = *hi;
    }
    return out;
}

// Closed curve: the two hits that neighbour the pick, wrapping
// over the seam. Fewer than two distinct hits is not a cut.
bool closed_pair(const std::vector<Hit>& hits, double pick, double total, double unit,
                 Hit& before, Hit& after) {
    if (hits.size() < 2) return false;
    if (pick_on_hit(hits, pick, unit, true, total)) return false;
    const Bracket side = bracket_at(hits, pick, unit);
    before = side.has_before ? side.before : hits.back();
    after = side.has_after ? side.after : hits.front();
    if (detail::same_param(before.t, after.t, unit)) return false;
    double removed = after.t - before.t;
    if (removed <= 0.0) removed += total;
    if (removed * unit <= policy::GEOMETRIC_EPS) return false;
    if ((total - removed) * unit <= policy::GEOMETRIC_EPS) return false;
    return true;
}

double project_pick(const Chain& chain, const Point2D& pick) {
    double best = std::numeric_limits<double>::infinity();
    double s_pick = 0.0;
    for (const ChainEdge& e : chain.edges) {
        const double elen = e.s1 - e.s0;
        if (!(elen > 0.0)) continue;
        double f = 0.0;
        double dist = 0.0;
        if (!e.curved) {
            const Point2D q = Geometry::closest_point_on_segment(pick, e.a, e.b);
            f = param_on(e.a, e.b, q);
            if (f < 0.0) f = 0.0;
            if (f > 1.0) f = 1.0;
            dist = pick.distance_to(q);
        } else {
            const double ang = math::atan2(pick.y - e.shape.center.y, pick.x - e.shape.center.x);
            const double raw = fraction_on_sweep(e.shape.start_angle, e.shape.sweep, ang, e.shape.radius);
            double best_f = 0.0;
            double best_d = pick.distance_to(e.a);
            const double db = pick.distance_to(e.b);
            if (db < best_d) {
                best_d = db;
                best_f = 1.0;
            }
            if (raw >= 0.0) {
                const double fc = std::clamp(raw, 0.0, 1.0);
                const double ang_c = e.shape.start_angle + fc * e.shape.sweep;
                double sin_c = 0.0;
                double cos_c = 0.0;
                math::sincos(ang_c, sin_c, cos_c);
                const Point2D on{e.shape.center.x + e.shape.radius * cos_c,
                                 e.shape.center.y + e.shape.radius * sin_c};
                const double dc = pick.distance_to(on);
                if (dc < best_d) {
                    best_d = dc;
                    best_f = fc;
                }
            }
            f = best_f;
            dist = best_d;
        }
        if (dist < best) {
            best = dist;
            s_pick = e.s0 + f * elen;
        }
    }
    return s_pick;
}

std::vector<Sample> span_samples(const Chain& chain, double s_lo, double s_hi,
                                 const Point2D& p_lo, const Point2D& p_hi) {
    std::vector<Sample> local;
    if (s_hi - s_lo <= policy::GEOMETRIC_EPS) return local;
    local.push_back(Sample{s_lo, p_lo});
    for (const ChainEdge& e : chain.edges) {
        if (e.s1 - s_lo <= policy::GEOMETRIC_EPS) continue;
        if (s_hi - e.s1 <= policy::GEOMETRIC_EPS) break;
        local.push_back(Sample{e.s1, e.b});
    }
    if (local.back().s + policy::GEOMETRIC_EPS < s_hi) local.push_back(Sample{s_hi, p_hi});
    if (local.size() < 2) return {};
    return local;
}

std::vector<Sample> join_samples(std::vector<Sample> tail, std::vector<Sample> head) {
    if (tail.empty()) return head;
    if (head.empty()) return tail;
    std::size_t i = 0;
    if (tail.back().p.distance_to(head.front().p) <= policy::GEOMETRIC_EPS) i = 1;
    for (; i < head.size(); ++i) tail.push_back(head[i]);
    return tail;
}

const ChainEdge* edge_at(const Chain& chain, double s) noexcept {
    for (const ChainEdge& e : chain.edges) {
        if (s <= e.s1) return &e;
    }
    return &chain.edges.back();
}

// Bulge of the piece of one edge between two chain parameters.
// A piece that still runs the whole edge keeps the stored bulge.
// A cut arc takes tan of a quarter of the remaining sweep.
double partial_bulge(const ChainEdge& e, double s0, double s1) noexcept {
    if (!e.curved) return 0.0;
    const double elen = e.s1 - e.s0;
    if (!(elen > 0.0)) return 0.0;
    double f0 = (s0 - e.s0) / elen;
    double f1 = (s1 - e.s0) / elen;
    if (f0 < 0.0) f0 = 0.0;
    if (f1 > 1.0) f1 = 1.0;
    if (!(f1 > f0)) return 0.0;
    if (f0 * elen <= policy::GEOMETRIC_EPS && (1.0 - f1) * elen <= policy::GEOMETRIC_EPS) {
        return e.bulge;
    }
    return detail::quarter_sweep_bulge(e.shape.sweep, f0, f1);
}

CadEntity piece_from(const CadEntity& src, const Chain& chain, const std::vector<Sample>& samples) {
    std::vector<Point2D> pts;
    std::vector<double> bgs;
    pts.reserve(samples.size());
    for (const Sample& sample : samples) pts.push_back(sample.p);
    if (chain.use_bulge) {
        bgs.reserve(samples.size());
        for (std::size_t i = 0; i + 1 < samples.size(); ++i) {
            double s0 = samples[i].s;
            double s1 = samples[i + 1].s;
            // The seam sample is the start of the first edge. The
            // segment that steps back across the seam is that edge.
            if (s1 + policy::GEOMETRIC_EPS < s0) s0 = 0.0;
            const ChainEdge* e = edge_at(chain, (s0 + s1) * 0.5);
            bgs.push_back(partial_bulge(*e, s0, s1));
        }
        bgs.push_back(0.0);
    }
    CadEntity kept = src;
    kept.points() = std::move(pts);
    kept.bulges() = std::move(bgs);
    kept.is_closed() = false;
    kept.fill() = false;
    return kept;
}

std::vector<Sample> closed_samples(const Chain& chain, const Hit& before, const Hit& after) {
    if (after.t <= before.t) {
        return span_samples(chain, after.t, before.t, after.point, before.point);
    }
    std::vector<Sample> tail = span_samples(chain, after.t, chain.total, after.point, chain.origin);
    std::vector<Sample> head = span_samples(chain, 0.0, before.t, chain.origin, before.point);
    return join_samples(std::move(tail), std::move(head));
}

Written trim_chain(const CadDatabase& db, const CadEntity& src,
                   const std::vector<uint64_t>& cutters, const Point2D& pick) {
    Written out;
    Chain chain;
    if (!build_chain(src, chain)) {
        out.error = KernelError::DegeneratePolyline;
        return out;
    }
    const std::vector<Hit> hits = chain_hits(db, src.id, cutters, chain);
    const double s_pick = project_pick(chain, pick);
    if (pick_on_hit(hits, s_pick, 1.0, chain.closed, chain.total)) return out;
    if (chain.closed) {
        Hit before;
        Hit after;
        if (!closed_pair(hits, s_pick, chain.total, 1.0, before, after)) return out;
        const std::vector<Sample> samples = closed_samples(chain, before, after);
        if (samples.size() < 2) return out;
        out.kept = piece_from(src, chain, samples);
        out.ok = true;
        out.error = KernelError::None;
        return out;
    }
    const Bracket side = bracket_at(hits, s_pick, 1.0);
    if (!side.has_before && !side.has_after) return out;
    const double s0 = side.has_before ? side.before.t : 0.0;
    const double s1 = side.has_after ? side.after.t : chain.total;
    if (s1 - s0 <= policy::GEOMETRIC_EPS) return out;
    const bool keep_left = s0 > policy::GEOMETRIC_EPS;
    const bool keep_right = chain.total - s1 > policy::GEOMETRIC_EPS;
    if (!keep_left && !keep_right) return out;
    const Point2D left_end = side.has_before ? side.before.point : chain.origin;
    const Point2D right_start = side.has_after ? side.after.point : chain.finish;
    std::vector<Sample> left;
    std::vector<Sample> right;
    if (keep_left) left = span_samples(chain, 0.0, s0, chain.origin, left_end);
    if (keep_right) right = span_samples(chain, s1, chain.total, right_start, chain.finish);
    if (keep_left && left.size() < 2) return out;
    if (keep_right && right.size() < 2) return out;
    if (keep_right) {
        out.kept = piece_from(src, chain, right);
        if (keep_left) {
            CadEntity left_ent = piece_from(src, chain, left);
            out.extra = true;
            out.rest = open_piece(src, std::move(left_ent.points()), std::move(left_ent.bulges()));
        }
    } else {
        out.kept = piece_from(src, chain, left);
    }
    out.ok = true;
    out.error = KernelError::None;
    return out;
}

// Full-circle parameters live in [0, 1). A hit on the seam from
// either side is one hit.

void close_fraction_hits(std::vector<Hit>& hits, double circ) {
    for (Hit& h : hits) {
        if (!(h.t < 1.0)) h.t = 0.0;
        if (h.t < 0.0) h.t = 0.0;
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) { return p.t < q.t; });
    hits.erase(std::unique(hits.begin(), hits.end(), [circ](const Hit& p, const Hit& q) {
        return detail::same_param(p.t, q.t, circ);
    }), hits.end());
    if (hits.size() >= 2 &&
        (hits.front().t + 1.0 - hits.back().t) * circ <= policy::GEOMETRIC_EPS) {
        hits.pop_back();
    }
}

// Open line or arc, parameter in [0, 1]. The removed stretch is the
// gap between the hit before the pick and the hit after it. A missing
// side runs to that end of the curve. Both sides remaining means the
// original id keeps the part after the pick.
struct OpenCut {
    bool ok{false};
    bool keep_left{false};
    bool keep_right{false};
    double s0{0.0};
    double s1{1.0};
    Hit before{};
    Hit after{};
};

OpenCut open_cut(const std::vector<Hit>& hits, double pick, double len) {
    OpenCut cut;
    if (!(len > policy::GEOMETRIC_EPS)) return cut;
    if (pick_on_hit(hits, pick, len, false, 0.0)) return cut;
    const Bracket side = bracket_at(hits, pick, len);
    if (!side.has_before && !side.has_after) return cut;
    cut.s0 = side.has_before ? side.before.t : 0.0;
    cut.s1 = side.has_after ? side.after.t : 1.0;
    cut.before = side.before;
    cut.after = side.after;
    if ((cut.s1 - cut.s0) * len <= policy::GEOMETRIC_EPS) return cut;
    cut.keep_left = cut.s0 * len > policy::GEOMETRIC_EPS;
    cut.keep_right = (1.0 - cut.s1) * len > policy::GEOMETRIC_EPS;
    cut.ok = cut.keep_left || cut.keep_right;
    return cut;
}

void ellipse_span_of(const CadEntity& ent, double& ns, double& span, bool& full) noexcept {
    ns = Geometry::normalize_angle(ent.start_angle());
    const double ne = Geometry::normalize_angle(ent.end_angle());
    span = ne - ns;
    if (span < 0.0) span += TWO_PI;
    full = span <= policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS;
}

bool recover_ellipse_param(const CadEntity& ent, const Point2D& hit, double& t) noexcept {
    const Point2D major = ent.major_axis();
    const Point2D minor{-major.y * ent.axis_ratio(), major.x * ent.axis_ratio()};
    const double a2 = major.length_sq();
    const double b2 = minor.length_sq();
    if (!(a2 > 0.0) || !(b2 > 0.0)) return false;
    const Point2D rel = hit - ent.center_pt();
    const double c = rel.dot(major) / a2;
    const double s = rel.dot(minor) / b2;
    if (!std::isfinite(c) || !std::isfinite(s)) return false;
    t = math::atan2(s, c);
    return std::isfinite(t);
}

bool remaining_ellipse_span_ok(double start, double end) noexcept {
    const double ns = Geometry::normalize_angle(start);
    const double ne = Geometry::normalize_angle(end);
    if (!std::isfinite(ns) || !std::isfinite(ne)) return false;
    double span = ne - ns;
    if (span < 0.0) span += TWO_PI;
    return span > policy::ANGLE_EPS && span < TWO_PI - policy::ANGLE_EPS;
}

// A recovered start that sits 1 ULP below ns would otherwise wrap to TWO_PI
// and land past the end, so the opposite half is trimmed. Values in
// (span, TWO_PI) clamp to the nearer end, as pick_on_sweep does for an arc.
double ellipse_param_on_span(double raw, bool full, double ns, double span) noexcept {
    double cur = Geometry::normalize_angle(raw);
    if (!std::isfinite(cur)) return cur;
    if (full) return cur;
    if (cur < ns) cur += TWO_PI;
    cur -= ns;
    if (cur < 0.0) return 0.0;
    if (cur > span) return (cur - span < TWO_PI - cur) ? span : 0.0;
    return cur;
}

void push_ellipse_hit(const CadEntity& ent, const Point2D& p, bool full, double ns, double span,
                      std::vector<Hit>& hits) {
    double t = 0.0;
    if (!recover_ellipse_param(ent, p, t)) return;
    const double cur = ellipse_param_on_span(t, full, ns, span);
    if (!std::isfinite(cur)) return;
    hits.push_back(Hit{cur, p});
}

void take_ellipse_hits(const CadEntity& ent, const Point2D* pts, int count, bool full,
                       double ns, double span, std::vector<Hit>& hits) {
    for (int k = 0; k < count; ++k) {
        push_ellipse_hit(ent, pts[k], full, ns, span, hits);
    }
}

void collect_ellipse_hits(const CadDatabase& db, const CadEntity& ent, uint64_t self,
                          const std::vector<uint64_t>& cutters, bool full, double ns, double span,
                          std::vector<Hit>& hits) {
    for (uint64_t cid : cutters) {
        if (cid == self) continue;
        const CadEntity* cutter = db.get_entity(cid);
        if (cutter == nullptr) continue;
        if (!internal::editable(cutter->type()) && cutter->type() != EntityType::Ellipse) continue;
        if (detail::edit_shape_error(*cutter) != KernelError::None) continue;
        switch (cutter->type()) {
            case EntityType::Line: {
                Point2D i1;
                Point2D i2;
                int count = 0;
                if (!Geometry::intersect_line_ellipse(
                        cutter->start_pt(), cutter->end_pt(), ent.center_pt(), ent.major_axis(),
                        ent.axis_ratio(), ent.start_angle(), ent.end_angle(), i1, i2, count)) {
                    break;
                }
                const double clen = (cutter->end_pt() - cutter->start_pt()).length();
                auto take = [&](const Point2D& p) {
                    if (!detail::param_on_segment(param_on(cutter->start_pt(), cutter->end_pt(), p), clen)) {
                        return;
                    }
                    push_ellipse_hit(ent, p, full, ns, span, hits);
                };
                if (count >= 1) take(i1);
                if (count >= 2) take(i2);
                break;
            }
            case EntityType::Polyline: {
                const std::size_t n = cutter->points().size();
                if (n < 2) break;
                const std::size_t edges = cutter->is_closed() ? n : n - 1;
                for (std::size_t i = 0; i < edges; ++i) {
                    const Point2D& a = cutter->points()[i];
                    const Point2D& b = cutter->points()[(i + 1) % n];
                    Point2D i1;
                    Point2D i2;
                    int count = 0;
                    if (!Geometry::intersect_line_ellipse(
                            a, b, ent.center_pt(), ent.major_axis(), ent.axis_ratio(),
                            ent.start_angle(), ent.end_angle(), i1, i2, count)) {
                        continue;
                    }
                    const double clen = (b - a).length();
                    auto take = [&](const Point2D& p) {
                        if (!detail::param_on_segment(param_on(a, b, p), clen)) return;
                        push_ellipse_hit(ent, p, full, ns, span, hits);
                    };
                    if (count >= 1) take(i1);
                    if (count >= 2) take(i2);
                }
                break;
            }
            case EntityType::Circle: {
                Point2D found[4];
                int count = 0;
                if (!Geometry::intersect_circle_ellipse(
                        cutter->center_pt(), cutter->radius(), ent.center_pt(), ent.major_axis(),
                        ent.axis_ratio(), ent.start_angle(), ent.end_angle(), found, count)) {
                    break;
                }
                take_ellipse_hits(ent, found, count, full, ns, span, hits);
                break;
            }
            case EntityType::Arc: {
                Point2D found[4];
                int count = 0;
                if (!Geometry::intersect_arc_ellipse(
                        cutter->center_pt(), cutter->radius(), cutter->start_angle(),
                        cutter->end_angle(), ent.center_pt(), ent.major_axis(), ent.axis_ratio(),
                        ent.start_angle(), ent.end_angle(), found, count)) {
                    break;
                }
                take_ellipse_hits(ent, found, count, full, ns, span, hits);
                break;
            }
            case EntityType::Ellipse: {
                Point2D found[4];
                int count = 0;
                if (!Geometry::intersect_ellipse_ellipse(
                        ent.center_pt(), ent.major_axis(), ent.axis_ratio(),
                        ent.start_angle(), ent.end_angle(),
                        cutter->center_pt(), cutter->major_axis(), cutter->axis_ratio(),
                        cutter->start_angle(), cutter->end_angle(), found, count)) {
                    break;
                }
                take_ellipse_hits(ent, found, count, full, ns, span, hits);
                break;
            }
            default:
                break;
        }
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) { return p.t < q.t; });
    hits.erase(std::unique(hits.begin(), hits.end(), [](const Hit& p, const Hit& q) {
        return p.point.distance_to(q.point) <= policy::GEOMETRIC_EPS;
    }), hits.end());
    if (full && hits.size() >= 2 &&
        hits.front().point.distance_to(hits.back().point) <= policy::GEOMETRIC_EPS) {
        hits.pop_back();
    }
}

bool ellipse_pick_on_hit(const std::vector<Hit>& hits, const Point2D& pick_pt) noexcept {
    for (const Hit& h : hits) {
        if (pick_pt.distance_to(h.point) <= policy::GEOMETRIC_EPS) return true;
    }
    return false;
}

} // namespace

bool CadDatabase::trim_entity(uint64_t id, const std::vector<uint64_t>& cutter_ids, const Point2D& pick) {
    // Read only: the trimmed copy is committed through
    // update_entity(). get_entity_mut() marked every cache dirty for nothing.
    const CadEntity* ent = get_entity(id);
    if (ent == nullptr) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    if (ent->type() != EntityType::Line && ent->type() != EntityType::Arc &&
        ent->type() != EntityType::Circle && ent->type() != EntityType::Polyline &&
        ent->type() != EntityType::Ellipse) {
        last_error_ = KernelError::InvalidEntityType;
        return false;
    }
    if (!std::isfinite(pick.x) || !std::isfinite(pick.y)) {
        last_error_ = KernelError::InvalidCoordinates;
        return false;
    }
    // Check the geometry before any point is read.
    if (const KernelError err = detail::edit_shape_error(*ent); err != KernelError::None) {
        last_error_ = err;
        return false;
    }

    // One undo step covers the shortened original and, when the pick
    // sits between two hits, the piece that was left on the other side.
    auto commit = [&](CadEntity kept, bool extra, CadEntity rest) -> bool {
        if (extra) {
            if (const KernelError err = check_update(kept); err != KernelError::None) {
                last_error_ = err;
                return false;
            }
            if (const KernelError err = check_insert(rest); err != KernelError::None) {
                last_error_ = err;
                return false;
            }
        }
        TransactionGuard scope(*this);
        bool ok = update_entity(kept);
        if (ok && extra) ok = add_entity(std::move(rest)) != 0;
        end_op_scope(scope, ok);
        return ok;
    };

    if (ent->type() == EntityType::Ellipse) {
        double ns = 0.0;
        double span = 0.0;
        bool full = false;
        ellipse_span_of(*ent, ns, span, full);
        if (full) {
            const Point2D from_center = pick - ent->center_pt();
            if (from_center.length_sq() <= policy::MIN_LEN_SQ) {
                last_error_ = KernelError::NoIntersection;
                return false;
            }
        }
        const Point2D pick_pt = Geometry::closest_point_on_ellipse(
            pick, ent->center_pt(), ent->major_axis(), ent->axis_ratio(),
            ent->start_angle(), ent->end_angle());
        if (!std::isfinite(pick_pt.x) || !std::isfinite(pick_pt.y)) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        double pick_raw = 0.0;
        if (!recover_ellipse_param(*ent, pick_pt, pick_raw)) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        double pick_t = ellipse_param_on_span(pick_raw, full, ns, span);
        if (!std::isfinite(pick_t)) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        std::vector<Hit> hits;
        collect_ellipse_hits(*this, *ent, id, cutter_ids, full, ns, span, hits);
        if (ellipse_pick_on_hit(hits, pick_pt)) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        if (full) {
            if (hits.size() < 2) {
                last_error_ = KernelError::NoIntersection;
                return false;
            }
            const Hit* before = nullptr;
            const Hit* after = nullptr;
            for (const Hit& h : hits) {
                if (h.t < pick_t) {
                    if (before == nullptr || h.t > before->t) before = &h;
                } else if (h.t > pick_t) {
                    if (after == nullptr || h.t < after->t) after = &h;
                }
            }
            Hit before_hit = (before != nullptr) ? *before : hits.back();
            Hit after_hit = (after != nullptr) ? *after : hits.front();
            if (before_hit.point.distance_to(after_hit.point) <= policy::GEOMETRIC_EPS) {
                last_error_ = KernelError::NoIntersection;
                return false;
            }
            double kept_span = before_hit.t - after_hit.t;
            if (kept_span <= 0.0) kept_span += TWO_PI;
            const double start = after_hit.t;
            const double end = start + kept_span;
            if (!remaining_ellipse_span_ok(start, end)) {
                last_error_ = KernelError::NoIntersection;
                return false;
            }
            CadEntity next = *ent;
            next.start_angle() = start;
            next.end_angle() = end;
            return commit(std::move(next), false, CadEntity{});
        }

        const Point2D start_pt = Geometry::ellipse_point(
            ent->center_pt(), ent->major_axis(), ent->axis_ratio(), ent->start_angle());
        const Point2D end_pt = Geometry::ellipse_point(
            ent->center_pt(), ent->major_axis(), ent->axis_ratio(), ent->end_angle());
        if (!std::isfinite(start_pt.x) || !std::isfinite(start_pt.y) ||
            !std::isfinite(end_pt.x) || !std::isfinite(end_pt.y)) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        if (pick_pt.distance_to(start_pt) <= policy::GEOMETRIC_EPS) {
            pick_t = 0.0;
        } else if (pick_pt.distance_to(end_pt) <= policy::GEOMETRIC_EPS) {
            pick_t = span;
        }
        std::vector<Hit> inside;
        for (const Hit& hit : hits) {
            if (hit.point.distance_to(start_pt) > policy::GEOMETRIC_EPS &&
                hit.point.distance_to(end_pt) > policy::GEOMETRIC_EPS) {
                inside.push_back(hit);
            }
        }
        const Hit* before = nullptr;
        const Hit* after = nullptr;
        for (const Hit& h : inside) {
            if (h.t < pick_t) {
                if (before == nullptr || h.t > before->t) before = &h;
            } else if (h.t > pick_t) {
                if (after == nullptr || h.t < after->t) after = &h;
            }
        }
        const bool keep_left = before != nullptr;
        const bool keep_right = after != nullptr;
        if (!keep_left && !keep_right) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        CadEntity kept = *ent;
        CadEntity rest;
        bool extra = false;
        if (keep_right) {
            kept.start_angle() = ns + after->t;
            kept.end_angle() = ns + span;
        } else {
            kept.start_angle() = ns;
            kept.end_angle() = ns + before->t;
        }
        if (!remaining_ellipse_span_ok(kept.start_angle(), kept.end_angle())) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        if (keep_left && keep_right) {
            rest = *ent;
            rest.id = 0;
            rest.start_angle() = ns;
            rest.end_angle() = ns + before->t;
            if (!remaining_ellipse_span_ok(rest.start_angle(), rest.end_angle())) {
                last_error_ = KernelError::NoIntersection;
                return false;
            }
            extra = true;
        }
        return commit(std::move(kept), extra, std::move(rest));
    }

    if (ent->type() == EntityType::Polyline) {
        const Written trimmed = trim_chain(*this, *ent, cutter_ids, pick);
        if (!trimmed.ok) {
            last_error_ = trimmed.error;
            return false;
        }
        return commit(trimmed.kept, trimmed.extra, trimmed.rest);
    }

    if (ent->type() == EntityType::Circle) {
        const Point2D from_center = pick - ent->center_pt();
        if (from_center.length_sq() <= policy::MIN_LEN_SQ) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        Query target;
        target.arc = true;
        target.center = ent->center_pt();
        target.radius = ent->radius();
        target.start = 0.0;
        target.sweep = TWO_PI;
        std::vector<Hit> hits = collect_hits(*this, target, id, cutter_ids);
        const double circ = ent->radius() * TWO_PI;
        close_fraction_hits(hits, circ);
        const double pick_t = Geometry::normalize_angle(
            math::atan2(from_center.y, from_center.x)) / TWO_PI;
        Hit before;
        Hit after;
        if (!closed_pair(hits, pick_t, 1.0, circ, before, after)) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        double span = before.t - after.t;
        if (span <= 0.0) span += 1.0;
        CadEntity next = *ent;
        next.become(EntityType::Arc);
        next.start_angle() = after.t * TWO_PI;
        next.end_angle() = next.start_angle() + span * TWO_PI;
        return commit(std::move(next), false, CadEntity{});
    }

    if (ent->type() == EntityType::Arc) {
        const Query target = arc_query(*ent);
        const double sweep = target.sweep;
        const std::vector<Hit> hits = collect_hits(*this, target, id, cutter_ids);
        const double tol = detail::arc_angle_tol(ent->radius());
        if (std::isnan(tol)) {
            last_error_ = KernelError::InvalidRadius;
            return false;
        }
        std::vector<Hit> inside;
        for (const Hit& hit : hits) {
            // Inside: more than the same-point distance along
            // the arc from both ends.
            if (hit.t * sweep > tol && (1.0 - hit.t) * sweep > tol) inside.push_back(hit);
        }
        const double s_pick = pick_on_sweep(ent->start_angle(), sweep,
                                            math::atan2(pick.y - ent->center_pt().y, pick.x - ent->center_pt().x),
                                            ent->radius());
        const OpenCut cut = open_cut(inside, s_pick, ent->radius() * sweep);
        if (!cut.ok) {
            last_error_ = KernelError::NoIntersection;
            return false;
        }
        CadEntity kept = *ent;
        if (cut.keep_right) {
            kept.start_angle() = ent->start_angle() + cut.s1 * sweep;
            kept.end_angle() = ent->end_angle();
        } else {
            kept.end_angle() = ent->start_angle() + cut.s0 * sweep;
        }
        CadEntity rest;
        const bool extra = cut.keep_left && cut.keep_right;
        if (extra) {
            rest = *ent;
            rest.id = 0;
            rest.start_angle() = ent->start_angle();
            rest.end_angle() = ent->start_angle() + cut.s0 * sweep;
        }
        return commit(std::move(kept), extra, std::move(rest));
    }

    const double len = (ent->end_pt() - ent->start_pt()).length();
    const std::vector<Hit> hits = collect_hits(*this, segment_query(ent->start_pt(), ent->end_pt()), id, cutter_ids);
    std::vector<Hit> inside;
    for (const Hit& hit : hits) {
        if (detail::param_inside(hit.t, len)) inside.push_back(hit);
    }
    const double t_pick = std::clamp(param_on(ent->start_pt(), ent->end_pt(), pick), 0.0, 1.0);
    const OpenCut cut = open_cut(inside, t_pick, len);
    if (!cut.ok) {
        last_error_ = KernelError::NoIntersection;
        return false;
    }
    CadEntity kept = *ent;
    if (cut.keep_right) kept.start_pt() = cut.after.point;
    else kept.end_pt() = cut.before.point;
    CadEntity rest;
    const bool extra = cut.keep_left && cut.keep_right;
    if (extra) {
        rest = *ent;
        rest.id = 0;
        rest.end_pt() = cut.before.point;
    }
    return commit(std::move(kept), extra, std::move(rest));
}

bool CadDatabase::extend_entity(uint64_t id, const std::vector<uint64_t>& cutter_ids, const Point2D& pick) {
    const CadEntity* ent = get_entity(id);
    if (ent == nullptr) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    if (ent->type() != EntityType::Line && ent->type() != EntityType::Polyline) {
        last_error_ = KernelError::InvalidEntityType;
        return false;
    }
    if (ent->type() == EntityType::Polyline && ent->is_closed()) {
        last_error_ = KernelError::InvalidEntityType;
        return false;
    }
    if (!std::isfinite(pick.x) || !std::isfinite(pick.y)) {
        last_error_ = KernelError::InvalidCoordinates;
        return false;
    }
    // Check the geometry before any point is read.
    if (const KernelError err = detail::edit_shape_error(*ent); err != KernelError::None) {
        last_error_ = err;
        return false;
    }

    Point2D a;
    Point2D b;
    bool at_start = true;
    if (ent->type() == EntityType::Line) {
        a = ent->start_pt();
        b = ent->end_pt();
        const double t_pick = param_on(a, b, pick);
        at_start = t_pick <= 0.5;
    } else {
        // edit_shape_error() guarantees n >= 2.
        const std::size_t n = ent->points().size();
        at_start = pick.distance_to(ent->points()[0]) <= pick.distance_to(ent->points()[n - 1]);
        if (at_start) {
            a = ent->points()[0];
            b = ent->points()[1];
        } else {
            a = ent->points()[n - 2];
            b = ent->points()[n - 1];
        }
        // A zero-length end segment has no direction to extend along.
        if (detail::is_degenerate_length_sq((b - a).length_sq())) {
            last_error_ = KernelError::DegeneratePolyline;
            return false;
        }
    }

    const std::vector<Hit> hits = collect_hits(*this, segment_query(a, b), id, cutter_ids);
    const Hit* best = nullptr;
    const double len = (b - a).length();
    for (const Hit& hit : hits) {
        if (at_start) {
            if (detail::param_before_start(hit.t, len) && (best == nullptr || hit.t > best->t)) best = &hit;
        } else if (detail::param_after_end(hit.t, len) && (best == nullptr || hit.t < best->t)) {
            best = &hit;
        }
    }
    if (best == nullptr) {
        last_error_ = KernelError::NoIntersection;
        return false;
    }

    CadEntity next = *ent;
    if (next.type() == EntityType::Line) {
        if (at_start) next.start_pt() = best->point;
        else next.end_pt() = best->point;
    } else if (at_start) {
        next.points().front() = best->point;
    } else {
        next.points().back() = best->point;
    }
    TransactionGuard scope(*this);
    const bool ok = update_entity(next);
    end_op_scope(scope, ok);
    return ok;
}


} // namespace nscad::kernel
