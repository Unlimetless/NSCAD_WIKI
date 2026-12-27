// Probe-matrix batch 1: ChordFrame::at (F01) and chord_frame (F02).
// Geometry.cpp is included so the anonymous-namespace helpers can be called.
#include "geometry/Geometry.cpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::BulgeArc;
using nscad::kernel::ChordFrame;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::chord_frame;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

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

int finite_pt(const Point2D& p) {
    return (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0;
}

int finite_frame(const ChordFrame& f) {
    return (std::isfinite(f.mid.x) && std::isfinite(f.mid.y) && std::isfinite(f.t.x) &&
            std::isfinite(f.t.y) && std::isfinite(f.n.x) && std::isfinite(f.n.y) &&
            std::isfinite(f.r) && std::isfinite(f.s) && std::isfinite(f.half))
               ? 1
               : 0;
}

constexpr int kFrameLeaves = 9;
constexpr int kArcLeaves = 7;

double frame_leaf(const ChordFrame& f, int k) {
    switch (k) {
        case 0:
            return f.mid.x;
        case 1:
            return f.mid.y;
        case 2:
            return f.t.x;
        case 3:
            return f.t.y;
        case 4:
            return f.n.x;
        case 5:
            return f.n.y;
        case 6:
            return f.r;
        case 7:
            return f.s;
        default:
            return f.half;
    }
}

void set_frame_leaf(ChordFrame& f, int k, double v) {
    const double x = vol(v);
    switch (k) {
        case 0:
            f.mid.x = x;
            break;
        case 1:
            f.mid.y = x;
            break;
        case 2:
            f.t.x = x;
            break;
        case 3:
            f.t.y = x;
            break;
        case 4:
            f.n.x = x;
            break;
        case 5:
            f.n.y = x;
            break;
        case 6:
            f.r = x;
            break;
        case 7:
            f.s = x;
            break;
        default:
            f.half = x;
            break;
    }
}

const char* frame_leaf_name(int k) {
    static const char* names[kFrameLeaves] = {"mid_x", "mid_y", "t_x", "t_y", "n_x",
                                              "n_y",   "r",     "s",   "half"};
    return names[k];
}

double arc_leaf(const BulgeArc& a, int k) {
    switch (k) {
        case 0:
            return a.center.x;
        case 1:
            return a.center.y;
        case 2:
            return a.radius;
        case 3:
            return a.start_angle;
        case 4:
            return a.sweep;
        case 5:
            return a.midpoint.x;
        default:
            return a.midpoint.y;
    }
}

void set_arc_leaf(BulgeArc& a, int k, double v) {
    const double x = vol(v);
    switch (k) {
        case 0:
            a.center.x = x;
            break;
        case 1:
            a.center.y = x;
            break;
        case 2:
            a.radius = x;
            break;
        case 3:
            a.start_angle = x;
            break;
        case 4:
            a.sweep = x;
            break;
        case 5:
            a.midpoint.x = x;
            break;
        default:
            a.midpoint.y = x;
            break;
    }
}

const char* arc_leaf_name(int k) {
    static const char* names[kArcLeaves] = {"center_x", "center_y", "radius", "start_angle",
                                            "sweep",    "midpoint_x", "midpoint_y"};
    return names[k];
}

void print_frame_vec_override(const ChordFrame& f, int k, double v) {
    std::printf("[");
    for (int i = 0; i < kFrameLeaves; ++i) {
        if (i != 0) {
            std::printf(",");
        }
        print_num(i == k ? v : frame_leaf(f, i));
    }
    std::printf("]");
}

void print_arc_vec_override(const BulgeArc& a, int k, double v) {
    std::printf("[");
    for (int i = 0; i < kArcLeaves; ++i) {
        if (i != 0) {
            std::printf(",");
        }
        print_num(i == k ? v : arc_leaf(a, i));
    }
    std::printf("]");
}

void print_xy_vec(double x, double y) {
    std::printf("[");
    print_num(x);
    std::printf(",");
    print_num(y);
    std::printf("]");
}

void print_at_result(const char* prefix, const Point2D& q) {
    std::printf(" %s_hit=%d %s_out_x=", prefix, finite_pt(q), prefix);
    print_num(q.x);
    std::printf(" %s_out_y=", prefix);
    print_num(q.y);
}

void print_frame_result(const char* prefix, const ChordFrame& f) {
    std::printf(" %s_hit=%d", prefix, finite_frame(f));
    std::printf(" %s_out_mid_x=", prefix);
    print_num(f.mid.x);
    std::printf(" %s_out_mid_y=", prefix);
    print_num(f.mid.y);
    std::printf(" %s_out_t_x=", prefix);
    print_num(f.t.x);
    std::printf(" %s_out_t_y=", prefix);
    print_num(f.t.y);
    std::printf(" %s_out_n_x=", prefix);
    print_num(f.n.x);
    std::printf(" %s_out_n_y=", prefix);
    print_num(f.n.y);
    std::printf(" %s_out_r=", prefix);
    print_num(f.r);
    std::printf(" %s_out_s=", prefix);
    print_num(f.s);
    std::printf(" %s_out_half=", prefix);
    print_num(f.half);
}

Point2D call_at(const ChordFrame& f, double phi) {
    const Point2D q = f.at(vol(phi));
    g_sink += q.x + q.y;
    return q;
}

ChordFrame call_frame(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& arc) {
    const ChordFrame f = chord_frame(p1, p2, vol(bulge), arc);
    g_sink += f.mid.x + f.r + f.s;
    return f;
}

bool make_arc(const Point2D& p1, const Point2D& p2, double bulge, BulgeArc& arc) {
    return Geometry::bulge_arc(p1, p2, vol(bulge), arc);
}

ChordFrame base_frame(BulgeArc& arc) {
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    if (!make_arc(p1, p2, 1.0, arc)) {
        arc = BulgeArc{};
    }
    return call_frame(p1, p2, 1.0, arc);
}

void emit_f01_this_c1(const ChordFrame& base) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::printf("CELL F01.this.C1");
    for (int k = 0; k < kFrameLeaves; ++k) {
        ChordFrame f = base;
        set_frame_leaf(f, k, nan);
        const Point2D q = call_at(f, 0.0);
        char prefix[32];
        std::snprintf(prefix, sizeof(prefix), "nan_%s", frame_leaf_name(k));
        std::printf(" %s_in=", prefix);
        print_frame_vec_override(base, k, nan);
        print_at_result(prefix, q);
    }
    std::printf("\n");
}

