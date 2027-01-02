// CurveBoolean.cpp - public line+arc boolean consumers of the shared motor.
#include "nscad/polygon_boolean.hpp"
#include "nscad/precision.hpp"
#include "internal/arrangement.hpp"
#include "internal/curve_query.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/work_budget.hpp"

#include <cstddef>
#include <vector>

namespace nscad::kernel {

namespace {

bool ring_is_straight(const BulgeRing& ring) noexcept {
    return arrangement::rings_are_straight({ring});
}

bool region_is_straight(const CurveRegion& region) noexcept {
    if (!ring_is_straight(region.outer)) {
        return false;
    }
    for (const BulgeRing& hole : region.holes) {
        if (!ring_is_straight(hole)) {
            return false;
        }
    }
    return true;
}

BulgeRing ring_from_polygon(const std::vector<Point2D>& loop) {
    BulgeRing ring;
    ring.vertices = loop;
    return ring;
}

CurveRegion region_from_chord(const Region& src) {
    CurveRegion out;
    out.outer = ring_from_polygon(src.outer.vertices);
    out.holes.reserve(src.holes.size());
    for (const Polygon2D& hole : src.holes) {
        out.holes.push_back(ring_from_polygon(hole.vertices));
    }
    return out;
}

Region chord_region(const CurveRegion& src) {
    Region out;
    out.outer = Polygon2D(src.outer.vertices);
    out.holes.reserve(src.holes.size());
    for (const BulgeRing& hole : src.holes) {
        out.holes.emplace_back(hole.vertices);
    }
    return out;
}

CurveBoolResult from_polygon_boolean(const BulgeRing& subject, const BulgeRing& clip,
                                     PolygonBoolOp op) {
    const PolyBoolResult pb = polygon_boolean(subject.vertices, clip.vertices, op);
    CurveBoolResult out;
    out.error = pb.error;
    if (pb.error != KernelError::None) {
        return out;
    }
    out.loops.reserve(pb.polygons.size());
    for (const auto& loop : pb.polygons) {
        out.loops.push_back(ring_from_polygon(loop));
    }
    out.shapes.reserve(pb.shapes.size());
    for (const Region& shape : pb.shapes) {
        out.shapes.push_back(region_from_chord(shape));
    }
    return out;
}

CurveBoolResult from_region_boolean(const CurveRegion& a, const CurveRegion& b, PolygonBoolOp op) {
    const RegionBoolResult rb = region_boolean(chord_region(a), chord_region(b), op);
    CurveBoolResult out;
    out.error = rb.error;
    if (rb.error != KernelError::None) {
        return out;
    }
    out.shapes.reserve(rb.shapes.size());
    for (const Region& shape : rb.shapes) {
        CurveRegion curve = region_from_chord(shape);
        out.loops.push_back(curve.outer);
        for (const BulgeRing& hole : curve.holes) {
            out.loops.push_back(hole);
        }
        out.shapes.push_back(std::move(curve));
    }
    return out;
}

bool point_in_curve_ring(const Point2D& p, const BulgeRing& ring) noexcept {
    return arrangement::winding_on_curve_ray(p, ring) != 0;
}

bool point_in_curve_region(const Point2D& p, const CurveRegion& region) noexcept {
    if (!point_in_curve_ring(p, region.outer)) {
        return false;
    }
    for (const BulgeRing& hole : region.holes) {
        if (point_in_curve_ring(p, hole)) {
            return false;
        }
    }
    return true;
}

bool apply_op(PolygonBoolOp op, bool a, bool b) noexcept {
    switch (op) {
    case PolygonBoolOp::Union:
        return a || b;
    case PolygonBoolOp::Intersection:
        return a && b;
    case PolygonBoolOp::Difference:
        return a && !b;
    case PolygonBoolOp::Xor:
        return a != b;
    }
    return false;
}

struct CurveRegionCtx {
    const CurveRegion* a = nullptr;
    const CurveRegion* b = nullptr;
    PolygonBoolOp op = PolygonBoolOp::Union;
};

bool curve_region_material(void* ctx, const Point2D& sample) {
    const auto* c = static_cast<const CurveRegionCtx*>(ctx);
    return apply_op(c->op, point_in_curve_region(sample, *c->a), point_in_curve_region(sample, *c->b));
}

bool hole_inside_outer(const BulgeRing& outer, const BulgeRing& hole) noexcept {
    Point2D sample{};
    if (!detail::curve_ring_interior_sample(hole, sample)) {
        return false;
    }
    return point_in_curve_ring(sample, outer);
}

CurveBoolResult nest_curve_loops(std::vector<BulgeRing> loops, KernelError& error) {
    CurveBoolResult out;
    std::vector<BulgeRing> outers;
    std::vector<BulgeRing> holes;
    for (BulgeRing& loop : loops) {
        const double area = Geometry::bulge_ring_signed_area(loop.vertices, loop.bulges);
        if (!std::isfinite(area)) {
            error = KernelError::BooleanTopologyError;
            return out;
        }
        if (area > 0.0) {
            outers.push_back(std::move(loop));
        } else if (area < 0.0) {
            holes.push_back(std::move(loop));
        }
    }
    if (outers.empty()) {
        if (!holes.empty()) {
            error = KernelError::BooleanTopologyError;
        }
        return out;
    }
    out.shapes.resize(outers.size());
    for (std::size_t i = 0; i < outers.size(); ++i) {
        out.shapes[i].outer = std::move(outers[i]);
        out.loops.push_back(out.shapes[i].outer);
    }
    for (BulgeRing& hole : holes) {
        std::size_t best = out.shapes.size();
        double best_area = 0.0;
        for (std::size_t i = 0; i < out.shapes.size(); ++i) {
            if (!hole_inside_outer(out.shapes[i].outer, hole)) {
                if (detail::budget_exceeded()) {
                    error = KernelError::WorkBudgetExceeded;
                    out.shapes.clear();
                    out.loops.clear();
                    return out;
                }
                continue;
            }
            const double area =
                Geometry::bulge_ring_signed_area(out.shapes[i].outer.vertices, out.shapes[i].outer.bulges);
            if (best == out.shapes.size() || area < best_area) {
                best = i;
                best_area = area;
            }
        }
        if (best == out.shapes.size()) {
            error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                              : KernelError::BooleanTopologyError;
            out.shapes.clear();
            out.loops.clear();
            return out;
        }
        out.loops.push_back(hole);
        out.shapes[best].holes.push_back(std::move(hole));
    }
    error = KernelError::None;
    return out;
}

CurveBoolResult arrange_curve_region_boolean(const CurveRegion& a, const CurveRegion& b,
                                             PolygonBoolOp op) {
    CurveBoolResult out;
    std::vector<BulgeRing> rings;
    rings.push_back(a.outer);
    rings.insert(rings.end(), a.holes.begin(), a.holes.end());
    rings.push_back(b.outer);
    rings.insert(rings.end(), b.holes.begin(), b.holes.end());
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves(rings, policy);
    if (g.error != KernelError::None) {
        out.error = g.error;
        return out;
    }
    std::vector<arrangement::Half> halves;
    std::vector<double> half_bulge;
    if (!arrangement::build_curve_halves(g, halves, half_bulge)) {
        out.error = KernelError::BooleanTopologyError;
        return out;
    }
    CurveRegionCtx ctx{&a, &b, op};
    std::vector<char> keep;
    if (!arrangement::classify_curve_faces(g, halves, half_bulge, curve_region_material, &ctx, keep)) {
        out.error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                              : KernelError::BooleanTopologyError;
        return out;
    }
    std::vector<BulgeRing> loops;
    KernelError error = KernelError::None;
    if (!arrangement::trace_curve_loops(g, halves, half_bulge, keep, loops, error)) {
        out.error = error != KernelError::None ? error : KernelError::BooleanTopologyError;
        return out;
    }
    if (loops.empty()) {
        out.error = KernelError::None;
        return out;
    }
    out = nest_curve_loops(std::move(loops), error);
    out.error = error;
    if (error != KernelError::None) {
        out.loops.clear();
        out.shapes.clear();
    }
    return out;
}

KernelError validate_curve_ring(const BulgeRing& ring) noexcept {
    const KernelError err = detail::curve_ring_error(ring);
    if (err != KernelError::None) {
        return err;
    }
    if (detail::curve_ring_self_intersects(ring)) {
        return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                         : KernelError::SelfIntersectingPolygon;
    }
    return KernelError::None;
}

KernelError validate_curve_region(const CurveRegion& region) noexcept {
    const KernelError err = detail::curve_region_error(region);
    if (err != KernelError::None) {
        return err;
    }
    if (const KernelError ring_err = validate_curve_ring(region.outer); ring_err != KernelError::None) {
        return ring_err;
    }
    for (std::size_t i = 0; i < region.holes.size(); ++i) {
        const BulgeRing& hole = region.holes[i];
        if (const KernelError hole_err = validate_curve_ring(hole); hole_err != KernelError::None) {
            return hole_err;
        }
        if (!detail::curve_hole_strictly_inside(hole, region.outer)) {
            return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                             : KernelError::BooleanTopologyError;
        }
        for (std::size_t j = i + 1; j < region.holes.size(); ++j) {
            if (detail::curve_holes_conflict(hole, region.holes[j])) {
                return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                 : KernelError::BooleanTopologyError;
            }
        }
    }
    return KernelError::None;
}

CurveBoolResult from_arranged_two_ring(const BulgeRing& subject, const BulgeRing& clip,
                                       PolygonBoolOp op) {
    const arrangement::CurveBoolResult arranged =
        arrangement::curve_boolean_arranged(subject, clip, op);
    CurveBoolResult out;
    out.error = arranged.error;
    if (arranged.error != KernelError::None) {
        return out;
    }
    if (arranged.loops.empty()) {
        return out;
    }
    KernelError error = KernelError::None;
    out = nest_curve_loops(arranged.loops, error);
    out.error = error;
    if (error != KernelError::None) {
        out.loops.clear();
        out.shapes.clear();
    }
    return out;
}

}  // namespace

CurveBoolResult curve_boolean(const BulgeRing& subject, const BulgeRing& clip,
                              PolygonBoolOp op) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    CurveBoolResult out;
    if (const KernelError err = validate_curve_ring(subject); err != KernelError::None) {
        out.error = err;
        return out;
    }
    if (const KernelError err = validate_curve_ring(clip); err != KernelError::None) {
        out.error = err;
        return out;
    }
    if (ring_is_straight(subject) && ring_is_straight(clip)) {
        return from_polygon_boolean(subject, clip, op);
    }
    return from_arranged_two_ring(subject, clip, op);
}

CurveBoolResult region_boolean(const CurveRegion& a, const CurveRegion& b,
                               PolygonBoolOp op) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    CurveBoolResult out;
    if (const KernelError err = validate_curve_region(a); err != KernelError::None) {
        out.error = err;
        return out;
    }
    if (const KernelError err = validate_curve_region(b); err != KernelError::None) {
        out.error = err;
        return out;
    }
    if (region_is_straight(a) && region_is_straight(b)) {
        return from_region_boolean(a, b, op);
    }
    if (a.holes.empty() && b.holes.empty()) {
        return curve_boolean(a.outer, b.outer, op);
    }
    return arrange_curve_region_boolean(a, b, op);
}

}  // namespace nscad::kernel
