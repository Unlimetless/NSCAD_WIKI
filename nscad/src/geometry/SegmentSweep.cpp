// SegmentSweep.cpp - 1D x-sweep and y-interval tree candidate pairs.
#include "internal/segment_sweep.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {
namespace {

struct Box {
    double xmin = 0.0;
    double xmax = 0.0;
    double ymin = 0.0;
    double ymax = 0.0;
    double y_event = 0.0;
    std::size_t id = 0;
    int group = 0;
    std::size_t y0 = 0;
    std::size_t y1 = 0;
};

struct Event {
    double x = 0.0;
    double y = 0.0;
    int type = 0;  // 0 start, 1 end
    std::size_t id = 0;
    std::size_t box = 0;
};

bool box_from_segment(const SweepSegment& seg, double pad, int group, Box& out) noexcept {
    if (!std::isfinite(seg.a.x) || !std::isfinite(seg.a.y) || !std::isfinite(seg.b.x) ||
        !std::isfinite(seg.b.y) || !std::isfinite(pad)) {
        return false;
    }
    const double p = pad > 0.0 ? pad : 0.0;
    out.xmin = std::min(seg.a.x, seg.b.x) - p;
    out.xmax = std::max(seg.a.x, seg.b.x) + p;
    out.ymin = std::min(seg.a.y, seg.b.y) - p;
    out.ymax = std::max(seg.a.y, seg.b.y) + p;
    out.y_event = std::min(seg.a.y, seg.b.y);
    out.id = seg.id;
    out.group = group;
    return std::isfinite(out.xmin) && std::isfinite(out.xmax) && std::isfinite(out.ymin) &&
           std::isfinite(out.ymax);
}

bool box_from_point(const Point2D& p, double pad, std::size_t id, Box& out) noexcept {
    SweepSegment seg;
    seg.a = p;
    seg.b = p;
    seg.id = id;
    return box_from_segment(seg, pad, 0, out);
}

// Closed boxes that meet at an endpoint share an x. Starts run before
// ends at that x so the touching pair is active together. y and id then
// keep the order deterministic.
bool event_less(const Event& a, const Event& b) noexcept {
    if (a.x < b.x) return true;
    if (b.x < a.x) return false;
    if (a.type < b.type) return true;
    if (b.type < a.type) return false;
    if (a.y < b.y) return true;
    if (b.y < a.y) return false;
    return a.id < b.id;
}

class YTree {
public:
    void build(std::vector<Box>& boxes) {
        coords_.clear();
        coords_.reserve(boxes.size() * 2);
        for (const Box& box : boxes) {
            coords_.push_back(box.ymin);
            coords_.push_back(box.ymax);
        }
        std::sort(coords_.begin(), coords_.end());
        coords_.erase(std::unique(coords_.begin(), coords_.end(),
                                  [](double a, double b) { return !(a < b) && !(b < a); }),
                      coords_.end());
        for (Box& box : boxes) {
            box.y0 = rank_of(box.ymin);
            box.y1 = rank_of(box.ymax);
        }
        nodes_.assign(coords_.empty() ? 1 : coords_.size() * 4, {});
        subtree_count_.assign(nodes_.size(), 0);
        stamp_.assign(boxes.size(), 0);
        stamp_now_ = 1;
    }

    void insert(std::size_t y0, std::size_t y1, std::size_t id) {
        if (coords_.empty()) {
            return;
        }
        insert_at(1, 0, coords_.size() - 1, y0, y1, id);
    }

    void erase(std::size_t y0, std::size_t y1, std::size_t id) {
        if (coords_.empty()) {
            return;
        }
        erase_at(1, 0, coords_.size() - 1, y0, y1, id);
    }

    void query(std::size_t y0, std::size_t y1, std::vector<std::size_t>& out) {
        out.clear();
        if (coords_.empty()) {
            return;
        }
        if (stamp_now_ == 0) {
            std::fill(stamp_.begin(), stamp_.end(), 0);
            stamp_now_ = 1;
        }
        query_at(1, 0, coords_.size() - 1, y0, y1, out);
        ++stamp_now_;
    }

private:
    std::size_t rank_of(double y) const noexcept {
        const auto it = std::lower_bound(coords_.begin(), coords_.end(), y);
        return static_cast<std::size_t>(it - coords_.begin());
    }

    void insert_at(std::size_t node, std::size_t lo, std::size_t hi, std::size_t y0, std::size_t y1,
                   std::size_t id) {
        if (y1 < lo || hi < y0) {
            return;
        }
        ++subtree_count_[node];
        if (y0 <= lo && hi <= y1) {
            nodes_[node].push_back(id);
            return;
        }
        const std::size_t mid = lo + (hi - lo) / 2;
        insert_at(node * 2, lo, mid, y0, y1, id);
        insert_at(node * 2 + 1, mid + 1, hi, y0, y1, id);
    }

    void erase_at(std::size_t node, std::size_t lo, std::size_t hi, std::size_t y0, std::size_t y1,
                  std::size_t id) {
        if (y1 < lo || hi < y0) {
            return;
        }
        if (subtree_count_[node] > 0) {
            --subtree_count_[node];
        }
        if (y0 <= lo && hi <= y1) {
            auto& list = nodes_[node];
            const auto it = std::find(list.begin(), list.end(), id);
            if (it != list.end()) {
                *it = list.back();
                list.pop_back();
            }
            return;
        }
        const std::size_t mid = lo + (hi - lo) / 2;
        erase_at(node * 2, lo, mid, y0, y1, id);
        erase_at(node * 2 + 1, mid + 1, hi, y0, y1, id);
    }

