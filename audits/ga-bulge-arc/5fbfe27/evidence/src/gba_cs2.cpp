// Follow-up copy-sweep probe: stored polyline bulge counts, stretch_grip, trim_entity.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using nscad::kernel::Geometry;
using nscad::kernel::GripPoint;
using nscad::kernel::GripRole;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::StretchResult;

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

const GripPoint* find_mid(const std::vector<GripPoint>& grips, std::uint32_t sub) {
    for (const GripPoint& g : grips) {
        if (g.role == GripRole::Midpoint && g.sub_index == sub) {
            return &g;
        }
    }
    return nullptr;
}

}  // namespace

int main() {
    const Point2D p1 = pt(0.0, 0.0);
    const Point2D p2 = pt(2.0, 0.0);
    const double nan_b = vol(std::numeric_limits<double>::quiet_NaN());

    CadDatabase db;
    const std::uint64_t nan_id = db.add_polyline({p1, p2}, {nan_b, 0.0}, false);
    const KernelError nan_err = db.last_error();
    const std::uint64_t short_id = db.add_polyline({p1, p2}, {vol(1.0)}, false);
    const KernelError short_err = db.last_error();
    const std::uint64_t ok_id = db.add_polyline({p1, p2}, {vol(1.0), 0.0}, false);
    const KernelError ok_err = db.last_error();

    StretchResult stretch = StretchResult::NoEntity;
    Point2D stored_mid{0.0, 0.0};
    int stored_mid_found = 0;
    if (ok_id != 0) {
        const CadEntity* stored = db.get_entity(ok_id);
        if (stored != nullptr) {
            const std::vector<GripPoint> grips = nscad::kernel::grip_points(*stored);
            const GripPoint* mid = find_mid(grips, 0);
            if (mid != nullptr) {
                stored_mid = mid->position;
                stored_mid_found = 1;
                stretch = db.stretch_grip(ok_id, *mid, pt(1.0, -1.0));
            }
        }
    }

    const std::uint64_t line_id = db.add_polyline({pt(1.0, -2.0), pt(1.0, 2.0)}, false);
    const KernelError line_err = db.last_error();
    bool trimmed = false;
    KernelError trim_err = KernelError::None;
    std::size_t after_n = 0;
    if (ok_id != 0 && line_id != 0) {
        trimmed = db.trim_entity(ok_id, {line_id}, pt(0.2, -0.2));
        trim_err = db.last_error();
        const CadEntity* after = db.get_entity(ok_id);
        if (after != nullptr) {
            after_n = after->points().size();
        }
    }

    CadEntity mem = CadEntity{};
    mem.become(nscad::kernel::EntityType::Polyline);
    mem.points() = {p1, p2};
    mem.bulges() = {nan_b, 0.0};
    mem.is_closed() = false;
    const std::vector<GripPoint> mem_grips = nscad::kernel::grip_points(mem);
    const GripPoint* mem_mid = find_mid(mem_grips, 0);

    std::printf("ADD nan_id=%llu nan_err=%d short_id=%llu short_err=%d ok_id_nonzero=%d ok_err=%d\n",
                static_cast<unsigned long long>(nan_id), static_cast<int>(nan_err),
                static_cast<unsigned long long>(short_id), static_cast<int>(short_err), ok_id != 0 ? 1 : 0,
                static_cast<int>(ok_err));
    std::printf("STRETCH found=%d mid_x=", stored_mid_found);
    print_num(stored_mid.x);
    std::printf(" mid_y=");
    print_num(stored_mid.y);
    std::printf(" result=%d\n", static_cast<int>(stretch));
    std::printf("TRIM line_id_nonzero=%d line_err=%d trimmed=%d trim_err=%d after_n=%zu\n", line_id != 0 ? 1 : 0,
                static_cast<int>(line_err), trimmed ? 1 : 0, static_cast<int>(trim_err), after_n);
    std::printf("MEM grip_n=%zu mid_found=%d mid_x=", mem_grips.size(), mem_mid != nullptr ? 1 : 0);
    if (mem_mid != nullptr) {
        print_num(mem_mid->position.x);
        std::printf(" mid_y=");
        print_num(mem_mid->position.y);
        std::printf(" finite=%d", (std::isfinite(mem_mid->position.x) && std::isfinite(mem_mid->position.y)) ? 1 : 0);
    } else {
        std::printf("none mid_y=none finite=0");
    }
    std::printf("\n");
    g_sink += stored_mid.x;
    std::printf("SINK ");
    print_num(g_sink);
    std::printf("\n");
    return 0;
}