void emit_f01_this_c2(const ChordFrame& base) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    std::printf("CELL F01.this.C2");
    for (int k = 0; k < kFrameLeaves; ++k) {
        ChordFrame fp = base;
        ChordFrame fn = base;
        set_frame_leaf(fp, k, pinf);
        set_frame_leaf(fn, k, ninf);
        const Point2D qp = call_at(fp, 0.0);
        const Point2D qn = call_at(fn, 0.0);
        char pfx[32];
        char nfx[32];
        std::snprintf(pfx, sizeof(pfx), "pinf_%s", frame_leaf_name(k));
        std::snprintf(nfx, sizeof(nfx), "ninf_%s", frame_leaf_name(k));
        std::printf(" %s_in=", pfx);
        print_frame_vec_override(base, k, pinf);
        print_at_result(pfx, qp);
        std::printf(" %s_in=", nfx);
        print_frame_vec_override(base, k, ninf);
        print_at_result(nfx, qn);
    }
    std::printf("\n");
}

void emit_f01_phi_c1(const ChordFrame& base) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D q = call_at(base, nan);
    std::printf("CELL F01.phi.C1 val_in=nan");
    print_at_result("val", q);
    std::printf("\n");
}

void emit_f01_phi_c2(const ChordFrame& base) {
    const double pinf = std::numeric_limits<double>::infinity();
    const Point2D qp = call_at(base, pinf);
    const Point2D qn = call_at(base, -pinf);
    std::printf("CELL F01.phi.C2 pinf_in=+inf");
    print_at_result("pinf", qp);
    std::printf(" ninf_in=-inf");
    print_at_result("ninf", qn);
    std::printf("\n");
}

