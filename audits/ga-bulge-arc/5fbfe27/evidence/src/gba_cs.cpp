// Copy-sweep probe for ga-bulge-arc: measure each sweep candidate on the
// wave-1 NaN-bulge, Inf-bulge, overflow and span-loop inputs.
#include "nscad/database.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"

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
using nscad::kernel::Dimension;
using nscad::kernel::DimensionGeometry;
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

const GripPoint* find_mid(const std::vector<GripPoint>& grips, std::uint32_t sub) {
    for (const GripPoint& g : grips) {
        if (g.role == GripRole::Midpoint && g.sub_index == sub) {
            return &g;
        }
    }
    return nullptr;
}

}  // namespace

int main() {
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const double nan_b = vol(std::numeric_limits<double>::quiet_NaN());
    const double pinf_b = vol(std::numeric_limits<double>::infinity());
    const double dmax = vol(std::numeric_limits<double>::max());

    // Unit functions and same-file bulge_arc consumers on NaN / +Inf bulge.
    {
        BulgeArc arc;
        const bool hit_nan = Geometry::bulge_arc(p1, p2, nan_b, arc);
        const bool hit_inf = Geometry::bulge_arc(p1, p2, pinf_b, arc);
        const Point2D mid_nan = Geometry::bulge_midpoint(p1, p2, nan_b);
        const Point2D mid_inf = Geometry::bulge_midpoint(p1, p2, pinf_b);
        const double len_nan = Geometry::bulge_segment_length(p1, p2, nan_b);
        const double len_inf = Geometry::bulge_segment_length(p1, p2, pinf_b);
        const double area_nan = Geometry::bulge_segment_area(p1, p2, nan_b);
        const double area_inf = Geometry::bulge_segment_area(p1, p2, pinf_b);
        const double area_nan_p = Geometry::bulge_segment_area(pt(std::numeric_limits<double>::quiet_NaN(), 0.0), p2, 1.0);
        const double area_dmax = Geometry::bulge_segment_area(pt(dmax, 0.0), p2, 1.0);
        Point2D c{};
        double r = 7.0;
        double sa = 0.25;
        double ea = 0.75;
        const bool to_nan = Geometry::bulge_to_arc(p1, p2, nan_b, c, r, sa, ea);
        const Bounds2D box_nan = Geometry::arc_segment_bounds(p1, p2, nan_b);
        const Bounds2D box_semi = Geometry::arc_segment_bounds(p1, p2, vol(1.0));
        const std::vector<Point2D> tess_nan = Geometry::tessellate_bulge(p1, p2, nan_b);
        const std::vector<Point2D> tess_semi = Geometry::tessellate_bulge(p1, p2, vol(1.0));
        std::printf("UNIT nan_kind=%d nan_arc=%d inf_arc=%d mid_nan_x=",
                    static_cast<int>(Geometry::bulge_kind(p1, p2, nan_b)), hit_nan ? 1 : 0, hit_inf ? 1 : 0);
        print_num(mid_nan.x);
        std::printf(" mid_nan_y=");
        print_num(mid_nan.y);
        std::printf(" mid_nan_finite=%d mid_inf_x=", (std::isfinite(mid_nan.x) && std::isfinite(mid_nan.y)) ? 1 : 0);
        print_num(mid_inf.x);
        std::printf(" mid_inf_finite=%d len_nan=", (std::isfinite(mid_inf.x) && std::isfinite(mid_inf.y)) ? 1 : 0);
        print_num(len_nan);
        std::printf(" len_inf=");
        print_num(len_inf);
        std::printf(" area_nan=");
        print_num(area_nan);
        std::printf(" area_inf=");
        print_num(area_inf);
        std::printf(" area_nan_p=");
        print_num(area_nan_p);
        std::printf(" area_dmax=");
        print_num(area_dmax);
        std::printf(" to_nan=%d to_r=", to_nan ? 1 : 0);
        print_num(r);
        std::printf(" box_nan_empty=%d box_nan_minx=", box_nan.is_empty() ? 1 : 0);
        print_num(box_nan.min_pt.x);
        std::printf(" box_nan_maxx=");
        print_num(box_nan.max_pt.x);
        std::printf(" box_nan_miny=");
        print_num(box_nan.min_pt.y);
        std::printf(" box_nan_maxy=");
        print_num(box_nan.max_pt.y);
        std::printf(" box_semi_miny=");
        print_num(box_semi.min_pt.y);
        std::printf(" tess_nan_n=%zu tess_nan_x1=", tess_nan.size());
        if (tess_nan.size() >= 2) {
            print_num(tess_nan[1].x);
        } else {
            std::printf("none");
        }
        std::printf(" tess_semi_n=%zu\n", tess_semi.size());
        g_sink += mid_nan.x + len_nan + area_nan;
    }

    // Ring area: NaN bulge, one-point NaN, excess NaN, DBL_MAX vertex.
    {
        const std::vector<Point2D> sq = {pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
        const std::vector<double> zero = {0.0, 0.0, 0.0, 0.0};
        const std::vector<double> nanb = {nan_b, 0.0, 0.0, 0.0};
        const std::vector<double> semi = {1.0, 0.0, 0.0, 0.0};
        const std::vector<double> excess = {1.0, 0.0, 0.0, 0.0, nan_b};
        const std::vector<Point2D> one_nan = {pt(std::numeric_limits<double>::quiet_NaN(), 0.0)};
        const std::vector<double> one_b = {0.0};
        const std::vector<Point2D> dmax_sq = {pt(dmax, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
        const double ring_zero = Geometry::bulge_ring_signed_area(sq, zero);
        const double ring_nan = Geometry::bulge_ring_signed_area(sq, nanb);
        const double ring_semi = Geometry::bulge_ring_signed_area(sq, semi);
        const double ring_excess = Geometry::bulge_ring_signed_area(sq, excess);
        const double ring_one = Geometry::bulge_ring_signed_area(one_nan, one_b);
        const double signed_one = Geometry::signed_area(one_nan);
        const double ring_dmax = Geometry::bulge_ring_signed_area(dmax_sq, zero);
        const std::vector<Point2D> poly_nan =
            Geometry::tessellate_polyline(std::span<const Point2D>(sq.data(), 2), std::span<const double>(&nan_b, 1), false);
        const std::vector<Point2D> poly_excess =
            Geometry::tessellate_polyline(sq, excess, true);
        const std::vector<Point2D> poly_semi = Geometry::tessellate_polyline(sq, semi, true);
        std::printf("RING zero=");
        print_num(ring_zero);
        std::printf(" nan=");
        print_num(ring_nan);
        std::printf(" semi=");
        print_num(ring_semi);
        std::printf(" excess=");
        print_num(ring_excess);
        std::printf(" one_nan=");
        print_num(ring_one);
        std::printf(" signed_one=");
        print_num(signed_one);
        std::printf(" dmax=");
        print_num(ring_dmax);
        std::printf(" poly_nan_n=%zu poly_excess_n=%zu poly_semi_n=%zu\n", poly_nan.size(), poly_excess.size(),
                    poly_semi.size());
        g_sink += ring_nan + ring_excess;
    }

    // Callers: grip_points, snap, bounds, stretch_grip on an in-memory NaN bulge.
    {
        CadEntity nan_seg = open_poly({p1, p2}, {nan_b});
        CadEntity semi_seg = open_poly({p1, p2}, {vol(1.0)});
        const std::vector<GripPoint> g_nan = nscad::kernel::grip_points(nan_seg);
        const std::vector<GripPoint> g_semi = nscad::kernel::grip_points(semi_seg);
        const GripPoint* mid_nan = find_mid(g_nan, 0);
        const GripPoint* mid_semi = find_mid(g_semi, 0);
        SnapEngine snapper(SNAP_MIDPOINT, 10.0);
        const CadEntity* cands_nan[1] = {&nan_seg};
        const CadEntity* cands_semi[1] = {&semi_seg};
        const SnapResult s_nan = snapper.snap(pt(1.0, 0.0), std::span<const CadEntity* const>(cands_nan, 1));
        const SnapResult s_semi = snapper.snap(pt(1.0, -1.0), std::span<const CadEntity* const>(cands_semi, 1));
        const Bounds2D b_nan = nan_seg.bounds();
        const Bounds2D b_semi = semi_seg.bounds();
        std::printf("CALL grip_nan_n=%zu grip_nan_midx=", g_nan.size());
        if (mid_nan != nullptr) {
            print_num(mid_nan->position.x);
            std::printf(" grip_nan_midy=");
            print_num(mid_nan->position.y);
            std::printf(" grip_nan_finite=%d",
                        (std::isfinite(mid_nan->position.x) && std::isfinite(mid_nan->position.y)) ? 1 : 0);
        } else {
            std::printf("none grip_nan_midy=none grip_nan_finite=0");
        }
        std::printf(" grip_semi_midy=");
        if (mid_semi != nullptr) {
            print_num(mid_semi->position.y);
        } else {
            std::printf("none");
        }
        std::printf(" snap_nan=%d snap_nan_x=", s_nan.snapped ? 1 : 0);
        print_num(s_nan.point.x);
        std::printf(" snap_nan_y=");
        print_num(s_nan.point.y);
        std::printf(" snap_semi=%d snap_semi_y=", s_semi.snapped ? 1 : 0);
        print_num(s_semi.point.y);
        std::printf(" bounds_nan_empty=%d bounds_nan_miny=", b_nan.is_empty() ? 1 : 0);
        print_num(b_nan.min_pt.y);
        std::printf(" bounds_nan_maxy=");
        print_num(b_nan.max_pt.y);
        std::printf(" bounds_semi_miny=");
        print_num(b_semi.min_pt.y);
        std::printf("\n");
        g_sink += s_nan.point.x;
    }

    // Database gates and stretch_grip / trim_entity on stored geometry.
    {
        CadDatabase db;
        const std::uint64_t nan_id =
            db.add_polyline({p1, p2}, {nan_b}, false);
        const KernelError nan_err = db.last_error();
        const std::uint64_t ok_id = db.add_polyline({p1, p2}, {vol(1.0)}, false);
        StretchResult stretch = StretchResult::NoEntity;
        if (ok_id != 0) {
            const CadEntity* stored = db.get_entity(ok_id);
            if (stored != nullptr) {
                const std::vector<GripPoint> grips = nscad::kernel::grip_points(*stored);
                const GripPoint* mid = find_mid(grips, 0);
                if (mid != nullptr) {
                    stretch = db.stretch_grip(ok_id, *mid, pt(1.0, -1.0));
                }
            }
        }
        const std::uint64_t line_id = db.add_polyline({pt(1.0, -2.0), pt(1.0, 2.0)}, false);
        bool trimmed = false;
        if (ok_id != 0 && line_id != 0) {
            trimmed = db.trim_entity(ok_id, {line_id}, pt(0.2, -0.2));
        }
        const double deg = Geometry::rad_to_deg(vol(nscad::kernel::PI));
        const DimensionGeometry diam = Dimension::calculate_diameter(p1, p2);
        std::printf("DB nan_id=%llu nan_err=%d ok_id_nonzero=%d stretch=%d trim=%d trim_err=%d rad_to_deg=",
                    static_cast<unsigned long long>(nan_id), static_cast<int>(nan_err), ok_id != 0 ? 1 : 0,
                    static_cast<int>(stretch), trimmed ? 1 : 0, static_cast<int>(db.last_error()));
        print_num(deg);
        std::printf(" diam_err=%d diam_len=", static_cast<int>(diam.error));
        print_num(diam.measured_length);
        std::printf(" diam_tx=");
        print_num(diam.text_position.x);
        std::printf(" diam_ty=");
        print_num(diam.text_position.y);
        std::printf("\n");
        g_sink += deg;
    }

    // chord_frame is observed through a successful bulge_arc midpoint.
    {
        BulgeArc arc;
        const bool hit = Geometry::bulge_arc(p1, p2, vol(1.0), arc);
        std::printf("FRAME hit=%d mid_x=", hit ? 1 : 0);
        print_num(arc.midpoint.x);
        std::printf(" mid_y=");
        print_num(arc.midpoint.y);
        std::printf(" chord_mid_x=");
        print_num(((p1 + p2) * 0.5).x);
        std::printf("\n");
    }

    std::printf("SINK ");
    print_num(g_sink);
    std::printf("\n");
    return 0;
}
