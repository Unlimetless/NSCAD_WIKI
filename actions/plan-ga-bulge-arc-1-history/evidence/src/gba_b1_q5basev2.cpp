// Shared driver for base and Q5-tree measurements of ga-bulge-arc batch 1.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/snap_engine.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();
const double kNInf = -std::numeric_limits<double>::infinity();
const double kDmax = std::numeric_limits<double>::max();

void print_pt(const char* tag, const Point2D& p) {
    std::printf("%s x=%.17g y=%.17g nanx=%d nany=%d infx=%d infy=%d\n",
                tag, p.x, p.y,
                std::isnan(p.x) ? 1 : 0, std::isnan(p.y) ? 1 : 0,
                std::isinf(p.x) ? 1 : 0, std::isinf(p.y) ? 1 : 0);
}

void print_len(const char* tag, double v) {
    std::printf("%s v=%.17g nan=%d inf=%d\n",
                tag, v, std::isnan(v) ? 1 : 0, std::isinf(v) ? 1 : 0);
}

void print_kind(const char* tag, const Point2D& a, const Point2D& b, double bulge) {
    const BulgeKind k = Geometry::bulge_kind(a, b, bulge);
    const int is_arc = Geometry::is_arc_bulge(a, b, bulge) ? 1 : 0;
    BulgeArc arc;
    const int hit = Geometry::bulge_arc(a, b, bulge, arc) ? 1 : 0;
    std::printf("%s kind=%d is_arc=%d arc_hit=%d\n", tag, static_cast<int>(k), is_arc, hit);
}

CadEntity make_poly(double bulge) {
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = {{0.0, 0.0}, {2.0, 0.0}};
    e.bulges() = {bulge, 0.0};
    return e;
}

}  // namespace

