// ArrangementWinding.cpp - winding, ray classification, and boolean selection.
#include "internal/arrangement_impl.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "nscad/precision.hpp"

namespace nscad::kernel {
namespace arrangement {

std::vector<Piece> pieces_of(const Arrangement& arr, std::size_t first_edge,
                             std::size_t last_edge) {
    std::vector<Piece> out;
    for (std::size_t e = first_edge; e < last_edge; ++e) {
        const std::vector<std::size_t>& list = arr.members[e];
        for (std::size_t k = 0; k + 1 < list.size(); ++k) {
            if (list[k] != list[k + 1]) {
                out.push_back(Piece{list[k], list[k + 1], e});
            }
        }
    }
    return out;
}

struct Segment {
    std::size_t lo;
    std::size_t hi;
    int subject_dir = 0;
    int clip_dir = 0;
    std::vector<std::size_t> edges;
};

void add_edge_once(std::vector<std::size_t>& edges, std::size_t e) {
    if (std::find(edges.begin(), edges.end(), e) == edges.end()) {
        edges.push_back(e);
    }
}

std::vector<Segment> tally_segments(const std::vector<Piece>& subject,
                                    const std::vector<Piece>& clip) {
    std::vector<Segment> segments;
    std::unordered_map<std::uint64_t, std::size_t> index;
    index.reserve(subject.size() + clip.size());
    const auto add = [&](const Piece& p, bool is_subject) {
        const std::size_t lo = std::min(p.from, p.to);
        const std::size_t hi = std::max(p.from, p.to);
        const std::uint64_t key = segment_key(lo, hi);
        auto it = index.find(key);
        if (it == index.end()) {
            it = index.emplace(key, segments.size()).first;
            segments.push_back(Segment{lo, hi, 0, 0, {}});
        }
        Segment& s = segments[it->second];
        add_edge_once(s.edges, p.edge);
        const int dir = p.from == lo ? 1 : -1;
        if (is_subject) {
            s.subject_dir += dir;
        } else {
            s.clip_dir += dir;
        }
    };
    for (const Piece& p : subject) add(p, true);
    for (const Piece& p : clip) add(p, false);
    return segments;
}

class RayIndex {
public:
    RayIndex(const Arrangement& arr, const std::vector<Piece>& pieces, bool rotated)
        : arr_(arr), pieces_(pieces), rotated_(rotated),
          buckets_(std::min<std::size_t>(pieces.size(), 4096)) {
        if (pieces.empty()) {
            return;
        }
        double lo = 0.0;
        double hi = 0.0;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            for (const std::size_t node : {pieces[k].from, pieces[k].to}) {
                const double y = frame(arr.nodes[node]).y;
                if ((k == 0 && node == pieces[k].from) || y < lo) lo = y;
                if ((k == 0 && node == pieces[k].from) || y > hi) hi = y;
            }
        }
        const std::size_t count = buckets_.size();
        y0_ = lo;
        scale_ = hi > lo ? static_cast<double>(count) / (hi - lo) : 0.0;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            const double ya = frame(arr.nodes[pieces[k].from]).y;
            const double yb = frame(arr.nodes[pieces[k].to]).y;
            const std::size_t b0 = bucket(std::min(ya, yb));
            const std::size_t b1 = bucket(std::max(ya, yb));
            for (std::size_t b = b0; b <= b1; ++b) {
                buckets_[b].push_back(k);
            }
        }
    }

    int winding(const Point2D& at, std::size_t lo, std::size_t hi) const noexcept {
        if (buckets_.empty()) {
            return 0;
        }
        const Point2D pt = frame(at);
        int w = 0;
        for (const std::size_t k : buckets_[bucket(pt.y)]) {
            const Piece& p = pieces_[k];
            if (std::min(p.from, p.to) == lo && std::max(p.from, p.to) == hi) {
                continue;
            }
            if (!detail::charge_work()) {
                return 0;
            }
            const Point2D a = frame(arr_.nodes[p.from]);
            const Point2D b = frame(arr_.nodes[p.to]);
            if (ray_crosses(pt, a, b)) {
                w += a.y < b.y ? 1 : -1;
            }
        }
        return w;
    }

private:
    Point2D frame(const Point2D& p) const noexcept {
        return rotated_ ? Point2D{p.y, -p.x} : p;
    }
    std::size_t bucket(double y) const noexcept {
        const double f = (y - y0_) * scale_;
        if (!(f > 0.0)) {
            return 0;
        }
        const std::size_t b = static_cast<std::size_t>(f);
        return b < buckets_.size() ? b : buckets_.size() - 1;
    }