void emit_f01_this_c3(const ChordFrame& base) {
    ChordFrame fp = base;
    ChordFrame fn = base;
    set_frame_leaf(fp, 0, 0.0);
    set_frame_leaf(fn, 0, -0.0);
    const Point2D qp = call_at(fp, 0.0);
    const Point2D qn = call_at(fn, 0.0);
    std::printf("CELL F01.this.C3 pz_mid_x_out_x=");
    print_num(qp.x);
    std::printf(" pz_mid_x_out_y=");
    print_num(qp.y);
    std::printf(" nz_mid_x_out_x=");
    print_num(qn.x);
    std::printf(" nz_mid_x_out_y=");
    print_num(qn.y);
    std::printf(" pz_hit=%d nz_hit=%d\n", finite_pt(qp), finite_pt(qn));
}

void emit_f01_this_c4(const ChordFrame& base) {
    ChordFrame f = base;
    set_frame_leaf(f, 0, -1.0);
    set_frame_leaf(f, 6, -1.0);
    const Point2D q = call_at(f, 0.0);
    std::printf("CELL F01.this.C4 neg_mid_x=-1 neg_r=-1 out_x=");
    print_num(q.x);
    std::printf(" out_y=");
    print_num(q.y);
    std::printf(" hit=%d\n", finite_pt(q));
}

void emit_f01_this_c5(const ChordFrame& base) {
    ChordFrame fmax = base;
    ChordFrame fdmax = base;
    ChordFrame fdmin = base;
    set_frame_leaf(fmax, 6, MAX_COORDINATE);
    set_frame_leaf(fdmax, 6, std::numeric_limits<double>::max());
    set_frame_leaf(fdmin, 6, std::numeric_limits<double>::denorm_min());
    const Point2D qmax = call_at(fmax, 0.0);
    const Point2D qdmax = call_at(fdmax, 0.0);
    const Point2D qdmin = call_at(fdmin, 0.0);
    std::printf("CELL F01.this.C5 maxcoord_r=1e8 maxcoord_out_x=");
    print_num(qmax.x);
    std::printf(" maxcoord_out_y=");
    print_num(qmax.y);
    std::printf(" maxcoord_hit=%d dmax_out_x=", finite_pt(qmax));
    print_num(qdmax.x);
    std::printf(" dmax_out_y=");
    print_num(qdmax.y);
    std::printf(" dmax_hit=%d denorm_out_x=", finite_pt(qdmax));
    print_num(qdmin.x);
    std::printf(" denorm_out_y=");
    print_num(qdmin.y);
    std::printf(" denorm_hit=%d\n", finite_pt(qdmin));
}

void emit_f01_phi_c3(const ChordFrame& base) {
    const Point2D qp = call_at(base, 0.0);
    const Point2D qn = call_at(base, -0.0);
    std::printf("CELL F01.phi.C3 pz_out_x=");
    print_num(qp.x);
    std::printf(" pz_out_y=");
    print_num(qp.y);
    std::printf(" nz_out_x=");
    print_num(qn.x);
    std::printf(" nz_out_y=");
    print_num(qn.y);
    std::printf(" pz_hit=%d nz_hit=%d\n", finite_pt(qp), finite_pt(qn));
}

void emit_f01_phi_c4(const ChordFrame& base) {
    const Point2D q = call_at(base, -0.5);
    std::printf("CELL F01.phi.C4 neg_phi=-0.5 out_x=");
    print_num(q.x);
    std::printf(" out_y=");
    print_num(q.y);
    std::printf(" hit=%d\n", finite_pt(q));
}

