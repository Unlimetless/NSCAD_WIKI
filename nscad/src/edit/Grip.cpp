// NSCAD 2D CAD Kernel - Grip Editing Implementation (FAZ 4.5)
#include "nscad/grip.hpp"
#include "nscad/database.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "nscad/transaction.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/reserve.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace nscad::kernel {

std::vector<GripPoint> grip_points(const CadEntity& e) noexcept {
    std::vector<GripPoint> grips;

    switch (e.type()) {
        case EntityType::Line: {
            grips.reserve(3);
            grips.push_back({e.start_pt(), GripRole::Endpoint, e.id, 0});
            grips.push_back({(e.start_pt() + e.end_pt()) * 0.5, GripRole::Midpoint, e.id, 0});
            grips.push_back({e.end_pt(), GripRole::Endpoint, e.id, 1});
            break;
        }

        case EntityType::Polyline: {
            const std::size_t n = e.points().size();
            if (n == 0) break;

            const std::size_t seg_count = e.is_closed() ? n : (n > 1 ? n - 1 : 0);
            grips.reserve(n + seg_count);

            for (std::size_t i = 0; i < n; ++i) {
                grips.push_back({e.points()[i], GripRole::Endpoint, e.id, static_cast<uint32_t>(i)});
            }

            for (std::size_t i = 0; i < seg_count; ++i) {
                const Point2D& p1 = e.points()[i];
                const Point2D& p2 = e.points()[(i + 1) % n];
                // The arc midpoint of Geometry::bulge_midpoint. It used to be
                // put on the left of p1 to p2, the side opposite the arc that bounds and
                // tessellation use, and a bulge under GEOMETRIC_EPS was ignored.
                const double b = (i < e.bulges().size()) ? e.bulges()[i] : 0.0;
                const Point2D mid = Geometry::bulge_midpoint(p1, p2, b);
                grips.push_back({mid, GripRole::Midpoint, e.id, static_cast<uint32_t>(i)});
            }
            break;
        }

        case EntityType::Circle: {
            grips.reserve(5);
            grips.push_back({e.center_pt(), GripRole::Center, e.id, 0});
            grips.push_back({e.center_pt() + Point2D{e.radius(), 0.0}, GripRole::Quadrant, e.id, 0});  // East
            grips.push_back({e.center_pt() + Point2D{0.0, e.radius()}, GripRole::Quadrant, e.id, 1});  // North
            grips.push_back({e.center_pt() + Point2D{-e.radius(), 0.0}, GripRole::Quadrant, e.id, 2}); // West
            grips.push_back({e.center_pt() + Point2D{0.0, -e.radius()}, GripRole::Quadrant, e.id, 3}); // South
            break;
        }

        case EntityType::Arc: {
            grips.reserve(4);
            double s_sin = 0.0;
            double s_cos = 0.0;
            detail::sincos_reduced(e.start_angle(), s_sin, s_cos);
            const Point2D p_start = e.center_pt() + Point2D{s_cos, s_sin} * e.radius();
            double e_sin = 0.0;
            double e_cos = 0.0;
            detail::sincos_reduced(e.end_angle(), e_sin, e_cos);
            const Point2D p_end = e.center_pt() + Point2D{e_cos, e_sin} * e.radius();

            double span = Geometry::normalize_angle(e.end_angle()) - Geometry::normalize_angle(e.start_angle());
            if (span <= 0.0) span += TWO_PI;
            const double mid_ang = e.start_angle() + span * 0.5;
            double m_sin = 0.0;
            double m_cos = 0.0;
            detail::sincos_reduced(mid_ang, m_sin, m_cos);
            const Point2D p_mid = e.center_pt() + Point2D{m_cos, m_sin} * e.radius();

            grips.push_back({e.center_pt(), GripRole::Center, e.id, 0});
            grips.push_back({p_start, GripRole::Endpoint, e.id, 0});
            grips.push_back({p_mid, GripRole::Midpoint, e.id, 0});
            grips.push_back({p_end, GripRole::Endpoint, e.id, 1});
            break;
        }

        case EntityType::Ellipse: {
            grips.reserve(5);
            grips.push_back({e.center_pt(), GripRole::Center, e.id, 0});
            grips.push_back({e.center_pt() + e.major_axis(), GripRole::Quadrant, e.id, 0});
            grips.push_back({e.center_pt() - e.major_axis(), GripRole::Quadrant, e.id, 1});

            const Point2D minor_vec{-e.major_axis().y * e.axis_ratio(), e.major_axis().x * e.axis_ratio()};
            grips.push_back({e.center_pt() + minor_vec, GripRole::Quadrant, e.id, 2});
            grips.push_back({e.center_pt() - minor_vec, GripRole::Quadrant, e.id, 3});
            break;
        }
        case EntityType::MText:
        case EntityType::Text: {
            grips.reserve(1);
            grips.push_back({e.insert_pt(), GripRole::TextInsertion, e.id, 0});
            break;
        }
        case EntityType::Insert: {
            grips.reserve(1);
            grips.push_back({e.insert_pt(), GripRole::InsertOrigin, e.id, 0});
            break;
        }
        case EntityType::Dimension: {
            grips.reserve(5);
            grips.push_back({e.origin1(), GripRole::DimensionAnchor, e.id, 0});
            grips.push_back({e.origin2(), GripRole::DimensionAnchor, e.id, 1});
            grips.push_back({e.dim_p1(), GripRole::Endpoint, e.id, 0});
            grips.push_back({e.dim_p2(), GripRole::Endpoint, e.id, 1});
            const Point2D tpos = e.text_pt().value_or((e.dim_p1() + e.dim_p2()) * 0.5);
            grips.push_back({tpos, GripRole::TextInsertion, e.id, 0});
            break;
        }

        case EntityType::Leader: {
            uint32_t sidx = 0;
            for (const auto& pt : e.points()) {
                grips.push_back({pt, GripRole::Endpoint, e.id, sidx++});
            }
            for (const auto& tip : e.leader_tips()) {
                grips.push_back({tip, GripRole::Endpoint, e.id, sidx++});
            }
            break;
        }
        case EntityType::Hatch: {
            uint32_t sidx = 0;
            if (!e.hatch().curve_loops.empty()) {
                for (const auto& shape : e.hatch().curve_loops) {
                    for (const auto& pt : shape.outer.vertices) {
                        grips.push_back({pt, GripRole::Endpoint, e.id, sidx++});
                    }
                }
            } else {
                for (const auto& shape : e.hatch().boundary_loops) {
                    for (const auto& pt : shape.outer.vertices) {
                        grips.push_back({pt, GripRole::Endpoint, e.id, sidx++});
                    }
                }
            }
            break;
        }
    }

    return grips;
}

