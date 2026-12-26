// Caller-impact probe for ga-bulge-arc: reach unit bulge functions through
// each CALLER row and record whether wave 1 NaN/Inf findings propagate.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/snap_engine.hpp"
#include "internal/refint.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::GripRole;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::SNAP_MIDPOINT;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::StretchResult;
using nscad::kernel::detail::is_hatch_boundary;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

void print_num(double v) {
    if (std::isnan(v)) {
        std::printf("nan");
        return;
    }
    if (std::isinf(v)) {
        std::printf(v > 0.0 ? "+inf" : "-inf");
        return;
    }
    std::printf("%.17g", v);
}

CadEntity open_poly(const std::vector<Point2D>& pts, const std::vector<double>& bulges) {
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = pts;
    e.bulges() = bulges;
    e.is_closed() = false;
    return e;
}

CadEntity closed_poly(const std::vector<Point2D>& pts, const std::vector<double>& bulges) {
    CadEntity e = open_poly(pts, bulges);
    e.is_closed() = true;
    return e;
}

const GripPoint* find_mid(const std::vector<GripPoint>& grips, std::uint32_t sub) {
    for (const GripPoint& g : grips) {
        if (g.role == GripRole::Midpoint && g.sub_index == sub) {
            return &g;
        }
    }
    return nullptr;
}

int finite_pt(const Point2D& p) {
    return (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0;
}

}  // namespace