    const Arrangement& arr_;
    const std::vector<Piece>& pieces_;
    bool rotated_;
    double y0_ = 0.0;
    double scale_ = 0.0;
    std::vector<std::vector<std::size_t>> buckets_;
};

struct OperandSides {
    bool left;
    bool right;
};

OperandSides operand_sides(int dir, const Point2D& from, const Point2D& to, std::size_t lo,
                    std::size_t hi, const RayIndex& x_ray, const RayIndex& y_ray) noexcept {
    const Point2D mid = (from + to) * 0.5;
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const int w = steep ? x_ray.winding(mid, lo, hi) : y_ray.winding(mid, lo, hi);
    const int left = rise < 0.0 ? w : w + dir;
    const int right = rise < 0.0 ? w - dir : w;
    return OperandSides{left != 0, right != 0};
}

bool apply_op(PolygonBoolOp op, bool a, bool b) noexcept {
    switch (op) {
    case PolygonBoolOp::Union: return a || b;
    case PolygonBoolOp::Intersection: return a && b;
    case PolygonBoolOp::Difference: return a && !b;
    case PolygonBoolOp::Xor: return a != b;
    }
    return false;
}

std::vector<BoundaryEdge> select_boundary(const Arrangement& arr,
                                          const std::vector<Piece>& subject,
                                          const std::vector<Piece>& clip, PolygonBoolOp op) {
    std::vector<Segment> segments = tally_segments(subject, clip);
    const RayIndex s_x(arr, subject, false);
    const RayIndex s_y(arr, subject, true);
    const RayIndex c_x(arr, clip, false);
    const RayIndex c_y(arr, clip, true);
    std::vector<BoundaryEdge> out;
    for (Segment& s : segments) {
        const Point2D& from = arr.nodes[s.lo];
        const Point2D& to = arr.nodes[s.hi];
        const OperandSides a = operand_sides(s.subject_dir, from, to, s.lo, s.hi, s_x, s_y);
        const OperandSides b = operand_sides(s.clip_dir, from, to, s.lo, s.hi, c_x, c_y);
        const bool left = apply_op(op, a.left, b.left);
        const bool right = apply_op(op, a.right, b.right);
        if (left && !right) {
            out.push_back(BoundaryEdge{s.lo, s.hi, std::move(s.edges)});
        } else if (right && !left) {
            out.push_back(BoundaryEdge{s.hi, s.lo, std::move(s.edges)});
        }
    }
    std::sort(out.begin(), out.end(), [](const BoundaryEdge& a, const BoundaryEdge& b) {
        return a.from < b.from || (a.from == b.from && a.to < b.to);
    });
    return out;
}

bool ray_crosses(const Point2D& pt, Point2D a, Point2D b) noexcept {
    if (b.y < a.y || (!(a.y < b.y) && b.x < a.x)) {
        std::swap(a, b);
    }
    if (!(a.y <= pt.y && pt.y < b.y)) {
        return false;
    }
    return (b - a).cross(pt - a) > 0.0;
}

int winding_on_ray(const Point2D& pt, const std::vector<Point2D>& ring, bool rotated,
                   const Point2D& skip_from, const Point2D& skip_to) noexcept {
    int winding = 0;
    const Point2D q = rotated ? Point2D{pt.y, -pt.x} : pt;
    const std::size_t n = ring.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a0 = ring[i];
        const Point2D& b0 = ring[(i + 1) % n];
        if (coincident(skip_from, a0, b0) && coincident(skip_to, a0, b0) &&
            coincident(pt, a0, b0)) {
            continue;
        }
        const Point2D a = rotated ? Point2D{a0.y, -a0.x} : a0;
        const Point2D b = rotated ? Point2D{b0.y, -b0.x} : b0;
        if (ray_crosses(q, a, b)) {
            winding += a.y < b.y ? 1 : -1;
        }
    }
    return winding;
}

namespace {

std::size_t bucket_of(double v, double origin, double scale, std::size_t count) noexcept {
    if (count == 0) {
        return 0;
    }
    const double f = (v - origin) * scale;
    if (!(f > 0.0)) {
        return 0;
    }
    const std::size_t b = static_cast<std::size_t>(f);
    return b < count ? b : count - 1;
}

}  // namespace

