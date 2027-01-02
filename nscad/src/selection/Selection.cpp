// NSCAD 2D CAD Kernel - Selection Set Implementation (FAZ 4.2)
#include "nscad/selection.hpp"
#include "nscad/database.hpp"
#include "nscad/grip.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "nscad/transform2d.hpp"
#include "internal/hatch_angle.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/text_angle.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nscad::kernel {

bool SelectionSet::add(uint64_t id) {
    // The old implementation used a linear std::find scan in
    // contains() for every add(), so selecting k candidates was O(k^2).
    // Membership is now an O(1) lookup in the pos_ map.
    if (id == 0) return false;
    if (pos_.find(id) != pos_.end()) return false;
    pos_.emplace(id, ids_.size());
    ids_.push_back(id);
    return true;
}

bool SelectionSet::remove(uint64_t id) {
    // The old implementation searched the vector linearly and then
    // erased the element, shifting the tail. The id is now overwritten in place
    // with a tombstone (0) and the vector is compacted lazily by ids().
    auto it = pos_.find(id);
    if (it == pos_.end()) return false;
    ids_[it->second] = 0;
    pos_.erase(it);
    ++tombstones_;
    return true;
}

void SelectionSet::toggle(uint64_t id) {
    if (id == 0) return;
    if (!remove(id)) {
        add(id);
    }
}

void SelectionSet::clear() noexcept {
    ids_.clear();
    pos_.clear();
    tombstones_ = 0;
}

bool SelectionSet::contains(uint64_t id) const noexcept {
    return pos_.find(id) != pos_.end();
}

void SelectionSet::compact() const {
    // Drop the tombstones and rebuild the id -> index map.
    ids_.erase(std::remove(ids_.begin(), ids_.end(), uint64_t{0}), ids_.end());
    for (std::size_t i = 0; i < ids_.size(); ++i) {
        pos_[ids_[i]] = i;
    }
    tombstones_ = 0;
}

const std::vector<uint64_t>& SelectionSet::ids() const {
    if (tombstones_ > 0) {
        compact();
    }
    return ids_;
}

void SelectionSet::select_all(const CadDatabase& db, bool selectable_only) {
    clear();
    for (const auto& ent : db.entities()) {
        if (!selectable_only) {
            add(ent.id);
        } else {
            const auto* lyr = db.get_layer(ent.layer);
            if (!lyr || lyr->is_selectable()) {
                add(ent.id);
            }
        }
    }
}

void SelectionSet::select_window(const CadDatabase& db, const Bounds2D& box, bool selectable_only) {
    clear();
    const auto candidates = db.query_window(box);
    for (uint64_t id : candidates) {
        if (!selectable_only) {
            add(id);
        } else {
            const auto* ent = db.get_entity(id);
            if (ent) {
                const auto* lyr = db.get_layer(ent->layer);
                if (!lyr || lyr->is_selectable()) {
                    add(id);
                }
            }
        }
    }
}

void SelectionSet::select_crossing(const CadDatabase& db, const Bounds2D& box, bool selectable_only) {
    clear();
    const auto candidates = db.query_crossing(box);
    for (uint64_t id : candidates) {
        if (!selectable_only) {
            add(id);
        } else {
            const auto* ent = db.get_entity(id);
            if (ent) {
                const auto* lyr = db.get_layer(ent->layer);
                if (!lyr || lyr->is_selectable()) {
                    add(id);
                }
            }
        }
    }
}

void SelectionSet::select_by_layer(const CadDatabase& db, const std::string& layer, bool selectable_only) {
    clear();
    const auto candidates = db.find_by_layer(layer);
    for (uint64_t id : candidates) {
        if (!selectable_only) {
            add(id);
        } else {
            const auto* ent = db.get_entity(id);
            if (ent) {
                const auto* lyr = db.get_layer(ent->layer);
                if (!lyr || lyr->is_selectable()) {
                    add(id);
                }
            }
        }
    }
}

Bounds2D SelectionSet::bounds(const CadDatabase& db) const noexcept {
    Bounds2D b;
    for (uint64_t id : ids()) {
        const auto* ent = db.get_entity(id);
        if (ent) {
            b.expand(db.entity_bounds(*ent));
        }
    }
    return b;
}