int main() {
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const double nan_b = vol(std::numeric_limits<double>::quiet_NaN());
    const double pinf_b = vol(std::numeric_limits<double>::infinity());
    const double semi_b = vol(1.0);
    const double zero_b = vol(0.0);

    CadEntity nan_seg = open_poly({p1, p2}, {nan_b, zero_b});
    CadEntity inf_seg = open_poly({p1, p2}, {pinf_b, zero_b});
    CadEntity semi_seg = open_poly({p1, p2}, {semi_b, zero_b});

    const std::vector<GripPoint> g_nan = nscad::kernel::grip_points(nan_seg);
    const std::vector<GripPoint> g_inf = nscad::kernel::grip_points(inf_seg);
    const std::vector<GripPoint> g_semi = nscad::kernel::grip_points(semi_seg);
    const GripPoint* mid_nan = find_mid(g_nan, 0);
    const GripPoint* mid_inf = find_mid(g_inf, 0);
    const GripPoint* mid_semi = find_mid(g_semi, 0);

    SnapEngine snapper(SNAP_MIDPOINT, 10.0);
    const CadEntity* cands_nan[1] = {&nan_seg};
    const CadEntity* cands_inf[1] = {&inf_seg};
    const CadEntity* cands_semi[1] = {&semi_seg};
    const SnapResult s_nan = snapper.snap(pt(1.0, 0.0), std::span<const CadEntity* const>(cands_nan, 1));
    const SnapResult s_inf = snapper.snap(pt(1.0, 0.0), std::span<const CadEntity* const>(cands_inf, 1));
    const SnapResult s_semi = snapper.snap(pt(1.0, -1.0), std::span<const CadEntity* const>(cands_semi, 1));

    std::printf("CELL F05.bulge.C1 caller=grip_points,snap grip_n=%zu grip_midx=", g_nan.size());
    if (mid_nan != nullptr) {
        print_num(mid_nan->position.x);
        std::printf(" grip_midy=");
        print_num(mid_nan->position.y);
        std::printf(" grip_finite=%d", finite_pt(mid_nan->position));
    } else {
        std::printf("none grip_midy=none grip_finite=0");
    }
    std::printf(" snap=%d snap_x=", s_nan.snapped ? 1 : 0);
    print_num(s_nan.point.x);
    std::printf(" snap_y=");
    print_num(s_nan.point.y);
    std::printf(" snap_finite=%d\n", finite_pt(s_nan.point));

    std::printf("CELL F05.bulge.C2 caller=grip_points,snap grip_n=%zu grip_midx=", g_inf.size());
    if (mid_inf != nullptr) {
        print_num(mid_inf->position.x);
        std::printf(" grip_midy=");
        print_num(mid_inf->position.y);
        std::printf(" grip_finite=%d", finite_pt(mid_inf->position));
    } else {
        std::printf("none grip_midy=none grip_finite=0");
    }
    std::printf(" snap=%d snap_x=", s_inf.snapped ? 1 : 0);
    print_num(s_inf.point.x);
    std::printf(" snap_y=");
    print_num(s_inf.point.y);
    std::printf(" snap_finite=%d\n", finite_pt(s_inf.point));

    std::printf("GRIP semi_n=%zu semi_midx=", g_semi.size());
    if (mid_semi != nullptr) {
        print_num(mid_semi->position.x);
        std::printf(" semi_midy=");
        print_num(mid_semi->position.y);
    } else {
        std::printf("none semi_midy=none");
    }
    std::printf(" snap_semi=%d snap_semi_y=", s_semi.snapped ? 1 : 0);
    print_num(s_semi.point.y);
    std::printf("\n");

    const CadEntity hatch_arc = closed_poly({p1, p2}, {semi_b, semi_b});
    const CadEntity hatch_nan = closed_poly({p1, p2}, {nan_b, nan_b});
    const CadEntity hatch_inf = closed_poly({p1, p2}, {pinf_b, pinf_b});
    const CadEntity hatch_sq = closed_poly({pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)},
                                           {zero_b, zero_b, zero_b, zero_b});
    std::printf("HATCH arc=%d nan=%d inf=%d square=%d kind_nan=%d kind_arc=%d\n",
                is_hatch_boundary(hatch_arc) ? 1 : 0, is_hatch_boundary(hatch_nan) ? 1 : 0,
                is_hatch_boundary(hatch_inf) ? 1 : 0, is_hatch_boundary(hatch_sq) ? 1 : 0,
                static_cast<int>(Geometry::bulge_kind(p1, p2, nan_b)),
                static_cast<int>(Geometry::bulge_kind(p1, p2, semi_b)));

    const std::vector<Point2D> tess_nan = Geometry::tessellate_bulge(p1, p2, nan_b);
    const std::vector<Point2D> tess_inf = Geometry::tessellate_bulge(p1, p2, pinf_b);
    const std::vector<Point2D> tess_semi = Geometry::tessellate_bulge(p1, p2, semi_b);
    std::printf("TESSB nan_n=%zu nan_x1=", tess_nan.size());
    if (tess_nan.size() >= 2) {
        print_num(tess_nan[1].x);
    } else {
        std::printf("none");
    }
    std::printf(" inf_n=%zu semi_n=%zu\n", tess_inf.size(), tess_semi.size());

    const Bounds2D box_nan = Geometry::arc_segment_bounds(p1, p2, nan_b);
    const Bounds2D box_inf = Geometry::arc_segment_bounds(p1, p2, pinf_b);
    const Bounds2D box_semi = Geometry::arc_segment_bounds(p1, p2, semi_b);
    BulgeArc seed;
    seed.radius = 7.0;
    const bool arc_nan = Geometry::bulge_arc(p1, p2, nan_b, seed);
    std::printf("BOUNDS nan_empty=%d nan_miny=", box_nan.is_empty() ? 1 : 0);
    print_num(box_nan.min_pt.y);
    std::printf(" nan_maxy=");
    print_num(box_nan.max_pt.y);
    std::printf(" inf_empty=%d inf_miny=", box_inf.is_empty() ? 1 : 0);
    print_num(box_inf.min_pt.y);
    std::printf(" semi_miny=");
    print_num(box_semi.min_pt.y);
    std::printf(" arc_nan=%d seed_r=", arc_nan ? 1 : 0);
    print_num(seed.radius);
    std::printf("\n");

    const std::vector<Point2D> sq = {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const std::vector<double> semi_ring = {semi_b, zero_b, zero_b, zero_b};
    const std::vector<double> excess = {semi_b, zero_b, zero_b, zero_b, nan_b};
    const std::vector<double> nan_open = {nan_b};
    const std::vector<Point2D> poly_nan =
        Geometry::tessellate_polyline(std::span<const Point2D>(sq.data(), 2), nan_open, false);
    const std::vector<Point2D> poly_semi = Geometry::tessellate_polyline(sq, semi_ring, true);
    const std::vector<Point2D> poly_excess = Geometry::tessellate_polyline(sq, excess, true);
    const int is_arc_nan = Geometry::is_arc_bulge(p1, p2, nan_b) ? 1 : 0;
    const int is_arc_semi = Geometry::is_arc_bulge(p1, p2, semi_b) ? 1 : 0;
    std::printf("POLYL nan_n=%zu semi_n=%zu excess_n=%zu is_arc_nan=%d is_arc_semi=%d\n", poly_nan.size(),
                poly_semi.size(), poly_excess.size(), is_arc_nan, is_arc_semi);

    CadDatabase db;
    const std::uint64_t nan_id = db.add_polyline({p1, p2}, {nan_b, zero_b}, false);
    const KernelError nan_err = db.last_error();
    const std::uint64_t inf_id = db.add_polyline({p1, p2}, {pinf_b, zero_b}, false);
    const KernelError inf_err = db.last_error();
    const std::uint64_t ok_id = db.add_polyline({p1, p2}, {semi_b, zero_b}, false);
    const KernelError ok_err = db.last_error();
    const std::uint64_t short_id = db.add_polyline({pt(0.0, 0.0), pt(1.0e-7, 0.0)}, {semi_b, zero_b}, false);
    const KernelError short_err = db.last_error();

    bool upd_nan = false;
    KernelError upd_err = KernelError::None;
    if (ok_id != 0) {
        CadEntity mutated = *db.get_entity(ok_id);
        mutated.bulges()[0] = nan_b;
        upd_nan = db.update_entity(mutated);
        upd_err = db.last_error();
    }

    StretchResult stretch_ok = StretchResult::NoEntity;
    StretchResult stretch_nan_store = StretchResult::NoEntity;
    Point2D stored_mid{0.0, 0.0};
    int stored_found = 0;
    if (ok_id != 0) {
        const CadEntity* stored = db.get_entity(ok_id);
        if (stored != nullptr) {
            const std::vector<GripPoint> grips = nscad::kernel::grip_points(*stored);
            const GripPoint* mid = find_mid(grips, 0);
            if (mid != nullptr) {
                stored_mid = mid->position;
                stored_found = 1;
                stretch_ok = db.stretch_grip(ok_id, *mid, pt(1.0, -1.0));
            }
        }
    }
    if (nan_id != 0) {
        stretch_nan_store = StretchResult::Ok;
    }

    const std::uint64_t line_id = db.add_polyline({pt(1.0, -2.0), pt(1.0, 2.0)}, false);
    bool trimmed = false;
    KernelError trim_err = KernelError::None;
    std::size_t after_n = 0;
    if (ok_id != 0 && line_id != 0) {
        trimmed = db.trim_entity(ok_id, {line_id}, pt(0.2, -0.2));
        trim_err = db.last_error();
        const CadEntity* after = db.get_entity(ok_id);
        if (after != nullptr) {
            after_n = after->points().size();
        }
    }
    const std::uint64_t nan_trim_id = db.add_polyline({p1, p2}, {nan_b, zero_b}, false);

    std::printf("DB nan_id=%llu nan_err=%d inf_id=%llu inf_err=%d ok_id_nonzero=%d ok_err=%d short_id=%llu short_err=%d\n",
                static_cast<unsigned long long>(nan_id), static_cast<int>(nan_err),
                static_cast<unsigned long long>(inf_id), static_cast<int>(inf_err), ok_id != 0 ? 1 : 0,
                static_cast<int>(ok_err), static_cast<unsigned long long>(short_id), static_cast<int>(short_err));
    std::printf("UPD nan_ok=%d upd_err=%d stored_found=%d stored_midx=", upd_nan ? 1 : 0, static_cast<int>(upd_err),
                stored_found);
    print_num(stored_mid.x);
    std::printf(" stored_midy=");
    print_num(stored_mid.y);
    std::printf(" stretch_ok=%d stretch_nan_store=%d\n", static_cast<int>(stretch_ok),
                static_cast<int>(stretch_nan_store));
    std::printf("TRIM line_nonzero=%d trimmed=%d trim_err=%d after_n=%zu nan_trim_id=%llu\n",
                line_id != 0 ? 1 : 0, trimmed ? 1 : 0, static_cast<int>(trim_err), after_n,
                static_cast<unsigned long long>(nan_trim_id));

    g_sink += stored_mid.x + s_nan.point.x + box_semi.min_pt.y;
    std::printf("SINK ");
    print_num(g_sink);
    std::printf("\n");
    return 0;
}
