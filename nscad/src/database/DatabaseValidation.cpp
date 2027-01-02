// NSCAD 2D CAD Kernel - per-type input validation.
// Split out so the core CRUD API stays thin and the validation rules are testable in isolation.
#include "nscad/database.hpp"
#include "nscad/attribute.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/limits.hpp"
#include "nscad/precision.hpp"
#include "nscad/transaction.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/layer_rules.hpp"
#include "internal/name_checks.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/reserve.hpp"
#include "internal/semantic_check.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nscad::kernel {

// Every check below exists once, as a pure function that only
// returns the error. The bool wrappers store that error in last_error_ for
// the callers that report it directly.
namespace {

KernelError point_error(const Point2D& p) noexcept {
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
        return KernelError::InvalidCoordinates;
    }
    if (std::abs(p.x) > policy::MAX_COORDINATE || std::abs(p.y) > policy::MAX_COORDINATE) {
        return KernelError::CoordinateOutOfRange;
    }
    return KernelError::None;
}

KernelError radius_error(double r) noexcept {
    if (!std::isfinite(r) || r <= 0.0) {
        return KernelError::InvalidRadius;
    }
    // a radius above the coordinate envelope cannot fit inside it
    if (r > policy::MAX_COORDINATE) {
        return KernelError::CoordinateOutOfRange;
    }
    return KernelError::None;
}

KernelError text_height_error(double h) noexcept {
    if (!std::isfinite(h) || h <= 0.0) {
        return KernelError::InvalidTextHeight;
    }
    return KernelError::None;
}

KernelError arc_angles_error(double start_angle, double end_angle) noexcept {
    if (!std::isfinite(start_angle) || !std::isfinite(end_angle)) {
        return KernelError::InvalidCoordinates;
    }
    const double ns = Geometry::normalize_angle(start_angle);
    const double ne = Geometry::normalize_angle(end_angle);
    double span = ne - ns;
    if (span < 0.0) {
        span += TWO_PI;
    }
    if (span <= policy::ANGLE_EPS) {
        return KernelError::DegenerateArc;   // use add_circle for full turns
    }
    return KernelError::None;
}

// The fields every entity type carries. The color is a 24-bit
// RGB value or one of the BYLAYER and BYBLOCK sentinels. The line weight is
// one of the two sentinels (exactly: line_weight_is_bylayer and
// line_weight_is_byblock), or finite and in [0, 2.11] mm, the layer rule;
// any other negative value used to resolve silently as BYLAYER, and an
// infinite one made the document unsavable. Whether line_type names a
// linetype is not checked here.
bool line_weight_sentinel(double w) noexcept {
    return line_weight_is_bylayer(w) || line_weight_is_byblock(w);
}

KernelError common_field_error(const CadEntity& entity) noexcept {
    const uint32_t c = entity.color_rgb;
    const double w = entity.line_weight;
    if (c > 0xFFFFFFu && c != COLOR_BYLAYER && c != COLOR_BYBLOCK) {
        return KernelError::InvalidEntityProperty;
    }
    if (!line_weight_sentinel(w) &&
        (!std::isfinite(w) || w < 0.0 || w > detail::MAX_LAYER_LINE_WEIGHT)) {
        return KernelError::InvalidEntityProperty;
    }
    return KernelError::None;
}

// True when an enum value lies above the last enumerator.
// Every enum checked here has a uint8_t underlying type, so any byte is a
// representable value; a cast or a loaded byte could store one that the
// enum does not define.
template <typename Enum>
bool above(Enum value, Enum last) noexcept {
    return static_cast<unsigned>(value) > static_cast<unsigned>(last);
}

// True when two attribute values of an Insert name the same
// definition id. A short list is compared pair by pair, which allocates
// nothing; a longer one is checked on a sorted copy of its ids, so a file
// with many values cannot make the check quadratic.
bool repeated_tag_def_id(const std::vector<AttributeValue>& values) noexcept {
    constexpr std::size_t PAIRWISE_MAX = 16;
    const std::size_t n = values.size();
    if (n <= PAIRWISE_MAX) {
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                if (values[i].tag_def_id == values[j].tag_def_id) return true;
            }
        }
        return false;
    }
    std::vector<uint64_t> ids;
    ids.reserve(n);
    for (const auto& av : values) {
        ids.push_back(av.tag_def_id);
    }
    std::sort(ids.begin(), ids.end());
    return std::adjacent_find(ids.begin(), ids.end()) != ids.end();
}

