// NSCAD 2D CAD Kernel - SpatialIndex implementation.
#include "nscad/spatial_index.hpp"
#include "nscad/precision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace {

double calc_area(const Bounds2D& b) noexcept {
    if (b.empty) return 0.0;
    const double w = b.max_pt.x - b.min_pt.x;
    const double h = b.max_pt.y - b.min_pt.y;
    return (w > 0.0 && h > 0.0) ? (w * h) : 0.0;
}

double calc_enlargement(const Bounds2D& base, const Bounds2D& add) noexcept {
    if (base.empty) return calc_area(add);
    Bounds2D combined = base;
    combined.expand(add);
    return calc_area(combined) - calc_area(base);
}

} // namespace

struct SpatialIndex::Node {
    bool is_leaf{true};
    Bounds2D bounds{};

    struct Entry {
        Bounds2D bounds{};
        uint64_t id{0}; // Entity ID if is_leaf, 0 otherwise
        std::unique_ptr<Node> child{nullptr};
    };

    std::vector<Entry> entries;

    void recalculate_bounds() noexcept {
        bounds.reset();
        for (const auto& e : entries) {
            bounds.expand(e.bounds);
        }
    }
};

SpatialIndex::SpatialIndex() noexcept = default;
SpatialIndex::~SpatialIndex() = default;

SpatialIndex::SpatialIndex(SpatialIndex&&) noexcept = default;
SpatialIndex& SpatialIndex::operator=(SpatialIndex&&) noexcept = default;

void SpatialIndex::clear() noexcept {
    root_.reset();
    count_ = 0;
    boxes_.clear();
}

Bounds2D SpatialIndex::bounds() const noexcept {
    return root_ ? root_->bounds : Bounds2D();
}

