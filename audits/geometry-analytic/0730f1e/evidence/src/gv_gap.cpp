#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <limits>
#include <vector>

namespace {
void emit(const char* cls, const nscad::kernel::Point2D& p1, const nscad::kernel::Point2D& p2, double bulge) {
    using nscad::kernel::Bounds2D;
    using nscad::kernel::BulgeArc;
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;

    std::printf("G_ISARC %s %d\n", cls, Geometry::is_arc_bulge(p1, p2, bulge) ? 1 : 0);

    const Point2D mid = Geometry::bulge_midpoint(p1, p2, bulge);
    std::printf("G_MID %s %.17g %.17g\n", cls, mid.x, mid.y);

    std::printf("G_LEN %s %.17g\n", cls, Geometry::bulge_segment_length(p1, p2, bulge));
    std::printf("G_AREA %s %.17g\n", cls, Geometry::bulge_segment_area(p1, p2, bulge));

    BulgeArc arc;
    arc.center = Point2D{7.25, -7.25};
    arc.radius = 7.25;
    const bool ok_arc = Geometry::bulge_arc(p1, p2, bulge, arc);
    std::printf("G_BARC %s %d %.17g %.17g %.17g\n", cls, ok_arc ? 1 : 0, arc.center.x, arc.center.y, arc.radius);

    Point2D c{7.25, -7.25};
    double r = 7.25, s = 7.25, e = 7.25;
    const bool ok_b2a = Geometry::bulge_to_arc(p1, p2, bulge, c, r, s, e);
    std::printf("G_B2A %s %d %.17g %.17g %.17g %.17g %.17g\n", cls, ok_b2a ? 1 : 0, c.x, c.y, r, s, e);

    const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, bulge);
    std::printf("G_BOUNDS %s %d %.17g %.17g %.17g %.17g\n", cls, b.is_empty() ? 1 : 0, b.min_pt.x, b.min_pt.y,
                b.max_pt.x, b.max_pt.y);

    const std::vector<Point2D> tess = Geometry::tessellate_bulge(p1, p2, bulge, 0.01);
    const double fx = tess.empty() ? 0.0 : tess.front().x;
    const double fy = tess.empty() ? 0.0 : tess.front().y;
    const double bx = tess.empty() ? 0.0 : tess.back().x;
    const double by = tess.empty() ? 0.0 : tess.back().y;
    std::printf("G_TESS %s %d %.17g %.17g %.17g %.17g\n", cls, static_cast<int>(tess.size()), fx, fy, bx, by);
}
}  // namespace

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const Point2D origin{0.0, 0.0};
    const Point2D one{1.0, 0.0};
    const double bulge = 1.0;

    emit("NAN", origin, Point2D{nan, nan}, bulge);
    emit("PINF", origin, Point2D{inf, 0.0}, bulge);
    emit("NINF", origin, Point2D{-inf, 0.0}, bulge);
    emit("PZERO", origin, Point2D{0.0, 0.0}, bulge);
    emit("NZERO", origin, Point2D{-0.0, -0.0}, bulge);
    emit("NEG", origin, Point2D{-1.0, 0.0}, bulge);
    emit("SWAP", one, origin, bulge);
    emit("SIZE2", origin, Point2D{2.0, 0.0}, bulge);
    emit("SIZEMILLI", origin, Point2D{1e-3, 0.0}, bulge);
    emit("MAXC", origin, Point2D{1e8, 0.0}, bulge);
    emit("SUBEPS", origin, Point2D{1e-9, 0.0}, bulge);

    // Extra coverage gaps.
    {
        const std::vector<Point2D> square{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
        const std::vector<double> insets_inf{0.1, inf, 0.1, 0.1};
        const std::vector<Point2D> res = Geometry::offset_polygon_variable(square, insets_inf);
        std::printf("X_OPV_INF_INSET %d\n", static_cast<int>(res.size()));
        const std::vector<double> insets_nan{0.1, nan, 0.1, 0.1};
        const std::vector<Point2D> res2 = Geometry::offset_polygon_variable(square, insets_nan);
        std::printf("X_OPV_NAN_INSET %d\n", static_cast<int>(res2.size()));
    }
    {
        const std::vector<Point2D> tri{{0.0, 0.0}, {1.0, 0.0}, {nan, 1.0}};
        const std::vector<double> flat{0.0, 0.0, 0.0};
        std::printf("X_BRSA_NAN_VERTEX %.17g\n", Geometry::bulge_ring_signed_area(tri, flat));
        const std::vector<Point2D> tri2{{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}};
        const std::vector<double> nanbulge{nan, 0.0, 0.0};
        std::printf("X_BRSA_NAN_BULGE %.17g\n", Geometry::bulge_ring_signed_area(tri2, nanbulge));
    }
    {
        const std::vector<Point2D> pts{{0.0, 0.0}, {1.0, 0.0}, {nan, 1.0}};
        const std::vector<double> bulges{1.0, 0.0};
        const std::vector<Point2D> out = Geometry::tessellate_polyline(pts, bulges, false, 0.01);
        const double lx = out.empty() ? 0.0 : out.back().x;
        std::printf("X_TP_NAN_VERTEX %d %.17g\n", static_cast<int>(out.size()), lx);
        const std::vector<Point2D> pts2{{0.0, 0.0}, {1.0, 0.0}};
        const std::vector<double> nanbulge{nan};
        const std::vector<Point2D> out2 = Geometry::tessellate_polyline(pts2, nanbulge, false, 0.01);
        std::printf("X_TP_NAN_BULGE %d\n", static_cast<int>(out2.size()));
    }
    return 0;
}
