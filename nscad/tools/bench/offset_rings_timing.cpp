// Timing harness for offset and offset_rings.
//
// Opt-in (NSCAD_BUILD_BENCH). Not run by ctest. Each row is one fixed
// polygon family, vertex count and distance (miter limit 4). The side
// time of one call is the total elapsed time of repeated calls divided by
// the number of calls; calls repeat until 0.3 s have passed or 1000 calls
// have run. Output, one line per row:
//   family n=<vertices> d=<distance> offset_ms=<t> offset_verts=<k>
//   rings_ms=<t> rings=<count> verts=<total ring vertices>
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/offset_rings.hpp"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <vector>

using namespace nscad::kernel;

namespace {

Point2D pt(double x, double y) {
    Point2D p;
    p.x = x;
    p.y = y;
    return p;
}

// Lobes of width 4 and height 4 joined by channels of height 0.5 at
// y = [1.75, 2.25]; n/8 lobes. An inset of d >= 0.25 closes every
// channel, so offset() is empty and offset_rings builds the lobes.
std::vector<Point2D> chain(int n) {
    const int lobes = n / 8 > 2 ? n / 8 : 2;
    std::vector<Point2D> v;
    for (int i = 0; i < lobes; ++i) {
        const double x = 5.0 * i;
        v.push_back(pt(x, 0.0));
        v.push_back(pt(x + 4.0, 0.0));
        if (i < lobes - 1) {
            v.push_back(pt(x + 4.0, 1.75));
            v.push_back(pt(x + 5.0, 1.75));
        }
    }
    for (int i = lobes - 1; i >= 0; --i) {
        const double x = 5.0 * i;
        v.push_back(pt(x + 4.0, 4.0));
        v.push_back(pt(x, 4.0));
        if (i > 0) {
            v.push_back(pt(x, 2.25));
            v.push_back(pt(x - 1.0, 2.25));
        }
    }
    return v;
}

// Alternating radii 10 and 6 around the origin.
std::vector<Point2D> star(int n) {
    std::vector<Point2D> v;
    const double pi = std::acos(-1.0);
    for (int i = 0; i < n; ++i) {
        const double t = 2.0 * pi * i / n;
        const double r = (i % 2) != 0 ? 6.0 : 10.0;
        v.push_back(pt(r * std::cos(t), r * std::sin(t)));
    }
    return v;
}

template <class F>
double per_call_ms(F call, std::size_t& out) {
    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    int calls = 0;
    double elapsed = 0.0;
    do {
        out = call();
        ++calls;
        elapsed = std::chrono::duration<double>(Clock::now() - start).count();
    } while (elapsed < 0.3 && calls < 1000);
    return elapsed / calls * 1e3;
}

struct Row {
    const char* family;
    std::vector<Point2D> (*make)(int);
    int n;
    double distance;
};

} // namespace

int main() {
    const Row rows[] = {{"chain", chain, 200, 0.5}, {"chain", chain, 200, 1.0},
                        {"chain", chain, 1000, 0.5}, {"star", star, 1000, 0.5},
                        {"star", star, 1000, 1.0}};
    for (const Row& row : rows) {
        const Polygon2D poly(row.make(row.n));
        std::size_t offset_verts = 0;
        std::size_t packed = 0;
        const double offset_ms =
            per_call_ms([&] { return offset(poly, row.distance, 4.0).size(); }, offset_verts);
        const double rings_ms = per_call_ms(
            [&] {
                const std::vector<Polygon2D> rings = offset_rings(poly, row.distance, 4.0);
                std::size_t verts = 0;
                for (const Polygon2D& ring : rings) {
                    verts += ring.size();
                }
                return rings.size() * 1000000 + verts;
            },
            packed);
        std::printf("%s n=%zu d=%g offset_ms=%.2f offset_verts=%zu rings_ms=%.2f rings=%zu "
                    "verts=%zu\n",
                    row.family, poly.size(), row.distance, offset_ms, offset_verts, rings_ms,
                    packed / 1000000, packed % 1000000);
    }
    return 0;
}
