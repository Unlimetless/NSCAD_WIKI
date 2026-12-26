// Probe-matrix batch 5: Geometry::bulge_segment_area (F07) and
// Geometry::bulge_ring_signed_area (F08).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

bool same_d(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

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

void print_vec(const double* v, int n) {
    std::printf("[");
    for (int i = 0; i < n; ++i) {
        if (i != 0) {
            std::printf(",");
        }
        print_num(v[i]);
    }
    std::printf("]");
}

double area_of(const Point2D& p1, const Point2D& p2, double bulge) {
    const double a = Geometry::bulge_segment_area(p1, p2, vol(bulge));
    g_sink += a;
    return a;
}

double ring_of(std::span<const Point2D> pts, std::span<const double> bulges) {
    const double a = Geometry::bulge_ring_signed_area(pts, bulges);
    g_sink += a;
    return a;
}

void print_area_result(const char* prefix, double a) {
    const int hit = std::isfinite(a) ? 1 : 0;
    std::printf(" %s_hit=%d %s_out=", prefix, hit, prefix);
    print_num(a);
}

void emit_area_p_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                    bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D dx = pt(nan, base_p.y);
    const Point2D dy = pt(base_p.x, nan);
    const double ax = drive_p1 ? area_of(dx, other, bulge) : area_of(other, dx, bulge);
    const double ay = drive_p1 ? area_of(dy, other, bulge) : area_of(other, dy, bulge);
    const double vx[2] = {nan, base_p.y};
    const double vy[2] = {base_p.x, nan};
    std::printf("CELL %s nan_x_in=", cell);
    print_vec(vx, 2);
    print_area_result("nan_x", ax);
    std::printf(" nan_y_in=");
    print_vec(vy, 2);
    print_area_result("nan_y", ay);
    std::printf("\n");
}

void emit_area_p_c2(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                    bool drive_p1) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? area_of(d, other, bulge) : area_of(other, d, bulge);
    };
    const double apx = drive(pinf, base_p.y);
    const double anx = drive(ninf, base_p.y);
    const double apy = drive(base_p.x, pinf);
    const double any = drive(base_p.x, ninf);
    const double vpx[2] = {pinf, base_p.y};
    const double vnx[2] = {ninf, base_p.y};
    const double vpy[2] = {base_p.x, pinf};
    const double vny[2] = {base_p.x, ninf};
    std::printf("CELL %s pinf_x_in=", cell);
    print_vec(vpx, 2);
    print_area_result("pinf_x", apx);
    std::printf(" ninf_x_in=");
    print_vec(vnx, 2);
    print_area_result("ninf_x", anx);
    std::printf(" pinf_y_in=");
    print_vec(vpy, 2);
    print_area_result("pinf_y", apy);
    std::printf(" ninf_y_in=");
    print_vec(vny, 2);
    print_area_result("ninf_y", any);
    std::printf("\n");
}

void leaves_of_pts(const std::vector<Point2D>& pts, double* out) {
    for (std::size_t i = 0; i < pts.size(); ++i) {
        out[2 * i] = pts[i].x;
        out[2 * i + 1] = pts[i].y;
    }
}

void emit_pts_c1(const std::vector<Point2D>& base, const std::vector<double>& bulges) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const int n = static_cast<int>(base.size());
    const int leaves = 2 * n;
    double vec[8];
    leaves_of_pts(base, vec);
    std::printf("CELL F08.pts.C1 in_n=%d", n);
    const char* names[4] = {"i0_x", "i0_y", "i1_x", "i1_y"};
    for (int k = 0; k < leaves; ++k) {
        double drive[8];
        for (int j = 0; j < leaves; ++j) {
            drive[j] = vec[j];
        }
        drive[k] = nan;
        std::vector<Point2D> pts = base;
        pts[static_cast<std::size_t>(k / 2)] =
            (k % 2 == 0) ? pt(nan, base[static_cast<std::size_t>(k / 2)].y)
                         : pt(base[static_cast<std::size_t>(k / 2)].x, nan);
        const double a = ring_of(pts, bulges);
        std::printf(" nan_%s_in=", names[k]);
        print_vec(drive, leaves);
        char prefix[32];
        std::snprintf(prefix, sizeof(prefix), "nan_%s", names[k]);
        print_area_result(prefix, a);
    }
    std::printf("\n");
}

