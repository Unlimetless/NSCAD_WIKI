// Probe-matrix batch 4: Geometry::bulge_midpoint (F05) and Geometry::bulge_segment_length (F06).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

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

bool same_pt(const Point2D& a, const Point2D& b) { return same_d(a.x, b.x) && same_d(a.y, b.y); }

bool finite_pt(const Point2D& p) { return std::isfinite(p.x) && std::isfinite(p.y); }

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

void print_vec2(double a, double b) {
    std::printf("[");
    print_num(a);
    std::printf(",");
    print_num(b);
    std::printf("]");
}

Point2D mid_of(const Point2D& p1, const Point2D& p2, double bulge) {
    const Point2D m = Geometry::bulge_midpoint(p1, p2, vol(bulge));
    g_sink += m.x;
    g_sink += m.y;
    return m;
}

double len_of(const Point2D& p1, const Point2D& p2, double bulge) {
    const double L = Geometry::bulge_segment_length(p1, p2, vol(bulge));
    g_sink += L;
    return L;
}

void print_mid_result(const char* prefix, const Point2D& m) {
    const int hit = finite_pt(m) ? 1 : 0;
    std::printf(" %s_hit=%d %s_out_x=", prefix, hit, prefix);
    print_num(m.x);
    std::printf(" %s_out_y=", prefix);
    print_num(m.y);
}

void print_len_result(const char* prefix, double L) {
    const int hit = std::isfinite(L) ? 1 : 0;
    std::printf(" %s_hit=%d %s_out=", prefix, hit, prefix);
    print_num(L);
}

void emit_mid_p_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                   bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D dx = pt(nan, base_p.y);
    const Point2D dy = pt(base_p.x, nan);
    const Point2D mx = drive_p1 ? mid_of(dx, other, bulge) : mid_of(other, dx, bulge);
    const Point2D my = drive_p1 ? mid_of(dy, other, bulge) : mid_of(other, dy, bulge);
    std::printf("CELL %s nan_x_in=", cell);
    print_vec2(nan, base_p.y);
    print_mid_result("nan_x", mx);
    std::printf(" nan_y_in=");
    print_vec2(base_p.x, nan);
    print_mid_result("nan_y", my);
    std::printf("\n");
}

void emit_mid_p_c2(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                   bool drive_p1) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? mid_of(d, other, bulge) : mid_of(other, d, bulge);
    };
    const Point2D mpx = drive(pinf, base_p.y);
    const Point2D mnx = drive(ninf, base_p.y);
    const Point2D mpy = drive(base_p.x, pinf);
    const Point2D mny = drive(base_p.x, ninf);
    std::printf("CELL %s pinf_x_in=", cell);
    print_vec2(pinf, base_p.y);
    print_mid_result("pinf_x", mpx);
    std::printf(" ninf_x_in=");
    print_vec2(ninf, base_p.y);
    print_mid_result("ninf_x", mnx);
    std::printf(" pinf_y_in=");
    print_vec2(base_p.x, pinf);
    print_mid_result("pinf_y", mpy);
    std::printf(" ninf_y_in=");
    print_vec2(base_p.x, ninf);
    print_mid_result("ninf_y", mny);
    std::printf("\n");
}

void emit_len_p_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                   bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D dx = pt(nan, base_p.y);
    const Point2D dy = pt(base_p.x, nan);
    const double lx = drive_p1 ? len_of(dx, other, bulge) : len_of(other, dx, bulge);
    const double ly = drive_p1 ? len_of(dy, other, bulge) : len_of(other, dy, bulge);
    std::printf("CELL %s nan_x_in=", cell);
    print_vec2(nan, base_p.y);
    print_len_result("nan_x", lx);
    std::printf(" nan_y_in=");
    print_vec2(base_p.x, nan);
    print_len_result("nan_y", ly);
    std::printf("\n");
}

