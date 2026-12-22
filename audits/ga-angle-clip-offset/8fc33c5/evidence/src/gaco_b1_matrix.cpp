// Probe driver for ga-angle-clip-offset probe-matrix batch 1.
// Functions: signed_area, angle, normalize_angle, clip_line_to_box.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

static volatile double g_sink = 0.0;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static const char* fmt(double x, char* buf, std::size_t n) {
    if (std::isnan(x)) {
        std::snprintf(buf, n, "nan");
    } else if (std::isinf(x)) {
        std::snprintf(buf, n, x > 0.0 ? "+inf" : "-inf");
    } else {
        std::snprintf(buf, n, "%.17g", x);
    }
    return buf;
}

static void print_vec(const double* v, int n) {
    char buf[64];
    std::fputc('[', stdout);
    for (int i = 0; i < n; ++i) {
        if (i) {
            std::fputc(',', stdout);
        }
        std::fputs(fmt(v[i], buf, sizeof buf), stdout);
    }
    std::fputc(']', stdout);
}

static Bounds2D box_of(double xmin, double ymin, double xmax, double ymax) {
    Bounds2D b;
    b.min_pt = vp(xmin, ymin);
    b.max_pt = vp(xmax, ymax);
    b.empty = false;
    return b;
}

static int hit_of(const Geometry::ClipLineResult& r) {
    return r.intersects ? 1 : 0;
}

static double area_of(const std::vector<Point2D>& pts) {
    const double a = Geometry::signed_area(std::span<const Point2D>(pts.data(), pts.size()));
    g_sink = a;
    return a;
}

static double ang_of(Point2D from, Point2D to) {
    const double a = Geometry::angle(from, to);
    g_sink = a;
    return a;
}

static double nrm_of(double rad) {
    const double a = Geometry::normalize_angle(vd(rad));
    g_sink = a;
    return a;
}

static Geometry::ClipLineResult clip_of(Point2D p1, Point2D p2, const Bounds2D& box) {
    Geometry::ClipLineResult r = Geometry::clip_line_to_box(p1, p2, box);
    g_sink = r.enter.x + r.exit.x;
    return r;
}