namespace {

// Guttman quadratic split helper
std::unique_ptr<SpatialIndex::Node> split_node(SpatialIndex::Node* old_node) {
    auto new_sibling = std::make_unique<SpatialIndex::Node>();
    new_sibling->is_leaf = old_node->is_leaf;

    auto all_entries = std::move(old_node->entries);
    old_node->entries.clear();

    const std::size_t total = all_entries.size();

    // 1. Pick two seeds with maximum dead area
    std::size_t seed1 = 0, seed2 = 1;
    double max_waste = -1.0;

    for (std::size_t i = 0; i < total; ++i) {
        for (std::size_t j = i + 1; j < total; ++j) {
            Bounds2D pair_box = all_entries[i].bounds;
            pair_box.expand(all_entries[j].bounds);
            const double waste = calc_area(pair_box) - calc_area(all_entries[i].bounds) - calc_area(all_entries[j].bounds);
            if (waste > max_waste) {
                max_waste = waste;
                seed1 = i;
                seed2 = j;
            }
        }
    }

    std::vector<bool> taken(total, false);
    old_node->entries.push_back(std::move(all_entries[seed1]));
    old_node->recalculate_bounds();
    taken[seed1] = true;

    new_sibling->entries.push_back(std::move(all_entries[seed2]));
    new_sibling->recalculate_bounds();
    taken[seed2] = true;

    // 2. Distribute remaining entries
    for (std::size_t assigned = 2; assigned < total; ++assigned) {
        // Enforce minimum entries
        if (old_node->entries.size() + (total - assigned) == SpatialIndex::MIN_CHILDREN) {
            for (std::size_t i = 0; i < total; ++i) {
                if (!taken[i]) {
                    old_node->entries.push_back(std::move(all_entries[i]));
                    taken[i] = true;
                }
            }
            break;
        }
        if (new_sibling->entries.size() + (total - assigned) == SpatialIndex::MIN_CHILDREN) {
            for (std::size_t i = 0; i < total; ++i) {
                if (!taken[i]) {
                    new_sibling->entries.push_back(std::move(all_entries[i]));
                    taken[i] = true;
                }
            }
            break;
        }

        // Pick next entry that has biggest preference difference between groups
        double max_diff = -1.0;
        std::size_t next_idx = 0;
        bool prefer_old = true;

        for (std::size_t i = 0; i < total; ++i) {
            if (taken[i]) continue;
            const double d1 = calc_enlargement(old_node->bounds, all_entries[i].bounds);
            const double d2 = calc_enlargement(new_sibling->bounds, all_entries[i].bounds);
            const double diff = std::abs(d1 - d2);
            if (diff > max_diff) {
                max_diff = diff;
                next_idx = i;
                prefer_old = (d1 < d2) || (policy::nearly_equal(d1, d2, SpatialIndex::AREA_EPS) && calc_area(old_node->bounds) < calc_area(new_sibling->bounds));
            }
        }

        if (prefer_old) {
            old_node->entries.push_back(std::move(all_entries[next_idx]));
            old_node->recalculate_bounds();
        } else {
            new_sibling->entries.push_back(std::move(all_entries[next_idx]));
            new_sibling->recalculate_bounds();
        }
        taken[next_idx] = true;
    }

    old_node->recalculate_bounds();
    new_sibling->recalculate_bounds();
    return new_sibling;
}

// Recursive insert helper. Returns new sibling if node split, else nullptr.
std::unique_ptr<SpatialIndex::Node> insert_recursive(SpatialIndex::Node* current,
                                                     SpatialIndex::Node::Entry&& new_entry) {
    current->bounds.expand(new_entry.bounds);

    if (current->is_leaf) {
        current->entries.push_back(std::move(new_entry));
    } else {
        // Choose best child
        double min_enlarge = std::numeric_limits<double>::infinity();
        double min_area = std::numeric_limits<double>::infinity();
        std::size_t best_child = 0;

        for (std::size_t i = 0; i < current->entries.size(); ++i) {
            const double enlarge = calc_enlargement(current->entries[i].bounds, new_entry.bounds);
            const double area = calc_area(current->entries[i].bounds);
            if (enlarge < min_enlarge || (policy::nearly_equal(enlarge, min_enlarge, SpatialIndex::AREA_EPS) && area < min_area)) {
                min_enlarge = enlarge;
                min_area = area;
                best_child = i;
            }
        }

        auto split_child = insert_recursive(current->entries[best_child].child.get(), std::move(new_entry));
        current->entries[best_child].bounds = current->entries[best_child].child->bounds;

        if (split_child) {
            SpatialIndex::Node::Entry child_entry;
            child_entry.bounds = split_child->bounds;
            child_entry.child = std::move(split_child);
            current->entries.push_back(std::move(child_entry));
        }
    }

    if (current->entries.size() > SpatialIndex::MAX_CHILDREN) {
        return split_node(current);
    }

    return nullptr;
}

// Collects every LEAF entry of a subtree and moves them into `out`.
// Used by the condense step to reinsert the entries of a node that was removed
// from its parent.
void collect_leaf_entries(SpatialIndex::Node* current,
                          std::vector<SpatialIndex::Node::Entry>& out) {
    if (!current) {
        return;
    }
    if (current->is_leaf) {
        for (auto& e : current->entries) {
            out.push_back(std::move(e));
        }
        return;
    }
    for (auto& e : current->entries) {
        collect_leaf_entries(e.child.get(), out);
    }
}

// Result of a removal attempt at one level of the tree.
enum class RemoveStatus {
    NotFound,  // the id is not in this subtree
    Removed,   // the id was removed, the node stays in the tree
    Condensed  // the id was removed and the node became underfull, so the
               // parent must drop it and reinsert its entries
};

// Descends to the leaf that may hold the entry with the given id.
// The descent uses the KNOWN bounds of the entry, so it visits O(log N) nodes
// instead of scanning the whole tree.
//
// leaf: erase the entry with that id and recalculate the node bounds.
// internal: only children whose bounds CONTAIN the entry bounds can hold it.
//   If the child survives the removal with at least MIN_CHILDREN entries, the
//   parent entry bounds are refreshed. Otherwise the child is underfull: its
//   leaf entries are collected as orphans, the child is dropped from this node
//   and the orphans are reinserted at the root (CondenseTree).
RemoveStatus find_and_remove_impl(SpatialIndex::Node* current, uint64_t entity_id,
                                   const Bounds2D& b,
                                   std::vector<SpatialIndex::Node::Entry>& orphans,
                                   bool is_root) {
    if (current->is_leaf) {
        for (auto it = current->entries.begin(); it != current->entries.end(); ++it) {
            if (it->id == entity_id) {
                current->entries.erase(it);
                current->recalculate_bounds();
                if (!is_root && current->entries.size() < SpatialIndex::MIN_CHILDREN) {
                    return RemoveStatus::Condensed;
                }
                return RemoveStatus::Removed;
            }
        }
        return RemoveStatus::NotFound;
    }

    for (std::size_t i = 0; i < current->entries.size(); ++i) {
        auto& e = current->entries[i];
        if (!e.child || !e.bounds.contains(b)) {
            continue;
        }

        const RemoveStatus status =
            find_and_remove_impl(e.child.get(), entity_id, b, orphans, false);
        if (status == RemoveStatus::NotFound) {
            continue;
        }

        if (status == RemoveStatus::Condensed) {
            // Underfull child: condense. Its leaf entries are reinserted at
            // the root, so the child subtree is dropped from this node.
            collect_leaf_entries(e.child.get(), orphans);
            current->entries.erase(current->entries.begin() +
                                   static_cast<std::ptrdiff_t>(i));
        } else {
            e.bounds = e.child->bounds;
        }
        current->recalculate_bounds();

        if (!is_root && current->entries.size() < SpatialIndex::MIN_CHILDREN) {
            return RemoveStatus::Condensed;
        }
        return RemoveStatus::Removed;
    }
    return RemoveStatus::NotFound;
}

// Public entry point of the removal descent. Returns true if the
// id was found and removed. Orphaned leaf entries (from the condense step)
// are appended to `orphans` and reinserted at the root by the caller.
bool find_and_remove(SpatialIndex::Node* current, uint64_t entity_id,
                     const Bounds2D& b,
                     std::vector<SpatialIndex::Node::Entry>& orphans) {
    return find_and_remove_impl(current, entity_id, b, orphans, true) !=
           RemoveStatus::NotFound;
}

// Inserts an entry into the tree. Does NOT touch the id -> bounds
// map or the entity counter, so it can be reused to reinsert the orphans
// produced by the condense step.
void insert_entry(std::unique_ptr<SpatialIndex::Node>& root,
                  SpatialIndex::Node::Entry&& entry) {
    if (!root) {
        root = std::make_unique<SpatialIndex::Node>();
        root->is_leaf = true;
        root->entries.push_back(std::move(entry));
        root->recalculate_bounds();
        return;
    }

    auto sibling = insert_recursive(root.get(), std::move(entry));
    if (sibling) {
        auto new_root = std::make_unique<SpatialIndex::Node>();
        new_root->is_leaf = false;

        SpatialIndex::Node::Entry e1;
        e1.bounds = root->bounds;
        e1.child = std::move(root);

        SpatialIndex::Node::Entry e2;
        e2.bounds = sibling->bounds;
        e2.child = std::move(sibling);

        new_root->entries.push_back(std::move(e1));
        new_root->entries.push_back(std::move(e2));
        new_root->recalculate_bounds();

        root = std::move(new_root);
    }
}

void query_crossing_recursive(const SpatialIndex::Node* current, const Bounds2D& box, std::vector<uint64_t>& out) {
    if (!current->bounds.intersects(box)) {
        return;
    }

    if (current->is_leaf) {
        for (const auto& e : current->entries) {
            if (e.bounds.intersects(box)) {
                out.push_back(e.id);
            }
        }
    } else {
        for (const auto& e : current->entries) {
            if (e.bounds.intersects(box)) {
                query_crossing_recursive(e.child.get(), box, out);
            }
        }
    }
}

void query_window_recursive(const SpatialIndex::Node* current, const Bounds2D& box, std::vector<uint64_t>& out) {
    if (!current->bounds.intersects(box)) {
        return;
    }

    if (current->is_leaf) {
        for (const auto& e : current->entries) {
            if (box.contains(e.bounds)) {
                out.push_back(e.id);
            }
        }
    } else {
        for (const auto& e : current->entries) {
            if (e.bounds.intersects(box)) {
                query_window_recursive(e.child.get(), box, out);
            }
        }
    }
}

} // namespace

