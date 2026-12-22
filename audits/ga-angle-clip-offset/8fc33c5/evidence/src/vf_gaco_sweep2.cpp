// Verifier probe: copy-sweep neighbours of ga-angle-clip-offset (independent driver, corrected).
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::GripRole;
using nscad::kernel::Point2D;
using nscad::kernel::StretchResult;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

double keep(double x) {
    volatile double slot = x;
    return slot;
}

Point2D mkpt(double x, double y) {
    return Point2D{keep(x), keep(y)};
}

void show(const char* key, double v) {
    std::printf(" %s=", key);
    if (std::isnan(v)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(v)) {
        std::fputs(v > 0.0 ? "+inf" : "-inf", stdout);
    } else if (v <= 0.0 && v >= 0.0 && std::signbit(v)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", v);
    }
}

void showi(const char* key, int v) {
    std::printf(" %s=%d", key, v);
}

double major_x(const CadDatabase& store, std::uint64_t id) {
    const CadEntity* e = store.get_entity(id);
    if (e == nullptr) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return e->major_axis().x;
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();

    CadDatabase store;
    const std::vector<double> bulges = {keep(1.0), keep(0.0), keep(0.0)};
    const std::uint64_t ok_id = store.add_polyline({mkpt(0.0, 0.0), mkpt(10.0, 0.0), mkpt(10.0, 10.0)}, bulges, false);
    const int ok_err = static_cast<int>(store.last_error());
    const std::uint64_t nan_id = store.add_polyline({mkpt(0.0, 0.0), mkpt(nan, 0.0), mkpt(10.0, 10.0)}, bulges, false);
    const int nan_err = static_cast<int>(store.last_error());
    const std::uint64_t inf_id = store.add_polyline({mkpt(0.0, 0.0), mkpt(pinf, 0.0), mkpt(10.0, 10.0)}, bulges, false);
    const int inf_err = static_cast<int>(store.last_error());
    const Bounds2D arc_box = Geometry::arc_segment_bounds(mkpt(0.0, 0.0), mkpt(10.0, 0.0), keep(1.0));
    std::fputs("S1", stdout);
    showi("ok_id", ok_id != 0 ? 1 : 0);
    showi("ok_err", ok_err);
    showi("nan_id", nan_id != 0 ? 1 : 0);
    showi("nan_err", nan_err);
    showi("inf_id", inf_id != 0 ? 1 : 0);
    showi("inf_err", inf_err);
    showi("arc_empty", arc_box.is_empty() ? 1 : 0);
    show("arc_min_x", arc_box.min_pt.x);
    show("arc_max_x", arc_box.max_pt.x);
    std::fputc(10, stdout);

    const std::uint64_t ellipse = store.add_ellipse(mkpt(0.0, 0.0), mkpt(4.0, 0.0), keep(0.5));
    GripPoint handle;
    handle.entity_id = ellipse;
    handle.role = GripRole::Quadrant;
    handle.sub_index = 0;
    handle.position = mkpt(4.0, 0.0);
    const StretchResult to_six = store.stretch_grip(ellipse, handle, mkpt(6.0, 0.0));
    const double major_six = major_x(store, ellipse);
    const StretchResult to_nan = store.stretch_grip(ellipse, handle, mkpt(nan, 0.0));
    const StretchResult to_dmax = store.stretch_grip(ellipse, handle, mkpt(dmax, 0.0));
    const StretchResult to_env = store.stretch_grip(ellipse, handle, mkpt(MAX_COORDINATE, 0.0));
    const double major_env = major_x(store, ellipse);
    std::fputs("S2", stdout);
    showi("ellipse", ellipse != 0 ? 1 : 0);
    showi("to_six", static_cast<int>(to_six));
    show("major_after_six", major_six);
    showi("to_nan", static_cast<int>(to_nan));
    showi("to_dmax", static_cast<int>(to_dmax));
    showi("to_env", static_cast<int>(to_env));
    show("major_after_env", major_env);
    std::fputc(10, stdout);

    return 0;
}