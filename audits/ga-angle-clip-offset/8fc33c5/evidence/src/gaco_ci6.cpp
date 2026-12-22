// Caller-impact: remaining grip geometry after mixed large-angle trim.
#include "nscad/database.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::GripPoint;
using nscad::kernel::Point2D;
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
    CadDatabase dbT;
    const uint64_t idT = dbT.add_arc(vp(0.0, 0.0), r, true_s, end_m);
    const uint64_t cutT = dbT.add_line(vp(cut_x, vd(-9.0e7)), vp(cut_x, vd(9.0e7)));
    const bool trimT = (idT != 0 && cutT != 0) &&
                       dbT.trim_entity(idT, std::vector<uint64_t>{cutT}, vp(r * c025, r * s025));

    std::fputs("trim_remain", stdout);
    kvi("L_ok", trimL ? 1 : 0);
    kvi("T_ok", trimT ? 1 : 0);
    if (idL != 0 && idT != 0) {
        const CadEntity* a = dbL.get_entity(idL);
        const CadEntity* b = dbT.get_entity(idT);
        if (a != nullptr && b != nullptr) {
            kv("L_start", a->start_angle());
            kv("T_start", b->start_angle());
            kv("L_end", a->end_angle());
            kv("T_end", b->end_angle());
            const std::vector<GripPoint> gL = grip_points(*a);
            const std::vector<GripPoint> gT = grip_points(*b);
            if (gL.size() >= 4 && gT.size() >= 4) {
                kv("d_sx", gL[1].position.x - gT[1].position.x);
                kv("d_sy", gL[1].position.y - gT[1].position.y);
                kv("d_mx", gL[2].position.x - gT[2].position.x);
                kv("d_my", gL[2].position.y - gT[2].position.y);
                kv("d_ex", gL[3].position.x - gT[3].position.x);
                kv("d_ey", gL[3].position.y - gT[3].position.y);
            }
        }
    }
    std::fputc('\n', stdout);

    std::fputs("CELL F03.C11 via=trim_entity L_ok=", stdout);
    std::printf("%d", trimL ? 1 : 0);
    std::fputs(" T_ok=", stdout);
    std::printf("%d", trimT ? 1 : 0);
    std::fputc('\n', stdout);
    return 0;
}