std::vector<GripPoint> grip_points(const CadDatabase& db, uint64_t entity_id) noexcept {
    const CadEntity* ent = db.get_entity(entity_id);
    if (!ent) {
        return {};
    }
    return grip_points(*ent);
}

bool CadDatabase::move_entity(uint64_t id, const Point2D& delta) {
    if (!std::isfinite(delta.x) || !std::isfinite(delta.y)) {
        last_error_ = KernelError::InvalidCoordinates;
        return false;
    }
    // Read through get_entity(): get_entity_mut() marked
    // every cache dirty even when the move was refused.
    const CadEntity* ent = get_entity(id);
    if (!ent) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    // The documented layer lock was not enforced (only
    // move_selection checked it). Rollback restores state regardless, as in
    // update_entity().
    // layer_error(), the rule update_entity() applies: the layer
    // must exist (UnknownLayer) and must not be locked (LayerLocked). Only
    // the lock was checked, so an entity on a missing layer could be moved
    // while update_entity() refused it.
    if (!rollback_in_progress_) {
        if (const KernelError err = layer_error(ent->layer); err != KernelError::None) {
            last_error_ = err;
            return false;
        }
    }

    // Apply the move to a copy first: the stored entity must not
    // change if the moved geometry turns out to be invalid.
    CadEntity moved = *ent;
    translate_entity(moved, delta);
    // A hatch moved without all its boundaries is no longer f of
    // them, and a hatch whose boundary moves without it is dissociated in
    // the same step (NQ3), unless move_selection() moves it with them.
    const bool keep = rebuild_scope_ != nullptr && detail::hatch_rebuilds_from_selection(*ent, *rebuild_scope_);
    if (moved.type() == EntityType::Hatch && moved.hatch().is_associative() && !keep &&
        !rollback_in_progress_) {
        detail::dissociate(moved.hatch());
    }
    std::vector<std::pair<std::size_t, CadEntity>> baked;
    if (!rollback_in_progress_) {  // the boundary test is in it
        if (const KernelError err = dissociated_users(id, &moved, baked); err != KernelError::None) {
            last_error_ = err;
            return false;
        }
    }

    // Validate the moved copy; the stored entity changes only if it
    // stays valid.
    if (!valid_entity(moved, false)) { return false; }

    // Journal first, then write. The entity used to be written
    // before the Move entry was pushed (an allocation that could then fail
    // left a move that rollback could not revert). The entry now also keeps
    // the entity as it was: undo and rollback restore that value exactly,
    // where translating back by -delta could round (x + d - d != x).
    if (in_transaction_ && !rollback_in_progress_) {
        InverseDelta d{DeltaOp::Move, id, delta, *ent, {}, {}};
        std::vector<InverseDelta> dissociated;
        dissociated.reserve(baked.size());
        for (const auto& b : baked) {
            dissociated.push_back(InverseDelta{DeltaOp::Update, entities_[b.first].id, {}, entities_[b.first], {}, {}});
        }
        detail::reserve_extra(active_deltas_, 1 + baked.size());
        active_deltas_.push_back(std::move(d));
        for (InverseDelta& x : dissociated) active_deltas_.push_back(std::move(x));
    }
    *get_entity_mut(id) = std::move(moved);
    for (auto& b : baked) entities_[b.first] = std::move(b.second);

    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    last_error_ = KernelError::None;
    return true;
}