void emit_f01_phi_c5(const ChordFrame& base) {
    const Point2D qmax = call_at(base, MAX_COORDINATE);
    const Point2D qdmax = call_at(base, std::numeric_limits<double>::max());
    const Point2D qbig = call_at(base, 1048576.0);
    const Point2D qover = call_at(base, 1048577.0);
    std::printf("CELL F01.phi.C5 maxcoord_out_x=");
    print_num(qmax.x);
    std::printf(" maxcoord_hit=%d dmax_out_x=", finite_pt(qmax));
    print_num(qdmax.x);
    std::printf(" dmax_hit=%d two20_out_x=", finite_pt(qdmax));
    print_num(qbig.x);
    std::printf(" two20_hit=%d over_two20_out_x=", finite_pt(qbig));
    print_num(qover.x);
    std::printf(" over_two20_hit=%d\n", finite_pt(qover));
}

void emit_f01_c9(const ChordFrame& base) {
    const Point2D qp = call_at(base, 0.5);
    const Point2D qn = call_at(base, -0.5);
    ChordFrame flipped = base;
    flipped.n.x = vol(-base.n.x);
    flipped.n.y = vol(-base.n.y);
    const Point2D qf = call_at(flipped, 0.0);
    std::printf("CELL F01.C9 pos_phi_out_x=");
    print_num(qp.x);
    std::printf(" pos_phi_out_y=");
    print_num(qp.y);
    std::printf(" neg_phi_out_x=");
    print_num(qn.x);
    std::printf(" neg_phi_out_y=");
    print_num(qn.y);
    std::printf(" flip_n_out_x=");
    print_num(qf.x);
    std::printf(" flip_n_out_y=");
    print_num(qf.y);
    std::printf(" pos_hit=%d neg_hit=%d flip_hit=%d\n", finite_pt(qp), finite_pt(qn), finite_pt(qf));
}

void emit_pt_c1(const char* cell, bool drive_p1, const Point2D& p1, const Point2D& p2, double bulge,
                const BulgeArc& arc) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D base = drive_p1 ? p1 : p2;
    const Point2D dx = pt(nan, base.y);
    const Point2D dy = pt(base.x, nan);
    const ChordFrame fx = drive_p1 ? call_frame(dx, p2, bulge, arc) : call_frame(p1, dx, bulge, arc);
    const ChordFrame fy = drive_p1 ? call_frame(dy, p2, bulge, arc) : call_frame(p1, dy, bulge, arc);
    std::printf("CELL %s nan_x_in=", cell);
    print_xy_vec(nan, base.y);
    print_frame_result("nan_x", fx);
    std::printf(" nan_y_in=");
    print_xy_vec(base.x, nan);
    print_frame_result("nan_y", fy);
    std::printf("\n");
}

void emit_pt_c2(const char* cell, bool drive_p1, const Point2D& p1, const Point2D& p2, double bulge,
                const BulgeArc& arc) {
    const double pinf = std::numeric_limits<double>::infinity();
    const Point2D base = drive_p1 ? p1 : p2;
    const Point2D px = pt(pinf, base.y);
    const Point2D nx = pt(-pinf, base.y);
    const Point2D py = pt(base.x, pinf);
    const Point2D ny = pt(base.x, -pinf);
    const ChordFrame fpx = drive_p1 ? call_frame(px, p2, bulge, arc) : call_frame(p1, px, bulge, arc);
    const ChordFrame fnx = drive_p1 ? call_frame(nx, p2, bulge, arc) : call_frame(p1, nx, bulge, arc);
    const ChordFrame fpy = drive_p1 ? call_frame(py, p2, bulge, arc) : call_frame(p1, py, bulge, arc);
    const ChordFrame fny = drive_p1 ? call_frame(ny, p2, bulge, arc) : call_frame(p1, ny, bulge, arc);
    std::printf("CELL %s pinf_x_in=", cell);
    print_xy_vec(pinf, base.y);
    print_frame_result("pinf_x", fpx);
    std::printf(" ninf_x_in=");
    print_xy_vec(-pinf, base.y);
    print_frame_result("ninf_x", fnx);
    std::printf(" pinf_y_in=");
    print_xy_vec(base.x, pinf);
    print_frame_result("pinf_y", fpy);
    std::printf(" ninf_y_in=");
    print_xy_vec(base.x, -pinf);
    print_frame_result("ninf_y", fny);
    std::printf("\n");
}

