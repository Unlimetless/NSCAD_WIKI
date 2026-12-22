// Caller-impact: legal mixed trim, add_arc error, snap on mixed tiny arc.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"
#include "nscad/snap_engine.hpp"

#include <cmath>
#include <cstdio>
#include <span>
#include <vector>

using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::Point2D;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;
using nscad::kernel::SNAP_MIDPOINT;
using nscad::kernel::grip_points;
using nscad::kernel::policy::ANGLE_EPS;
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
    const double large = vd(1.0e7);
    const double true_s = vd(2.707543636322236);
    const double end_m = vd(1.0);
    const double r = vd(MAX_COORDINATE);
    double s05 = 0.0;
    double c05 = 0.0;
    nscad::kernel::math::sincos(vd(0.5), s05, c05);
    double s025 = 0.0;
    double c025 = 0.0;
    nscad::kernel::math::sincos(vd(0.25), s025, c025);
    const double cut_x = r * c05;

    CadDatabase dbL;
    const uint64_t idL = dbL.add_arc(vp(0.0, 0.0), r, large, end_m);
    const uint64_t cutL = dbL.add_line(vp(cut_x, vd(-9.0e7)), vp(cut_x, vd(9.0e7)));
    const bool trimL = (idL != 0 && cutL != 0) &&
                       dbL.trim_entity(idL, std::vector<uint64_t>{cutL}, vp(r * c025, r * s025));
    std::fputs("trim_mixed", stdout);
    kvi("arc", idL != 0 ? 1 : 0);
    kvi("cut", cutL != 0 ? 1 : 0);
    kvi("ok", trimL ? 1 : 0);
    kvi("err", static_cast<int>(dbL.last_error()));
    if (idL != 0) {
        const CadEntity* te = dbL.get_entity(idL);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

    CadDatabase dbT;
    const uint64_t idT = dbT.add_arc(vp(0.0, 0.0), r, true_s, end_m);
    const uint64_t cutT = dbT.add_line(vp(cut_x, vd(-9.0e7)), vp(cut_x, vd(9.0e7)));
    const bool trimT = (idT != 0 && cutT != 0) &&
                       dbT.trim_entity(idT, std::vector<uint64_t>{cutT}, vp(r * c025, r * s025));
    std::fputs("trim_true", stdout);
    kvi("arc", idT != 0 ? 1 : 0);
    kvi("cut", cutT != 0 ? 1 : 0);
    kvi("ok", trimT ? 1 : 0);
    kvi("err", static_cast<int>(dbT.last_error()));
    if (idT != 0) {
        const CadEntity* te = dbT.get_entity(idT);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

    const double tiny = true_s + vd(1.1) * ANGLE_EPS;
    CadDatabase dbD;
    const uint64_t d_mix = dbD.add_arc(vp(0.0, 0.0), vd(10.0), large, tiny);
    const int mix_err = static_cast<int>(dbD.last_error());
    const uint64_t d_true = dbD.add_arc(vp(20.0, 0.0), vd(10.0), true_s, tiny);
    const int true_err = static_cast<int>(dbD.last_error());
    std::fputs("add_tiny", stdout);
    kvi("mix", d_mix != 0 ? 1 : 0);
    kvi("mix_err", mix_err);
    kvi("tru", d_true != 0 ? 1 : 0);
    kvi("tru_err", true_err);
    std::fputc('\n', stdout);

    CadEntity mixA = make_arc(MAX_COORDINATE, 1.0e7, 1.0);
    CadEntity truA = make_arc(MAX_COORDINATE, true_s, 1.0);
    const std::vector<GripPoint> gL = grip_points(mixA);
    const std::vector<GripPoint> gT = grip_points(truA);
    SnapEngine snapper;
    snapper.set_active_modes(SNAP_MIDPOINT);
    snapper.set_tolerance(vd(1.0));
    const CadEntity* cL[1] = {&mixA};
    const CadEntity* cT[1] = {&truA};
    Point2D midT = vp(0.0, 0.0);
    if (gT.size() >= 3) {
        midT = gT[2].position;
    }
    const SnapResult smL = snapper.snap(midT, std::span<const CadEntity* const>(cL, 1));
    const SnapResult smT = snapper.snap(midT, std::span<const CadEntity* const>(cT, 1));
    std::fputs("snap_mixed", stdout);
    kvi("L", smL.snapped ? 1 : 0);
    kv("L_x", smL.point.x);
    kv("L_y", smL.point.y);
    kvi("T", smT.snapped ? 1 : 0);
    kv("T_x", smT.point.x);
    kv("T_y", smT.point.y);
    kv("d_x", smL.point.x - smT.point.x);
    kv("d_y", smL.point.y - smT.point.y);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.rad.C4 via=add_arc mix=", stdout);
    std::printf("%d", d_mix != 0 ? 1 : 0);
    std::fputs(" mix_err=", stdout);
    std::printf("%d", mix_err);
    std::fputs(" tru=", stdout);
    std::printf("%d", d_true != 0 ? 1 : 0);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.C8 via=trim_entity mixed_ok=", stdout);
    std::printf("%d", trimL ? 1 : 0);
    std::fputs(" true_ok=", stdout);
    std::printf("%d", trimT ? 1 : 0);
    if (idL != 0 && idT != 0) {
        const CadEntity* a = dbL.get_entity(idL);
        const CadEntity* b = dbT.get_entity(idT);
        if (a != nullptr && b != nullptr) {
            kv("d_start", a->start_angle() - b->start_angle());
            kv("d_end", a->end_angle() - b->end_angle());
        }
    }
    std::fputc('\n', stdout);

    return 0;
}
