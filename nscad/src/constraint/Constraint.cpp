// NSCAD 2D CAD Kernel - Closed-Form 2D Geometric Constraints Implementation
#include "nscad/constraint.hpp"
#include "nscad/database.hpp"
#include "nscad/limits.hpp"
#include "nscad/precision.hpp"
#include "internal/refint.hpp"
#include "internal/reserve.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <iterator>
#include <set>
#include <utility>

namespace nscad::kernel {

namespace {

// The solve writes only these fields, so equal fields mean an
// unchanged entity. Exact: any change, however small, is a change.
bool same_geometry(const CadEntity& a, const CadEntity& b) noexcept {
    if (a.type() != b.type()) return false;
    switch (a.type()) {
        case EntityType::Line:
            return a.start_pt().exact_equal(b.start_pt()) && a.end_pt().exact_equal(b.end_pt());
        case EntityType::Polyline:
        case EntityType::Leader: {
            const std::vector<Point2D>& ap = a.points();
            const std::vector<Point2D>& bp = b.points();
            if (ap.size() != bp.size()) return false;
            for (std::size_t i = 0; i < ap.size(); ++i) {
                if (!ap[i].exact_equal(bp[i])) return false;
            }
            return true;
        }
        case EntityType::Circle:
        case EntityType::Arc:
        case EntityType::Ellipse:
            return a.center_pt().exact_equal(b.center_pt());
        case EntityType::Text:
        case EntityType::MText:
        case EntityType::Insert:
            return a.insert_pt().exact_equal(b.insert_pt());
        default:
            return true;
    }
}

bool same_anchors(const std::vector<Constraint>& old, const std::vector<Constraint>& work) noexcept {
    for (std::size_t i = 0; i < work.size(); ++i) {
        const Constraint& c = old[i];
        if (!c.anchor_a.exact_equal(work[i].anchor_a) || !c.anchor_b.exact_equal(work[i].anchor_b)) {
            return false;
        }
    }
    return true;
}

} // namespace

bool ConstraintSolver::add(Constraint c) {
    // An unknown kind has no rule to solve.
    if (static_cast<unsigned>(c.kind) > static_cast<unsigned>(ConstraintKind::FixedDistance)) {
        return false;
    }
    if (c.kind == ConstraintKind::FixedDistance && c.distance < 0.0) {
        return false;
    }
    // A non-finite value anywhere in the constraint would be
    // written into the document as NaN/Inf coordinates. Reject the whole
    // constraint instead of storing it.
    if (!std::isfinite(c.distance)) {
        return false;
    }
    if (!std::isfinite(c.anchor_a.x) || !std::isfinite(c.anchor_a.y)) {
        return false;
    }
    if (!std::isfinite(c.anchor_b.x) || !std::isfinite(c.anchor_b.y)) {
        return false;
    }
    if (c.target_point.has_value() &&
        (!std::isfinite(c.target_point->x) || !std::isfinite(c.target_point->y))) {
        return false;
    }
    constraints_.push_back(c);
    return true;
}

bool ConstraintSolver::remove(std::size_t index) {
    if (index >= constraints_.size()) {
        return false;
    }
    constraints_.erase(constraints_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool ConstraintSolver::solve() {
    // Standalone point-anchor closed-form solver: no database is involved.
    // All-or-nothing: work on a copy and publish it only on success.
    std::vector<Constraint> work = constraints_;

    for (auto& c : work) {
        if (!c.enabled) {
            continue;
        }

        switch (c.kind) {
            case ConstraintKind::Coincident: {
                if (c.target_point.has_value()) {
                    c.anchor_a = *c.target_point;
                } else {
                    c.anchor_b = c.anchor_a;
                }
                break;
            }

            case ConstraintKind::Horizontal: {
                c.anchor_b.y = c.anchor_a.y;
                break;
            }

            case ConstraintKind::Vertical: {
                c.anchor_b.x = c.anchor_a.x;
                break;
            }

            case ConstraintKind::Parallel: {
                if (detail::is_degenerate_length_sq(c.anchor_a.length_sq())) {
                    return false;
                }
                Point2D u_a = c.anchor_a.normalized();
                double len_b = c.anchor_b.length();
                if (len_b <= policy::GEOMETRIC_EPS) {
                    len_b = 1.0;
                }
                if (c.anchor_b.dot(u_a) < 0.0) {
                    u_a = -u_a;
                }
                c.anchor_b = u_a * len_b;
                break;
            }

            case ConstraintKind::Perpendicular: {
                if (detail::is_degenerate_length_sq(c.anchor_a.length_sq())) {
                    return false;
                }
                Point2D perp_a = c.anchor_a.normalized().perpendicular();
                double len_b = c.anchor_b.length();
                if (len_b <= policy::GEOMETRIC_EPS) {
                    len_b = 1.0;
                }
                if (c.anchor_b.dot(perp_a) < 0.0) {
                    perp_a = -perp_a;
                }
                c.anchor_b = perp_a * len_b;
                break;
            }

            case ConstraintKind::FixedDistance: {
                if (c.distance < 0.0) {
                    return false;
                }
                Point2D v = c.anchor_b - c.anchor_a;
                Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();
                c.anchor_b = c.anchor_a + u * c.distance;
                break;
            }
        }
    }
    constraints_ = std::move(work);
    return true;
}

bool ConstraintSolver::solve(CadDatabase& db) {
    // All-or-nothing solve. Every entity change goes through
    // CadDatabase::update_entity (validation, layer lock, transaction delta)
    // and nothing is written until every constraint has been evaluated and
    // every touched entity has been validated. On failure the document and
    // the stored constraints are unchanged.
    db.last_error_ = KernelError::None;

    std::vector<Constraint> work = constraints_;
    std::map<uint64_t, CadEntity> staged;
    // Ids a constraint actually changed. Entities only read as references
    // (for example on a locked layer) are never written back.
    std::set<uint64_t> written;

    // Returns the staged copy of an entity, seeded from the database on first
    // use. Later constraints therefore observe the result of earlier ones.
    auto stage = [&staged, &db](uint64_t id) -> CadEntity* {
        const auto it = staged.find(id);
        if (it != staged.end()) {
            return &it->second;
        }
        const CadEntity* e = db.get_entity(id);
        if (e == nullptr) {
            return nullptr;
        }
        return &(staged.emplace(id, *e).first->second);
    };

    for (auto& c : work) {
        if (!c.enabled) {
            continue;
        }

        switch (c.kind) {
            case ConstraintKind::Coincident: {
                if (c.entity_a != 0) {
                    CadEntity* ent_a = stage(c.entity_a);
                    if (!ent_a) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }

                    Point2D target = c.target_point.value_or(c.anchor_a);
                    if (c.entity_b != 0) {
                        const CadEntity* ent_b = stage(c.entity_b);
                        if (!ent_b) {
                            db.last_error_ = KernelError::UnknownEntity;
                            return false;
                        }
                        if (ent_b->type() == EntityType::Line) {
                            target = (c.anchor_b.distance_to_sq(ent_b->start_pt()) <= c.anchor_b.distance_to_sq(ent_b->end_pt()))
                                         ? ent_b->start_pt() : ent_b->end_pt();
                        } else if (ent_b->type() == EntityType::Circle || ent_b->type() == EntityType::Arc || ent_b->type() == EntityType::Ellipse) {
                            target = ent_b->center_pt();
                        } else {
                            target = ent_b->insert_pt();
                        }
                    }

                    if (ent_a->type() == EntityType::Line) {
                        if (c.anchor_a.distance_to_sq(ent_a->start_pt()) <= c.anchor_a.distance_to_sq(ent_a->end_pt())) {
                            ent_a->start_pt() = target;
                        } else {
                            ent_a->end_pt() = target;
                        }
                    } else if (ent_a->type() == EntityType::Circle || ent_a->type() == EntityType::Arc || ent_a->type() == EntityType::Ellipse) {
                        ent_a->center_pt() = target;
                    } else if (ent_a->type() == EntityType::Text || ent_a->type() == EntityType::Insert) {
                        ent_a->insert_pt() = target;
                    } else if (ent_a->type() == EntityType::Polyline && !ent_a->points().empty()) {
                        std::size_t best_i = 0;
                        double best_d = c.anchor_a.distance_to_sq(ent_a->points()[0]);
                        for (std::size_t i = 1; i < ent_a->points().size(); ++i) {
                            double d = c.anchor_a.distance_to_sq(ent_a->points()[i]);
                            if (d < best_d) { best_d = d; best_i = i; }
                        }
                        ent_a->points()[best_i] = target;
                    }
                    c.anchor_a = target;
                    written.insert(c.entity_a);
                } else {
                    if (c.target_point.has_value()) {
                        c.anchor_a = *c.target_point;
                    } else {
                        c.anchor_b = c.anchor_a;
                    }
                }
                break;
            }

            case ConstraintKind::Horizontal: {
                if (c.entity_a != 0) {
                    CadEntity* ent_a = stage(c.entity_a);
                    if (!ent_a) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }

                    if (ent_a->type() == EntityType::Line) {
                        ent_a->end_pt().y = ent_a->start_pt().y;
                        written.insert(c.entity_a);
                        c.anchor_a = ent_a->start_pt();
                        c.anchor_b = ent_a->end_pt();
                    } else if (c.entity_b != 0) {
                        CadEntity* ent_b = stage(c.entity_b);
                        if (!ent_b) {
                            db.last_error_ = KernelError::UnknownEntity;
                            return false;
                        }
                        const double ref_y = (ent_a->type() == EntityType::Line) ? ent_a->start_pt().y : ent_a->center_pt().y;
                        if (ent_b->type() == EntityType::Line) {
                            const double dy = ref_y - ent_b->start_pt().y;
                            ent_b->start_pt().y += dy;
                            ent_b->end_pt().y += dy;
                            written.insert(c.entity_b);
                        } else {
                            ent_b->center_pt().y = ref_y;
                            written.insert(c.entity_b);
                        }
                    }
                } else {
                    c.anchor_b.y = c.anchor_a.y;
                }
                break;
            }

            case ConstraintKind::Vertical: {
                if (c.entity_a != 0) {
                    CadEntity* ent_a = stage(c.entity_a);
                    if (!ent_a) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }

                    if (ent_a->type() == EntityType::Line) {
                        ent_a->end_pt().x = ent_a->start_pt().x;
                        written.insert(c.entity_a);
                        c.anchor_a = ent_a->start_pt();
                        c.anchor_b = ent_a->end_pt();
                    } else if (c.entity_b != 0) {
                        CadEntity* ent_b = stage(c.entity_b);
                        if (!ent_b) {
                            db.last_error_ = KernelError::UnknownEntity;
                            return false;
                        }
                        const double ref_x = (ent_a->type() == EntityType::Line) ? ent_a->start_pt().x : ent_a->center_pt().x;
                        if (ent_b->type() == EntityType::Line) {
                            const double dx = ref_x - ent_b->start_pt().x;
                            ent_b->start_pt().x += dx;
                            ent_b->end_pt().x += dx;
                            written.insert(c.entity_b);
                        } else {
                            ent_b->center_pt().x = ref_x;
                            written.insert(c.entity_b);
                        }
                    }
                } else {
                    c.anchor_b.x = c.anchor_a.x;
                }
                break;
            }

            case ConstraintKind::Parallel: {
                if (c.entity_a != 0 && c.entity_b != 0) {
                    CadEntity* ent_a = stage(c.entity_a);
                    if (!ent_a) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }
                    CadEntity* ent_b = stage(c.entity_b);
                    if (!ent_b) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }
                    if (ent_a->type() != EntityType::Line || ent_b->type() != EntityType::Line) {
                        db.last_error_ = KernelError::InvalidConstraint;
                        return false;
                    }
                    const Point2D dir_a = ent_a->end_pt() - ent_a->start_pt();
                    if (detail::is_degenerate_length_sq(dir_a.length_sq())) {
                        db.last_error_ = KernelError::InvalidConstraint;
                        return false;
                    }
                    Point2D u_a = dir_a.normalized();
                    const Point2D dir_b = ent_b->end_pt() - ent_b->start_pt();
                    double len_b = dir_b.length();
                    if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;
                    if (dir_b.dot(u_a) < 0.0) u_a = -u_a;
                    ent_b->end_pt() = ent_b->start_pt() + u_a * len_b;
                    written.insert(c.entity_b);
                    c.anchor_a = dir_a;
                    c.anchor_b = ent_b->end_pt() - ent_b->start_pt();
                } else {
                    if (detail::is_degenerate_length_sq(c.anchor_a.length_sq())) {
                        db.last_error_ = KernelError::InvalidConstraint;
                        return false;
                    }
                    Point2D u_a = c.anchor_a.normalized();
                    double len_b = c.anchor_b.length();
                    if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;
                    if (c.anchor_b.dot(u_a) < 0.0) u_a = -u_a;
                    c.anchor_b = u_a * len_b;
                }
                break;
            }