bool SpatialIndex::insert(uint64_t entity_id, const Bounds2D& bounds) {
    // An empty box carries no geometry, so it is rejected before
    // anything is mutated.
    if (bounds.empty) {
        return false;
    }
    // An id may appear only once in the index. The duplicate is
    // rejected before the tree or the id -> bounds map is touched.
    if (boxes_.find(entity_id) != boxes_.end()) {
        return false;
    }

    Node::Entry entry;
    entry.bounds = bounds;
    entry.id = entity_id;

    insert_entry(root_, std::move(entry));
    boxes_.emplace(entity_id, bounds);
    ++count_;
    return true;
}

bool SpatialIndex::remove(uint64_t entity_id) {
    // The id -> bounds map hands the descent the bounds of the
    // target, so the removal does not have to scan the whole tree.
    const auto it = boxes_.find(entity_id);
    if (it == boxes_.end()) {
        return false;
    }
    const Bounds2D target_bounds = it->second;

    std::vector<Node::Entry> orphans;
    if (!find_and_remove(root_.get(), entity_id, target_bounds, orphans)) {
        // The descent did not find the id (should not happen while the
        // invariants hold). The index is left untouched.
        return false;
    }

    boxes_.erase(it);
    --count_;

    if (root_ && root_->entries.empty()) {
        root_.reset();
    }

    // Reinsert the entries of the condensed subtree. They are
    // already indexed, so neither the id -> bounds map nor the counter moves.
    for (auto& orphan : orphans) {
        insert_entry(root_, std::move(orphan));
    }

    // Collapse a root that is left with a single child.
    while (root_ && !root_->is_leaf && root_->entries.size() == 1) {
        std::unique_ptr<Node> child = std::move(root_->entries[0].child);
        root_ = std::move(child);
    }
    return true;
}