void emit_f02_bulge_c1(const Point2D& p1, const Point2D& p2, const BulgeArc& arc) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const ChordFrame f = call_frame(p1, p2, nan, arc);
    std::printf("CELL F02.bulge.C1 val_in=nan");
    print_frame_result("val", f);
    std::printf("\n");
}

void emit_f02_bulge_c2(const Point2D& p1, const Point2D& p2, const BulgeArc& arc) {
    const double pinf = std::numeric_limits<double>::infinity();
    const ChordFrame fp = call_frame(p1, p2, pinf, arc);
    const ChordFrame fn = call_frame(p1, p2, -pinf, arc);
    std::printf("CELL F02.bulge.C2 pinf_in=+inf");
    print_frame_result("pinf", fp);
    std::printf(" ninf_in=-inf");
    print_frame_result("ninf", fn);
    std::printf("\n");
}

void emit_f02_arc_c1(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& base) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::printf("CELL F02.arc.C1");
    for (int k = 0; k < kArcLeaves; ++k) {
        BulgeArc a = base;
        set_arc_leaf(a, k, nan);
        const ChordFrame f = call_frame(p1, p2, bulge, a);
        char prefix[40];
        std::snprintf(prefix, sizeof(prefix), "nan_%s", arc_leaf_name(k));
        std::printf(" %s_in=", prefix);
        print_arc_vec_override(base, k, nan);
        print_frame_result(prefix, f);
    }
    std::printf("\n");
}

void emit_f02_arc_c2(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& base) {
    const double pinf = std::numeric_limits<double>::infinity();
    std::printf("CELL F02.arc.C2");
    for (int k = 0; k < kArcLeaves; ++k) {
        BulgeArc ap = base;
        BulgeArc an = base;
        set_arc_leaf(ap, k, pinf);
        set_arc_leaf(an, k, -pinf);
        const ChordFrame fp = call_frame(p1, p2, bulge, ap);
        const ChordFrame fn = call_frame(p1, p2, bulge, an);
        char pfx[40];
        char nfx[40];
        std::snprintf(pfx, sizeof(pfx), "pinf_%s", arc_leaf_name(k));
        std::snprintf(nfx, sizeof(nfx), "ninf_%s", arc_leaf_name(k));
        std::printf(" %s_in=", pfx);
        print_arc_vec_override(base, k, pinf);
        print_frame_result(pfx, fp);
        std::printf(" %s_in=", nfx);
        print_arc_vec_override(base, k, -pinf);
        print_frame_result(nfx, fn);
    }
    std::printf("\n");
}

void emit_pt_c3(const char* cell, bool drive_p1, const Point2D& p1, const Point2D& p2, double bulge,
                const BulgeArc& arc) {
    const Point2D pz = drive_p1 ? pt(0.0, p1.y) : pt(0.0, p2.y);
    const Point2D nz = drive_p1 ? pt(-0.0, p1.y) : pt(-0.0, p2.y);
    const ChordFrame fp = drive_p1 ? call_frame(pz, p2, bulge, arc) : call_frame(p1, pz, bulge, arc);
    const ChordFrame fn = drive_p1 ? call_frame(nz, p2, bulge, arc) : call_frame(p1, nz, bulge, arc);
    std::printf("CELL %s pz_out_mid_x=", cell);
    print_num(fp.mid.x);
    std::printf(" nz_out_mid_x=");
    print_num(fn.mid.x);
    std::printf(" pz_hit=%d nz_hit=%d\n", finite_frame(fp), finite_frame(fn));
}