// The bulge rules of a polyline whose points and bulge values
// are already finite. bulges is empty (all segments straight) or holds one
// value per point, as DXF group 42 does (the last value is used only when
// the polyline is closed); 3 points with 1 bulge used to be stored and
// padded with 0 by every reader. A closed polyline needs 3 points, or 2
// points with an arc segment (a donut); 2 closed points without bulges are
// a zero-area back-and-forth ring. Every arc segment must lie inside the
// coordinate envelope: a 1-unit segment with bulge 1e12 used to be stored
// with bounds reaching 5e11. The envelope is checked, not a bulge cap,
// because a moderate bulge on a long chord can leave it too. A bulge so
// large that the arc overflows is out of range as well. A straight segment
// (Geometry::bulge_kind) is not checked. A Degenerate one, a
// sagitta above 1e-6 on ends at most 1e-6 apart, is DegeneratePolyline:
// its arc has no defined position, it turns with the chord direction.
KernelError polyline_bulge_error(const CadEntity& pl) noexcept {
    const std::size_t n = pl.points().size();
    if (!pl.bulges().empty() && pl.bulges().size() != n) {
        return KernelError::DegeneratePolyline;
    }
    if (pl.bulges().empty()) {
        return (pl.is_closed() && n < 3) ? KernelError::DegeneratePolyline : KernelError::None;
    }
    const std::size_t segments = pl.is_closed() ? n : n - 1;
    bool has_arc = false;
    for (std::size_t i = 0; i < segments; ++i) {
        const double b = pl.bulges()[i];
        const Point2D& p1 = pl.points()[i];
        const Point2D& p2 = pl.points()[(i + 1) % n];
        const BulgeKind kind = Geometry::bulge_kind(p1, p2, b);
        if (kind == BulgeKind::Degenerate) {
            return KernelError::DegeneratePolyline;
        }
        if (kind != BulgeKind::Arc) {
            continue;
        }
        has_arc = true;
        BulgeArc arc;
        if (!Geometry::bulge_arc(p1, p2, b, arc)) {
            return KernelError::CoordinateOutOfRange;
        }
        const Bounds2D box = Geometry::arc_segment_bounds(p1, p2, b);
        if (box.is_empty() || point_error(box.min_pt) != KernelError::None ||
            point_error(box.max_pt) != KernelError::None) {
            return KernelError::CoordinateOutOfRange;
        }
    }
    if (pl.is_closed() && n < 3 && !has_arc) {
        return KernelError::DegeneratePolyline;
    }
    return KernelError::None;
}

// A closed polyline whose points all coincide is a ring of zero
// size, like 2 closed points without an arc. Two points whose
// squared distance is at or below policy::MIN_LEN_SQ count as one point,
// as a segment between them carries no arc. pts is not empty.
bool all_points_coincide(const std::vector<Point2D>& pts) noexcept {
    for (const Point2D& p : pts) {
        if (!detail::is_degenerate_length_sq((p - pts.front()).length_sq())) {
            return false;
        }
    }
    return true;
}

// Whether the loop has fewer than 3 distinct vertices: every
// vertex lies within policy::GEOMETRIC_EPS of the first vertex or of one
// other vertex. This covers a loop whose vertices all coincide.
bool fewer_than_three_points(const Polygon2D& loop) noexcept {
    const Point2D& a = loop.vertices.front();
    const Point2D* b = nullptr;
    for (const Point2D& v : loop.vertices) {
        if (v.nearly_equals(a, policy::GEOMETRIC_EPS)) {
            continue;
        }
        if (b == nullptr) {
            b = &v;
        } else if (!v.nearly_equals(*b, policy::GEOMETRIC_EPS)) {
            return false;
        }
    }
    return true;
}

