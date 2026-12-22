// Caller-impact: trim through a real cutter, mixed degenerate span, bounds.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::Point2D;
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
    CadDatabase db;
    const uint64_t aid = db.add_arc(vp(0.0, 0.0), vd(10.0), vd(0.0), vd(1.5707963267948966));
    const uint64_t cut = db.add_line(vp(5.0, -2.0), vp(5.0, 12.0));
    double ps = 0.0;
    double pc = 0.0;
    nscad::kernel::math::sincos(vd(0.17453292519943295), ps, pc);
    const bool tok = (aid != 0 && cut != 0) &&
                     db.trim_entity(aid, std::vector<uint64_t>{cut}, vp(10.0 * pc, 10.0 * ps));
    std::fputs("trim_small", stdout);
    kvi("ok", tok ? 1 : 0);
    kvi("err", static_cast<int>(db.last_error()));
    if (aid != 0) {
        const CadEntity* te = db.get_entity(aid);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
        }
    }
    std::fputc('\n', stdout);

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
    const uint64_t cutL = dbL.add_line(vp(cut_x, -2.0e8), vp(cut_x, 2.0e8));
    const bool trimL = (idL != 0 && cutL != 0) &&
                       dbL.trim_entity(idL, std::vector<uint64_t>{cutL}, vp(r * c025, r * s025));
    std::fputs("trim_mixed", stdout);
    kvi("added", idL != 0 ? 1 : 0);
    kvi("ok", trimL ? 1 : 0);
    kvi("err", static_cast<int>(dbL.last_error()));
    if (idL != 0) {
        const CadEntity* te = dbL.get_entity(idL);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
            const std::vector<GripPoint> g = grip_points(*te);
            if (g.size() >= 2) {
                kv("sx", g[1].position.x);
                kv("sy", g[1].position.y);
            }
        }
    }
    std::fputc('\n', stdout);

    CadDatabase dbT;
    const uint64_t idT = dbT.add_arc(vp(0.0, 0.0), r, true_s, end_m);
    const uint64_t cutT = dbT.add_line(vp(cut_x, -2.0e8), vp(cut_x, 2.0e8));
    const bool trimT = (idT != 0 && cutT != 0) &&
                       dbT.trim_entity(idT, std::vector<uint64_t>{cutT}, vp(r * c025, r * s025));
    std::fputs("trim_true", stdout);
    kvi("added", idT != 0 ? 1 : 0);
    kvi("ok", trimT ? 1 : 0);
    kvi("err", static_cast<int>(dbT.last_error()));
    if (idT != 0) {
        const CadEntity* te = dbT.get_entity(idT);
        if (te != nullptr) {
            kv("start", te->start_angle());
            kv("end", te->end_angle());
            const std::vector<GripPoint> g = grip_points(*te);
            if (g.size() >= 2) {
                kv("sx", g[1].position.x);
                kv("sy", g[1].position.y);
            }
        }
    }
    std::fputc('\n', stdout);

    const double tiny = true_s + vd(1.1) * ANGLE_EPS;
    CadDatabase dbD;
    const uint64_t d_small = dbD.add_arc(vp(0.0, 0.0), vd(10.0), vd(0.0), vd(0.5) * ANGLE_EPS);
    const uint64_t d_same = dbD.add_arc(vp(20.0, 0.0), vd(10.0), large, large + vd(0.5) * ANGLE_EPS);
    const uint64_t d_mix_tiny = dbD.add_arc(vp(40.0, 0.0), vd(10.0), large, tiny);
    const uint64_t d_true_tiny = dbD.add_arc(vp(60.0, 0.0), vd(10.0), true_s, tiny);
    const uint64_t d_ok = dbD.add_arc(vp(80.0, 0.0), vd(10.0), large, large + vd(2.0) * ANGLE_EPS);
    std::fputs("degen_span", stdout);
    kvi("small", d_small != 0 ? 1 : 0);
    kvi("same", d_same != 0 ? 1 : 0);
    kvi("mix_tiny", d_mix_tiny != 0 ? 1 : 0);
    kvi("true_tiny", d_true_tiny != 0 ? 1 : 0);
    kvi("ok", d_ok != 0 ? 1 : 0);
    kvi("mix_err", static_cast<int>(dbD.last_error()));
    kv("tiny", tiny);
    kv("kern_s", Geometry::normalize_angle(large));
    kv("kern_span", tiny - Geometry::normalize_angle(large));
    kv("true_span", tiny - true_s);
    std::fputc('\n', stdout);

    CadEntity mixTiny = make_arc(MAX_COORDINATE, 1.0e7, tiny);
    CadEntity truTiny = make_arc(MAX_COORDINATE, true_s, tiny);
    const Bounds2D bMix = mixTiny.bounds();
    const Bounds2D bTru = truTiny.bounds();
    const std::vector<GripPoint> gMix = grip_points(mixTiny);
    const std::vector<GripPoint> gTru = grip_points(truTiny);
    std::fputs("bounds_tiny", stdout);
    kv("mix_minx", bMix.min_pt.x);
    kv("mix_maxx", bMix.max_pt.x);
    kv("mix_miny", bMix.min_pt.y);
    kv("mix_maxy", bMix.max_pt.y);
    kv("tru_minx", bTru.min_pt.x);
    kv("tru_maxx", bTru.max_pt.x);
    kv("tru_miny", bTru.min_pt.y);
    kv("tru_maxy", bTru.max_pt.y);
    kv("d_maxx", bMix.max_pt.x - bTru.max_pt.x);
    kv("d_maxy", bMix.max_pt.y - bTru.max_pt.y);
    if (gMix.size() >= 3 && gTru.size() >= 3) {
        kv("d_mx", gMix[2].position.x - gTru[2].position.x);
        kv("d_my", gMix[2].position.y - gTru[2].position.y);
        kv("d_sx", gMix[1].position.x - gTru[1].position.x);
        kv("d_sy", gMix[1].position.y - gTru[1].position.y);
    }
    std::fputc('\n', stdout);

    const bool on_mid = Geometry::is_angle_on_arc(true_s + vd(0.55) * ANGLE_EPS, large, tiny);
    const bool on_true_mid = Geometry::is_angle_on_arc(true_s + vd(0.55) * ANGLE_EPS, true_s, tiny);
    const bool on_past = Geometry::is_angle_on_arc(tiny + vd(2.0) * ANGLE_EPS, large, tiny);
    std::fputs("on_arc_tiny", stdout);
    kvi("mix_mid", on_mid ? 1 : 0);
    kvi("true_mid", on_true_mid ? 1 : 0);
    kvi("mix_past", on_past ? 1 : 0);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.rad.C5 via=add_arc mix_tiny=", stdout);
    std::printf("%d", d_mix_tiny != 0 ? 1 : 0);
    std::fputs(" true_tiny=", stdout);
    std::printf("%d", d_true_tiny != 0 ? 1 : 0);
    kv("kern_span", tiny - Geometry::normalize_angle(large));
    kv("true_span", tiny - true_s);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.C10 via=bounds mix_maxx=", stdout);
    put(bMix.max_pt.x);
    std::fputs(" tru_maxx=", stdout);
    put(bTru.max_pt.x);
    std::fputs(" mix_maxy=", stdout);
    put(bMix.max_pt.y);
    std::fputs(" tru_maxy=", stdout);
    put(bTru.max_pt.y);
    std::fputc('\n', stdout);

    std::fputs("CELL F03.C9 via=trim_entity mixed_ok=", stdout);
    std::printf("%d", trimL ? 1 : 0);
    std::fputs(" true_ok=", stdout);
    std::printf("%d", trimT ? 1 : 0);
    std::fputc('\n', stdout);

    return 0;
}
