// Follow-up copy-sweep probe: open semicircle store, circle-circle snap overflow,
// and last_error of the open unit semicircle add.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/snap_engine.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::EntityType;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::SNAP_INTERSECTION;
using nscad::kernel::SnapEngine;
using nscad::kernel::SnapResult;

namespace {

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

CadEntity make_circle(const Point2D& c, double r) {
    CadEntity e;
    e.become(EntityType::Circle);
    e.center_pt() = c;
    e.radius() = r;
    return e;
}

}  // namespace

int main() {
    const double dmax = std::numeric_limits<double>::max();
    CadDatabase db;
    const uint64_t open_semi = db.add_polyline({pt(0.0, 0.0), pt(2.0, 0.0)}, {vol(1.0)}, false);
    const int open_err = static_cast<int>(db.last_error());
    const uint64_t closed_semi =
        db.add_polyline({pt(0.0, 0.0), pt(2.0, 0.0)}, {vol(1.0), vol(1.0)}, true);
    const int closed_err = static_cast<int>(db.last_error());
    const uint64_t open_zero =
        db.add_polyline({pt(0.0, 0.0), pt(2.0, 0.0)}, {vol(0.0), vol(0.0)}, false);
    const int zero_err = static_cast<int>(db.last_error());
    std::printf("store open_semi=%llu open_err=%d closed_semi=%llu closed_err=%d open_zero=%llu zero_err=%d\n",
                static_cast<unsigned long long>(open_semi), open_err,
                static_cast<unsigned long long>(closed_semi), closed_err,
                static_cast<unsigned long long>(open_zero), zero_err);

    CadEntity c1 = make_circle(pt(0.0, 0.0), vol(dmax));
    CadEntity c2 = make_circle(pt(1.0, 0.0), vol(dmax));
    const CadEntity* pair[] = {&c1, &c2};
    SnapEngine eng(SNAP_INTERSECTION, 10.0);
    const SnapResult hit = eng.snap(pt(0.5, 0.0), std::span<const CadEntity* const>(pair, 2));
    std::printf("snap_cc_ov hit=%d hx=", hit.snapped ? 1 : 0);
    print_num(hit.point.x);
    std::printf(" hy=");
    print_num(hit.point.y);
    std::printf(" err=%d\n", static_cast<int>(hit.error));

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    const bool cc = nscad::kernel::Geometry::intersect_circle_circle(
        pt(0.0, 0.0), vol(dmax), pt(1.0, 0.0), vol(dmax), i1, i2, count);
    std::printf("cc_ov ok=%d count=%d i1x=", cc ? 1 : 0, count);
    print_num(i1.x);
    std::printf(" i2x=");
    print_num(i2.x);
    std::printf("\n");
    return 0;
}