// The shape rule of one hatch boundary loop whose vertices are
// already finite and in range (at least 3 of them). A bow-tie loop such as
// (0,0) (10,10) (10,0) (0,10) used to be stored, and its fill then
// depended on the fill rule. A zero-length edge (a vertex repeated next to
// itself, or a last vertex equal to the first) is a single point that is
// already an end of its neighbouring edges, so it adds no point to the
// boundary and is ignored by every check below; the stored vertices are
// not changed. A loop with fewer than 3 distinct vertices, for example one
// whose vertices all coincide, is DegeneratePolygon. A loop of more than
// policy::MAX_SIMPLE_CHECK_VERTICES vertices, counted without the vertices
// before zero-length edges, is EntityLimitExceeded, because the simplicity
// check compares every pair of edges. Any other loop that is not simple
// (Polygon2D::is_simple_ignoring_zero_length_edges: edges that cross,
// touch or overlap, a vertex visited again later, or no area) is
// SelfIntersectingPolygon.
KernelError hatch_loop_error(const Polygon2D& loop) noexcept {
    if (fewer_than_three_points(loop)) {
        return KernelError::DegeneratePolygon;
    }
    if (const KernelError err = detail::hatch_loop_vertex_cap_error(loop); err != KernelError::None) {
        return err;
    }
    return loop.is_simple_ignoring_zero_length_edges() ? KernelError::None
                                                       : KernelError::SelfIntersectingPolygon;
}

// The first error of checks listed in their check order (all are pure, so
// evaluating every one gives the same result as stopping at the first).
KernelError first_error(std::initializer_list<KernelError> errors) noexcept {
    for (const KernelError err : errors) {
        if (err != KernelError::None) return err;
    }
    return KernelError::None;
}

// Stores a validator result in `slot`; true when there was no error.
bool store(KernelError& slot, KernelError err) noexcept {
    if (err == KernelError::None) return true;
    slot = err;
    return false;
}

} // namespace

bool CadDatabase::valid_point(const Point2D& p) noexcept {
    return store(last_error_, point_error(p));
}

bool CadDatabase::valid_radius(double r) noexcept {
    return store(last_error_, radius_error(r));
}

bool CadDatabase::valid_text_height(double h) noexcept {
    return store(last_error_, text_height_error(h));
}

bool CadDatabase::valid_arc_angles(double start_angle, double end_angle) noexcept {
    return store(last_error_, arc_angles_error(start_angle, end_angle));
}

KernelError CadDatabase::layer_error(const std::string& layer) const noexcept {
    const CadLayer* lyr = get_layer(layer);
    if (!lyr) {
        return KernelError::UnknownLayer;
    }
    if (lyr->locked) {
        return KernelError::LayerLocked;
    }
    return KernelError::None;
}

bool CadDatabase::layer_accepts_entities(const std::string& layer) noexcept {
    return store(last_error_, layer_error(layer));
}

// One layer-record rule; see src/internal/layer_rules.hpp.
KernelError detail::layer_record_error(CadLayer& layer, const char** field) noexcept {
    const char* bad = nullptr;
    KernelError err = KernelError::InvalidLayerProperty;
    const NameFault fault = symbol_name_fault(layer.name);
    if (fault != NameFault::None) {
        bad = "name";
        err = fault == NameFault::Empty ? KernelError::EmptyLayerName : KernelError::InvalidLayerName;
    } else if (layer.color_rgb > 0xFFFFFFu) {
        bad = "color_rgb";
    } else if (!std::isfinite(layer.line_weight) || layer.line_weight < 0.0 ||
               layer.line_weight > MAX_LAYER_LINE_WEIGHT) {
        bad = "line_weight";
    } else if (layer.line_type.empty() || ascii_equals_ci(layer.line_type, "BYLAYER") ||
               ascii_equals_ci(layer.line_type, "BYBLOCK")) {
        bad = "line_type";
    } else if (!std::isfinite(layer.transparency)) {
        bad = "transparency";
    }
    if (bad != nullptr) {
        if (field != nullptr) *field = bad;
        return err;
    }
    layer.transparency = std::clamp(layer.transparency, 0.0, 1.0);
    return KernelError::None;
}