            case ConstraintKind::Perpendicular: {
                if (c.entity_a != 0 && c.entity_b != 0) {
                    CadEntity* ent_a = stage(c.entity_a);
                    if (!ent_a) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }
                    CadEntity* ent_b = stage(c.entity_b);
                    if (!ent_b) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }
                    if (ent_a->type() != EntityType::Line || ent_b->type() != EntityType::Line) {
                        db.last_error_ = KernelError::InvalidConstraint;
                        return false;
                    }
                    const Point2D dir_a = ent_a->end_pt() - ent_a->start_pt();
                    if (detail::is_degenerate_length_sq(dir_a.length_sq())) {
                        db.last_error_ = KernelError::InvalidConstraint;
                        return false;
                    }
                    Point2D perp_a = dir_a.normalized().perpendicular();
                    const Point2D dir_b = ent_b->end_pt() - ent_b->start_pt();
                    double len_b = dir_b.length();
                    if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;
                    if (dir_b.dot(perp_a) < 0.0) perp_a = -perp_a;
                    ent_b->end_pt() = ent_b->start_pt() + perp_a * len_b;
                    written.insert(c.entity_b);
                    c.anchor_a = dir_a;
                    c.anchor_b = ent_b->end_pt() - ent_b->start_pt();
                } else {
                    if (detail::is_degenerate_length_sq(c.anchor_a.length_sq())) {
                        db.last_error_ = KernelError::InvalidConstraint;
                        return false;
                    }
                    Point2D perp_a = c.anchor_a.normalized().perpendicular();
                    double len_b = c.anchor_b.length();
                    if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;
                    if (c.anchor_b.dot(perp_a) < 0.0) perp_a = -perp_a;
                    c.anchor_b = perp_a * len_b;
                }
                break;
            }

            case ConstraintKind::FixedDistance: {
                if (c.distance < 0.0) {
                    db.last_error_ = KernelError::InvalidConstraint;
                    return false;
                }
                if (c.entity_a != 0) {
                    CadEntity* ent_a = stage(c.entity_a);
                    if (!ent_a) {
                        db.last_error_ = KernelError::UnknownEntity;
                        return false;
                    }

                    if (ent_a->type() == EntityType::Line) {
                        const Point2D v = ent_a->end_pt() - ent_a->start_pt();
                        const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();
                        ent_a->end_pt() = ent_a->start_pt() + u * c.distance;
                        written.insert(c.entity_a);
                        c.anchor_a = ent_a->start_pt();
                        c.anchor_b = ent_a->end_pt();
                    } else if (c.entity_b != 0) {
                        CadEntity* ent_b = stage(c.entity_b);
                        if (!ent_b) {
                            db.last_error_ = KernelError::UnknownEntity;
                            return false;
                        }
                        const Point2D v = ent_b->center_pt() - ent_a->center_pt();
                        const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();
                        ent_b->center_pt() = ent_a->center_pt() + u * c.distance;
                        written.insert(c.entity_b);
                        c.anchor_a = ent_a->center_pt();
                        c.anchor_b = ent_b->center_pt();
                    }
                } else {
                    const Point2D v = c.anchor_b - c.anchor_a;
                    const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();
                    c.anchor_b = c.anchor_a + u * c.distance;
                }
                break;
            }
        }
    }

    // Drop read-only references: only changed entities are validated and written.
    // An entity the solve leaves as it was is not written either.
    for (auto it = staged.begin(); it != staged.end();) {
        const CadEntity* orig = db.get_entity(it->first);
        const bool same = orig != nullptr && same_geometry(*orig, it->second);
        it = (written.count(it->first) != 0 && !same) ? std::next(it) : staged.erase(it);
    }

    // Validate phase: nothing has been written to the document yet.
    for (const auto& entry : staged) {
        const CadEntity& e = entry.second;
        if (!db.valid_entity(e, true)) {
            return false;
        }
        if (!db.layer_accepts_entities(e.layer)) {
            return false;
        }
    }

    // Apply phase: every change goes through the single write path.
    // The entity updates and the anchors are one journaled step:
    // the anchors choose the endpoint the next solve moves, so a rollback
    // or undo that restored only the entities left a state no call made.
    // A failure reverts this call only and leaves no journal entry (the old
    // restore loop wrote each original back as a new entry); outside a
    // transaction the solve is one undo step.
    if (staged.empty() && same_anchors(constraints_, work)) {
        return true;
    }
    TransactionGuard scope(db);
    const detail::UsersScope users(db.users_scope_, db.entities_);
    for (const auto& entry : staged) {
        if (!db.update_entity(entry.second)) {
            db.end_op_scope(scope, false);
            return false;
        }
    }
    if (this == &db.constraints_) {
        db.record_constraint_table();
    }
    constraints_ = std::move(work);
    db.end_op_scope(scope, true);
    return true;
}

