// Caller-impact: nearest snap reaches angle_on_ccw_arc on a mixed large arc.
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"

#include <cstdio>
#include <span>
#include <vector>

using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::GripPoint;
using nscad::kernel::Point2D;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::SNAP_NEAREST;
using nscad::kernel::grip_points;
using nscad::kernel::policy::MAX_COORDINATE;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static void put(double x) {
    std::printf("%.17g", x);
}

static CadEntity make_arc(double r, double s, double e) {
    CadEntity ent;
    ent.become(EntityType::Arc);
    ent.center_pt() = vp(0.0, 0.0);
    ent.radius() = vd(r);
    ent.start_angle() = vd(s);
    ent.end_angle() = vd(e);
    return ent;
}

int main() {
    CadEntity mixL = make_arc(MAX_COORDINATE, 1.0e7, 1.0);
    CadEntity mixT = make_arc(MAX_COORDINATE, 2.707543636322236, 1.0);
    const std::vector<GripPoint> gT = grip_points(mixT);
    SnapEngine snapper;
    snapper.set_active_modes(SNAP_NEAREST);
    snapper.set_tolerance(vd(1.0));
    const CadEntity* cL[1] = {&mixL};
    const CadEntity* cT[1] = {&mixT};
    const SnapResult sL = snapper.snap(gT[2].position, std::span<const CadEntity* const>(cL, 1));
    const SnapResult sT = snapper.snap(gT[2].position, std::span<const CadEntity* const>(cT, 1));
    std::fputs("nearest_mixed L=", stdout);
    std::printf("%d", sL.snapped ? 1 : 0);
    std::fputs(" L_x=", stdout);
    put(sL.point.x);
    std::fputs(" L_y=", stdout);
    put(sL.point.y);
    std::fputs(" T=", stdout);
    std::printf("%d", sT.snapped ? 1 : 0);
    std::fputs(" T_x=", stdout);
    put(sT.point.x);
    std::fputs(" T_y=", stdout);
    put(sT.point.y);
    std::fputs(" d_x=", stdout);
    put(sL.point.x - sT.point.x);
    std::fputs(" d_y=", stdout);
    put(sL.point.y - sT.point.y);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.C12 via=snap nearest_L=", stdout);
    std::printf("%d", sL.snapped ? 1 : 0);
    std::fputs(" nearest_T=", stdout);
    std::printf("%d", sT.snapped ? 1 : 0);
    std::fputs(" d_x=", stdout);
    put(sL.point.x - sT.point.x);
    std::fputc('\n', stdout);
    return 0;
}