void emit_len_p_c2(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                   bool drive_p1) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? len_of(d, other, bulge) : len_of(other, d, bulge);
    };
    const double lpx = drive(pinf, base_p.y);
    const double lnx = drive(ninf, base_p.y);
    const double lpy = drive(base_p.x, pinf);
    const double lny = drive(base_p.x, ninf);
    std::printf("CELL %s pinf_x_in=", cell);
    print_vec2(pinf, base_p.y);
    print_len_result("pinf_x", lpx);
    std::printf(" ninf_x_in=");
    print_vec2(ninf, base_p.y);
    print_len_result("ninf_x", lnx);
    std::printf(" pinf_y_in=");
    print_vec2(base_p.x, pinf);
    print_len_result("pinf_y", lpy);
    std::printf(" ninf_y_in=");
    print_vec2(base_p.x, ninf);
    print_len_result("ninf_y", lny);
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

    emit_mid_p_c1("F05.p1.C1", o, two, arc_b, true);
    emit_mid_p_c2("F05.p1.C2", o, two, arc_b, true);
    {
        const Point2D mpp = mid_of(pt(pz, pz), two, arc_b);
        const Point2D mnn = mid_of(pt(nz, nz), pt(2.0, nz), arc_b);
        const Point2D mmix = mid_of(pt(nz, pz), pt(2.0, nz), arc_b);
        std::printf("CELL F05.p1.C3 pz_hit=%d nz_hit=%d mix_hit=%d pz_out_x=", finite_pt(mpp) ? 1 : 0,
                    finite_pt(mnn) ? 1 : 0, finite_pt(mmix) ? 1 : 0);
        print_num(mpp.x);
        std::printf(" pz_out_y=");
        print_num(mpp.y);
        std::printf(" nz_out_x=");
        print_num(mnn.x);
        std::printf(" nz_out_y=");
        print_num(mnn.y);
        std::printf("\n");
    }
    {
        const Point2D mn = mid_of(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b);
        std::printf("CELL F05.p1.C4 neg_hit=%d neg_out_x=", finite_pt(mn) ? 1 : 0);
        print_num(mn.x);
        std::printf(" neg_out_y=");
        print_num(mn.y);
        std::printf("\n");
    }
    {
        const Point2D mmax = mid_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const Point2D mdmax = mid_of(pt(std::numeric_limits<double>::max(), 0.0), two, arc_b);
        const Point2D mdmin = mid_of(pt(std::numeric_limits<double>::min(), 0.0), two, arc_b);
        const Point2D mden = mid_of(pt(std::numeric_limits<double>::denorm_min(), 0.0), two, arc_b);
        std::printf("CELL F05.p1.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out_x=",
                    finite_pt(mmax) ? 1 : 0, finite_pt(mdmax) ? 1 : 0, finite_pt(mdmin) ? 1 : 0,
                    finite_pt(mden) ? 1 : 0);
        print_num(mmax.x);
        std::printf(" maxcoord_out_y=");
        print_num(mmax.y);
        std::printf(" dmax_out_x=");
        print_num(mdmax.x);
        std::printf(" dmax_out_y=");
        print_num(mdmax.y);
        std::printf(" dmin_out_x=");
        print_num(mdmin.x);
        std::printf(" dmin_out_y=");
        print_num(mdmin.y);
        std::printf("\n");
    }

    emit_mid_p_c1("F05.p2.C1", two, o, arc_b, false);
    emit_mid_p_c2("F05.p2.C2", two, o, arc_b, false);
    {
        const Point2D mpp = mid_of(o, pt(2.0, pz), arc_b);
        const Point2D mnn = mid_of(pt(nz, nz), pt(2.0, nz), arc_b);
        std::printf("CELL F05.p2.C3 pz_hit=%d nz_hit=%d pz_out_x=", finite_pt(mpp) ? 1 : 0,
                    finite_pt(mnn) ? 1 : 0);
        print_num(mpp.x);
        std::printf(" pz_out_y=");
        print_num(mpp.y);
        std::printf("\n");
    }
    {
        const Point2D mn = mid_of(pt(0.0, 0.0), pt(-3.0, -4.0), arc_b);
        std::printf("CELL F05.p2.C4 neg_hit=%d neg_out_x=", finite_pt(mn) ? 1 : 0);
        print_num(mn.x);
        std::printf(" neg_out_y=");
        print_num(mn.y);
        std::printf("\n");
    }
    {
        const Point2D mmax = mid_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const Point2D mdmax = mid_of(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const Point2D mdmin = mid_of(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b);
        const Point2D mden = mid_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b);
        std::printf("CELL F05.p2.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out_x=",
                    finite_pt(mmax) ? 1 : 0, finite_pt(mdmax) ? 1 : 0, finite_pt(mdmin) ? 1 : 0,
                    finite_pt(mden) ? 1 : 0);
        print_num(mmax.x);
        std::printf(" maxcoord_out_y=");
        print_num(mmax.y);
        std::printf(" dmax_out_x=");
        print_num(mdmax.x);
        std::printf(" dmax_out_y=");
        print_num(mdmax.y);
        std::printf("\n");
    }

    {
        const Point2D mn = mid_of(o, two, nan);
        std::printf("CELL F05.bulge.C1 val_in=nan");
        print_mid_result("val", mn);
        std::printf("\n");
    }
    {
        const Point2D mp = mid_of(o, two, pinf);
        const Point2D mn = mid_of(o, two, ninf);
        std::printf("CELL F05.bulge.C2 pinf_in=+inf");
        print_mid_result("pinf", mp);
        std::printf(" ninf_in=-inf");
        print_mid_result("ninf", mn);
        std::printf("\n");
    }
    {
        const Point2D mp = mid_of(o, two, pz);
        const Point2D mn = mid_of(o, two, nz);
        std::printf("CELL F05.bulge.C3 pz_hit=%d nz_hit=%d pz_out_x=", finite_pt(mp) ? 1 : 0,
                    finite_pt(mn) ? 1 : 0);
        print_num(mp.x);
        std::printf(" pz_out_y=");
        print_num(mp.y);
        std::printf(" nz_out_x=");
        print_num(mn.x);
        std::printf(" nz_out_y=");
        print_num(mn.y);
        std::printf("\n");
    }
    {
        const Point2D mn = mid_of(o, two, -1.0);
        std::printf("CELL F05.bulge.C4 neg_hit=%d neg_out_x=", finite_pt(mn) ? 1 : 0);
        print_num(mn.x);
        std::printf(" neg_out_y=");
        print_num(mn.y);
        std::printf("\n");
    }
    {
        const Point2D mdmin = mid_of(o, two, std::numeric_limits<double>::min());
        const Point2D mden = mid_of(o, two, std::numeric_limits<double>::denorm_min());
        const Point2D mdmax = mid_of(o, two, std::numeric_limits<double>::max());
        const Point2D mmax = mid_of(o, two, MAX_COORDINATE);
        std::printf("CELL F05.bulge.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d "
                    "dmin_out_x=",
                    finite_pt(mdmin) ? 1 : 0, finite_pt(mden) ? 1 : 0, finite_pt(mdmax) ? 1 : 0,
                    finite_pt(mmax) ? 1 : 0);
        print_num(mdmin.x);
        std::printf(" dmin_out_y=");
        print_num(mdmin.y);
        std::printf(" dmax_out_x=");
        print_num(mdmax.x);
        std::printf(" dmax_out_y=");
        print_num(mdmax.y);
        std::printf(" maxcoord_out_x=");
        print_num(mmax.x);
        std::printf(" maxcoord_out_y=");
        print_num(mmax.y);
        std::printf("\n");
    }

    {
        const Point2D fwd = mid_of(o, two, 0.5);
        const Point2D swp = mid_of(two, o, 0.5);
        const Point2D rec = mid_of(two, o, -0.5);
        const int same_rec = same_pt(fwd, rec) ? 1 : 0;
        const int same_swp = same_pt(fwd, swp) ? 1 : 0;
        std::printf("CELL F05.C8 fwd_hit=%d swap_same_hit=%d swap_neg_hit=%d same_swap=%d "
                    "same_rec=%d fwd_out_x=",
                    finite_pt(fwd) ? 1 : 0, finite_pt(swp) ? 1 : 0, finite_pt(rec) ? 1 : 0, same_swp,
                    same_rec);
        print_num(fwd.x);
        std::printf(" fwd_out_y=");
        print_num(fwd.y);
        std::printf(" swap_same_out_x=");
        print_num(swp.x);
        std::printf(" swap_same_out_y=");
        print_num(swp.y);
        std::printf(" swap_neg_out_x=");
        print_num(rec.x);
        std::printf(" swap_neg_out_y=");
        print_num(rec.y);
        std::printf("\n");
    }
    {
        const Point2D pos = mid_of(o, two, 0.5);
        const Point2D neg = mid_of(o, two, -0.5);
        const Point2D refl = mid_of(pt(0.0, 0.0), pt(2.0, -0.0), -0.5);
        const int opp_y = (finite_pt(pos) && finite_pt(neg) && same_d(pos.x, neg.x) &&
                           same_d(pos.y, -neg.y))
                              ? 1
                              : 0;
        std::printf("CELL F05.C9 pos_hit=%d neg_hit=%d opp_y=%d pos_out_x=", finite_pt(pos) ? 1 : 0,
                    finite_pt(neg) ? 1 : 0, opp_y);
        print_num(pos.x);
        std::printf(" pos_out_y=");
        print_num(pos.y);
        std::printf(" neg_out_x=");
        print_num(neg.x);
        std::printf(" neg_out_y=");
        print_num(neg.y);
        std::printf(" refl_hit=%d\n", finite_pt(refl) ? 1 : 0);
    }
    {
        const Point2D coin = mid_of(pt(1.0, 1.0), pt(1.0, 1.0), arc_b);
        const Point2D zb = mid_of(o, two, 0.0);
        const Point2D at = mid_of(o, two, GEOMETRIC_EPS);
        const Point2D above = mid_of(o, two, 2.0e-6);
        const Point2D huge = mid_of(o, two, 1.0e300);
        std::printf("CELL F05.C10 coincident_hit=%d zero_bulge_hit=%d at_eps_hit=%d above_eps_hit=%d "
                    "huge_hit=%d coin_out_x=",
                    finite_pt(coin) ? 1 : 0, finite_pt(zb) ? 1 : 0, finite_pt(at) ? 1 : 0,
                    finite_pt(above) ? 1 : 0, finite_pt(huge) ? 1 : 0);
        print_num(coin.x);
        std::printf(" coin_out_y=");
        print_num(coin.y);
        std::printf(" zero_out_x=");
        print_num(zb.x);
        std::printf(" zero_out_y=");
        print_num(zb.y);
        std::printf(" at_eps_out_x=");
        print_num(at.x);
        std::printf(" at_eps_out_y=");
        print_num(at.y);
        std::printf(" above_out_x=");
        print_num(above.x);
        std::printf(" above_out_y=");
        print_num(above.y);
        std::printf(" huge_out_x=");
        print_num(huge.x);
        std::printf(" huge_out_y=");
        print_num(huge.y);
        std::printf("\n");
    }
    {
        const Point2D env = mid_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const Point2D lng = mid_of(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13);
        const Point2D tiny = mid_of(o, two, 1.0e-12);
        const Point2D mix = mid_of(o, pt(MAX_COORDINATE, 1.0e-8), arc_b);
        std::printf("CELL F05.C11 env_hit=%d long_hit=%d tiny_hit=%d mix_hit=%d env_out_x=",
                    finite_pt(env) ? 1 : 0, finite_pt(lng) ? 1 : 0, finite_pt(tiny) ? 1 : 0,
                    finite_pt(mix) ? 1 : 0);
        print_num(env.x);
        std::printf(" env_out_y=");
        print_num(env.y);
        std::printf(" long_out_x=");
        print_num(lng.x);
        std::printf(" long_out_y=");
        print_num(lng.y);
        std::printf(" mix_out_x=");
        print_num(mix.x);
        std::printf(" mix_out_y=");
        print_num(mix.y);
        std::printf(" tiny_out_x=");
        print_num(tiny.x);
        std::printf(" tiny_out_y=");
        print_num(tiny.y);
        std::printf("\n");
    }

    emit_len_p_c1("F06.p1.C1", o, two, arc_b, true);
    emit_len_p_c2("F06.p1.C2", o, two, arc_b, true);
    {
        const double lpp = len_of(pt(pz, pz), two, arc_b);
        const double lnn = len_of(pt(nz, nz), pt(2.0, nz), arc_b);
        const double lmix = len_of(pt(nz, pz), pt(2.0, nz), arc_b);
        std::printf("CELL F06.p1.C3 pz_hit=%d nz_hit=%d mix_hit=%d pz_out=", std::isfinite(lpp) ? 1 : 0,
                    std::isfinite(lnn) ? 1 : 0, std::isfinite(lmix) ? 1 : 0);
        print_num(lpp);
        std::printf(" nz_out=");
        print_num(lnn);
        std::printf("\n");
    }
    {
        const double ln = len_of(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b);
        std::printf("CELL F06.p1.C4 neg_hit=%d neg_out=", std::isfinite(ln) ? 1 : 0);
        print_num(ln);
        std::printf("\n");
    }
    {
        const double lmax = len_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const double ldmax = len_of(pt(std::numeric_limits<double>::max(), 0.0), two, arc_b);
        const double ldmin = len_of(pt(std::numeric_limits<double>::min(), 0.0), two, arc_b);
        const double lden = len_of(pt(std::numeric_limits<double>::denorm_min(), 0.0), two, arc_b);
        std::printf("CELL F06.p1.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out=",
                    std::isfinite(lmax) ? 1 : 0, std::isfinite(ldmax) ? 1 : 0,
                    std::isfinite(ldmin) ? 1 : 0, std::isfinite(lden) ? 1 : 0);
        print_num(lmax);
        std::printf(" dmax_out=");
        print_num(ldmax);
        std::printf(" dmin_out=");
        print_num(ldmin);
        std::printf(" denorm_out=");
        print_num(lden);
        std::printf("\n");
    }

    emit_len_p_c1("F06.p2.C1", two, o, arc_b, false);
    emit_len_p_c2("F06.p2.C2", two, o, arc_b, false);
    {
        const double lpp = len_of(o, pt(2.0, pz), arc_b);
        const double lnn = len_of(pt(nz, nz), pt(2.0, nz), arc_b);
        std::printf("CELL F06.p2.C3 pz_hit=%d nz_hit=%d pz_out=", std::isfinite(lpp) ? 1 : 0,
                    std::isfinite(lnn) ? 1 : 0);
        print_num(lpp);
        std::printf("\n");
    }
    {
        const double ln = len_of(pt(0.0, 0.0), pt(-3.0, -4.0), arc_b);
        std::printf("CELL F06.p2.C4 neg_hit=%d neg_out=", std::isfinite(ln) ? 1 : 0);
        print_num(ln);
        std::printf("\n");
    }
    {
        const double lmax = len_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const double ldmax = len_of(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const double ldmin = len_of(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b);
        const double lden = len_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b);
        std::printf("CELL F06.p2.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out=",
                    std::isfinite(lmax) ? 1 : 0, std::isfinite(ldmax) ? 1 : 0,
                    std::isfinite(ldmin) ? 1 : 0, std::isfinite(lden) ? 1 : 0);
        print_num(lmax);
        std::printf(" dmax_out=");
        print_num(ldmax);
        std::printf("\n");
    }

    {
        const double ln = len_of(o, two, nan);
        std::printf("CELL F06.bulge.C1 val_in=nan");
        print_len_result("val", ln);
        std::printf("\n");
    }
    {
        const double lp = len_of(o, two, pinf);
        const double ln = len_of(o, two, ninf);
        std::printf("CELL F06.bulge.C2 pinf_in=+inf");
        print_len_result("pinf", lp);
        std::printf(" ninf_in=-inf");
        print_len_result("ninf", ln);
        std::printf("\n");
    }
    {
        const double lp = len_of(o, two, pz);
        const double ln = len_of(o, two, nz);
        std::printf("CELL F06.bulge.C3 pz_hit=%d nz_hit=%d pz_out=", std::isfinite(lp) ? 1 : 0,
                    std::isfinite(ln) ? 1 : 0);
        print_num(lp);
        std::printf(" nz_out=");
        print_num(ln);
        std::printf("\n");
    }
    {
        const double ln = len_of(o, two, -1.0);
        std::printf("CELL F06.bulge.C4 neg_hit=%d neg_out=", std::isfinite(ln) ? 1 : 0);
        print_num(ln);
        std::printf("\n");
    }
    {
        const double ldmin = len_of(o, two, std::numeric_limits<double>::min());
        const double lden = len_of(o, two, std::numeric_limits<double>::denorm_min());
        const double ldmax = len_of(o, two, std::numeric_limits<double>::max());
        const double lmax = len_of(o, two, MAX_COORDINATE);
        std::printf("CELL F06.bulge.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d "
                    "dmin_out=",
                    std::isfinite(ldmin) ? 1 : 0, std::isfinite(lden) ? 1 : 0,
                    std::isfinite(ldmax) ? 1 : 0, std::isfinite(lmax) ? 1 : 0);
        print_num(ldmin);
        std::printf(" dmax_out=");
        print_num(ldmax);
        std::printf(" maxcoord_out=");
        print_num(lmax);
        std::printf("\n");
    }

    {
        const double fwd = len_of(o, two, 0.5);
        const double swp = len_of(two, o, 0.5);
        const double rec = len_of(two, o, -0.5);
        const int same_swp = same_d(fwd, swp) ? 1 : 0;
        const int same_rec = same_d(fwd, rec) ? 1 : 0;
        std::printf("CELL F06.C8 fwd_hit=%d swap_same_hit=%d swap_neg_hit=%d same_swap=%d "
                    "same_rec=%d fwd_out=",
                    std::isfinite(fwd) ? 1 : 0, std::isfinite(swp) ? 1 : 0, std::isfinite(rec) ? 1 : 0,
                    same_swp, same_rec);
        print_num(fwd);
        std::printf(" swap_same_out=");
        print_num(swp);
        std::printf(" swap_neg_out=");
        print_num(rec);
        std::printf("\n");
    }
    {
        const double pos = len_of(o, two, 0.5);
        const double neg = len_of(o, two, -0.5);
        const double refl = len_of(pt(0.0, 0.0), pt(2.0, -0.0), -0.5);
        const int same_sign = same_d(pos, neg) ? 1 : 0;
        std::printf("CELL F06.C9 pos_hit=%d neg_hit=%d same_sign=%d pos_out=",
                    std::isfinite(pos) ? 1 : 0, std::isfinite(neg) ? 1 : 0, same_sign);
        print_num(pos);
        std::printf(" neg_out=");
        print_num(neg);
        std::printf(" refl_hit=%d refl_out=", std::isfinite(refl) ? 1 : 0);
        print_num(refl);
        std::printf("\n");
    }
    {
        const double coin = len_of(pt(1.0, 1.0), pt(1.0, 1.0), arc_b);
        const double zb = len_of(o, two, 0.0);
        const double at = len_of(o, two, GEOMETRIC_EPS);
        const double above = len_of(o, two, 2.0e-6);
        const double huge = len_of(o, two, 1.0e300);
        std::printf("CELL F06.C10 coincident_hit=%d zero_bulge_hit=%d at_eps_hit=%d above_eps_hit=%d "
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
        const double env = len_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const double lng = len_of(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13);
        const double tiny = len_of(o, two, 1.0e-12);
        const double mix = len_of(o, pt(MAX_COORDINATE, 1.0e-8), arc_b);
        std::printf("CELL F06.C11 env_hit=%d long_hit=%d tiny_hit=%d mix_hit=%d env_out=",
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

    return g_sink == 0.0 ? 1 : 0;
}