// The geometry change of move_entity(), shared with the pure
// undo/redo check (replay_error) so both compute the same moved copy.
void CadDatabase::translate_entity(CadEntity& moved, const Point2D& delta) noexcept {
    switch (moved.type()) {
        case EntityType::Line:
            moved.start_pt() += delta;
            moved.end_pt() += delta;
            break;
        case EntityType::Polyline:
            for (auto& p : moved.points()) {
                p += delta;
            }
            break;
        case EntityType::Arc:
        case EntityType::Circle:
        case EntityType::Ellipse:
            moved.center_pt() += delta;
            break;
        case EntityType::Text:
        case EntityType::MText:
        case EntityType::Insert:
            moved.insert_pt() += delta;
            break;
        case EntityType::Dimension:
            moved.origin1() += delta;
            moved.origin2() += delta;
            moved.dim_p1() += delta;
            moved.dim_p2() += delta;
            if (auto& placed = moved.text_pt()) {
                *placed += delta;
            }
            break;
        case EntityType::Leader:
            for (auto& pt : moved.points()) pt += delta;
            for (auto& tip : moved.leader_tips()) tip += delta;
            break;
        case EntityType::Hatch:
            for (auto& shape : moved.hatch().boundary_loops) {
                for (auto& pt : shape.outer.vertices) {
                    pt += delta;
                }
                for (auto& hole : shape.holes) {
                    for (auto& pt : hole.vertices) {
                        pt += delta;
                    }
                }
            }
            detail::translate_curve_loops(moved.hatch().curve_loops, delta);
            break;
    }
}