std::size_t CadDatabase::move_selection(const Point2D& delta) {
    last_error_ = KernelError::None;
    if (selection_.empty()) {
        return 0;
    }
    if (!std::isfinite(delta.x) || !std::isfinite(delta.y)) {
        last_error_ = KernelError::InvalidCoordinates;
        return 0;
    }

    // Atomic pre-validation: check that every entity exists, is not on a locked layer,
    // and would not overflow MAX_COORDINATE or produce non-finite points.
    for (uint64_t id : selection_.ids()) {
        const CadEntity* ent = get_entity(id);
        if (!ent) {
            last_error_ = KernelError::UnknownEntity;
            return 0;
        }
        const CadLayer* lyr = get_layer(ent->layer);
        if (lyr && lyr->locked) {
            last_error_ = KernelError::LayerLocked;
            return 0;
        }

        auto check_pt = [&](const Point2D& p) -> bool {
            const Point2D shifted = p + delta;
            return std::isfinite(shifted.x) && std::isfinite(shifted.y) &&
                   std::abs(shifted.x) <= policy::MAX_COORDINATE &&
                   std::abs(shifted.y) <= policy::MAX_COORDINATE;
        };

        switch (ent->type()) {
            case EntityType::Line:
                if (!check_pt(ent->start_pt()) || !check_pt(ent->end_pt())) {
                    last_error_ = KernelError::CoordinateOutOfRange;
                    return 0;
                }
                break;
            case EntityType::Polyline:
                for (const auto& p : ent->points()) {
                    if (!check_pt(p)) {
                        last_error_ = KernelError::CoordinateOutOfRange;
                        return 0;
                    }
                }
                break;
            case EntityType::Arc:
            case EntityType::Circle:
            case EntityType::Ellipse:
                if (!check_pt(ent->center_pt())) {
                    last_error_ = KernelError::CoordinateOutOfRange;
                    return 0;
                }
                break;
            case EntityType::Text:
            case EntityType::MText:
            case EntityType::Insert:
                if (!check_pt(ent->insert_pt())) {
                    last_error_ = KernelError::CoordinateOutOfRange;
                    return 0;
                }
                break;
            case EntityType::Dimension:
                if (!check_pt(ent->origin1()) || !check_pt(ent->origin2()) ||
                    !check_pt(ent->dim_p1()) || !check_pt(ent->dim_p2())) {
                    last_error_ = KernelError::CoordinateOutOfRange;
                    return 0;
                }
                if (const auto& placed = ent->text_pt(); placed && !check_pt(*placed)) {
                    last_error_ = KernelError::CoordinateOutOfRange;
                    return 0;
                }
                break;
            case EntityType::Leader:
                for (const auto& pt : ent->points()) {
                    if (!check_pt(pt)) {
                        last_error_ = KernelError::CoordinateOutOfRange;
                        return 0;
                    }
                }
                for (const auto& tip : ent->leader_tips()) {
                    if (!check_pt(tip)) {
                        last_error_ = KernelError::CoordinateOutOfRange;
                        return 0;
                    }
                }
                break;
            case EntityType::Hatch:
                for (const auto& shape : ent->hatch().boundary_loops) {
                    for (const auto& pt : shape.outer.vertices) {
                        if (!check_pt(pt)) {
                            last_error_ = KernelError::CoordinateOutOfRange;
                            return 0;
                        }
                    }
                    for (const auto& hole : shape.holes) {
                        for (const auto& pt : hole.vertices) {
                            if (!check_pt(pt)) {
                                last_error_ = KernelError::CoordinateOutOfRange;
                                return 0;
                            }
                        }
                    }
                }
                for (const auto& shape : ent->hatch().curve_loops) {
                    Bounds2D outer_box;
                    detail::expand_bulge_ring_bounds(outer_box, shape.outer);
                    if (!outer_box.empty && (!check_pt(outer_box.min_pt) || !check_pt(outer_box.max_pt))) {
                        last_error_ = KernelError::CoordinateOutOfRange;
                        return 0;
                    }
                    for (const auto& hole : shape.holes) {
                        Bounds2D hole_box;
                        detail::expand_bulge_ring_bounds(hole_box, hole);
                        if (!hole_box.empty && (!check_pt(hole_box.min_pt) || !check_pt(hole_box.max_pt))) {
                            last_error_ = KernelError::CoordinateOutOfRange;
                            return 0;
                        }
                    }
                }
                break;
        }
    }

    // The checks above do not cover all of move_entity(): a line
    // valid before the move can be degenerate after it (adding 8e6 rounds
    // both ends of a 1e-6 long line to nearly the same x). move_entity()
    // refused that line, the loop skipped it and returned the count of the
    // others with last_error None. Every moved copy now runs the checks of
    // move_entity() (layer, then shape) before the first write.
    for (uint64_t id : selection_.ids()) {
        const CadEntity* ent = get_entity(id);
        CadEntity next = *ent;
        translate_entity(next, delta);
        KernelError err = layer_error(ent->layer);
        if (err == KernelError::None) err = entity_error(next, false);
        if (err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
    }

    // One step: outside a transaction the moves were not
    // journalled at all (undo() could not move the entities back); inside a
    // caller's transaction a failure reverts only this call.
    TransactionGuard scope(*this);
    const detail::RebuildScope rebuilding(rebuild_scope_, selection_);
    const detail::UsersScope users(users_scope_, entities_);
    std::size_t moved = 0;
    for (uint64_t id : selection_.ids()) {
        if (!move_entity(id, delta)) {
            end_op_scope(scope, false);
            return 0;
        }
        ++moved;
    }
    end_op_scope(scope, true);

    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    last_error_ = KernelError::None;
    return moved;
}

namespace detail {
CadEntity transform_entity(const CadEntity& sub, const Transform2D& m);
} // namespace detail

namespace {

bool point_in_range(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y) &&
           std::abs(p.x) <= policy::MAX_COORDINATE &&
           std::abs(p.y) <= policy::MAX_COORDINATE;
}

bool geometry_in_range(const CadEntity& ent) noexcept {
    switch (ent.type()) {
        case EntityType::Line:
            return point_in_range(ent.start_pt()) && point_in_range(ent.end_pt());
        case EntityType::Polyline:
            for (const auto& p : ent.points()) {
                if (!point_in_range(p)) return false;
            }
            return true;
        case EntityType::Arc:
        case EntityType::Circle:
            return point_in_range(ent.center_pt());
        case EntityType::Ellipse:
            return point_in_range(ent.center_pt()) &&
                   std::isfinite(ent.major_axis().x) && std::isfinite(ent.major_axis().y) &&
                   std::abs(ent.major_axis().x) <= policy::MAX_COORDINATE &&
                   std::abs(ent.major_axis().y) <= policy::MAX_COORDINATE;
        case EntityType::Text:
        case EntityType::MText:
        case EntityType::Insert:
            return point_in_range(ent.insert_pt());
        case EntityType::Dimension: {
            if (!point_in_range(ent.origin1()) || !point_in_range(ent.origin2()) ||
                !point_in_range(ent.dim_p1()) || !point_in_range(ent.dim_p2())) {
                return false;
            }
            const auto& placed = ent.text_pt();
            return !placed || point_in_range(*placed);
        }
        case EntityType::Leader:
            for (const auto& pt : ent.points()) {
                if (!point_in_range(pt)) return false;
            }
            for (const auto& tip : ent.leader_tips()) {
                if (!point_in_range(tip)) return false;
            }
            return true;
        case EntityType::Hatch:
            for (const auto& shape : ent.hatch().boundary_loops) {
                for (const auto& pt : shape.outer.vertices) {
                    if (!point_in_range(pt)) return false;
                }
                for (const auto& hole : shape.holes) {
                    for (const auto& pt : hole.vertices) {
                        if (!point_in_range(pt)) return false;
                    }
                }
            }
            for (const auto& shape : ent.hatch().curve_loops) {
                Bounds2D outer_box;
                detail::expand_bulge_ring_bounds(outer_box, shape.outer);
                if (!outer_box.empty &&
                    (!point_in_range(outer_box.min_pt) || !point_in_range(outer_box.max_pt))) {
                    return false;
                }
                for (const auto& hole : shape.holes) {
                    Bounds2D hole_box;
                    detail::expand_bulge_ring_bounds(hole_box, hole);
                    if (!hole_box.empty &&
                        (!point_in_range(hole_box.min_pt) || !point_in_range(hole_box.max_pt))) {
                        return false;
                    }
                }
            }
            return true;
    }
    return false;
}

bool value_has_ref(const SemanticValue& value) noexcept {
    if (value.kind == SemanticKind::Ref) return true;
    if (value.kind != SemanticKind::List) return false;
    for (const SemanticValue& item : value.items) {
        if (item.kind == SemanticKind::Ref) return true;
    }
    return false;
}

bool fields_have_ref(const std::vector<SemanticField>& fields) noexcept {
    for (const SemanticField& f : fields) {
        if (value_has_ref(f.value)) return true;
    }
    return false;
}

// A ref whose target was copied is rewritten to that copy. A ref whose
// target was not copied, including 0, stays as stored.
void remap_copied_ref(SemanticValue& value, const std::unordered_map<uint64_t, uint64_t>& copy_id) noexcept {
    if (value.kind == SemanticKind::Ref) {
        const auto found = copy_id.find(value.ref);
        if (found != copy_id.end()) value.ref = found->second;
        return;
    }
    if (value.kind != SemanticKind::List) return;
    for (SemanticValue& item : value.items) {
        if (item.kind != SemanticKind::Ref) continue;
        const auto found = copy_id.find(item.ref);
        if (found != copy_id.end()) item.ref = found->second;
    }
}

// True when world is T*R*S. The sign of source_sx is kept, so a later
// translation does not rewrite a mirrored insert as theta+pi with both
// scales flipped. Columns that are not orthogonal within
// PARALLEL_REL_TOL are shear: Insert cannot store them.
bool decompose_insert_trs(const Transform2D& world, double source_sx,
                          Point2D& insert_pt, double& rotation, Point2D& scale) {
    const double a = world.m00();
    const double b = world.m10();
    const double c = world.m01();
    const double d = world.m11();
    const double len0 = math::hypot(a, b);
    const double len1 = math::hypot(c, d);
    if (!(len0 > 0.0) || !(len1 > 0.0) || !std::isfinite(len0) || !std::isfinite(len1)) {
        return false;
    }
    const double dot = a * c + b * d;
    const double rel = std::abs(dot) / (len0 * len1);
    if (!std::isfinite(rel) || rel > policy::PARALLEL_REL_TOL) {
        return false;
    }
    const bool neg_x = source_sx < 0.0;
    const double sx = neg_x ? -len0 : len0;
    const double theta = math::atan2(neg_x ? -b : b, neg_x ? -a : a);
    double sin_theta = 0.0;
    double cos_theta = 0.0;
    math::sincos(theta, sin_theta, cos_theta);
    const double sy = c * (-sin_theta) + d * cos_theta;
    if (!std::isfinite(theta) || !std::isfinite(sy) || !(std::abs(sy) > 0.0)) {
        return false;
    }
    const Point2D at{world.m02(), world.m12()};
    if (!std::isfinite(at.x) || !std::isfinite(at.y)) {
        return false;
    }
    insert_pt = at;
    rotation = theta;
    scale = Point2D{sx, sy};
    return true;
}

KernelError apply_record_transform(const CadEntity& src, const Transform2D& m, CadEntity& out) {
    out = detail::transform_entity(src, m);
    out.id = src.id;
    if (src.type() == EntityType::Insert) {
        // M = parent * T(insert_pt) * R(rotation) * S(scale). Decompose
        // that product. A pure rotation of a non-uniform insert is still
        // T*R*S and is kept. Shear is not representable.
        const Transform2D placed =
            Transform2D::translation(src.insert_pt()) *
            Transform2D::rotation(src.rotation_rad()) *
            Transform2D::scaling(src.scale().x, src.scale().y);
        Point2D insert_pt;
        double rotation = 0.0;
        Point2D scale;
        if (!decompose_insert_trs(m * placed, src.scale().x, insert_pt, rotation, scale)) {
            return KernelError::InsertShear;
        }
        out.insert_pt() = insert_pt;
        out.rotation_rad() = rotation;
        out.scale() = scale;
    } else if (src.type() == EntityType::Dimension &&
               src.dim_type() != DimensionType::Ordinate &&
               src.text_is_auto() && !src.has_custom_text_rotation()) {
        const double dx = out.origin2().x - out.origin1().x;
        const double dy = out.origin2().y - out.origin1().y;
        // MIN_LEN_SQ is m^2. GEOMETRIC_EPS is metres, so the old test
        // skipped every span shorter than 1 mm.
        if (dx * dx + dy * dy > policy::MIN_LEN_SQ) {
            // The rule calculate uses, so a rotated dimension
            // reads as one measured in the new direction.
            out.rotation_rad() = detail::readable_text_angle(math::atan2(dy, dx));
        }
    }
    return KernelError::None;
}

using detail::hatch_rebuilds_from_selection;

} // namespace

