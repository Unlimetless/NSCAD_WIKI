// Lessons-pass probe for unit ga-bulge-arc.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

static bool bits_eq(double x, double y) {
    std::uint64_t bx = 0;
    std::uint64_t by = 0;
    std::memcpy(&bx, &x, sizeof(bx));
    std::memcpy(&by, &y, sizeof(by));
    return bx == by;
}

static const char* kind_name(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return "straight";
    }
    if (k == BulgeKind::Arc) {
        return "arc";
    }
    return "degenerate";
}

int main() {
    const Point2D a{0.0, 0.0};
    const Point2D b{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double two_pi = nscad::kernel::TWO_PI;

    BulgeArc seed;
    seed.radius = 7.0;
    seed.center = Point2D{9.0, 8.0};
    seed.start_angle = 0.25;
    seed.sweep = 0.5;
    seed.midpoint = Point2D{1.0, 2.0};
    const bool arc_nan_hit = Geometry::bulge_arc(a, b, nan, seed);
    const int arc_nan_preserved =
        (bits_eq(seed.radius, 7.0) && bits_eq(seed.center.x, 9.0) && bits_eq(seed.center.y, 8.0) &&
         bits_eq(seed.start_angle, 0.25) && bits_eq(seed.sweep, 0.5) && bits_eq(seed.midpoint.x, 1.0) &&
         bits_eq(seed.midpoint.y, 2.0))
            ? 1
            : 0;
    std::printf("LES009 arc_nan_hit=%d preserved=%d radius=%.17g\n",
                arc_nan_hit ? 1 : 0, arc_nan_preserved, seed.radius);

    Point2D oc{3.0, 4.0};
    double orad = 5.0;
    double ost = 0.25;
    double oen = 0.75;
    const bool to_nan_hit = Geometry::bulge_to_arc(a, b, nan, oc, orad, ost, oen);
    const int to_nan_preserved =
        (bits_eq(oc.x, 3.0) && bits_eq(oc.y, 4.0) && bits_eq(orad, 5.0) && bits_eq(ost, 0.25) &&
         bits_eq(oen, 0.75))
            ? 1
            : 0;
    std::printf("LES009 to_nan_hit=%d preserved=%d cx=%.17g r=%.17g st=%.17g en=%.17g\n",
                to_nan_hit ? 1 : 0, to_nan_preserved, oc.x, orad, ost, oen);

    BulgeArc ok;
    const bool arc_ok_hit = Geometry::bulge_arc(a, b, 1.0, ok);
    std::printf("LES009 arc_ok_hit=%d radius=%.17g start=%.17g sweep=%.17g\n",
                arc_ok_hit ? 1 : 0, ok.radius, ok.start_angle, ok.sweep);

    Point2D oc2{0.0, 0.0};
    double r2 = 0.0;
    double s2 = 0.0;
    double e2 = 0.0;
    const bool to_ok_hit = Geometry::bulge_to_arc(a, b, 1.0, oc2, r2, s2, e2);
    const int start_in = (s2 >= 0.0 && s2 < two_pi) ? 1 : 0;
    const int end_in = (e2 >= 0.0 && e2 < two_pi) ? 1 : 0;
    std::printf("LES013 to_ok_hit=%d start=%.17g end=%.17g start_in_range=%d end_in_range=%d\n",
                to_ok_hit ? 1 : 0, s2, e2, start_in, end_in);

    const BulgeKind nan_p1_kind = Geometry::bulge_kind(Point2D{nan, 0.0}, b, 1.0);
    BulgeArc nan_seed;
    nan_seed.radius = 7.0;
    const bool nan_p1_hit = Geometry::bulge_arc(Point2D{nan, 0.0}, b, 1.0, nan_seed);
    std::printf("LES016 nan_p1_kind=%s nan_p1_arc_hit=%d preserved=%d\n",
                kind_name(nan_p1_kind), nan_p1_hit ? 1 : 0, bits_eq(nan_seed.radius, 7.0) ? 1 : 0);

    const BulgeKind inf_p2_kind = Geometry::bulge_kind(a, Point2D{pinf, 0.0}, 1.0);
    std::printf("LES016 pinf_p2_kind=%s is_arc=%d\n", kind_name(inf_p2_kind),
                Geometry::is_arc_bulge(a, Point2D{pinf, 0.0}, 1.0) ? 1 : 0);

    const Point2D mid_nan = Geometry::bulge_midpoint(a, b, nan);
    const double len_nan = Geometry::bulge_segment_length(a, b, nan);
    const double area_nan = Geometry::bulge_segment_area(a, b, nan);
    std::printf("NANB kind=%s mid_x=%.17g mid_y=%.17g mid_finite=%d len=%.17g area=%.17g\n",
                kind_name(Geometry::bulge_kind(a, b, nan)), mid_nan.x, mid_nan.y,
                (std::isfinite(mid_nan.x) && std::isfinite(mid_nan.y)) ? 1 : 0, len_nan,
                area_nan);

    const std::vector<Point2D> sq{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<double> b4{1.0, 0.0, 0.0, 0.0};
    const std::vector<double> b5{1.0, 0.0, 0.0, 0.0, nan};
    const double ring4 = Geometry::bulge_ring_signed_area(sq, b4);
    const double ring5 = Geometry::bulge_ring_signed_area(sq, b5);
    std::printf("LES017 ring_base=%.17g ring_excess_nan=%.17g same=%d\n", ring4, ring5,
                bits_eq(ring4, ring5) ? 1 : 0);

    const std::vector<Point2D> one_nan{{nan, 0.0}};
    const std::vector<Point2D> two_nan{{nan, 0.0}, {2.0, 0.0}};
    const double sa1 = Geometry::signed_area(one_nan);
    const double rg1 = Geometry::bulge_ring_signed_area(one_nan, {});
    const double sa2 = Geometry::signed_area(two_nan);
    const double rg2 = Geometry::bulge_ring_signed_area(two_nan, std::vector<double>{1.0});
    std::printf("LES018 one_nan_signed_nan=%d one_nan_ring=%.17g two_nan_signed_nan=%d two_nan_ring_nan=%d\n",
                std::isnan(sa1) ? 1 : 0, rg1, std::isnan(sa2) ? 1 : 0, std::isnan(rg2) ? 1 : 0);

    const double sweep_short = 0.0105;
    const double r_env = 1.0e8;
    const Point2D p_short1{r_env, 0.0};
    const Point2D p_short2{r_env * std::cos(sweep_short), r_env * std::sin(sweep_short)};
    const double bulge_short = std::tan(sweep_short * 0.25);
    const std::vector<Point2D> tess_short =
        Geometry::tessellate_bulge(p_short1, p_short2, bulge_short, 0.01);
    double max_sag = 0.0;
    for (std::size_t i = 1; i < tess_short.size(); ++i) {
        const Point2D& u = tess_short[i - 1];
        const Point2D& v = tess_short[i];
        const Point2D mid{(u.x + v.x) * 0.5, (u.y + v.y) * 0.5};
        const double dist = std::sqrt(mid.x * mid.x + mid.y * mid.y);
        const double sag = r_env - dist;
        if (sag > max_sag) {
            max_sag = sag;
        }
    }
    std::printf("LES006 short_n=%zu bulge=%.17g max_mid_sag=%.17g bound=0.01\n",
                tess_short.size(), bulge_short, max_sag);

    const std::vector<Point2D> tess_semi =
        Geometry::tessellate_bulge(Point2D{-r_env, 0.0}, Point2D{r_env, 0.0}, 1.0, 0.01);
    const std::vector<Point2D> poly_semi = Geometry::tessellate_polyline(
        std::vector<Point2D>{{-r_env, 0.0}, {r_env, 0.0}}, std::vector<double>{1.0}, false,
        0.01);
    std::printf("LES007 tess_n=%zu poly_n=%zu dropped=%zu\n", tess_semi.size(),
                poly_semi.size(),
                tess_semi.size() > poly_semi.size() ? tess_semi.size() - poly_semi.size()
                                                    : 0);

    std::printf("SWAP kind_fwd=%s kind_rev=%s same=%d\n",
                kind_name(Geometry::bulge_kind(a, b, 0.5)),
                kind_name(Geometry::bulge_kind(b, a, 0.5)),
                Geometry::bulge_kind(a, b, 0.5) == Geometry::bulge_kind(b, a, 0.5) ? 1 : 0);

    std::printf("UNIT bulge_kind_has_chord_error_arg=0 tessellate_has_chord_error_arg=1\n");
    return 0;
}