KernelError CadDatabase::register_error(const CadEntity& entity, std::size_t pending_adds) const noexcept {
    if (!rollback_in_progress_) {
        if (const KernelError err = layer_error(entity.layer); err != KernelError::None) {
            return err;
        }
    }
    // Entity count limit. Transaction rollback is exempt (it must
    // always restore the pre-transaction state). Undo and redo
    // are not exempt; replay_error() checks the limit for the whole step
    // before its first write. pending_adds
    // counts the entities the same operation inserts before this one.
    if (!rollback_in_progress_ &&
        (entities_.size() >= max_entities_ || pending_adds >= max_entities_ - entities_.size())) {
        return KernelError::EntityLimitExceeded;
    }
    // Id-space guards: id = UINT64_MAX would wrap
    // next_id_ to 0, colliding with the "rejected" sentinel and corrupting the index.
    if (entity.id > policy::MAX_ENTITY_ID) {
        return KernelError::InvalidEntityId;
    }
    if (entity.id != 0) {
        if (id_index_.find(entity.id) != id_index_.end()) {
            return KernelError::DuplicateEntityId;
        }
    } else if (next_id_ > policy::MAX_ENTITY_ID || pending_adds > policy::MAX_ENTITY_ID - next_id_) {
        return KernelError::InvalidEntityId;   // id space exhausted
    }
    return KernelError::None;
}

KernelError CadDatabase::check_insert(const CadEntity& entity, std::size_t pending_adds) const noexcept {
    if (const KernelError err = entity_error(entity, true); err != KernelError::None) {
        return err;
    }
    // Every boundary id names a live entity.
    if (const KernelError err = detail::boundary_ids_error(*this, entity); err != KernelError::None) {
        return err;
    }
    return register_error(entity, pending_adds);
}

KernelError CadDatabase::check_update(const CadEntity& next) const noexcept {
    if (next.id == 0) {
        return KernelError::InvalidEntityId;
    }
    const auto it = id_index_.find(next.id);
    if (it == id_index_.end()) {
        return KernelError::UnknownEntity;
    }
    if (const KernelError err = entity_error(next, true); err != KernelError::None) {
        return err;
    }
    if (rollback_in_progress_) {
        return KernelError::None;
    }
    // As in check_insert().
    if (const KernelError err = detail::boundary_ids_error(*this, next); err != KernelError::None) {
        return err;
    }
    const CadLayer* lyr_old = get_layer(entities_[it->second].layer);
    if (lyr_old && lyr_old->locked) {
        return KernelError::LayerLocked;
    }
    return layer_error(next.layer);
}

// Prepare, then commit. Every allocation the insert needs happens
// before the first visible write, so a failed allocation cannot leave a used
// id, an index entry without its entity, or an add that is not journalled:
//   1. the id goes into a local (next_id_ is not touched yet);
//   2. entities_ and, inside a transaction, active_deltas_ get space for one
//      more element (geometric growth, so inserts stay amortized O(1));
//   3. id_index_.emplace is the only allocation left; it changes nothing
//      when it fails, and no later step can fail;
//   4. next_id_ is set, then the two push_backs run without allocating.
// Ids of inserts that succeed and are later rolled back stay used; that is
// by design (CAD handle convention, ids are never reused; see clear()).
bool CadDatabase::register_entity(CadEntity& entity) {
    if (!store(last_error_, register_error(entity, 0))) {
        return false;
    }
    const bool journal = in_transaction_ && !rollback_in_progress_;
    const uint64_t id = (entity.id == 0) ? next_id_ : entity.id;
    const uint64_t next_id = (id >= next_id_) ? id + 1 : next_id_;
    detail::reserve_extra(entities_, 1);
    if (journal) {
        detail::reserve_extra(active_deltas_, 1);
    }
    id_index_.emplace(id, entities_.size());
    next_id_ = next_id;
    entity.id = id;
    entities_.push_back(std::move(entity));
    if (journal) {
        active_deltas_.push_back({DeltaOp::Add, id, {}, {}, {}, {}});
    }
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
    last_error_ = KernelError::None;
    return true;
}