void emit_pts_c2(const std::vector<Point2D>& base, const std::vector<double>& bulges) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const int n = static_cast<int>(base.size());
    const int leaves = 2 * n;
    double vec[8];
    leaves_of_pts(base, vec);
    std::printf("CELL F08.pts.C2 in_n=%d", n);
    const char* names[4] = {"i0_x", "i0_y", "i1_x", "i1_y"};
    const char* tags[2] = {"pinf", "ninf"};
    const double infs[2] = {pinf, ninf};
    for (int s = 0; s < 2; ++s) {
        for (int k = 0; k < leaves; ++k) {
            double drive[8];
            for (int j = 0; j < leaves; ++j) {
                drive[j] = vec[j];
            }
            drive[k] = infs[s];
            std::vector<Point2D> pts = base;
            pts[static_cast<std::size_t>(k / 2)] =
                (k % 2 == 0) ? pt(infs[s], base[static_cast<std::size_t>(k / 2)].y)
                             : pt(base[static_cast<std::size_t>(k / 2)].x, infs[s]);
            const double a = ring_of(pts, bulges);
            std::printf(" %s_%s_in=", tags[s], names[k]);
            print_vec(drive, leaves);
            char prefix[32];
            std::snprintf(prefix, sizeof(prefix), "%s_%s", tags[s], names[k]);
            print_area_result(prefix, a);
        }
    }
    std::printf("\n");
}

void emit_bulges_c1(const std::vector<Point2D>& pts, const std::vector<double>& base) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const int n = static_cast<int>(base.size());
    std::printf("CELL F08.bulges.C1 in_n=%d", n);
    const char* names[2] = {"i0_val", "i1_val"};
    for (int k = 0; k < n; ++k) {
        std::vector<double> b = base;
        b[static_cast<std::size_t>(k)] = nan;
        double drive[4];
        for (int j = 0; j < n; ++j) {
            drive[j] = (j == k) ? nan : base[static_cast<std::size_t>(j)];
        }
        const double a = ring_of(pts, b);
        std::printf(" nan_%s_in=", names[k]);
        print_vec(drive, n);
        char prefix[32];
        std::snprintf(prefix, sizeof(prefix), "nan_%s", names[k]);
        print_area_result(prefix, a);
    }
    std::printf("\n");
}