    void take(std::size_t node, std::vector<std::size_t>& out) {
        for (const std::size_t id : nodes_[node]) {
            if (id < stamp_.size() && stamp_[id] != stamp_now_) {
                stamp_[id] = stamp_now_;
                out.push_back(id);
            }
        }
    }

    void query_at(std::size_t node, std::size_t lo, std::size_t hi, std::size_t y0, std::size_t y1,
                  std::vector<std::size_t>& out) {
        if (y1 < lo || hi < y0) {
            return;
        }
        if (node >= subtree_count_.size() || subtree_count_[node] == 0) {
            return;
        }
        take(node, out);
        if (lo == hi) {
            return;
        }
        const std::size_t mid = lo + (hi - lo) / 2;
        query_at(node * 2, lo, mid, y0, y1, out);
        query_at(node * 2 + 1, mid + 1, hi, y0, y1, out);
    }

    std::vector<double> coords_;
    std::vector<std::vector<std::size_t>> nodes_;
    std::vector<std::size_t> subtree_count_;
    std::vector<unsigned> stamp_;
    unsigned stamp_now_ = 1;
};

void sort_unique_pairs(std::vector<std::pair<std::size_t, std::size_t>>& pairs) {
    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
}

bool run_sweep(std::vector<Box> boxes, bool same_group,
               std::vector<std::pair<std::size_t, std::size_t>>& pairs) {
    pairs.clear();
    if (boxes.empty()) {
        return true;
    }
    YTree tree;
    tree.build(boxes);
    std::vector<Event> events;
    events.reserve(boxes.size() * 2);
    for (std::size_t i = 0; i < boxes.size(); ++i) {
        events.push_back(Event{boxes[i].xmin, boxes[i].y_event, 0, boxes[i].id, i});
        events.push_back(Event{boxes[i].xmax, boxes[i].y_event, 1, boxes[i].id, i});
    }
    std::sort(events.begin(), events.end(), event_less);

    std::vector<char> active(boxes.size(), 0);
    std::vector<std::size_t> hits;
    for (const Event& ev : events) {
        const Box& box = boxes[ev.box];
        if (ev.type == 0) {
            tree.query(box.y0, box.y1, hits);
            for (const std::size_t other : hits) {
                if (other >= boxes.size() || active[other] == 0) {
                    continue;
                }
                const Box& ob = boxes[other];
                if (same_group) {
                    if (ob.group != box.group) {
                        continue;
                    }
                    const std::size_t i = std::min(box.id, ob.id);
                    const std::size_t j = std::max(box.id, ob.id);
                    if (i == j) {
                        continue;
                    }
                    if (!charge_work()) {
                        pairs.clear();
                        return false;
                    }
                    pairs.emplace_back(i, j);
                } else {
                    if (ob.group == box.group) {
                        continue;
                    }
                    if (!charge_work()) {
                        pairs.clear();
                        return false;
                    }
                    if (box.group == 0) {
                        pairs.emplace_back(box.id, ob.id);
                    } else {
                        pairs.emplace_back(ob.id, box.id);
                    }
                }
            }
            tree.insert(box.y0, box.y1, ev.box);
            active[ev.box] = 1;
        } else if (active[ev.box] != 0) {
            tree.erase(box.y0, box.y1, ev.box);
            active[ev.box] = 0;
        }
    }
    sort_unique_pairs(pairs);
    return true;
}

}  // namespace

bool sweep_overlap_pairs(const std::vector<SweepSegment>& segs, double pad,
                         std::vector<std::pair<std::size_t, std::size_t>>& pairs) {
    std::vector<Box> boxes;
    boxes.reserve(segs.size());
    for (std::size_t i = 0; i < segs.size(); ++i) {
        SweepSegment seg = segs[i];
        seg.id = i;
        Box box;
        if (!box_from_segment(seg, pad, 0, box)) {
            pairs.clear();
            return false;
        }
        boxes.push_back(box);
    }
    return run_sweep(std::move(boxes), true, pairs);
}

bool sweep_cross_pairs(const std::vector<SweepSegment>& a, const std::vector<SweepSegment>& b,
                       double pad, std::vector<std::pair<std::size_t, std::size_t>>& pairs) {
    std::vector<Box> boxes;
    boxes.reserve(a.size() + b.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        SweepSegment seg = a[i];
        seg.id = i;
        Box box;
        if (!box_from_segment(seg, pad, 0, box)) {
            pairs.clear();
            return false;
        }
        boxes.push_back(box);
    }
    for (std::size_t i = 0; i < b.size(); ++i) {
        SweepSegment seg = b[i];
        seg.id = i;
        Box box;
        if (!box_from_segment(seg, pad, 1, box)) {
            pairs.clear();
            return false;
        }
        boxes.push_back(box);
    }
    return run_sweep(std::move(boxes), false, pairs);
}

bool sweep_point_hits(const std::vector<Point2D>& points, const std::vector<SweepSegment>& segs,
                      double pad, std::vector<std::pair<std::size_t, std::size_t>>& hits) {
    std::vector<Box> boxes;
    boxes.reserve(points.size() + segs.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        Box box;
        if (!box_from_point(points[i], pad, i, box)) {
            hits.clear();
            return false;
        }
        boxes.push_back(box);
    }
    for (std::size_t i = 0; i < segs.size(); ++i) {
        SweepSegment seg = segs[i];
        seg.id = i;
        Box box;
        if (!box_from_segment(seg, pad, 1, box)) {
            hits.clear();
            return false;
        }
        boxes.push_back(box);
    }
    return run_sweep(std::move(boxes), false, hits);
}

}  // namespace nscad::kernel::detail