RingSideIndex::RingSideIndex(const std::vector<Point2D>& ring)
    : ring_(ring),
      y_buckets_(std::min<std::size_t>(ring.size(), 4096)),
      ry_buckets_(std::min<std::size_t>(ring.size(), 4096)) {
    if (ring_.empty()) {
        return;
    }
    double ymin = ring_[0].y;
    double ymax = ring_[0].y;
    double rxmin = -ring_[0].x;
    double rxmax = -ring_[0].x;
    for (const Point2D& p : ring_) {
        ymin = std::min(ymin, p.y);
        ymax = std::max(ymax, p.y);
        rxmin = std::min(rxmin, -p.x);
        rxmax = std::max(rxmax, -p.x);
    }
    y0_ = ymin;
    ry0_ = rxmin;
    y_scale_ = ymax > ymin ? static_cast<double>(y_buckets_.size()) / (ymax - ymin) : 0.0;
    ry_scale_ = rxmax > rxmin ? static_cast<double>(ry_buckets_.size()) / (rxmax - rxmin) : 0.0;
    const std::size_t n = ring_.size();
    const double eps = policy::GEOMETRIC_EPS;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = ring_[i];
        const Point2D& b = ring_[(i + 1) % n];
        const std::size_t y0 =
            bucket_of(std::min(a.y, b.y) - eps, y0_, y_scale_, y_buckets_.size());
        const std::size_t y1 =
            bucket_of(std::max(a.y, b.y) + eps, y0_, y_scale_, y_buckets_.size());
        for (std::size_t k = y0; k <= y1; ++k) {
            y_buckets_[k].push_back(i);
        }
        const double ra = -a.x;
        const double rb = -b.x;
        const std::size_t r0 =
            bucket_of(std::min(ra, rb) - eps, ry0_, ry_scale_, ry_buckets_.size());
        const std::size_t r1 =
            bucket_of(std::max(ra, rb) + eps, ry0_, ry_scale_, ry_buckets_.size());
        for (std::size_t k = r0; k <= r1; ++k) {
            ry_buckets_[k].push_back(i);
        }
    }
}

int RingSideIndex::dir_on_segment(const Point2D& from, const Point2D& to) const noexcept {
    if (ring_.empty() || y_buckets_.empty()) {
        return 0;
    }
    const std::size_t n = ring_.size();
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    int dir = 0;
    const std::size_t yb = bucket_of(mid.y, y0_, y_scale_, y_buckets_.size());
    for (const std::size_t i : y_buckets_[yb]) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a = ring_[i];
        const Point2D& b = ring_[(i + 1) % n];
        if (point_outside_segment_box(from, a, b) || point_outside_segment_box(to, a, b) ||
            point_outside_segment_box(mid, a, b)) {
            continue;
        }
        if (!coincident(from, a, b) || !coincident(to, a, b) || !coincident(mid, a, b)) {
            continue;
        }
        const Point2D edge = b - a;
        const double along = (to - from).dot(edge);
        if (along > 0.0) {
            ++dir;
        } else if (along < 0.0) {
            --dir;
        }
    }
    return dir;
}

int RingSideIndex::winding_at(const Point2D& p) const noexcept {
    if (ring_.empty() || y_buckets_.empty()) {
        return 0;
    }
    const std::size_t n = ring_.size();
    int winding = 0;
    const std::size_t qb = bucket_of(p.y, y0_, y_scale_, y_buckets_.size());
    if (qb < y_buckets_.size()) {
        for (const std::size_t i : y_buckets_[qb]) {
            if (!detail::charge_work()) {
                return 0;
            }
            const Point2D& a = ring_[i];
            const Point2D& b = ring_[(i + 1) % n];
            if (ray_crosses(p, a, b)) {
                winding += a.y < b.y ? 1 : -1;
            }
        }
    }
    return winding;
}

Sides RingSideIndex::sides(const Point2D& from, const Point2D& to) const noexcept {
    if (ring_.empty()) {
        return Sides{};
    }
    const std::size_t n = ring_.size();
    const int dir = dir_on_segment(from, to);
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const bool rotated = !steep;
    const Point2D q = rotated ? Point2D{mid.y, -mid.x} : mid;
    int winding = 0;
    const std::vector<std::vector<std::size_t>>& buckets = rotated ? ry_buckets_ : y_buckets_;
    const std::size_t qb = rotated ? bucket_of(q.y, ry0_, ry_scale_, buckets.size())
                                   : bucket_of(q.y, y0_, y_scale_, buckets.size());
    if (qb < buckets.size()) {
        for (const std::size_t i : buckets[qb]) {
            if (!detail::charge_work()) {
                return Sides{};
            }
            const Point2D& a0 = ring_[i];
            const Point2D& b0 = ring_[(i + 1) % n];
            if (coincident(from, a0, b0) && coincident(to, a0, b0) && coincident(mid, a0, b0)) {
                continue;
            }
            const Point2D a = rotated ? Point2D{a0.y, -a0.x} : a0;
            const Point2D b = rotated ? Point2D{b0.y, -b0.x} : b0;
            if (ray_crosses(q, a, b)) {
                winding += a.y < b.y ? 1 : -1;
            }
        }
    }
    const int left = rise < 0.0 ? winding : winding + dir;
    const int right = rise < 0.0 ? winding - dir : winding;
    return Sides{left != 0, right != 0};
}

