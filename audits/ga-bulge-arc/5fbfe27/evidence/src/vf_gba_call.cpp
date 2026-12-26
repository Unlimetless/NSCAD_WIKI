// Verifier caller probe for ga-bulge-arc: reaches the unit through grip_points,
// snap, arc_segment_bounds, CadEntity::bounds, tessellate_bulge and
// tessellate_polyline on in-memory polylines with a non-finite bulge.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/snap_engine.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::GripRole;
using nscad::kernel::Point2D;
using nscad::kernel::SNAP_MIDPOINT;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;

namespace {

volatile double g_acc = 0.0;

double hold(double v) {
    volatile double t = v;
    return t;
}

Point2D P(double x, double y) { return Point2D{hold(x), hold(y)}; }

void put(double v) {
    if (std::isnan(v)) {
        std::printf("nan");
    } else if (std::isinf(v)) {
        std::printf(v > 0.0 ? "+inf" : "-inf");
    } else {
        std::printf("%.17g", v);
    }
}

void kv(const char* k, double v) {
    std::printf(" %s=", k);
    put(v);
}

void ki(const char* k, int v) { std::printf(" %s=%d", k, v); }

CadEntity make_poly(const std::vector<Point2D>& pts, const std::vector<double>& bulges, bool closed) {
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = pts;
    e.bulges() = bulges;
    e.is_closed() = closed;
    return e;
}

bool mid_grip(const std::vector<GripPoint>& grips, std::uint32_t sub, Point2D& out) {
    for (const GripPoint& g : grips) {
        if (g.role == GripRole::Midpoint && g.sub_index == sub) {
            out = g.position;
            return true;
        }
    }
    return false;
}

}  // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const Point2D o = P(0.0, 0.0);
    const Point2D two = P(2.0, 0.0);
    const std::vector<Point2D> chord{o, two};

    const double bulges[3] = {qnan, pinf, 1.0};
    const char* names[3] = {"nan", "inf", "semi"};
    CadDatabase db;

    for (int k = 0; k < 3; ++k) {
        const std::vector<double> b{bulges[k], 0.0};
        const CadEntity e = make_poly(chord, b, false);
        const std::vector<GripPoint> grips = nscad::kernel::grip_points(e);
        Point2D mid{0.0, 0.0};
        const bool found = mid_grip(grips, 0, mid);
        SnapEngine engine(SNAP_MIDPOINT, 10.0);
        const CadEntity* cands[1] = {&e};
        const SnapResult sr = engine.snap(P(1.0, 0.0), std::span<const CadEntity* const>(cands, 1));
        const Bounds2D box = Geometry::arc_segment_bounds(o, two, bulges[k]);
        const Bounds2D ent_box = e.bounds(&db);
        const std::vector<Point2D> tess = Geometry::tessellate_bulge(o, two, bulges[k]);

        std::printf("CALL %s", names[k]);
        ki("grip_n", static_cast<int>(grips.size()));
        ki("grip_found", found ? 1 : 0);
        kv("grip_mid_x", mid.x);
        kv("grip_mid_y", mid.y);
        ki("snap", sr.snapped ? 1 : 0);
        kv("snap_x", sr.point.x);
        kv("snap_y", sr.point.y);
        ki("box_empty", box.is_empty() ? 1 : 0);
        kv("box_min_x", box.min_pt.x);
        kv("box_min_y", box.min_pt.y);
        kv("box_max_x", box.max_pt.x);
        kv("box_max_y", box.max_pt.y);
        ki("ent_box_empty", ent_box.is_empty() ? 1 : 0);
        kv("ent_box_min_y", ent_box.min_pt.y);
        kv("ent_box_max_y", ent_box.max_pt.y);
        ki("tess_n", static_cast<int>(tess.size()));
        g_acc += mid.x + sr.point.x + box.min_pt.y + ent_box.min_pt.y;
        std::printf("\n");
    }

    // tessellate_polyline: closed square with one semicircle, with and without
    // an excess non-finite bulge, and the open two-point span with a NaN bulge.
    {
        const std::vector<Point2D> square{P(0.0, 0.0), P(2.0, 0.0), P(2.0, 2.0), P(0.0, 2.0)};
        const std::vector<double> semi{1.0, 0.0, 0.0, 0.0};
        const std::vector<double> semi_excess_nan{1.0, 0.0, 0.0, 0.0, qnan};
        const std::vector<double> semi_excess_inf{1.0, 0.0, 0.0, 0.0, pinf};
        const std::vector<double> open_nan{qnan};
        const std::vector<Point2D> p_semi = Geometry::tessellate_polyline(square, semi, true);
        const std::vector<Point2D> p_nan = Geometry::tessellate_polyline(square, semi_excess_nan, true);
        const std::vector<Point2D> p_inf = Geometry::tessellate_polyline(square, semi_excess_inf, true);
        const std::vector<Point2D> p_open = Geometry::tessellate_polyline(chord, open_nan, false);
        std::printf("POLY");
        ki("semi_n", static_cast<int>(p_semi.size()));
        ki("excess_nan_n", static_cast<int>(p_nan.size()));
        ki("excess_inf_n", static_cast<int>(p_inf.size()));
        ki("open_nan_n", static_cast<int>(p_open.size()));
        ki("semi_arc", Geometry::is_arc_bulge(o, two, hold(1.0)) ? 1 : 0);
        ki("nan_arc", Geometry::is_arc_bulge(o, two, hold(qnan)) ? 1 : 0);
        g_acc += static_cast<double>(p_semi.size());
        std::printf("\n");
    }

    // The stored path: a NaN bulge cannot be stored.
    {
        const std::uint64_t nan_id = db.add_polyline(chord, {qnan, 0.0}, false);
        const int nan_err = static_cast<int>(db.last_error());
        const std::uint64_t ok_id = db.add_polyline(chord, {1.0, 0.0}, false);
        const int ok_err = static_cast<int>(db.last_error());
        std::printf("DB");
        ki("nan_id_zero", nan_id == 0 ? 1 : 0);
        ki("nan_err", nan_err);
        ki("ok_id_nonzero", ok_id != 0 ? 1 : 0);
        ki("ok_err", ok_err);
        std::printf("\n");
    }

    std::printf("SINK ");
    put(g_acc);
    std::printf("\n");
    return 0;
}
