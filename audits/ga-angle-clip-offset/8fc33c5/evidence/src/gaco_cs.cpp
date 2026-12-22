// Copy-sweep probe for ga-angle-clip-offset candidates.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/math.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::GripRole;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::StretchResult;
using nscad::kernel::TWO_PI;
using nscad::kernel::math::sincos_deg;
using nscad::kernel::offset_edges;
using nscad::kernel::policy::MAX_COORDINATE;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static void put(double x) {
    if (std::isnan(x)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(x)) {
        std::fputs(x > 0.0 ? "+inf" : "-inf", stdout);
    } else if (x == 0.0 && std::signbit(x)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", x);
    }
}

static void kv(const char* key, double x) {
    std::printf(" %s=", key);
    put(x);
}

static void kvi(const char* key, int x) {
    std::printf(" %s=%d", key, x);
}

static void kvz(const char* key, std::size_t x) {
    std::printf(" %s=%zu", key, x);
}

int main() {
    const double nan = vd(std::numeric_limits<double>::quiet_NaN());
    const double pinf = vd(std::numeric_limits<double>::infinity());
    const double ninf = vd(-std::numeric_limits<double>::infinity());
    const double dmax = vd(std::numeric_limits<double>::max());

    const double n0 = Geometry::normalize_angle(vd(0.0));
    const double n_two = Geometry::normalize_angle(vd(TWO_PI));
    const double n_large = Geometry::normalize_angle(vd(1.0e7));
    const double n_nan = Geometry::normalize_angle(nan);
    std::fputs("normalize_angle", stdout);
    kv("zero", n0);
    kv("two_pi", n_two);
    kv("large", n_large);
    kv("nan", n_nan);
    std::fputc('\n', stdout);

    double s90 = 0.0;
    double c90 = 0.0;
    sincos_deg(vd(90.0), s90, c90);
    double s1e7 = 0.0;
    double c1e7 = 0.0;
    sincos_deg(vd(1.0e7), s1e7, c1e7);
    double snan = 0.0;
    double cnan = 0.0;
    sincos_deg(nan, snan, cnan);
    std::fputs("sincos_deg", stdout);
    kv("s90", s90);
    kv("c90", c90);
    kv("s1e7", s1e7);
    kv("c1e7", c1e7);
    kv("snan", snan);
    kv("cnan", cnan);
    std::fputc('\n', stdout);

    const Bounds2D finite_box(vp(0.0, 0.0), vp(10.0, 10.0));
    Bounds2D nan_box;
    nan_box.min_pt = vp(nan, 0.0);
    nan_box.max_pt = vp(10.0, 10.0);
    nan_box.empty = false;
    Bounds2D inf_box;
    inf_box.min_pt = vp(ninf, 0.0);
    inf_box.max_pt = vp(10.0, 10.0);
    inf_box.empty = false;
    const auto clip_ok = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), finite_box);
    const auto clip_nan = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), nan_box);
    const auto clip_inf = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), inf_box);
    const Bounds2D unit_box(vp(-1.0, -1.0), vp(1.0, 1.0));
    const auto clip_dmax = Geometry::clip_line_to_box(vp(-dmax, 0.0), vp(dmax, 0.0), unit_box);
    std::fputs("clip_line_to_box", stdout);
    kvi("ok_hit", clip_ok.intersects ? 1 : 0);
    kv("ok_ex", clip_ok.enter.x);
    kvi("nan_empty", nan_box.is_empty() ? 1 : 0);
    kvi("nan_hit", clip_nan.intersects ? 1 : 0);
    kv("nan_ex", clip_nan.enter.x);
    kvi("inf_empty", inf_box.is_empty() ? 1 : 0);
    kvi("inf_hit", clip_inf.intersects ? 1 : 0);
    kv("inf_ex", clip_inf.enter.x);
    kvi("dmax_hit", clip_dmax.intersects ? 1 : 0);
    kv("dmax_ex", clip_dmax.enter.x);
    kv("dmax_xx", clip_dmax.exit.x);
    kvi("contains_nan", finite_box.contains(vp(1.0, 1.0)) && nan_box.contains(vp(1.0, 1.0)) ? 1 : 0);
    kvi("nan_contains", nan_box.contains(vp(1.0, 1.0)) ? 1 : 0);
    kvi("inf_contains", inf_box.contains(vp(1.0, 1.0)) ? 1 : 0);
    std::fputc('\n', stdout);

    const auto ext_ok = Geometry::extend_segment(vp(0.0, 0.0), vp(10.0, 0.0), vd(1.0), vd(1.0));
    const auto ext_dmax = Geometry::extend_segment(vp(0.0, 0.0), vp(dmax, 0.0), vd(1.0), vd(1.0));
    const Point2D nrm_dmax = vp(dmax, 0.0).normalized();
    const Point2D nrm_ok = vp(3.0, 4.0).normalized();
    const Point2D nrm_zero = vp(0.0, 0.0).normalized();
    std::fputs("extend_and_normalized", stdout);
    kv("ext_ok0x", ext_ok.first.x);
    kv("ext_ok1x", ext_ok.second.x);
    kv("ext_dmax0x", ext_dmax.first.x);
    kv("ext_dmax1x", ext_dmax.second.x);
    kv("len_dmax", vp(dmax, 0.0).length());
    kv("nrm_dmaxx", nrm_dmax.x);
    kv("nrm_dmaxy", nrm_dmax.y);
    kv("nrm_okx", nrm_ok.x);
    kv("nrm_oky", nrm_ok.y);
    kv("nrm_zerox", nrm_zero.x);
    kv("nrm_zeroy", nrm_zero.y);
    std::fputc('\n', stdout);

    const std::vector<Point2D> sq{vp(0.0, 0.0), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
    const std::vector<double> in4{vd(1.0), vd(1.0), vd(1.0), vd(1.0)};
    const std::vector<double> in5nan{vd(1.0), vd(1.0), vd(1.0), vd(1.0), nan};
    const std::vector<double> in5inf{vd(1.0), vd(1.0), vd(1.0), vd(1.0), pinf};
    const std::vector<double> in_nan{nan, vd(1.0), vd(1.0), vd(1.0)};
    const auto ov4 = Geometry::offset_polygon_variable(sq, in4);
    const auto ov5n = Geometry::offset_polygon_variable(sq, in5nan);
    const auto ov5i = Geometry::offset_polygon_variable(sq, in5inf);
    const auto ovn = Geometry::offset_polygon_variable(sq, in_nan);
    const Polygon2D poly(sq);
    const Polygon2D oe4 = offset_edges(poly, in4);
    const Polygon2D oe5n = offset_edges(poly, in5nan);
    const Polygon2D oe5i = offset_edges(poly, in5inf);
    const Polygon2D oen = offset_edges(poly, in_nan);
    std::fputs("offset_copies", stdout);
    kvz("ov4", ov4.size());
    kv("ov4x", ov4.empty() ? nan : ov4[0].x);
    kvz("ov5n", ov5n.size());
    kv("ov5nx", ov5n.empty() ? nan : ov5n[0].x);
    kvz("ov5i", ov5i.size());
    kvz("ovn", ovn.size());
    kvz("oe4", oe4.vertices.size());
    kv("oe4x", oe4.vertices.empty() ? nan : oe4.vertices[0].x);
    kvz("oe5n", oe5n.vertices.size());
    kv("oe5nx", oe5n.vertices.empty() ? nan : oe5n.vertices[0].x);
    kvz("oe5i", oe5i.vertices.size());
    kvz("oen", oen.vertices.size());
    std::fputc('\n', stdout);

    CadDatabase db;
    const uint64_t good_id = db.add_polyline(
        {vp(0.0, 0.0), vp(10.0, 0.0), vp(10.0, 10.0)}, {vd(1.0), vd(0.0), vd(0.0)}, false);
    const int good_err = static_cast<int>(db.last_error());
    const uint64_t nan_id = db.add_polyline(
        {vp(0.0, 0.0), vp(nan, 0.0), vp(10.0, 10.0)}, {vd(1.0), vd(0.0), vd(0.0)}, false);
    const int nan_err = static_cast<int>(db.last_error());
    const uint64_t inf_id = db.add_polyline(
        {vp(0.0, 0.0), vp(pinf, 0.0), vp(10.0, 10.0)}, {vd(1.0), vd(0.0), vd(0.0)}, false);
    const int inf_err = static_cast<int>(db.last_error());
    const Bounds2D arc_box = Geometry::arc_segment_bounds(vp(0.0, 0.0), vp(10.0, 0.0), vd(1.0));
    std::fputs("polyline_bulge_error", stdout);
    kvi("good", good_id != 0 ? 1 : 0);
    kvi("good_err", good_err);
    kvi("nan_pt", nan_id != 0 ? 1 : 0);
    kvi("nan_err", nan_err);
    kvi("inf_pt", inf_id != 0 ? 1 : 0);
    kvi("inf_err", inf_err);
    kvi("arc_empty", arc_box.is_empty() ? 1 : 0);
    kv("arc_minx", arc_box.min_pt.x);
    kv("arc_maxx", arc_box.max_pt.x);
    kvi("nan_box_empty", nan_box.is_empty() ? 1 : 0);
    std::fputc('\n', stdout);

    const uint64_t eid = db.add_ellipse(vp(0.0, 0.0), vp(4.0, 0.0), vd(0.5));
    GripPoint q0;
    q0.entity_id = eid;
    q0.role = GripRole::Quadrant;
    q0.sub_index = 0;
    q0.position = vp(4.0, 0.0);
    const StretchResult st_ok = db.stretch_grip(eid, q0, vp(6.0, 0.0));
    const CadEntity* after_ok = db.get_entity(eid);
    const double maj_ok = after_ok == nullptr ? nan : after_ok->major_axis().x;
    const StretchResult st_nan = db.stretch_grip(eid, q0, vp(nan, 0.0));
    const StretchResult st_dmax = db.stretch_grip(eid, q0, vp(dmax, 0.0));
    const StretchResult st_env = db.stretch_grip(eid, q0, vp(MAX_COORDINATE, 0.0));
    const CadEntity* after_env = db.get_entity(eid);
    const double maj_env = after_env == nullptr ? nan : after_env->major_axis().x;
    std::fputs("stretch_grip", stdout);
    kvi("id_ok", eid != 0 ? 1 : 0);
    kvi("st_ok", static_cast<int>(st_ok));
    kv("maj_ok", maj_ok);
    kvi("st_nan", static_cast<int>(st_nan));
    kvi("st_dmax", static_cast<int>(st_dmax));
    kvi("st_env", static_cast<int>(st_env));
    kv("maj_env", maj_env);
    std::fputc('\n', stdout);

    return 0;
}