int ring_dir_on_segment(const std::vector<Point2D>& ring, const Point2D& from,
                        const Point2D& to) noexcept {
    return RingSideIndex(ring).dir_on_segment(from, to);
}

arrangement::Sides ring_sides(const std::vector<Point2D>& ring, const Point2D& from,
                              const Point2D& to) noexcept {
    return RingSideIndex(ring).sides(from, to);
}

bool ring_contains(const std::vector<Point2D>& ring, const Point2D& p) noexcept {
    return RingSideIndex(ring).winding_at(p) != 0;
}

class CurveRayIndex {
public:
    CurveRayIndex(const CurveGraph& g, bool rotated)
        : g_(g), rotated_(rotated), buckets_(std::min<std::size_t>(g.edges.size(), 4096)) {
        if (g.edges.empty()) {
            return;
        }
        double lo = 0.0;
        double hi = 0.0;
        for (std::size_t k = 0; k < g.edges.size(); ++k) {
            for (const std::size_t node : {g.edges[k].first, g.edges[k].second}) {
                const double y = frame(g.nodes[node]).y;
                if ((k == 0 && node == g.edges[k].first) || y < lo) lo = y;
                if ((k == 0 && node == g.edges[k].first) || y > hi) hi = y;
            }
        }
        const std::size_t count = buckets_.size();
        y0_ = lo;
        scale_ = hi > lo ? static_cast<double>(count) / (hi - lo) : 0.0;
        const double eps = policy::GEOMETRIC_EPS;
        for (std::size_t k = 0; k < g.edges.size(); ++k) {
            const double ya = frame(g.nodes[g.edges[k].first]).y;
            const double yb = frame(g.nodes[g.edges[k].second]).y;
            const std::size_t b0 = bucket(std::min(ya, yb) - eps);
            const std::size_t b1 = bucket(std::max(ya, yb) + eps);
            for (std::size_t b = b0; b <= b1; ++b) {
                buckets_[b].push_back(k);
            }
        }
    }

    int winding(const Point2D& at) const noexcept {
        if (buckets_.empty()) {
            return 0;
        }
        const Point2D pt = frame(at);
        int w = 0;
        for (const std::size_t k : buckets_[bucket(pt.y)]) {
            if (!detail::charge_work()) {
                return 0;
            }
            const Point2D a = frame(g_.nodes[g_.edges[k].first]);
            const Point2D b = frame(g_.nodes[g_.edges[k].second]);
            const double bulge = k < g_.bulges.size() ? g_.bulges[k] : 0.0;
            if (ray_crosses_curve(pt, a, b, bulge)) {
                w += a.y < b.y ? 1 : -1;
            }
        }
        return w;
    }

private:
    Point2D frame(const Point2D& p) const noexcept {
        return rotated_ ? Point2D{p.y, -p.x} : p;
    }
    std::size_t bucket(double y) const noexcept {
        const double f = (y - y0_) * scale_;
        if (!(f > 0.0)) {
            return 0;
        }
        const std::size_t b = static_cast<std::size_t>(f);
        return b < buckets_.size() ? b : buckets_.size() - 1;
    }

    const CurveGraph& g_;
    bool rotated_;
    double y0_ = 0.0;
    double scale_ = 0.0;
    std::vector<std::vector<std::size_t>> buckets_;
};

int winding_on_curve_ray(const Point2D& pt, const BulgeRing& ring) noexcept {
    BulgeRing mono = ring;
    if (!rings_are_straight({ring})) {
        if (!split_ring_xy_monotone(ring, mono)) {
            return 0;
        }
    } else if (mono.bulges.empty()) {
        mono.bulges.assign(mono.vertices.size(), 0.0);
    }
    CurveGraph g;
    g.nodes = mono.vertices;
    const std::size_t n = mono.vertices.size();
    for (std::size_t i = 0; i < n; ++i) {
        g.edges.emplace_back(i, (i + 1) % n);
        g.bulges.push_back(i < mono.bulges.size() ? mono.bulges[i] : 0.0);
    }
    const CurveRayIndex index(g, false);
    return index.winding(pt);
}

}  // namespace arrangement
}  // namespace nscad::kernel