int main() {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};

    print_kind("nan_bulge", p1, p2, kNaN);
    print_pt("nan_bulge_mid", Geometry::bulge_midpoint(p1, p2, kNaN));
    print_len("nan_bulge_len", Geometry::bulge_segment_length(p1, p2, kNaN));

    print_kind("pinf_bulge", p1, p2, kInf);
    print_pt("pinf_bulge_mid", Geometry::bulge_midpoint(p1, p2, kInf));
    print_len("pinf_bulge_len", Geometry::bulge_segment_length(p1, p2, kInf));

    print_kind("ninf_bulge", p1, p2, kNInf);
    print_pt("ninf_bulge_mid", Geometry::bulge_midpoint(p1, p2, kNInf));
    print_len("ninf_bulge_len", Geometry::bulge_segment_length(p1, p2, kNInf));

    print_kind("nan_p1x", Point2D{kNaN, 0.0}, p2, 1.0);
    print_pt("nan_p1x_mid", Geometry::bulge_midpoint(Point2D{kNaN, 0.0}, p2, 1.0));
    print_len("nan_p1x_len", Geometry::bulge_segment_length(Point2D{kNaN, 0.0}, p2, 1.0));

    print_kind("nan_p1y", Point2D{0.0, kNaN}, p2, 1.0);
    print_pt("nan_p1y_mid", Geometry::bulge_midpoint(Point2D{0.0, kNaN}, p2, 1.0));
    print_len("nan_p1y_len", Geometry::bulge_segment_length(Point2D{0.0, kNaN}, p2, 1.0));

    print_kind("nan_p2x", p1, Point2D{kNaN, 0.0}, 1.0);
    print_pt("nan_p2x_mid", Geometry::bulge_midpoint(p1, Point2D{kNaN, 0.0}, 1.0));
    print_len("nan_p2x_len", Geometry::bulge_segment_length(p1, Point2D{kNaN, 0.0}, 1.0));

    print_kind("nan_p2y", p1, Point2D{2.0, kNaN}, 1.0);
    print_pt("nan_p2y_mid", Geometry::bulge_midpoint(p1, Point2D{2.0, kNaN}, 1.0));
    print_len("nan_p2y_len", Geometry::bulge_segment_length(p1, Point2D{2.0, kNaN}, 1.0));

    print_kind("inf_p1x", Point2D{kInf, 0.0}, p2, 1.0);
    print_pt("inf_p1x_mid", Geometry::bulge_midpoint(Point2D{kInf, 0.0}, p2, 1.0));
    print_len("inf_p1x_len", Geometry::bulge_segment_length(Point2D{kInf, 0.0}, p2, 1.0));

    print_kind("ninf_p2y", p1, Point2D{2.0, kNInf}, 1.0);
    print_pt("ninf_p2y_mid", Geometry::bulge_midpoint(p1, Point2D{2.0, kNInf}, 1.0));
    print_len("ninf_p2y_len", Geometry::bulge_segment_length(p1, Point2D{2.0, kNInf}, 1.0));

    print_kind("straight0", p1, p2, 0.0);
    print_pt("straight0_mid", Geometry::bulge_midpoint(p1, p2, 0.0));
    print_len("straight0_len", Geometry::bulge_segment_length(p1, p2, 0.0));

    print_kind("straight_1e13", p1, Point2D{2.0, 4.0}, 1e-13);
    print_pt("straight_1e13_mid", Geometry::bulge_midpoint(p1, Point2D{2.0, 4.0}, 1e-13));
    print_len("straight_1e13_len", Geometry::bulge_segment_length(p1, Point2D{2.0, 4.0}, 1e-13));

    print_kind("sagitta_1e6", p1, p2, 1e-6);
    print_pt("sagitta_1e6_mid", Geometry::bulge_midpoint(p1, p2, 1e-6));
    print_len("sagitta_1e6_len", Geometry::bulge_segment_length(p1, p2, 1e-6));

    const Point2D short_a{0.0, 0.0};
    const Point2D short_b{1e-6, 0.0};
    print_kind("short_deg", short_a, short_b, 3.0);
    print_pt("short_deg_mid", Geometry::bulge_midpoint(short_a, short_b, 3.0));
    print_len("short_deg_len", Geometry::bulge_segment_length(short_a, short_b, 3.0));

    print_kind("zero_chord", Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, 1.0);
    print_pt("zero_chord_mid", Geometry::bulge_midpoint(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, 1.0));
    print_len("zero_chord_len", Geometry::bulge_segment_length(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, 1.0));

    const Point2D west{1.0e308, 0.0};
    const Point2D east{-1.0e308, 0.0};
    print_kind("overflow_chord", west, east, 1.0);
    print_pt("overflow_chord_mid", Geometry::bulge_midpoint(west, east, 1.0));
    print_len("overflow_chord_len", Geometry::bulge_segment_length(west, east, 1.0));

    print_kind("arc_ovf_1e300", p1, p2, 1e300);
    print_pt("arc_ovf_1e300_mid", Geometry::bulge_midpoint(p1, p2, 1e300));
    print_len("arc_ovf_1e300_len", Geometry::bulge_segment_length(p1, p2, 1e300));

    print_kind("dmax_bulge", p1, p2, kDmax);
    print_pt("dmax_bulge_mid", Geometry::bulge_midpoint(p1, p2, kDmax));
    print_len("dmax_bulge_len", Geometry::bulge_segment_length(p1, p2, kDmax));

    print_kind("dmax_p2", p1, Point2D{kDmax, 0.0}, 1.0);
    print_pt("dmax_p2_mid", Geometry::bulge_midpoint(p1, Point2D{kDmax, 0.0}, 1.0));
    print_len("dmax_p2_len", Geometry::bulge_segment_length(p1, Point2D{kDmax, 0.0}, 1.0));

    print_kind("env_1e8", Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0);
    print_pt("env_1e8_mid", Geometry::bulge_midpoint(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0));
    print_len("env_1e8_len", Geometry::bulge_segment_length(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0));

    print_kind("semi", p1, p2, 1.0);
    print_pt("semi_mid", Geometry::bulge_midpoint(p1, p2, 1.0));
    print_len("semi_len", Geometry::bulge_segment_length(p1, p2, 1.0));

    print_kind("neg_semi", p1, p2, -1.0);
    print_pt("neg_semi_mid", Geometry::bulge_midpoint(p1, p2, -1.0));
    print_len("neg_semi_len", Geometry::bulge_segment_length(p1, p2, -1.0));

    print_kind("arc_05", p1, p2, 0.5);
    print_pt("arc_05_mid", Geometry::bulge_midpoint(p1, p2, 0.5));
    print_len("arc_05_len", Geometry::bulge_segment_length(p1, p2, 0.5));

    print_kind("eps_below", p1, p2, 9e-7);
    print_pt("eps_below_mid", Geometry::bulge_midpoint(p1, p2, 9e-7));
    print_len("eps_below_len", Geometry::bulge_segment_length(p1, p2, 9e-7));

    print_kind("eps_above", p1, p2, 1.1e-6);
    print_pt("eps_above_mid", Geometry::bulge_midpoint(p1, p2, 1.1e-6));
    print_len("eps_above_len", Geometry::bulge_segment_length(p1, p2, 1.1e-6));

    const Point2D frozen_a{41234567.0, 4567890.0};
    const Point2D frozen_b{41234587.0, 4567890.0};
    print_pt("frozen_mid", Geometry::bulge_midpoint(frozen_a, frozen_b, 0.5));
    print_len("frozen_len", Geometry::bulge_segment_length(frozen_a, frozen_b, 0.5));

    CadEntity nan_poly = make_poly(kNaN);
    const auto nan_grips = grip_points(nan_poly);
    std::printf("grip_nan n=%zu\n", nan_grips.size());
    if (nan_grips.size() >= 3) {
        print_pt("grip_nan_mid", nan_grips[2].position);
    }

    CadEntity inf_poly = make_poly(kInf);
    const auto inf_grips = grip_points(inf_poly);
    std::printf("grip_inf n=%zu\n", inf_grips.size());
    if (inf_grips.size() >= 3) {
        print_pt("grip_inf_mid", inf_grips[2].position);
    }

    CadEntity semi_poly = make_poly(1.0);
    const auto semi_grips = grip_points(semi_poly);
    std::printf("grip_semi n=%zu\n", semi_grips.size());
    if (semi_grips.size() >= 3) {
        print_pt("grip_semi_mid", semi_grips[2].position);
    }

    SnapEngine engine(SNAP_MIDPOINT, 10.0);
    const CadEntity* nan_ptr = &nan_poly;
    const SnapResult nan_snap = engine.snap(Point2D{1.0, 0.0}, std::span<const CadEntity* const>(&nan_ptr, 1));
    std::printf("snap_nan snapped=%d mode=%d\n", nan_snap.snapped ? 1 : 0, static_cast<int>(nan_snap.mode));
    print_pt("snap_nan_pt", nan_snap.point);

    const CadEntity* inf_ptr = &inf_poly;
    const SnapResult inf_snap = engine.snap(Point2D{1.0, 0.0}, std::span<const CadEntity* const>(&inf_ptr, 1));
    std::printf("snap_inf snapped=%d mode=%d\n", inf_snap.snapped ? 1 : 0, static_cast<int>(inf_snap.mode));
    print_pt("snap_inf_pt", inf_snap.point);

    const CadEntity* semi_ptr = &semi_poly;
    const SnapResult semi_snap = engine.snap(Point2D{1.0, -1.0}, std::span<const CadEntity* const>(&semi_ptr, 1));
    std::printf("snap_semi snapped=%d mode=%d\n", semi_snap.snapped ? 1 : 0, static_cast<int>(semi_snap.mode));
    print_pt("snap_semi_pt", semi_snap.point);

    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {1.0, 0.0}, false);
    std::printf("add_semi id_ok=%d err=%d\n", id != 0 ? 1 : 0, static_cast<int>(db.last_error()));
    if (id != 0) {
        const auto grips = grip_points(*db.get_entity(id));
        std::printf("stretch_grips n=%zu\n", grips.size());
        if (grips.size() >= 3) {
            print_pt("stretch_grip_mid", grips[2].position);
            const StretchResult same = db.stretch_grip(id, grips[2], grips[2].position);
            std::printf("stretch_same result=%d\n", static_cast<int>(same));
            const CadEntity* after_same = db.get_entity(id);
            if (after_same != nullptr) {
                print_pt("stretch_same_p1", after_same->points()[0]);
                print_pt("stretch_same_p2", after_same->points()[1]);
            }
        }
    }

    CadDatabase db_nan;
    const uint64_t bad_id = db_nan.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {kNaN, 0.0}, false);
    std::printf("add_nan id_ok=%d err=%d\n", bad_id != 0 ? 1 : 0, static_cast<int>(db_nan.last_error()));

    const Point2D sum_a{1.5e308, 0.0};
    const Point2D sum_b{1.5e308, 0.0};
    print_kind("sum_ovf_straight", sum_a, sum_b, 0.0);
    print_pt("sum_ovf_straight_mid", Geometry::bulge_midpoint(sum_a, sum_b, 0.0));
    print_len("sum_ovf_straight_len", Geometry::bulge_segment_length(sum_a, sum_b, 0.0));

    const Point2D deg_a{1.5e308, 0.0};
    const Point2D deg_b{1.5e308, 5e-7};
    print_kind("sum_ovf_deg", deg_a, deg_b, 5.0);
    print_pt("sum_ovf_deg_mid", Geometry::bulge_midpoint(deg_a, deg_b, 5.0));
    print_len("sum_ovf_deg_len", Geometry::bulge_segment_length(deg_a, deg_b, 5.0));

    return 0;
}