// The loops of an associative hatch built from its boundary
// entities moved by delta. Leaves loops unchanged on failure.
// Shared with remove_entity() (internal/refint.hpp).
// The loops are f of the boundaries (detail::hatch_loops).
KernelError detail::loops_from_boundaries(const CadDatabase& db, const CadEntity& hatch, const Point2D& delta,
                                          HatchKernel& hk) {
    std::vector<const CadEntity*> boundaries;
    boundaries.reserve(hatch.hatch().boundary_ids.size());
    for (uint64_t bid : hatch.hatch().boundary_ids) boundaries.push_back(db.get_entity(bid));
    HatchKernel built;
    if (const KernelError err = hatch_rebuild(boundaries, built); err != KernelError::None) return err;
    const auto shift = [&delta](Polygon2D& ring) {
        for (Point2D& pt : ring.vertices) pt = Point2D{pt.x + delta.x, pt.y + delta.y};
    };
    for (PolygonWithHoles& shape : built.boundary_loops) {
        shift(shape.outer);
        for (Polygon2D& hole : shape.holes) shift(hole);
    }
    translate_curve_loops(built.curve_loops, delta);
    hk.boundary_loops = std::move(built.boundary_loops);
    hk.curve_loops = std::move(built.curve_loops);
    return KernelError::None;
}