namespace {

// Exact comparison of two boxes.
// The node bounds are unions computed only with min/max, so the arithmetic
// never rounds: any difference means a stale or corrupted bound. A tolerance
// would hide such a defect, so the comparison is exact.
bool bounds_equal(const Bounds2D& a, const Bounds2D& b) noexcept {
    if (a.empty != b.empty) {
        return false;
    }
    if (a.empty) {
        return true;
    }
    // Point2D::exact_equal is the project wide bit-exact comparison, so this
    // stays compliant with -Wfloat-equal.
    return a.min_pt.exact_equal(b.min_pt) && a.max_pt.exact_equal(b.max_pt);
}

// Outcome of the invariant check of one subtree.
struct InvariantResult {
    bool ok{true};
    std::size_t leaf_depth{0}; // depth of the leaves of this subtree
};

// Recursive structural check of one node.
// Checks the fill level, the stored bounds, the child pointers, the id
// uniqueness and the id -> bounds map consistency, and returns the depth of
// the leaves so that the caller can verify a uniform leaf depth.
InvariantResult check_node(const SpatialIndex::Node* node, bool is_root,
                           std::size_t depth,
                           std::unordered_set<uint64_t>& ids,
                           const std::unordered_map<uint64_t, Bounds2D>& boxes,
                           std::size_t& leaf_count) {
    InvariantResult res;

    if (node->entries.size() > SpatialIndex::MAX_CHILDREN) {
        res.ok = false;
    }
    // The root is exempt from the minimum fill level.
    if (!is_root && node->entries.size() < SpatialIndex::MIN_CHILDREN) {
        res.ok = false;
    }
    if (is_root && !node->is_leaf && node->entries.size() < 2) {
        res.ok = false;
    }

    Bounds2D recomputed;
    for (const auto& e : node->entries) {
        recomputed.expand(e.bounds);
    }
    if (!bounds_equal(recomputed, node->bounds)) {
        res.ok = false;
    }

    if (node->is_leaf) {
        res.leaf_depth = depth;
        for (const auto& e : node->entries) {
            if (e.child) {
                res.ok = false; // a leaf entry must not carry a child
            }
            const auto it = boxes.find(e.id);
            if (it == boxes.end() || !bounds_equal(it->second, e.bounds)) {
                res.ok = false; // id not indexed, or indexed bounds differ from tree bounds
            }
            if (!ids.insert(e.id).second) {
                res.ok = false; // duplicate id in the tree
            }
            ++leaf_count;
        }
        return res;
    }

    bool depth_set = false;
    std::size_t depth_ref = 0;
    for (const auto& e : node->entries) {
        if (!e.child) {
            res.ok = false;
            continue;
        }
        if (!bounds_equal(e.child->bounds, e.bounds)) {
            res.ok = false;
        }
        const InvariantResult sub =
            check_node(e.child.get(), false, depth + 1, ids, boxes, leaf_count);
        if (!sub.ok) {
            res.ok = false;
        }
        if (!depth_set) {
            depth_set = true;
            depth_ref = sub.leaf_depth;
        } else if (sub.leaf_depth != depth_ref) {
            res.ok = false; // leaves are not at a uniform depth
        }
    }
    res.leaf_depth = depth_ref;
    return res;
}

} // namespace

bool SpatialIndex::check_invariants() const {
    // The counter and the id -> bounds map must agree exactly.
    if (count_ != boxes_.size()) {
        return false;
    }
    if (!root_) {
        return count_ == 0 && boxes_.empty();
    }

    std::unordered_set<uint64_t> ids;
    std::size_t leaf_count = 0;
    const InvariantResult res =
        check_node(root_.get(), true, 0, ids, boxes_, leaf_count);
    if (!res.ok) {
        return false;
    }
    // Every indexed id must be in the tree exactly once, and the tree must
    // not hold an id that is not indexed.
    if (leaf_count != count_) {
        return false;
    }
    if (ids.size() != boxes_.size()) {
        return false;
    }
    return true;
}

std::vector<uint64_t> SpatialIndex::query_crossing(const Bounds2D& box) const {
    std::vector<uint64_t> result;
    if (!root_ || box.empty) {
        return result;
    }
    query_crossing_recursive(root_.get(), box, result);
    return result;
}

std::vector<uint64_t> SpatialIndex::query_window(const Bounds2D& box) const {
    std::vector<uint64_t> result;
    if (!root_ || box.empty) {
        return result;
    }
    query_window_recursive(root_.get(), box, result);
    return result;
}

std::vector<uint64_t> SpatialIndex::query_point(const Point2D& pt, double tolerance) const {
    if (!std::isfinite(tolerance) || tolerance < 0.0) {
        return {};
    }
    const Bounds2D query_box(
        Point2D{pt.x - tolerance, pt.y - tolerance},
        Point2D{pt.x + tolerance, pt.y + tolerance}
    );
    return query_crossing(query_box);
}

} // namespace nscad::kernel