// Snapshots the constraint table once per transaction, before
// its first change, as record_layer_table() does for layers.
void CadDatabase::record_constraint_table() {
    if (!in_transaction_ || rollback_in_progress_) return;
    if (recorded_since_savepoint(DeltaOp::ConstraintTable)) return;
    InverseDelta d{};
    d.op = DeltaOp::ConstraintTable;
    d.pre_constraints = constraints_.constraints();
    active_deltas_.push_back(std::move(d));
}

bool CadDatabase::add_constraint(Constraint c) {
    last_error_ = KernelError::None;
    ConstraintSolver probe;
    if (!probe.add(c)) {
        last_error_ = KernelError::InvalidConstraint;
        return false;
    }
    // policy::MAX_CONSTRAINTS bounds the table.
    if (constraints_.size() >= policy::MAX_CONSTRAINTS) {
        last_error_ = KernelError::InvalidConstraint;
        return false;
    }
    // Invariant C2 (src/internal/refint.hpp).
    const KernelError err = detail::constraint_error(c, [this](uint64_t id) { return get_entity(id); });
    if (err != KernelError::None) {
        last_error_ = err;
        return false;
    }
    std::vector<Constraint>& table = constraints_.constraints();
    detail::reserve_extra(table, 1);
    record_constraint_table();
    table.push_back(c);
    return true;
}

bool CadDatabase::remove_constraint(std::size_t index) {
    last_error_ = KernelError::None;
    if (index >= constraints_.size()) {
        last_error_ = KernelError::InvalidConstraint;
        return false;
    }
    record_constraint_table();
    return constraints_.remove(index);
}

void CadDatabase::clear_constraints() {
    last_error_ = KernelError::None;
    record_constraint_table();
    constraints_.clear();
}

bool CadDatabase::solve_constraints() {
    return constraints_.solve(*this);
}

} // namespace nscad::kernel