void emit_bulges_c2(const std::vector<Point2D>& pts, const std::vector<double>& base) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const int n = static_cast<int>(base.size());
    std::printf("CELL F08.bulges.C2 in_n=%d", n);
    const char* names[2] = {"i0_val", "i1_val"};
    const char* tags[2] = {"pinf", "ninf"};
    const double infs[2] = {pinf, ninf};
    for (int s = 0; s < 2; ++s) {
        for (int k = 0; k < n; ++k) {
            std::vector<double> b = base;
            b[static_cast<std::size_t>(k)] = infs[s];
            double drive[4];
            for (int j = 0; j < n; ++j) {
                drive[j] = (j == k) ? infs[s] : base[static_cast<std::size_t>(j)];
            }
            const double a = ring_of(pts, b);
            std::printf(" %s_%s_in=", tags[s], names[k]);
            print_vec(drive, n);
            char prefix[32];
            std::snprintf(prefix, sizeof(prefix), "%s_%s", tags[s], names[k]);
            print_area_result(prefix, a);
        }
    }
    std::printf("\n");
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double pz = 0.0;
    const double nz = -0.0;
    const Point2D o = pt(0.0, 0.0);
    const Point2D two = pt(2.0, 0.0);
    const double arc_b = 1.0;
    const std::vector<Point2D> donut{pt(0.0, 0.0), pt(2.0, 0.0)};
    const std::vector<double> donut_b{1.0, 1.0};
    const std::vector<Point2D> square{pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const std::vector<double> square_b{0.0, 0.0, 0.0, 0.0};

    emit_area_p_c1("F07.p1.C1", o, two, arc_b, true);
    emit_area_p_c2("F07.p1.C2", o, two, arc_b, true);
    {
        const double app = area_of(pt(pz, pz), two, arc_b);
        const double ann = area_of(pt(nz, nz), pt(2.0, nz), arc_b);
        const double amix = area_of(pt(nz, pz), pt(2.0, nz), arc_b);
        std::printf("CELL F07.p1.C3 pz_hit=%d nz_hit=%d mix_hit=%d pz_out=", std::isfinite(app) ? 1 : 0,
                    std::isfinite(ann) ? 1 : 0, std::isfinite(amix) ? 1 : 0);
        print_num(app);
        std::printf(" nz_out=");
        print_num(ann);
        std::printf(" mix_out=");
        print_num(amix);
        std::printf("\n");
    }
    {
        const double an = area_of(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b);
        std::printf("CELL F07.p1.C4 neg_hit=%d neg_out=", std::isfinite(an) ? 1 : 0);
        print_num(an);
        std::printf("\n");
    }
    {
        const double amax = area_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const double admax = area_of(pt(std::numeric_limits<double>::max(), 0.0), two, arc_b);
        const double admin = area_of(pt(std::numeric_limits<double>::min(), 0.0), two, arc_b);
        const double aden = area_of(pt(std::numeric_limits<double>::denorm_min(), 0.0), two, arc_b);
        std::printf("CELL F07.p1.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out=",
                    std::isfinite(amax) ? 1 : 0, std::isfinite(admax) ? 1 : 0,
                    std::isfinite(admin) ? 1 : 0, std::isfinite(aden) ? 1 : 0);
        print_num(amax);
        std::printf(" dmax_out=");
        print_num(admax);
        std::printf(" dmin_out=");
        print_num(admin);
        std::printf(" denorm_out=");
        print_num(aden);
        std::printf("\n");
    }

    emit_area_p_c1("F07.p2.C1", two, o, arc_b, false);
    emit_area_p_c2("F07.p2.C2", two, o, arc_b, false);
    {
        const double app = area_of(o, pt(2.0, pz), arc_b);
        const double ann = area_of(pt(nz, nz), pt(2.0, nz), arc_b);
        std::printf("CELL F07.p2.C3 pz_hit=%d nz_hit=%d pz_out=", std::isfinite(app) ? 1 : 0,
                    std::isfinite(ann) ? 1 : 0);
        print_num(app);
        std::printf(" nz_out=");
        print_num(ann);
        std::printf("\n");
    }
    {
        const double an = area_of(pt(0.0, 0.0), pt(-3.0, -4.0), arc_b);
        std::printf("CELL F07.p2.C4 neg_hit=%d neg_out=", std::isfinite(an) ? 1 : 0);
        print_num(an);
        std::printf("\n");
    }
    {
        const double amax = area_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const double admax = area_of(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const double admin = area_of(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b);
        const double aden = area_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b);
        std::printf("CELL F07.p2.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out=",
                    std::isfinite(amax) ? 1 : 0, std::isfinite(admax) ? 1 : 0,
                    std::isfinite(admin) ? 1 : 0, std::isfinite(aden) ? 1 : 0);
        print_num(amax);
        std::printf(" dmax_out=");
        print_num(admax);
        std::printf("\n");
    }

    {
        const double an = area_of(o, two, nan);
        std::printf("CELL F07.bulge.C1 val_in=nan");
        print_area_result("val", an);
        std::printf("\n");
    }
    {
        const double ap = area_of(o, two, pinf);
        const double an = area_of(o, two, ninf);
        std::printf("CELL F07.bulge.C2 pinf_in=+inf");
        print_area_result("pinf", ap);
        std::printf(" ninf_in=-inf");
        print_area_result("ninf", an);
        std::printf("\n");
    }
    {
        const double ap = area_of(o, two, pz);
        const double an = area_of(o, two, nz);
        std::printf("CELL F07.bulge.C3 pz_hit=%d nz_hit=%d pz_out=", std::isfinite(ap) ? 1 : 0,
                    std::isfinite(an) ? 1 : 0);
        print_num(ap);
        std::printf(" nz_out=");
        print_num(an);
        std::printf(" pz_bits=%d nz_bits=%d\n", same_d(ap, 0.0) ? 1 : 0, same_d(an, 0.0) ? 1 : 0);
    }
    {
        const double an = area_of(o, two, -1.0);
        std::printf("CELL F07.bulge.C4 neg_hit=%d neg_out=", std::isfinite(an) ? 1 : 0);
        print_num(an);
        std::printf("\n");
    }
    {
        const double admin = area_of(o, two, std::numeric_limits<double>::min());
        const double aden = area_of(o, two, std::numeric_limits<double>::denorm_min());
        const double admax = area_of(o, two, std::numeric_limits<double>::max());
        const double amax = area_of(o, two, MAX_COORDINATE);
        std::printf("CELL F07.bulge.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d "
                    "dmin_out=",
                    std::isfinite(admin) ? 1 : 0, std::isfinite(aden) ? 1 : 0,
                    std::isfinite(admax) ? 1 : 0, std::isfinite(amax) ? 1 : 0);
        print_num(admin);
        std::printf(" dmax_out=");
        print_num(admax);
        std::printf(" maxcoord_out=");
        print_num(amax);
        std::printf("\n");
    }

    {
        const double fwd = area_of(o, two, 0.5);
        const double swp = area_of(two, o, 0.5);
        const double rec = area_of(two, o, -0.5);
        const int same_swp = same_d(fwd, swp) ? 1 : 0;
        const int same_rec = same_d(fwd, rec) ? 1 : 0;
        const int opp_swp = same_d(fwd, -swp) ? 1 : 0;
        const int opp_rec = same_d(fwd, -rec) ? 1 : 0;
        std::printf("CELL F07.C8 fwd_hit=%d swap_same_hit=%d swap_neg_hit=%d same_swap=%d "
                    "same_rec=%d opp_swap=%d opp_rec=%d fwd_out=",
                    std::isfinite(fwd) ? 1 : 0, std::isfinite(swp) ? 1 : 0, std::isfinite(rec) ? 1 : 0,
                    same_swp, same_rec, opp_swp, opp_rec);
        print_num(fwd);
        std::printf(" swap_same_out=");
        print_num(swp);
        std::printf(" swap_neg_out=");
        print_num(rec);
        std::printf("\n");
    }
    {
        const double pos = area_of(o, two, 0.5);
        const double neg = area_of(o, two, -0.5);
        const double refl = area_of(pt(0.0, 0.0), pt(2.0, -0.0), -0.5);
        const int opp = (std::isfinite(pos) && std::isfinite(neg) && same_d(pos, -neg)) ? 1 : 0;
        std::printf("CELL F07.C9 pos_hit=%d neg_hit=%d opp_sign=%d pos_out=",
                    std::isfinite(pos) ? 1 : 0, std::isfinite(neg) ? 1 : 0, opp);
        print_num(pos);
        std::printf(" neg_out=");
        print_num(neg);
        std::printf(" refl_hit=%d refl_out=", std::isfinite(refl) ? 1 : 0);
        print_num(refl);
        std::printf("\n");
    }
    {
        const double coin = area_of(pt(1.0, 1.0), pt(1.0, 1.0), arc_b);
        const double zb = area_of(o, two, 0.0);
        const double at = area_of(o, two, GEOMETRIC_EPS);
        const double above = area_of(o, two, 2.0e-6);
        const double huge = area_of(o, two, 1.0e300);
        std::printf("CELL F07.C10 coincident_hit=%d zero_bulge_hit=%d at_eps_hit=%d above_eps_hit=%d "
                    "huge_hit=%d coin_out=",
                    std::isfinite(coin) ? 1 : 0, std::isfinite(zb) ? 1 : 0, std::isfinite(at) ? 1 : 0,
                    std::isfinite(above) ? 1 : 0, std::isfinite(huge) ? 1 : 0);
        print_num(coin);
        std::printf(" zero_out=");
        print_num(zb);
        std::printf(" at_eps_out=");
        print_num(at);
        std::printf(" above_out=");
        print_num(above);
        std::printf(" huge_out=");
        print_num(huge);
        std::printf("\n");
    }
    {
        const double env = area_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const double lng = area_of(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13);
        const double tiny = area_of(o, two, 1.0e-12);
        const double mix = area_of(o, pt(MAX_COORDINATE, 1.0e-8), arc_b);
        std::printf("CELL F07.C11 env_hit=%d long_hit=%d tiny_hit=%d mix_hit=%d env_out=",
                    std::isfinite(env) ? 1 : 0, std::isfinite(lng) ? 1 : 0,
                    std::isfinite(tiny) ? 1 : 0, std::isfinite(mix) ? 1 : 0);
        print_num(env);
        std::printf(" long_out=");
        print_num(lng);
        std::printf(" mix_out=");
        print_num(mix);
        std::printf(" tiny_out=");
        print_num(tiny);
        std::printf("\n");
    }

    emit_pts_c1(donut, donut_b);
    emit_pts_c2(donut, donut_b);
    {
        const std::vector<Point2D> pzpts{pt(pz, pz), pt(2.0, pz)};
        const std::vector<Point2D> nzpts{pt(nz, nz), pt(2.0, nz)};
        const double ap = ring_of(pzpts, donut_b);
        const double an = ring_of(nzpts, donut_b);
        std::printf("CELL F08.pts.C3 pz_hit=%d nz_hit=%d pz_out=", std::isfinite(ap) ? 1 : 0,
                    std::isfinite(an) ? 1 : 0);
        print_num(ap);
        std::printf(" nz_out=");
        print_num(an);
        std::printf("\n");
    }
    {
        const std::vector<Point2D> negpts{pt(-2.0, 0.0), pt(0.0, 0.0)};
        const double an = ring_of(negpts, donut_b);
        std::printf("CELL F08.pts.C4 neg_hit=%d neg_out=", std::isfinite(an) ? 1 : 0);
        print_num(an);
        std::printf("\n");
    }
    {
        const std::vector<Point2D> env{pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0)};
        const std::vector<Point2D> dmax{pt(0.0, 0.0), pt(std::numeric_limits<double>::max(), 0.0)};
        const std::vector<Point2D> dmin{pt(0.0, 0.0), pt(std::numeric_limits<double>::min(), 0.0)};
        const std::vector<Point2D> den{pt(0.0, 0.0),
                                       pt(std::numeric_limits<double>::denorm_min(), 0.0)};
        const double aenv = ring_of(env, donut_b);
        const double admax = ring_of(dmax, donut_b);
        const double admin = ring_of(dmin, donut_b);
        const double aden = ring_of(den, donut_b);
        std::printf("CELL F08.pts.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out=",
                    std::isfinite(aenv) ? 1 : 0, std::isfinite(admax) ? 1 : 0,
                    std::isfinite(admin) ? 1 : 0, std::isfinite(aden) ? 1 : 0);
        print_num(aenv);
        std::printf(" dmax_out=");
        print_num(admax);
        std::printf("\n");
    }
    {
        const std::vector<Point2D> empty;
        const std::vector<Point2D> one{pt(0.0, 0.0)};
        const double a0 = ring_of(empty, donut_b);
        const double a1 = ring_of(one, donut_b);
        const double a2 = ring_of(donut, donut_b);
        const double a4 = ring_of(square, square_b);
        std::printf("CELL F08.pts.C6 empty_hit=%d one_hit=%d two_hit=%d four_hit=%d empty_out=",
                    std::isfinite(a0) ? 1 : 0, std::isfinite(a1) ? 1 : 0, std::isfinite(a2) ? 1 : 0,
                    std::isfinite(a4) ? 1 : 0);
        print_num(a0);
        std::printf(" one_out=");
        print_num(a1);
        std::printf(" two_out=");
        print_num(a2);
        std::printf(" four_out=");
        print_num(a4);
        std::printf("\n");
    }

    emit_bulges_c1(donut, donut_b);
    emit_bulges_c2(donut, donut_b);
    {
        const std::vector<double> pz_b{pz, pz};
        const std::vector<double> nz_b{nz, nz};
        const double ap = ring_of(donut, pz_b);
        const double an = ring_of(donut, nz_b);
        std::printf("CELL F08.bulges.C3 pz_hit=%d nz_hit=%d pz_out=", std::isfinite(ap) ? 1 : 0,
                    std::isfinite(an) ? 1 : 0);
        print_num(ap);
        std::printf(" nz_out=");
        print_num(an);
        std::printf("\n");
    }
    {
        const std::vector<double> neg_b{-1.0, -1.0};
        const double an = ring_of(donut, neg_b);
        std::printf("CELL F08.bulges.C4 neg_hit=%d neg_out=", std::isfinite(an) ? 1 : 0);
        print_num(an);
        std::printf("\n");
    }
    {
        const std::vector<double> dmin_b{std::numeric_limits<double>::min(), 1.0};
        const std::vector<double> den_b{std::numeric_limits<double>::denorm_min(), 1.0};
        const std::vector<double> dmax_b{std::numeric_limits<double>::max(), 1.0};
        const std::vector<double> maxc_b{MAX_COORDINATE, 1.0};
        const double admin = ring_of(donut, dmin_b);
        const double aden = ring_of(donut, den_b);
        const double admax = ring_of(donut, dmax_b);
        const double amax = ring_of(donut, maxc_b);
        std::printf("CELL F08.bulges.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d "
                    "dmin_out=",
                    std::isfinite(admin) ? 1 : 0, std::isfinite(aden) ? 1 : 0,
                    std::isfinite(admax) ? 1 : 0, std::isfinite(amax) ? 1 : 0);
        print_num(admin);
        std::printf(" dmax_out=");
        print_num(admax);
        std::printf(" maxcoord_out=");
        print_num(amax);
        std::printf("\n");
    }
    {
        const std::vector<double> empty;
        const std::vector<double> one{1.0};
        const std::vector<double> three{1.0, 1.0, 1.0};
        const double a0 = ring_of(donut, empty);
        const double a1 = ring_of(donut, one);
        const double a2 = ring_of(donut, donut_b);
        const double a3 = ring_of(donut, three);
        const double asq = ring_of(square, empty);
        std::printf("CELL F08.bulges.C6 empty_hit=%d one_hit=%d two_hit=%d three_hit=%d "
                    "square_empty_hit=%d empty_out=",
                    std::isfinite(a0) ? 1 : 0, std::isfinite(a1) ? 1 : 0, std::isfinite(a2) ? 1 : 0,
                    std::isfinite(a3) ? 1 : 0, std::isfinite(asq) ? 1 : 0);
        print_num(a0);
        std::printf(" one_out=");
        print_num(a1);
        std::printf(" two_out=");
        print_num(a2);
        std::printf(" three_out=");
        print_num(a3);
        std::printf(" square_empty_out=");
        print_num(asq);
        std::printf("\n");
    }

    {
        const double fwd = ring_of(square, square_b);
        const std::vector<Point2D> rev{pt(0.0, 0.0), pt(0.0, 2.0), pt(2.0, 2.0), pt(2.0, 0.0)};
        const double swapped = ring_of(rev, square_b);
        const std::vector<Point2D> donut_rev{pt(2.0, 0.0), pt(0.0, 0.0)};
        const std::vector<double> donut_neg{-1.0, -1.0};
        const double d_fwd = ring_of(donut, donut_b);
        const double d_rev = ring_of(donut_rev, donut_neg);
        const int opp_sq = same_d(fwd, -swapped) ? 1 : 0;
        const int same_donut = same_d(d_fwd, d_rev) ? 1 : 0;
        std::printf("CELL F08.C8 fwd_hit=%d swap_hit=%d donut_hit=%d opp_square=%d same_donut_rev=%d "
                    "fwd_out=",
                    std::isfinite(fwd) ? 1 : 0, std::isfinite(swapped) ? 1 : 0,
                    std::isfinite(d_fwd) ? 1 : 0, opp_sq, same_donut);
        print_num(fwd);
        std::printf(" swap_out=");
        print_num(swapped);
        std::printf(" donut_out=");
        print_num(d_fwd);
        std::printf(" donut_rev_out=");
        print_num(d_rev);
        std::printf("\n");
    }
    {
        const double pos = ring_of(donut, donut_b);
        const std::vector<double> neg_b{-1.0, -1.0};
        const double neg = ring_of(donut, neg_b);
        const std::vector<Point2D> refl{pt(0.0, -0.0), pt(2.0, -0.0)};
        const double r = ring_of(refl, neg_b);
        const int opp = same_d(pos, -neg) ? 1 : 0;
        std::printf("CELL F08.C9 pos_hit=%d neg_hit=%d opp_sign=%d pos_out=",
                    std::isfinite(pos) ? 1 : 0, std::isfinite(neg) ? 1 : 0, opp);
        print_num(pos);
        std::printf(" neg_out=");
        print_num(neg);
        std::printf(" refl_hit=%d refl_out=", std::isfinite(r) ? 1 : 0);
        print_num(r);
        std::printf("\n");
    }
    {
        const std::vector<Point2D> empty;
        const std::vector<Point2D> one{pt(1.0, 1.0)};
        const std::vector<Point2D> coin{pt(1.0, 1.0), pt(1.0, 1.0)};
        const std::vector<double> zb{0.0, 0.0};
        const double a0 = ring_of(empty, zb);
        const double a1 = ring_of(one, zb);
        const double ac = ring_of(coin, donut_b);
        const double az = ring_of(donut, zb);
        const double asq = ring_of(square, square_b);
        std::printf("CELL F08.C10 empty_hit=%d one_hit=%d coin_hit=%d zero_bulge_hit=%d "
                    "square_hit=%d empty_out=",
                    std::isfinite(a0) ? 1 : 0, std::isfinite(a1) ? 1 : 0, std::isfinite(ac) ? 1 : 0,
                    std::isfinite(az) ? 1 : 0, std::isfinite(asq) ? 1 : 0);
        print_num(a0);
        std::printf(" one_out=");
        print_num(a1);
        std::printf(" coin_out=");
        print_num(ac);
        std::printf(" zero_out=");
        print_num(az);
        std::printf(" square_out=");
        print_num(asq);
        std::printf("\n");
    }
    {
        const double nanv = nan;
        const double pinfv = pinf;
        const double ninfv = ninf;
        const std::vector<double> over_nan{1.0, 1.0, nanv};
        const std::vector<double> over_pinf{1.0, 1.0, pinfv};
        const std::vector<double> over_ninf{1.0, 1.0, ninfv};
        const std::vector<double> short_b{1.0};
        const double base = ring_of(donut, donut_b);
        const double an = ring_of(donut, over_nan);
        const double ap = ring_of(donut, over_pinf);
        const double ai = ring_of(donut, over_ninf);
        const double ashort = ring_of(donut, short_b);
        const double vnan[3] = {1.0, 1.0, nanv};
        const double vpinf[3] = {1.0, 1.0, pinfv};
        const double vninf[3] = {1.0, 1.0, ninfv};
        std::printf("CELL F08.C11 base_n=2 base_hit=%d short_hit=%d over_nan_in=",
                    std::isfinite(base) ? 1 : 0, std::isfinite(ashort) ? 1 : 0);
        print_vec(vnan, 3);
        print_area_result("over_nan", an);
        std::printf(" over_pinf_in=");
        print_vec(vpinf, 3);
        print_area_result("over_pinf", ap);
        std::printf(" over_ninf_in=");
        print_vec(vninf, 3);
        print_area_result("over_ninf", ai);
        std::printf(" base_out=");
        print_num(base);
        std::printf(" short_out=");
        print_num(ashort);
        std::printf("\n");
    }

    return g_sink == 0.0 ? 1 : 0;
}