std::size_t CadDatabase::copy_selection(const Point2D& delta) {
    last_error_ = KernelError::None;
    if (selection_.empty()) {
        return 0;
    }
    if (!std::isfinite(delta.x) || !std::isfinite(delta.y)) {
        last_error_ = KernelError::InvalidCoordinates;
        return 0;
    }
    const Transform2D shift = Transform2D::translation(delta);
    // register_entities() gives copy k the id next_id_ + k, so
    // the id of every copy is known before the first one is made. The map
    // from a selected id to the id of its copy is filled the first time a
    // copied hatch follows its boundaries or a copied ref names a selected
    // entity.
    const std::vector<uint64_t>& ids = selection_.ids();
    std::unordered_map<uint64_t, uint64_t> copy_id;
    const auto ensure_copy_ids = [&]() {
        if (!copy_id.empty()) return;
        copy_id.reserve(ids.size());
        for (std::size_t k = 0; k < ids.size(); ++k) {
            copy_id.emplace(ids[k], next_id_ + k);
        }
    };
    std::vector<CadEntity> copies;
    copies.reserve(ids.size());
    for (uint64_t id : ids) {
        const CadEntity* ent = get_entity(id);
        if (!ent) {
            last_error_ = KernelError::UnknownEntity;
            return 0;
        }
        const CadLayer* lyr = get_layer(ent->layer);
        if (lyr && lyr->locked) {
            last_error_ = KernelError::LayerLocked;
            return 0;
        }
        CadEntity copy;
        if (const KernelError err = apply_record_transform(*ent, shift, copy); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
        copy.id = 0;
        bool remap = false;
        // A hatch copied with all its boundaries follows the
        // copied boundaries, as with AutoCAD COPY; it used to lose its
        // association. A hatch copied without them is no longer associative
        // and keeps its own loops; one that had only boundary ids (no loops
        // of its own) gets the loops of its boundaries. It used to have no
        // geometry left, so the whole copy was refused (InvalidCoordinates).
        if (copy.type() == EntityType::Hatch) {
            if (hatch_rebuilds_from_selection(*ent, selection_)) {
                remap = true;
            } else {
                if (copy.hatch().boundary_loops.empty() && ent->hatch().is_associative()) {
                    (void)detail::loops_from_boundaries(*this, *ent, delta, copy.hatch());
                }
                detail::dissociate(copy.hatch());
            }
        }
        if (!geometry_in_range(copy)) {
            last_error_ = KernelError::CoordinateOutOfRange;
            return 0;
        }
        // Everything add_entity() checks, counting the copies
        // this call inserts before this one (entity limit, id space), so a
        // refused copy writes nothing and uses up no entity id.
        if (const KernelError err = check_insert(copy, copies.size()); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
        // The ids are mapped to those of the copies after
        // check_insert(), which checks the original boundaries: each one is
        // selected and copied, and the map is one-to-one, so this checks the
        // final state, in which a boundary copy may come later.
        if (remap) {
            ensure_copy_ids();
            // remap is set only when every boundary id is selected, and
            // copy_id has every selected id. libstdc++ end() is a null
            // node, so GCC -O3 -Wnull-dereference rejects the unchecked
            // find()->second. A miss is refused here, before the
            // transaction, so the document is unchanged.
            for (uint64_t& bid : copy.hatch().boundary_ids) {
                const auto found = copy_id.find(bid);
                if (found == copy_id.end()) {
                    last_error_ = KernelError::UnknownEntity;
                    return 0;
                }
                bid = found->second;
            }
        }
        if (fields_have_ref(copy.fields)) {
            ensure_copy_ids();
            for (SemanticField& f : copy.fields) {
                remap_copied_ref(f.value, copy_id);
            }
        }
        copies.push_back(std::move(copy));
    }

    // All copies in one batch: every allocation (entity storage,
    // journal, index) happens before the first copy is visible. add_entity()
    // per copy allocated again after the first copy was in place.
    const std::size_t made = copies.size();
    TransactionGuard scope(*this);
    const bool ok = register_entities(copies);
    end_op_scope(scope, ok);
    if (!ok) {
        return 0;
    }
    last_error_ = KernelError::None;
    return made;
}

std::size_t CadDatabase::transform_selection(const Transform2D& xform) {
    last_error_ = KernelError::None;
    if (selection_.empty()) {
        return 0;
    }
    // validate() rejects a non-finite entry (InvalidCoordinates), a non-finite
    // determinant, and a linear part that fails the scale-relative test
    // (SingularTransform).
    const KernelError gate = xform.validate();
    if (gate != KernelError::None) {
        last_error_ = gate;
        return 0;
    }
    for (uint64_t id : selection_.ids()) {
        const CadEntity* ent = get_entity(id);
        if (!ent) {
            last_error_ = KernelError::UnknownEntity;
            return 0;
        }
        const CadLayer* lyr = get_layer(ent->layer);
        if (lyr && lyr->locked) {
            last_error_ = KernelError::LayerLocked;
            return 0;
        }
    }

    std::unordered_map<uint64_t, CadEntity> proposed;
    proposed.reserve(selection_.ids().size());
    for (uint64_t id : selection_.ids()) {
        const CadEntity* ent = get_entity(id);
        if (hatch_rebuilds_from_selection(*ent, selection_)) {
            continue;
        }
        CadEntity next;
        if (const KernelError err = apply_record_transform(*ent, xform, next); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
        // A hatch moved without all its boundaries keeps its
        // moved loops and is no longer associative (as with a copy): its
        // loops are no longer f of the boundaries.
        if (next.type() == EntityType::Hatch) {
            detail::dissociate(next.hatch());
        }
        if (!geometry_in_range(next)) {
            last_error_ = KernelError::CoordinateOutOfRange;
            return 0;
        }
        proposed.emplace(id, std::move(next));
    }

    const double rot = math::atan2(xform.m10(), xform.m00());
    const double linear = math::hypot(xform.m00(), xform.m10());
    for (uint64_t id : selection_.ids()) {
        const CadEntity* ent = get_entity(id);
        if (!hatch_rebuilds_from_selection(*ent, selection_)) {
            continue;
        }
        CadEntity next = *ent;
        // The loops are f of the transformed boundaries
        // (detail::hatch_loops); every boundary is selected, so each is in
        // proposed. Boundaries that the transform makes meet are refused.
        std::vector<const CadEntity*> boundaries;
        boundaries.reserve(ent->hatch().boundary_ids.size());
        for (uint64_t bid : ent->hatch().boundary_ids) {
            const auto found = proposed.find(bid);
            boundaries.push_back(found != proposed.end() ? &found->second : nullptr);
        }
        if (const KernelError err = detail::hatch_rebuild(boundaries, next.hatch()); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
        next.hatch().angle_rad = detail::transformed_hatch_angle(ent->hatch(), xform, rot);
        next.hatch().scale *= linear;
        if (!geometry_in_range(next)) {
            last_error_ = KernelError::CoordinateOutOfRange;
            return 0;
        }
        proposed.emplace(id, std::move(next));
    }

    // Every planned update is checked, in selection order, before
    // the first write. The updates used to be applied in the iteration
    // order of the unordered_map, which differs between standard libraries,
    // and a degenerate result (a horizontal line scaled by 1e-7 in x) was
    // found only after some of the others were already written.
    for (uint64_t id : selection_.ids()) {
        const auto planned = proposed.find(id);
        if (const KernelError err = check_update(planned->second); err != KernelError::None) {
            last_error_ = err;
            return 0;
        }
    }
    TransactionGuard scope(*this);
    const detail::RebuildScope rebuilding(rebuild_scope_, selection_);
    const detail::UsersScope users(users_scope_, entities_);
    std::size_t changed = 0;
    // Rebuilt hatches last: update_entity() checks their loops
    // against the boundaries already written. Told apart by the
    // proposed value: a boundary write can dissociate the stored hatch.
    for (const bool hatches : {false, true}) {
        for (uint64_t id : selection_.ids()) {
            // Every selected id was emplaced in proposed above. The
            // unchecked find()->second bound a reference GCC -O3 treats
            // as a possible null (end() is a null node), and the inlined
            // hatch_rebuilds_from_selection read of ent.type() was the
            // warning. A miss rolls this operation back instead of
            // applying the rest.
            const auto found = proposed.find(id);
            if (found == proposed.end()) {
                last_error_ = KernelError::UnknownEntity;
                end_op_scope(scope, false);
                return 0;
            }
            const CadEntity& next = found->second;
            if (hatch_rebuilds_from_selection(next, selection_) != hatches) continue;
            if (!update_entity(next)) {
                end_op_scope(scope, false);
                return 0;
            }
            ++changed;
        }
    }
    end_op_scope(scope, true);
    last_error_ = KernelError::None;
    return changed;
}

// Invariant S (database.hpp).
bool CadDatabase::set_selection(SelectionSet sel) noexcept {
    last_error_ = KernelError::None;
    for (uint64_t id : sel.ids()) {
        if (get_entity(id) == nullptr) {
            last_error_ = KernelError::UnknownEntity;
            return false;
        }
    }
    selection_ = std::move(sel);
    return true;
}

std::size_t CadDatabase::remove_selection() {
    last_error_ = KernelError::None;
    if (selection_.empty()) {
        return 0;
    }
    // Check every selected entity before the guard. An unknown id or
    // a locked layer refuses the whole call. The document and the
    // selection stay, and no undo step is opened.
    for (uint64_t id : selection_.ids()) {
        const CadEntity* ent = get_entity(id);
        if (!ent) {
            last_error_ = KernelError::UnknownEntity;
            return 0;
        }
        const CadLayer* lyr = get_layer(ent->layer);
        if (lyr && lyr->locked) {
            last_error_ = KernelError::LayerLocked;
            return 0;
        }
    }
    // One step. A hatch on a locked layer is refused inside
    // remove_entities, before any Remove is journaled, and this guard
    // rolls that refusal back. The ids are copied first: the removal
    // tombstones the selection.
    const detail::UsersScope users(users_scope_, entities_);
    const std::vector<uint64_t> ids = selection_.ids();
    TransactionGuard scope(*this);
    if (!remove_entities(ids.data(), ids.size())) {
        end_op_scope(scope, false);
        return 0;
    }
    end_op_scope(scope, true);
    last_error_ = KernelError::None;
    return ids.size();
}

std::vector<GripPoint> CadDatabase::selection_grips() const {
    std::vector<GripPoint> all_grips;
    for (uint64_t id : selection_.ids()) {
        const auto grips = grip_points(*this, id);
        all_grips.insert(all_grips.end(), grips.begin(), grips.end());
    }
    return all_grips;
}

} // namespace nscad::kernel