void emit_pt_c4(const char* cell, bool drive_p1, const BulgeArc& arc) {
    const Point2D p1 = drive_p1 ? pt(-2.0, -1.0) : pt(0.0, 0.0);
    const Point2D p2 = drive_p1 ? pt(0.0, 0.0) : pt(-2.0, -1.0);
    const ChordFrame f = call_frame(p1, p2, 1.0, arc);
    std::printf("CELL %s neg_out_mid_x=", cell);
    print_num(f.mid.x);
    std::printf(" neg_out_t_x=");
    print_num(f.t.x);
    std::printf(" hit=%d\n", finite_frame(f));
}

void emit_pt_c5(const char* cell, bool drive_p1, const BulgeArc& arc) {
    const Point2D p1 = drive_p1 ? pt(MAX_COORDINATE, 0.0) : pt(0.0, 0.0);
    const Point2D p2 = drive_p1 ? pt(0.0, 0.0) : pt(MAX_COORDINATE, 0.0);
    const ChordFrame f = call_frame(p1, p2, 1.0, arc);
    const Point2D d1 = drive_p1 ? pt(std::numeric_limits<double>::max(), 0.0) : pt(0.0, 0.0);
    const Point2D d2 = drive_p1 ? pt(0.0, 0.0) : pt(std::numeric_limits<double>::max(), 0.0);
    const ChordFrame fd = call_frame(d1, d2, 1.0, arc);
    std::printf("CELL %s maxcoord_out_mid_x=", cell);
    print_num(f.mid.x);
    std::printf(" maxcoord_hit=%d dmax_out_t_x=", finite_frame(f));
    print_num(fd.t.x);
    std::printf(" dmax_hit=%d\n", finite_frame(fd));
}

void emit_f02_bulge_c3(const Point2D& p1, const Point2D& p2, const BulgeArc& arc) {
    const ChordFrame fp = call_frame(p1, p2, 0.0, arc);
    const ChordFrame fn = call_frame(p1, p2, -0.0, arc);
    std::printf("CELL F02.bulge.C3 pz_out_n_y=");
    print_num(fp.n.y);
    std::printf(" nz_out_n_y=");
    print_num(fn.n.y);
    std::printf(" pz_out_s=");
    print_num(fp.s);
    std::printf(" nz_out_s=");
    print_num(fn.s);
    std::printf(" pz_hit=%d nz_hit=%d\n", finite_frame(fp), finite_frame(fn));
}

void emit_f02_bulge_c4(const Point2D& p1, const Point2D& p2, const BulgeArc& arc) {
    const ChordFrame f = call_frame(p1, p2, -1.0, arc);
    std::printf("CELL F02.bulge.C4 neg_bulge=-1 out_n_y=");
    print_num(f.n.y);
    std::printf(" out_s=");
    print_num(f.s);
    std::printf(" hit=%d\n", finite_frame(f));
}

void emit_f02_bulge_c5(const Point2D& p1, const Point2D& p2, const BulgeArc& arc) {
    const ChordFrame fmax = call_frame(p1, p2, MAX_COORDINATE, arc);
    const ChordFrame fdmax = call_frame(p1, p2, std::numeric_limits<double>::max(), arc);
    const ChordFrame fdmin = call_frame(p1, p2, std::numeric_limits<double>::denorm_min(), arc);
    std::printf("CELL F02.bulge.C5 maxcoord_out_s=");
    print_num(fmax.s);
    std::printf(" maxcoord_hit=%d dmax_out_s=", finite_frame(fmax));
    print_num(fdmax.s);
    std::printf(" dmax_hit=%d denorm_out_s=", finite_frame(fdmax));
    print_num(fdmin.s);
    std::printf(" denorm_hit=%d\n", finite_frame(fdmin));
}