// register_entity() for several new entities at once, with the
// same prepare-then-commit order for the whole batch. Inserting the copies
// one by one allocated again after the first copy was visible: space in
// entities_ and the journal and an id_index_ node per copy. Here every
// allocation comes first: space for all of them in entities_ and the
// journal, buckets for all of them in id_index_ (reserve, so no insert
// rehashes), and their index nodes in a local map. Moving the nodes into
// id_index_ (extract/insert of a node handle) and the push_backs then
// allocate nothing. Every entity must have id 0; entity k gets
// next_id_ + k, in order.
bool CadDatabase::register_entities(std::vector<CadEntity>& batch) {
    for (std::size_t k = 0; k < batch.size(); ++k) {
        if (batch[k].id != 0) {
            last_error_ = KernelError::InvalidEntityId;
            return false;
        }
        if (!store(last_error_, register_error(batch[k], k))) {
            return false;
        }
    }
    const std::size_t n = batch.size();
    const bool journal = in_transaction_ && !rollback_in_progress_;
    detail::reserve_extra(entities_, n);
    if (journal) {
        detail::reserve_extra(active_deltas_, n);
    }
    detail::reserve_buckets(id_index_, id_index_.size() + n);
    std::unordered_map<uint64_t, std::size_t> staged;
    for (std::size_t k = 0; k < n; ++k) {
        staged.emplace(next_id_ + k, entities_.size() + k);
    }
    while (!staged.empty()) {
        id_index_.insert(staged.extract(staged.begin()));
    }
    for (CadEntity& entity : batch) {
        const uint64_t id = next_id_++;
        entity.id = id;
        entities_.push_back(std::move(entity));
        if (journal) {
            active_deltas_.push_back({DeltaOp::Add, id, {}, {}, {}, {}});
        }
    }
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
    last_error_ = KernelError::None;
    return true;
}