int main() {
    const double nanv = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -std::numeric_limits<double>::infinity();
    const double pz = 0.0;
    const double nz = -0.0;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    char b0[64], b1[64], b2[64], b3[64], b4[64], b5[64], b6[64], b7[64];

    // ----- F01 signed_area -----
    {
        std::vector<Point2D> base = {vp(0, 0), vp(4, 0), vp(0, 3)};
        const int n = 3;
        double leaves[6] = {0, 0, 4, 0, 0, 3};

        std::printf("CELL F01.pts.C1 in_n=%d", n);
        for (int k = 0; k < 6; ++k) {
            double drive[6];
            for (int j = 0; j < 6; ++j) {
                drive[j] = leaves[j];
            }
            drive[k] = nanv;
            std::vector<Point2D> pts = {vp(drive[0], drive[1]), vp(drive[2], drive[3]),
                                        vp(drive[4], drive[5])};
            const double out = area_of(pts);
            static const char* names[6] = {"i0_x", "i0_y", "i1_x", "i1_y", "i2_x", "i2_y"};
            std::printf(" nan_%s_in=", names[k]);
            print_vec(drive, 6);
            std::printf(" nan_%s_out=%s", names[k], fmt(out, b0, sizeof b0));
        }
        std::printf("\n");

        std::printf("CELL F01.pts.C2 in_n=%d", n);
        for (int k = 0; k < 6; ++k) {
            static const char* names[6] = {"i0_x", "i0_y", "i1_x", "i1_y", "i2_x", "i2_y"};
            for (int s = 0; s < 2; ++s) {
                const double infv = (s == 0) ? pinf : ninf;
                const char* tag = (s == 0) ? "pinf" : "ninf";
                double drive[6];
                for (int j = 0; j < 6; ++j) {
                    drive[j] = leaves[j];
                }
                drive[k] = infv;
                std::vector<Point2D> pts = {vp(drive[0], drive[1]), vp(drive[2], drive[3]),
                                            vp(drive[4], drive[5])};
                const double out = area_of(pts);
                std::printf(" %s_%s_in=", tag, names[k]);
                print_vec(drive, 6);
                std::printf(" %s_%s_out=%s", tag, names[k], fmt(out, b0, sizeof b0));
            }
        }
        std::printf("\n");

        std::vector<Point2D> zp = {vp(pz, pz), vp(4, pz), vp(pz, 3)};
        std::vector<Point2D> zn = {vp(nz, nz), vp(4, nz), vp(nz, 3)};
        std::printf("CELL F01.pts.C3 in_n=3 posz_out=%s negz_out=%s\n",
                    fmt(area_of(zp), b0, sizeof b0), fmt(area_of(zn), b1, sizeof b1));

        std::vector<Point2D> neg = {vp(-4, -3), vp(0, -3), vp(-4, 0)};
        std::printf("CELL F01.pts.C4 in_n=3 neg_out=%s\n", fmt(area_of(neg), b0, sizeof b0));

        std::vector<Point2D> env = {vp(0, 0), vp(MAX_COORDINATE, 0), vp(0, MAX_COORDINATE)};
        std::vector<Point2D> mx = {vp(0, 0), vp(dmax, 0), vp(0, dmax)};
        std::vector<Point2D> mn = {vp(0, 0), vp(dmin, 0), vp(0, dmin)};
        std::vector<Point2D> dn = {vp(0, 0), vp(denorm, 0), vp(0, denorm)};
        std::printf("CELL F01.pts.C5 in_n=3 env_out=%s dmax_out=%s dmin_out=%s denorm_out=%s\n",
                    fmt(area_of(env), b0, sizeof b0), fmt(area_of(mx), b1, sizeof b1),
                    fmt(area_of(mn), b2, sizeof b2), fmt(area_of(dn), b3, sizeof b3));

        std::vector<Point2D> n0;
        std::vector<Point2D> n1 = {vp(1, 1)};
        std::vector<Point2D> n2 = {vp(0, 0), vp(1, 0)};
        std::vector<Point2D> n3 = {vp(0, 0), vp(4, 0), vp(0, 3)};
        std::vector<Point2D> n4 = {vp(0, 0), vp(4, 0), vp(4, 3), vp(0, 3)};
        std::printf("CELL F01.pts.C6 n0_out=%s n1_out=%s n2_out=%s n3_out=%s n4_out=%s\n",
                    fmt(area_of(n0), b0, sizeof b0), fmt(area_of(n1), b1, sizeof b1),
                    fmt(area_of(n2), b2, sizeof b2), fmt(area_of(n3), b3, sizeof b3),
                    fmt(area_of(n4), b4, sizeof b4));

        std::vector<Point2D> fwd = {vp(0, 0), vp(4, 0), vp(0, 3)};
        std::vector<Point2D> rev = {vp(0, 0), vp(0, 3), vp(4, 0)};
        std::printf("CELL F01.C8 fwd_out=%s rev_out=%s\n",
                    fmt(area_of(fwd), b0, sizeof b0), fmt(area_of(rev), b1, sizeof b1));

        std::vector<Point2D> ccw = {vp(0, 0), vp(4, 0), vp(0, 3)};
        std::vector<Point2D> cw = {vp(0, 0), vp(4, 0), vp(0, -3)};
        std::printf("CELL F01.C9 ccw_out=%s cw_out=%s\n",
                    fmt(area_of(ccw), b0, sizeof b0), fmt(area_of(cw), b1, sizeof b1));

        std::vector<Point2D> col = {vp(0, 0), vp(1, 0), vp(2, 0)};
        std::vector<Point2D> same = {vp(1, 1), vp(1, 1), vp(1, 1)};
        std::printf("CELL F01.C10 col_out=%s same_out=%s\n",
                    fmt(area_of(col), b0, sizeof b0), fmt(area_of(same), b1, sizeof b1));

        std::vector<Point2D> far = {vp(MAX_COORDINATE, MAX_COORDINATE),
                                    vp(MAX_COORDINATE - 4, MAX_COORDINATE),
                                    vp(MAX_COORDINATE, MAX_COORDINATE - 3)};
        std::printf("CELL F01.C11 in_n=3 local_out=%s far_out=%s\n",
                    fmt(area_of(fwd), b0, sizeof b0), fmt(area_of(far), b1, sizeof b1));
    }

    // ----- F02 angle -----
    {
        const Point2D from0 = vp(0, 0);
        const Point2D to0 = vp(1, 0);
        const char* names[2] = {"x", "y"};

        std::printf("CELL F02.from.C1");
        for (int k = 0; k < 2; ++k) {
            double drive[2] = {0, 0};
            drive[k] = nanv;
            const double out = ang_of(vp(drive[0], drive[1]), to0);
            std::printf(" nan_%s_in=", names[k]);
            print_vec(drive, 2);
            std::printf(" nan_%s_out=%s", names[k], fmt(out, b0, sizeof b0));
        }
        std::printf("\n");

        std::printf("CELL F02.from.C2");
        for (int k = 0; k < 2; ++k) {
            for (int s = 0; s < 2; ++s) {
                const double infv = (s == 0) ? pinf : ninf;
                const char* tag = (s == 0) ? "pinf" : "ninf";
                double drive[2] = {0, 0};
                drive[k] = infv;
                const double out = ang_of(vp(drive[0], drive[1]), to0);
                std::printf(" %s_%s_in=", tag, names[k]);
                print_vec(drive, 2);
                std::printf(" %s_%s_out=%s", tag, names[k], fmt(out, b0, sizeof b0));
            }
        }
        std::printf("\n");

        std::printf("CELL F02.from.C3 posz_out=%s negz_out=%s\n",
                    fmt(ang_of(vp(pz, pz), to0), b0, sizeof b0),
                    fmt(ang_of(vp(nz, nz), to0), b1, sizeof b1));
        std::printf("CELL F02.from.C4 neg_out=%s\n",
                    fmt(ang_of(vp(-2, -3), vp(-1, -3)), b0, sizeof b0));
        std::printf("CELL F02.from.C5 env_out=%s dmax_out=%s dmin_out=%s denorm_out=%s\n",
                    fmt(ang_of(vp(0, 0), vp(MAX_COORDINATE, 0)), b0, sizeof b0),
                    fmt(ang_of(vp(0, 0), vp(dmax, 0)), b1, sizeof b1),
                    fmt(ang_of(vp(0, 0), vp(dmin, 0)), b2, sizeof b2),
                    fmt(ang_of(vp(0, 0), vp(denorm, 0)), b3, sizeof b3));

        std::printf("CELL F02.to.C1");
        for (int k = 0; k < 2; ++k) {
            double drive[2] = {1, 0};
            drive[k] = nanv;
            const double out = ang_of(from0, vp(drive[0], drive[1]));
            std::printf(" nan_%s_in=", names[k]);
            print_vec(drive, 2);
            std::printf(" nan_%s_out=%s", names[k], fmt(out, b0, sizeof b0));
        }
        std::printf("\n");

        std::printf("CELL F02.to.C2");
        for (int k = 0; k < 2; ++k) {
            for (int s = 0; s < 2; ++s) {
                const double infv = (s == 0) ? pinf : ninf;
                const char* tag = (s == 0) ? "pinf" : "ninf";
                double drive[2] = {1, 0};
                drive[k] = infv;
                const double out = ang_of(from0, vp(drive[0], drive[1]));
                std::printf(" %s_%s_in=", tag, names[k]);
                print_vec(drive, 2);
                std::printf(" %s_%s_out=%s", tag, names[k], fmt(out, b0, sizeof b0));
            }
        }
        std::printf("\n");

        std::printf("CELL F02.to.C3 posz_out=%s negz_out=%s\n",
                    fmt(ang_of(from0, vp(1, pz)), b0, sizeof b0),
                    fmt(ang_of(from0, vp(1, nz)), b1, sizeof b1));
        std::printf("CELL F02.to.C4 neg_out=%s\n",
                    fmt(ang_of(vp(0, 0), vp(-1, 0)), b0, sizeof b0));
        std::printf("CELL F02.to.C5 env_out=%s dmax_out=%s dmin_out=%s denorm_out=%s\n",
                    fmt(ang_of(from0, vp(MAX_COORDINATE, 0)), b0, sizeof b0),
                    fmt(ang_of(from0, vp(dmax, 0)), b1, sizeof b1),
                    fmt(ang_of(from0, vp(dmin, 0)), b2, sizeof b2),
                    fmt(ang_of(from0, vp(denorm, 0)), b3, sizeof b3));

        const double a_ft = ang_of(vp(0, 0), vp(1, 0));
        const double a_tf = ang_of(vp(1, 0), vp(0, 0));
        std::printf("CELL F02.C8 fwd_out=%s swap_out=%s\n",
                    fmt(a_ft, b0, sizeof b0), fmt(a_tf, b1, sizeof b1));

        const double a_up = ang_of(vp(0, 0), vp(0, 1));
        const double a_dn = ang_of(vp(0, 0), vp(0, -1));
        std::printf("CELL F02.C9 up_out=%s down_out=%s\n",
                    fmt(a_up, b0, sizeof b0), fmt(a_dn, b1, sizeof b1));

        const double a_coin = ang_of(vp(2, 3), vp(2, 3));
        std::printf("CELL F02.C10 coin_out=%s\n", fmt(a_coin, b0, sizeof b0));

        const double a_far = ang_of(vp(-MAX_COORDINATE, 0), vp(MAX_COORDINATE, 0));
        std::printf("CELL F02.C11 far_out=%s\n", fmt(a_far, b0, sizeof b0));
    }

    // ----- F03 normalize_angle -----
    {
        std::printf("CELL F03.rad.C1 val_in=nan val_out=%s\n",
                    fmt(nrm_of(nanv), b0, sizeof b0));
        std::printf("CELL F03.rad.C2 pinf_in=+inf pinf_out=%s ninf_in=-inf ninf_out=%s\n",
                    fmt(nrm_of(pinf), b0, sizeof b0), fmt(nrm_of(ninf), b1, sizeof b1));
        std::printf("CELL F03.rad.C3 posz_out=%s negz_out=%s\n",
                    fmt(nrm_of(pz), b0, sizeof b0), fmt(nrm_of(nz), b1, sizeof b1));
        std::printf("CELL F03.rad.C4 neg_pi_out=%s neg_half_out=%s\n",
                    fmt(nrm_of(-nscad::kernel::PI), b0, sizeof b0),
                    fmt(nrm_of(-0.5), b1, sizeof b1));
        std::printf("CELL F03.rad.C5 twopi_out=%s big_out=%s dmax_out=%s dmin_out=%s\n",
                    fmt(nrm_of(nscad::kernel::TWO_PI), b0, sizeof b0),
                    fmt(nrm_of(1.0e7), b1, sizeof b1),
                    fmt(nrm_of(dmax), b2, sizeof b2),
                    fmt(nrm_of(dmin), b3, sizeof b3));
        std::printf("CELL F03.C9 pos_out=%s neg_out=%s\n",
                    fmt(nrm_of(0.5), b0, sizeof b0), fmt(nrm_of(-0.5), b1, sizeof b1));
    }

    // ----- F04 clip_line_to_box -----
    {
        const Bounds2D box = box_of(0, 0, 10, 10);
        const Point2D p1 = vp(-1, 5);
        const Point2D p2 = vp(11, 5);
        const char* pnames[2] = {"x", "y"};
        const char* bnames[4] = {"min_pt_x", "min_pt_y", "max_pt_x", "max_pt_y"};

        std::printf("CELL F04.p1.C1");
        for (int k = 0; k < 2; ++k) {
            double drive[2] = {-1, 5};
            drive[k] = nanv;
            const auto r = clip_of(vp(drive[0], drive[1]), p2, box);
            std::printf(" nan_%s_in=", pnames[k]);
            print_vec(drive, 2);
            std::printf(" nan_%s_hit=%d nan_%s_out_enter_x=%s", pnames[k], hit_of(r), pnames[k],
                        fmt(r.enter.x, b0, sizeof b0));
        }
        std::printf("\n");

        std::printf("CELL F04.p1.C2");
        for (int k = 0; k < 2; ++k) {
            for (int s = 0; s < 2; ++s) {
                const double infv = (s == 0) ? pinf : ninf;
                const char* tag = (s == 0) ? "pinf" : "ninf";
                double drive[2] = {-1, 5};
                drive[k] = infv;
                const auto r = clip_of(vp(drive[0], drive[1]), p2, box);
                std::printf(" %s_%s_in=", tag, pnames[k]);
                print_vec(drive, 2);
                std::printf(" %s_%s_hit=%d", tag, pnames[k], hit_of(r));
            }
        }
        std::printf("\n");

        std::printf("CELL F04.p1.C3 posz_hit=%d negz_hit=%d\n",
                    hit_of(clip_of(vp(pz, 5), p2, box)),
                    hit_of(clip_of(vp(nz, 5), p2, box)));
        std::printf("CELL F04.p1.C4 neg_hit=%d neg_out_enter_x=%s\n",
                    hit_of(clip_of(vp(-20, -5), vp(-5, -5), box_of(-30, -10, -1, 0))),
                    fmt(clip_of(vp(-20, -5), vp(-5, -5), box_of(-30, -10, -1, 0)).enter.x, b0,
                        sizeof b0));
        {
            const auto renv = clip_of(vp(-MAX_COORDINATE, 0), vp(MAX_COORDINATE, 0),
                                      box_of(-MAX_COORDINATE, -1, MAX_COORDINATE, 1));
            const auto rdmax = clip_of(vp(-dmax, 0), vp(dmax, 0), box_of(-1, -1, 1, 1));
            std::printf("CELL F04.p1.C5 env_hit=%d env_out_enter_x=%s dmax_hit=%d dmax_out_enter_x=%s\n",
                        hit_of(renv), fmt(renv.enter.x, b0, sizeof b0),
                        hit_of(rdmax), fmt(rdmax.enter.x, b1, sizeof b1));
        }

        std::printf("CELL F04.p2.C1");
        for (int k = 0; k < 2; ++k) {
            double drive[2] = {11, 5};
            drive[k] = nanv;
            const auto r = clip_of(p1, vp(drive[0], drive[1]), box);
            std::printf(" nan_%s_in=", pnames[k]);
            print_vec(drive, 2);
            std::printf(" nan_%s_hit=%d", pnames[k], hit_of(r));
        }
        std::printf("\n");

        std::printf("CELL F04.p2.C2");
        for (int k = 0; k < 2; ++k) {
            for (int s = 0; s < 2; ++s) {
                const double infv = (s == 0) ? pinf : ninf;
                const char* tag = (s == 0) ? "pinf" : "ninf";
                double drive[2] = {11, 5};
                drive[k] = infv;
                const auto r = clip_of(p1, vp(drive[0], drive[1]), box);
                std::printf(" %s_%s_in=", tag, pnames[k]);
                print_vec(drive, 2);
                std::printf(" %s_%s_hit=%d", tag, pnames[k], hit_of(r));
            }
        }
        std::printf("\n");

        std::printf("CELL F04.p2.C3 posz_hit=%d negz_hit=%d\n",
                    hit_of(clip_of(p1, vp(11, pz + 5), box)),
                    hit_of(clip_of(p1, vp(11, nz + 5), box)));
        std::printf("CELL F04.p2.C4 neg_hit=%d\n",
                    hit_of(clip_of(vp(-20, -5), vp(-5, -5), box_of(-30, -10, -1, 0))));
        {
            const auto renv = clip_of(vp(0, 0), vp(MAX_COORDINATE, 0),
                                      box_of(-1, -1, MAX_COORDINATE, 1));
            const auto rdmax = clip_of(vp(0, 0), vp(dmax, 0), box_of(-1, -1, 1, 1));
            std::printf("CELL F04.p2.C5 env_hit=%d dmax_hit=%d\n", hit_of(renv), hit_of(rdmax));
        }

        std::printf("CELL F04.box.C1");
        for (int k = 0; k < 4; ++k) {
            double drive[4] = {0, 0, 10, 10};
            drive[k] = nanv;
            Bounds2D b = box_of(drive[0], drive[1], drive[2], drive[3]);
            const auto r = clip_of(p1, p2, b);
            std::printf(" nan_%s_in=", bnames[k]);
            print_vec(drive, 4);
            std::printf(" nan_%s_hit=%d nan_%s_out_enter_x=%s nan_%s_out_enter_y=%s",
                        bnames[k], hit_of(r), bnames[k], fmt(r.enter.x, b0, sizeof b0),
                        bnames[k], fmt(r.enter.y, b1, sizeof b1));
        }
        std::printf("\n");

        std::printf("CELL F04.box.C2");
        for (int k = 0; k < 4; ++k) {
            for (int s = 0; s < 2; ++s) {
                const double infv = (s == 0) ? pinf : ninf;
                const char* tag = (s == 0) ? "pinf" : "ninf";
                double drive[4] = {0, 0, 10, 10};
                drive[k] = infv;
                Bounds2D b = box_of(drive[0], drive[1], drive[2], drive[3]);
                const auto r = clip_of(p1, p2, b);
                std::printf(" %s_%s_in=", tag, bnames[k]);
                print_vec(drive, 4);
                std::printf(" %s_%s_hit=%d %s_%s_out_enter_x=%s", tag, bnames[k], hit_of(r),
                            tag, bnames[k], fmt(r.enter.x, b0, sizeof b0));
            }
        }
        std::printf("\n");

        {
            const auto rzp = clip_of(p1, p2, box_of(pz, pz, 10, 10));
            const auto rzn = clip_of(p1, p2, box_of(nz, nz, 10, 10));
            std::printf("CELL F04.box.C3 posz_hit=%d negz_hit=%d posz_out_enter_x=%s negz_out_enter_x=%s\n",
                        hit_of(rzp), hit_of(rzn),
                        fmt(rzp.enter.x, b0, sizeof b0), fmt(rzn.enter.x, b1, sizeof b1));
        }
        {
            const auto rn = clip_of(vp(-20, -5), vp(-5, -5), box_of(-30, -10, -1, 0));
            std::printf("CELL F04.box.C4 neg_hit=%d neg_out_enter_x=%s neg_out_exit_x=%s\n",
                        hit_of(rn), fmt(rn.enter.x, b0, sizeof b0), fmt(rn.exit.x, b1, sizeof b1));
        }
        {
            const auto renv = clip_of(vp(-MAX_COORDINATE, 0), vp(MAX_COORDINATE, 0),
                                      box_of(-MAX_COORDINATE, -1, MAX_COORDINATE, 1));
            const auto rdmax = clip_of(vp(-1, 0), vp(1, 0), box_of(-dmax, -1, dmax, 1));
            std::printf("CELL F04.box.C5 env_hit=%d env_out_enter_x=%s dmax_hit=%d dmax_out_enter_x=%s\n",
                        hit_of(renv), fmt(renv.enter.x, b0, sizeof b0),
                        hit_of(rdmax), fmt(rdmax.enter.x, b1, sizeof b1));
        }

        {
            const auto rf = clip_of(p1, p2, box);
            const auto rs = clip_of(p2, p1, box);
            std::printf("CELL F04.C8 fwd_hit=%d fwd_out_enter_x=%s fwd_out_exit_x=%s swap_hit=%d swap_out_enter_x=%s swap_out_exit_x=%s\n",
                        hit_of(rf), fmt(rf.enter.x, b0, sizeof b0), fmt(rf.exit.x, b1, sizeof b1),
                        hit_of(rs), fmt(rs.enter.x, b2, sizeof b2), fmt(rs.exit.x, b3, sizeof b3));
        }
        {
            const auto ru = clip_of(vp(5, -1), vp(5, 11), box);
            const auto rd = clip_of(vp(5, 11), vp(5, -1), box);
            std::printf("CELL F04.C9 up_hit=%d up_out_enter_y=%s down_hit=%d down_out_enter_y=%s\n",
                        hit_of(ru), fmt(ru.enter.y, b0, sizeof b0),
                        hit_of(rd), fmt(rd.enter.y, b1, sizeof b1));
        }
        {
            const double below = 0.5 * GEOMETRIC_EPS;
            const double above = 1.5 * GEOMETRIC_EPS;
            const auto rb = clip_of(vp(5, 5), vp(5 + below, 5), box);
            const auto ra = clip_of(vp(5, 5), vp(5 + above, 5), box);
            const auto rz = clip_of(vp(5, 5), vp(5, 5), box);
            const auto ro = clip_of(vp(-5, 20), vp(15, 20), box);
            std::printf("CELL F04.C10 eps_val=%s below_eps_in=%s below_eps_hit=%d above_eps_in=%s above_eps_hit=%d degen_hit=%d miss_hit=%d\n",
                        fmt(GEOMETRIC_EPS, b0, sizeof b0),
                        fmt(below, b1, sizeof b1), hit_of(rb),
                        fmt(above, b2, sizeof b2), hit_of(ra),
                        hit_of(rz), hit_of(ro));
        }
        {
            const auto rin = clip_of(vp(1, 1), vp(2, 2), box);
            const auto rout = clip_of(vp(20, 20), vp(30, 30), box);
            const auto rcross = clip_of(vp(-1, 5), vp(11, 5), box);
            std::printf("CELL F04.C11 in_hit=%d out_hit=%d cross_hit=%d cross_out_enter_x=%s cross_out_exit_x=%s\n",
                        hit_of(rin), hit_of(rout), hit_of(rcross),
                        fmt(rcross.enter.x, b0, sizeof b0), fmt(rcross.exit.x, b1, sizeof b1));
        }
    }

    (void)b4;
    (void)b5;
    (void)b6;
    (void)b7;
    return 0;
}