void emit_f02_arc_c3(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& base) {
    BulgeArc ap = base;
    BulgeArc an = base;
    ap.radius = vol(0.0);
    an.radius = vol(-0.0);
    const ChordFrame fp = call_frame(p1, p2, bulge, ap);
    const ChordFrame fn = call_frame(p1, p2, bulge, an);
    std::printf("CELL F02.arc.C3 pz_out_r=");
    print_num(fp.r);
    std::printf(" nz_out_r=");
    print_num(fn.r);
    std::printf(" pz_hit=%d nz_hit=%d\n", finite_frame(fp), finite_frame(fn));
}

void emit_f02_arc_c4(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& base) {
    BulgeArc a = base;
    a.radius = vol(-1.0);
    a.sweep = vol(-base.sweep);
    const ChordFrame f = call_frame(p1, p2, bulge, a);
    std::printf("CELL F02.arc.C4 neg_radius=-1 neg_sweep=");
    print_num(a.sweep);
    std::printf(" out_r=");
    print_num(f.r);
    std::printf(" out_half=");
    print_num(f.half);
    std::printf(" hit=%d\n", finite_frame(f));
}

void emit_f02_arc_c5(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& base) {
    BulgeArc amax = base;
    BulgeArc admax = base;
    amax.radius = vol(MAX_COORDINATE);
    admax.radius = vol(std::numeric_limits<double>::max());
    const ChordFrame fmax = call_frame(p1, p2, bulge, amax);
    const ChordFrame fdmax = call_frame(p1, p2, bulge, admax);
    std::printf("CELL F02.arc.C5 maxcoord_out_r=");
    print_num(fmax.r);
    std::printf(" maxcoord_hit=%d dmax_out_r=", finite_frame(fmax));
    print_num(fdmax.r);
    std::printf(" dmax_hit=%d\n", finite_frame(fdmax));
}

void emit_f02_c8(const Point2D& p1, const Point2D& p2, double bulge, const BulgeArc& arc) {
    const ChordFrame fwd = call_frame(p1, p2, bulge, arc);
    const ChordFrame swp = call_frame(p2, p1, bulge, arc);
    std::printf("CELL F02.C8 fwd_t_x=");
    print_num(fwd.t.x);
    std::printf(" swap_t_x=");
    print_num(swp.t.x);
    std::printf(" fwd_n_y=");
    print_num(fwd.n.y);
    std::printf(" swap_n_y=");
    print_num(swp.n.y);
    std::printf(" fwd_mid_x=");
    print_num(fwd.mid.x);
    std::printf(" swap_mid_x=");
    print_num(swp.mid.x);
    std::printf(" fwd_hit=%d swap_hit=%d\n", finite_frame(fwd), finite_frame(swp));
}

void emit_f02_c9(const Point2D& p1, const Point2D& p2, const BulgeArc& arc_pos, const BulgeArc& arc_neg) {
    const ChordFrame pos = call_frame(p1, p2, 1.0, arc_pos);
    const ChordFrame neg = call_frame(p1, p2, -1.0, arc_neg);
    std::printf("CELL F02.C9 pos_n_x=");
    print_num(pos.n.x);
    std::printf(" pos_n_y=");
    print_num(pos.n.y);
    std::printf(" neg_n_x=");
    print_num(neg.n.x);
    std::printf(" neg_n_y=");
    print_num(neg.n.y);
    std::printf(" pos_s=");
    print_num(pos.s);
    std::printf(" neg_s=");
    print_num(neg.s);
    std::printf(" pos_hit=%d neg_hit=%d\n", finite_frame(pos), finite_frame(neg));
}