// ============================================================================
// Shared per-type validation (used by add_entity and add_block)
// ============================================================================
KernelError CadDatabase::entity_error(const CadEntity& entity, bool blocks_must_exist) const noexcept {
    KernelError e = KernelError::None;
    // The id and every id reference (hatch boundary_ids,
    // attribute tagDefId) must fit policy::MAX_ENTITY_ID, the largest id a
    // .nscad file carries exactly; otherwise save would write a document
    // that load rejects. Covers API adds, block entities and loaded records.
    if (entity.id > policy::MAX_ENTITY_ID) {
        return KernelError::InvalidEntityId;
    }
    if (entity.type() == EntityType::Hatch) {
        for (const uint64_t bid : entity.hatch().boundary_ids) {
            if (bid > policy::MAX_ENTITY_ID) {
                return KernelError::InvalidEntityId;
            }
        }
    }
    if (entity.type() == EntityType::Insert) {
        for (const auto& av : entity.attribute_values()) {
            if (av.tag_def_id > policy::MAX_ENTITY_ID) {
                return KernelError::InvalidEntityId;
            }
        }
    }
    // An unknown type used to pass every check and save, and the
    // file then could not be loaded.
    if (above(entity.type(), EntityType::MText)) {
        return KernelError::InvalidEntityType;
    }
    e = common_field_error(entity);
    if (e != KernelError::None) return e;
    switch (entity.type()) {
        case EntityType::Line:
            e = first_error({point_error(entity.start_pt()), point_error(entity.end_pt())});
            if (e != KernelError::None) return e;
            if (entity.start_pt().nearly_equals(entity.end_pt(), policy::GEOMETRIC_EPS)) {
                return KernelError::DegenerateLine;
            }
            break;
        case EntityType::Polyline:
            if (entity.points().size() < 2) {
                return KernelError::DegeneratePolyline;
            }
            for (const auto& p : entity.points()) {
                e = point_error(p);
                if (e != KernelError::None) return e;
            }
            for (double b : entity.bulges()) {
                if (!std::isfinite(b)) {
                    return KernelError::InvalidCoordinates;
                }
            }
            e = polyline_bulge_error(entity);
            if (e != KernelError::None) return e;
            if (entity.is_closed() && all_points_coincide(entity.points())) {
                return KernelError::DegeneratePolyline;
            }
            // SOLID fill is only meaningful for closed polygons.
            if (entity.fill() && !entity.is_closed()) {
                return KernelError::InvalidEntityType;
            }
            break;
        case EntityType::Arc:
            e = first_error({point_error(entity.center_pt()), radius_error(entity.radius()),
                             arc_angles_error(entity.start_angle(), entity.end_angle())});
            if (e != KernelError::None) return e;
            break;
        case EntityType::Circle:
            e = first_error({point_error(entity.center_pt()), radius_error(entity.radius())});
            if (e != KernelError::None) return e;
            break;
        case EntityType::MText:
            if (!std::isfinite(entity.mtext_width()) || entity.mtext_width() < 0.0) {
                return KernelError::InvalidCoordinates;
            }
            [[fallthrough]];
        case EntityType::Text:
            e = first_error({point_error(entity.insert_pt()), text_height_error(entity.text_height())});
            if (e != KernelError::None) return e;
            if (!std::isfinite(entity.rotation_rad())) {
                return KernelError::InvalidCoordinates;
            }
            if (above(entity.text_halign(), TextHAlign::Right) || above(entity.text_valign(), TextVAlign::Top)) {
                return KernelError::InvalidEntityProperty;
            }
            // An empty string drew nothing, had empty bounds and
            // could not be picked, but was stored and saved.
            if (entity.text_value().empty()) {
                return KernelError::InvalidEntityProperty;
            }
            break;
        case EntityType::Dimension: {
            const auto& placed = entity.text_pt();
            e = first_error({point_error(entity.dim_p1()), point_error(entity.dim_p2()),
                             placed ? point_error(*placed) : KernelError::None});
            if (e != KernelError::None) return e;
            e = first_error({point_error(entity.origin1()), point_error(entity.origin2())});
            if (e != KernelError::None) return e;
            if (entity.dim_p1().nearly_equals(entity.dim_p2())) {
                return KernelError::DegenerateDimension;
            }
            if (above(entity.dim_type(), DimensionType::Ordinate) || above(entity.ordinate_axis(), OrdinateAxis::Y)) {
                return KernelError::InvalidEntityProperty;
            }
            // The numbers beside the points. A NaN rotation or
            // measured value, or a NaN datum on an ordinate dimension (the
            // only type that saves it), made the document unsavable. A text
            // height of 0 takes the height from the dimension style; a
            // negative one did the same silently and is now refused.
            if (!std::isfinite(entity.rotation_rad())) {
                return KernelError::InvalidCoordinates;
            }
            if (entity.dim_type() == DimensionType::Ordinate) {
                e = point_error(entity.ordinate_datum());
                if (e != KernelError::None) return e;
            }
            if (!std::isfinite(entity.measured_value())) {
                return KernelError::InvalidEntityProperty;
            }
            // 0 means the style height; any other height is a style
            // length (DimStyle::validate), so at most MAX_COORDINATE. The
            // code stays InvalidTextHeight, the one this field already has.
            if (!(entity.text_height() >= 0.0 && entity.text_height() <= policy::MAX_COORDINATE)) {
                return KernelError::InvalidTextHeight;
            }
            // The style fields the entity caches follow the style
            // rule (DimStyle::validate): precision and a single-line suffix.
            if (entity.dim_precision() > MAX_DIM_PRECISION ||
                detail::has_control_chars(entity.dim_unit_suffix())) {
                return KernelError::InvalidEntityProperty;
            }
            break;
        }
        case EntityType::Ellipse:
            e = point_error(entity.center_pt());
            if (e != KernelError::None) return e;
            if (!std::isfinite(entity.major_axis().x) || !std::isfinite(entity.major_axis().y) ||
                std::abs(entity.major_axis().x) > policy::MAX_COORDINATE || std::abs(entity.major_axis().y) > policy::MAX_COORDINATE ||
                // F23-2: the major axis is a LENGTH, but this test compared it
                // against MIN_LEN_SQ (a squared length), so any axis above
                // 1e-6 m was accepted while the intended 1 um floor was not
                // enforced. Use the same length test as Entity::bounds
                // (Entity.cpp): policy::is_zero() on the length, i.e. the
                // GEOMETRIC_EPS (1 um) floor.
                policy::is_zero(entity.major_axis().length()) ||
                !std::isfinite(entity.axis_ratio()) || entity.axis_ratio() <= 0.0 || entity.axis_ratio() > 1.0) {
                return KernelError::DegenerateEllipse;
            }
            if (!std::isfinite(entity.start_angle()) || !std::isfinite(entity.end_angle())) {
                return KernelError::InvalidCoordinates;
            }
            break;
        case EntityType::Insert:
            if (blocks_must_exist && !has_block(entity.block_name())) {
                return KernelError::UnknownBlock;
            }
            e = point_error(entity.insert_pt());
            if (e != KernelError::None) return e;
            if (!std::isfinite(entity.scale().x) || !std::isfinite(entity.scale().y) ||
                policy::is_zero(entity.scale().x, policy::SCALE_EPS) ||
                policy::is_zero(entity.scale().y, policy::SCALE_EPS) ||
                !std::isfinite(entity.rotation_rad())) {
                return KernelError::InvalidCoordinates;
            }
            // A NaN text point made the document unsavable. Id 0
            // is the reserved id that no definition carries, and two values
            // for one definition were both stored.
            for (const auto& av : entity.attribute_values()) {
                if (av.tag_def_id == 0) {
                    return KernelError::InvalidEntityId;
                }
                e = point_error(av.text_point);
                if (e != KernelError::None) return e;
            }
            if (repeated_tag_def_id(entity.attribute_values())) {
                return KernelError::InvalidEntityProperty;
            }
            // And each names a definition of the block.
            if (blocks_must_exist &&
                detail::orphan_value(entity, [this](const std::string& n) { return get_block(n); })) {
                return KernelError::InvalidEntityProperty;
            }
            break;
        case EntityType::Leader: {
            if (entity.points().size() < 2) {
                return KernelError::DegeneratePolyline;
            }
            bool span = false;
            for (std::size_t i = 0; i + 1 < entity.points().size(); ++i) {
                e = first_error({point_error(entity.points()[i]), point_error(entity.points()[i + 1])});
                if (e != KernelError::None) return e;
                if (entity.points()[i].distance_to(entity.points()[i + 1]) > policy::GEOMETRIC_EPS) span = true;
            }
            if (!span) {
                return KernelError::DegeneratePolyline;
            }
            for (const auto& tip : entity.leader_tips()) {
                e = point_error(tip);
                if (e != KernelError::None) return e;
            }
            if (!std::isfinite(entity.arrow_size()) || entity.arrow_size() <= 0.0) {
                return KernelError::InvalidCoordinates;
            }
            e = text_height_error(entity.text_height());
            if (e != KernelError::None) return e;
            break;
        }
        case EntityType::Hatch:
            if (entity.hatch().pattern_id.empty() ||
                !std::isfinite(entity.hatch().scale) || entity.hatch().scale <= 0.0 ||
                !std::isfinite(entity.hatch().angle_rad)) {
                return KernelError::InvalidCoordinates;
            }
            // The fill is the pattern clipped to the region: with
            // no table entry it has no meaning, whatever the flags say. The
            // table is fixed (the 5 built-ins), so no drawable name is lost.
            if (!PatternTable::instance().has(entity.hatch().pattern_id)) {
                return KernelError::UnknownPattern;
            }
            // Unknown flag bits are refused, not masked off.
            if (above(entity.hatch().rule, HatchRule::NonZeroWinding) ||
                (entity.hatch().flags & ~(HATCH_SOLID | HATCH_ASSOCIATIVE | HATCH_DOUBLE)) != 0u) {
                return KernelError::InvalidEntityProperty;
            }
            if (entity.hatch().boundary_loops.empty() && entity.hatch().boundary_ids.empty() &&
                entity.hatch().curve_loops.empty()) {
                return KernelError::InvalidCoordinates;
            }
            for (const auto& shape : entity.hatch().curve_loops) {
                e = detail::curve_region_error(shape);
                if (e != KernelError::None) return e;
                PolygonWithHoles tess;
                if (!detail::tessellate_curve_region(shape, tess)) {
                    return KernelError::DegeneratePolygon;
                }
                e = hatch_loop_error(tess.outer);
                if (e != KernelError::None) return e;
                for (const auto& hole : tess.holes) {
                    e = hatch_loop_error(hole);
                    if (e != KernelError::None) return e;
                }
            }
            for (const auto& shape : entity.hatch().boundary_loops) {
                if (shape.outer.vertices.size() < 3) {
                    return KernelError::DegeneratePolyline;
                }
                for (const auto& pt : shape.outer.vertices) {
                    e = point_error(pt);
                    if (e != KernelError::None) return e;
                }
                e = hatch_loop_error(shape.outer);
                if (e != KernelError::None) return e;
                for (const auto& hole : shape.holes) {
                    if (hole.vertices.size() < 3) {
                        return KernelError::DegeneratePolyline;
                    }
                    for (const auto& pt : hole.vertices) {
                        e = point_error(pt);
                        if (e != KernelError::None) return e;
                    }
                    e = hatch_loop_error(hole);
                    if (e != KernelError::None) return e;
                }
            }
            break;
    }
    // Every entity type. A dangling ref is stored; this clause does not
    // look at whether the id names an entity.
    return detail::semantic_fields_error(entity.fields);
}