StretchResult CadDatabase::stretch_grip(uint64_t id, const GripPoint& grip, const Point2D& new_pos) {
    if (!std::isfinite(new_pos.x) || !std::isfinite(new_pos.y) ||
        std::abs(new_pos.x) > policy::MAX_COORDINATE || std::abs(new_pos.y) > policy::MAX_COORDINATE) {
        return StretchResult::InvalidGrip;
    }

    // stretch_grip used to edit the stored entity in
    // place through get_entity_mut(): a DegenerateShape or InvalidGrip
    // return left the half-edited entity stored, the layer lock was ignored,
    // no undo delta was recorded and a result beyond MAX_COORDINATE was
    // stored with Ok (the saved document then failed to load). The grip is
    // now applied to a copy that is committed through update_entity(), the
    // path every other edit op uses: valid_entity(), the layer locks, the
    // Update undo delta inside a transaction and the cache invalidation. On
    // any failure the stored entity is unchanged.
    const CadEntity* stored = get_entity(id);
    if (!stored) {
        last_error_ = KernelError::UnknownEntity;
        return StretchResult::NoEntity;
    }
    if (const CadLayer* lyr = get_layer(stored->layer); lyr && lyr->locked) {
        last_error_ = KernelError::LayerLocked;
        return StretchResult::LayerLocked;
    }
    CadEntity edited = *stored;
    CadEntity* ent = &edited;

    switch (ent->type()) {
        case EntityType::Line: {
            if (grip.role == GripRole::Endpoint) {
                if (grip.sub_index == 0) {
                    ent->start_pt() = new_pos;
                } else if (grip.sub_index == 1) {
                    ent->end_pt() = new_pos;
                } else {
                    return StretchResult::InvalidGrip;
                }
                if (ent->start_pt().nearly_equals(ent->end_pt())) {
                    return StretchResult::DegenerateShape;
                }
            } else if (grip.role == GripRole::Midpoint) {
                const Point2D mid = (ent->start_pt() + ent->end_pt()) * 0.5;
                const Point2D delta = new_pos - mid;
                ent->start_pt() += delta;
                ent->end_pt() += delta;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Polyline: {
            if (grip.role == GripRole::Endpoint) {
                if (grip.sub_index >= ent->points().size()) {
                    return StretchResult::InvalidGrip;
                }
                ent->points()[grip.sub_index] = new_pos;
                if (ent->points().size() < 2) {
                    return StretchResult::DegenerateShape;
                }
            } else if (grip.role == GripRole::Midpoint) {
                const std::size_t n = ent->points().size();
                if (grip.sub_index >= n) {
                    return StretchResult::InvalidGrip;
                }
                const std::size_t next_idx = (grip.sub_index + 1) % n;
                // The same point as the Midpoint grip, so a drag to the
                // grip position moves nothing.
                const double b = (grip.sub_index < ent->bulges().size()) ? ent->bulges()[grip.sub_index] : 0.0;
                const Point2D mid = Geometry::bulge_midpoint(ent->points()[grip.sub_index], ent->points()[next_idx], b);
                const Point2D delta = new_pos - mid;
                ent->points()[grip.sub_index] += delta;
                ent->points()[next_idx] += delta;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Circle: {
            if (grip.role == GripRole::Center) {
                ent->center_pt() = new_pos;
            } else if (grip.role == GripRole::Quadrant || grip.role == GripRole::Radius) {
                const double new_r = ent->center_pt().distance_to(new_pos);
                if (policy::is_zero(new_r) || !std::isfinite(new_r)) {
                    return StretchResult::DegenerateShape;
                }
                ent->radius() = new_r;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Arc: {
            if (grip.role == GripRole::Center) {
                ent->center_pt() = new_pos;
            } else if (grip.role == GripRole::Endpoint) {
                const double ang = math::atan2(new_pos.y - ent->center_pt().y, new_pos.x - ent->center_pt().x);
                if (grip.sub_index == 0) {
                    ent->start_angle() = Geometry::normalize_angle(ang);
                } else if (grip.sub_index == 1) {
                    ent->end_angle() = Geometry::normalize_angle(ang);
                } else {
                    return StretchResult::InvalidGrip;
                }
                const double new_r = ent->center_pt().distance_to(new_pos);
                if (!std::isfinite(new_r) || policy::is_zero(new_r)) {
                    return StretchResult::DegenerateShape;
                }
                ent->radius() = new_r;
            } else if (grip.role == GripRole::Midpoint || grip.role == GripRole::Radius) {
                const double new_r = ent->center_pt().distance_to(new_pos);
                if (policy::is_zero(new_r) || !std::isfinite(new_r)) {
                    return StretchResult::DegenerateShape;
                }
                ent->radius() = new_r;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Ellipse: {
            if (grip.role == GripRole::Center) {
                ent->center_pt() = new_pos;
            } else if (grip.role == GripRole::Quadrant) {
                if (grip.sub_index == 0 || grip.sub_index == 1) {
                    const Point2D v = new_pos - ent->center_pt();
                    const double len = v.length();
                    if (policy::is_zero(len)) {
                        return StretchResult::DegenerateShape;
                    }
                    ent->major_axis() = v;
                } else if (grip.sub_index == 2 || grip.sub_index == 3) {
                    const double dist = ent->center_pt().distance_to(new_pos);
                    const double maj_len = ent->major_axis().length();
                    if (policy::is_zero(maj_len) || dist <= policy::GEOMETRIC_EPS) {
                        return StretchResult::DegenerateShape;
                    }
                    ent->axis_ratio() = std::min(dist / maj_len, 1.0);
                } else {
                    return StretchResult::InvalidGrip;
                }
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::MText:
        case EntityType::Text: {
            if (grip.role == GripRole::TextInsertion) {
                ent->insert_pt() = new_pos;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Insert: {
            if (grip.role == GripRole::InsertOrigin || grip.role == GripRole::Center) {
                ent->insert_pt() = new_pos;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Dimension: {
            if (grip.role == GripRole::DimensionAnchor) {
                if (grip.sub_index == 0) {
                    ent->origin1() = new_pos;
                    ent->dim_p1() = new_pos;
                } else if (grip.sub_index == 1) {
                    ent->origin2() = new_pos;
                    ent->dim_p2() = new_pos;
                    if (ent->dim_type() == DimensionType::Ordinate) ent->text_pt() = new_pos;
                } else {
                    return StretchResult::InvalidGrip;
                }
                if (ent->origin1().nearly_equals(ent->origin2())) {
                    return StretchResult::DegenerateShape;
                }
                if (ent->dim_type() == DimensionType::Ordinate) {
                    ent->measured_value() = ordinate_value(ent->ordinate_datum(), ent->origin1(), ent->ordinate_axis());
                } else {
                    ent->measured_value() = ent->origin1().distance_to(ent->origin2());
                }
                if (ent->text_is_auto()) {
                    ent->text_override() = Dimension::format_auto_text(ent->dim_type(),
                                                                     ent->measured_value(),
                                                                     ent->dim_precision(),
                                                                     ent->dim_unit_suffix());
                }
            } else if (grip.role == GripRole::TextInsertion) {
                ent->text_pt() = new_pos;
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }

        case EntityType::Leader: {
            if (grip.role != GripRole::Endpoint) return StretchResult::InvalidGrip;
            if (grip.sub_index < ent->points().size()) {
                ent->points()[grip.sub_index] = new_pos;
            } else {
                const uint32_t tip_index = grip.sub_index - static_cast<uint32_t>(ent->points().size());
                if (tip_index >= ent->leader_tips().size()) return StretchResult::InvalidGrip;
                ent->leader_tips()[tip_index] = new_pos;
            }
            break;
        }

        case EntityType::Hatch: {
            if (grip.role == GripRole::Endpoint) {
                uint32_t sidx = 0;
                bool found = false;
                if (!ent->hatch().curve_loops.empty()) {
                    for (auto& shape : ent->hatch().curve_loops) {
                        for (auto& pt : shape.outer.vertices) {
                            if (sidx++ == grip.sub_index) {
                                pt = new_pos;
                                found = true;
                                break;
                            }
                        }
                        if (found) break;
                    }
                    if (!found) {
                        return StretchResult::InvalidGrip;
                    }
                    if (detail::sync_hatch_boundary_view(ent->hatch()) != KernelError::None) {
                        return StretchResult::DegenerateShape;
                    }
                } else {
                    for (auto& shape : ent->hatch().boundary_loops) {
                        for (auto& pt : shape.outer.vertices) {
                            if (sidx++ == grip.sub_index) {
                                pt = new_pos;
                                found = true;
                                break;
                            }
                        }
                        if (found) break;
                    }
                    if (!found) {
                        return StretchResult::InvalidGrip;
                    }
                }
                // A stretched loop is no longer f of the boundaries,
                // so the hatch is dissociated in the same step (NQ3), as by
                // move_entity(). update_entity() refused it as it was.
                detail::dissociate(ent->hatch());
            } else {
                return StretchResult::InvalidGrip;
            }
            break;
        }
    }

    if (!update_entity(edited)) {
        switch (last_error_) {
            case KernelError::LayerLocked:
                return StretchResult::LayerLocked;
            case KernelError::DegenerateLine:
            case KernelError::DegeneratePolyline:
            case KernelError::DegenerateArc:
            case KernelError::DegenerateEllipse:
            case KernelError::DegenerateDimension:
            case KernelError::InvalidRadius:
                return StretchResult::DegenerateShape;
            default:
                return StretchResult::InvalidResult;
        }
    }
    return StretchResult::Ok;
}

} // namespace nscad::kernel