void emit_f02_c10(const BulgeArc& arc) {
    const Point2D p = pt(1.0, 1.0);
    const ChordFrame coinc = call_frame(p, p, 1.0, arc);
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const ChordFrame zbulge = call_frame(p1, p2, 0.0, arc);
    BulgeArc zarc = arc;
    zarc.radius = vol(0.0);
    zarc.sweep = vol(0.0);
    const ChordFrame zframe = call_frame(p1, p2, 1.0, zarc);
    std::printf("CELL F02.C10 coinc_t_x=");
    print_num(coinc.t.x);
    std::printf(" coinc_t_y=");
    print_num(coinc.t.y);
    std::printf(" coinc_s=");
    print_num(coinc.s);
    std::printf(" coinc_hit=%d zero_bulge_s=", finite_frame(coinc));
    print_num(zbulge.s);
    std::printf(" zero_bulge_n_y=");
    print_num(zbulge.n.y);
    std::printf(" zero_arc_r=");
    print_num(zframe.r);
    std::printf(" zero_arc_half=");
    print_num(zframe.half);
    std::printf("\n");
}

void emit_f02_c11(const Point2D& p1, const Point2D& p2, const BulgeArc& arc) {
    BulgeArc mismatch = arc;
    mismatch.radius = vol(10.0);
    mismatch.sweep = vol(0.25);
    const ChordFrame f = call_frame(p1, p2, 1.0, mismatch);
    const Point2D far_p2 = pt(MAX_COORDINATE, 0.0);
    const ChordFrame env = call_frame(p1, far_p2, 1.0, arc);
    std::printf("CELL F02.C11 mismatch_out_r=");
    print_num(f.r);
    std::printf(" mismatch_out_half=");
    print_num(f.half);
    std::printf(" mismatch_out_s=");
    print_num(f.s);
    std::printf(" mismatch_hit=%d env_out_mid_x=", finite_frame(f));
    print_num(env.mid.x);
    std::printf(" env_out_s=");
    print_num(env.s);
    std::printf(" env_hit=%d\n", finite_frame(env));
}

}  // namespace

int main() {
    BulgeArc arc{};
    const ChordFrame base = base_frame(arc);
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    BulgeArc arc_neg{};
    if (!make_arc(p1, p2, -1.0, arc_neg)) {
        arc_neg = BulgeArc{};
    }

    emit_f01_this_c1(base);
    emit_f01_this_c2(base);
    emit_f01_this_c3(base);
    emit_f01_this_c4(base);
    emit_f01_this_c5(base);
    emit_f01_phi_c1(base);
    emit_f01_phi_c2(base);
    emit_f01_phi_c3(base);
    emit_f01_phi_c4(base);
    emit_f01_phi_c5(base);
    emit_f01_c9(base);

    emit_pt_c1("F02.p1.C1", true, p1, p2, 1.0, arc);
    emit_pt_c2("F02.p1.C2", true, p1, p2, 1.0, arc);
    emit_pt_c3("F02.p1.C3", true, p1, p2, 1.0, arc);
    emit_pt_c4("F02.p1.C4", true, arc);
    emit_pt_c5("F02.p1.C5", true, arc);
    emit_pt_c1("F02.p2.C1", false, p1, p2, 1.0, arc);
    emit_pt_c2("F02.p2.C2", false, p1, p2, 1.0, arc);
    emit_pt_c3("F02.p2.C3", false, p1, p2, 1.0, arc);
    emit_pt_c4("F02.p2.C4", false, arc);
    emit_pt_c5("F02.p2.C5", false, arc);
    emit_f02_bulge_c1(p1, p2, arc);
    emit_f02_bulge_c2(p1, p2, arc);
    emit_f02_bulge_c3(p1, p2, arc);
    emit_f02_bulge_c4(p1, p2, arc);
    emit_f02_bulge_c5(p1, p2, arc);
    emit_f02_arc_c1(p1, p2, 1.0, arc);
    emit_f02_arc_c2(p1, p2, 1.0, arc);
    emit_f02_arc_c3(p1, p2, 1.0, arc);
    emit_f02_arc_c4(p1, p2, 1.0, arc);
    emit_f02_arc_c5(p1, p2, 1.0, arc);
    emit_f02_c8(p1, p2, 1.0, arc);
    emit_f02_c9(p1, p2, arc, arc_neg);
    emit_f02_c10(arc);
    emit_f02_c11(p1, p2, arc);
    return 0;
}