bool CadDatabase::valid_entity(const CadEntity& entity, bool blocks_must_exist) noexcept {
    return store(last_error_, entity_error(entity, blocks_must_exist));
}

std::vector<SemanticDanglingRef> CadDatabase::dangling_semantic_refs() const {
    // A ref is live when its id is the id of a model entity or of any
    // block-definition entity. Id 0 is not an entity.
    std::unordered_set<uint64_t> live;
    live.reserve(entities_.size());
    for (const CadEntity& entity : entities_) {
        if (entity.id != 0) {
            live.insert(entity.id);
        }
    }
    for (const auto& entry : block_table_) {
        for (const CadEntity& entity : entry.second.entities) {
            if (entity.id != 0) {
                live.insert(entity.id);
            }
        }
    }

    std::vector<SemanticDanglingRef> out;
    const auto note = [&](SemanticOwner owner, const std::string& block_name, uint64_t entity_id,
                          const std::string& key, uint64_t ref) {
        if (ref == 0 || live.find(ref) != live.end()) {
            return;
        }
        out.push_back(SemanticDanglingRef{owner, block_name, entity_id, key, ref});
    };
    const auto take = [&](SemanticOwner owner, const std::string& block_name, uint64_t entity_id,
                          const std::vector<SemanticField>& fields) {
        for (const SemanticField& f : fields) {
            if (f.value.kind == SemanticKind::Ref) {
                note(owner, block_name, entity_id, f.key, f.value.ref);
            } else if (f.value.kind == SemanticKind::List) {
                for (const SemanticValue& item : f.value.items) {
                    if (item.kind == SemanticKind::Ref) {
                        note(owner, block_name, entity_id, f.key, item.ref);
                    }
                }
            }
        }
    };
    for (const CadEntity& entity : entities_) {
        take(SemanticOwner::Entity, std::string{}, entity.id, entity.fields);
    }
    for (const auto& entry : block_table_) {
        take(SemanticOwner::Block, entry.second.name, 0, entry.second.fields);
        for (const CadEntity& entity : entry.second.entities) {
            take(SemanticOwner::Entity, entry.second.name, entity.id, entity.fields);
        }
    }
    return out;
}

} // namespace nscad::kernel
