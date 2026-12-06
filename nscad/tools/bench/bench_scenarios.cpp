#include "bench_scenarios.hpp"

#include "nscad/geometry.hpp"
#include "nscad/simplify.hpp"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace nscad::bench {
namespace {

using nscad::kernel::CadDatabase;
using nscad::kernel::KernelError;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::PolygonBoolOp;
using nscad::kernel::polygon_boolean;

constexpr std::uint64_t kFnvOffset = 14695981039346656037ull;
constexpr std::uint64_t kFnvPrime = 1099511628211ull;

std::uint64_t mix(std::uint64_t h, std::uint64_t v) {
    h ^= v;
    h *= kFnvPrime;
    return h;
}

// Comb coordinates are multiples of 0.25, so x * 4 is an integer there.
// The same llround mix is used for every scenario and does not depend on
// host endianness.
std::uint64_t mix_coord(std::uint64_t h, double x) {
    const long long q = std::llround(x * 4.0);
    return mix(h, static_cast<std::uint64_t>(q));
}

std::uint64_t mix_point(std::uint64_t h, const Point2D& p) {
    h = mix_coord(h, p.x);
    h = mix_coord(h, p.y);
    return h;
}

// n teeth. Width 2n+1, height 2, notch bottoms at y = 1.
// n = 1: (0,0) (3,0) (3,2) (2,2) (2,1) (1,1) (1,2) (0,2).
std::vector<Point2D> comb_vertices(std::size_t n) {
    std::vector<Point2D> v;
    v.reserve(4 + 4 * n);
    const double w = static_cast<double>(2 * n + 1);
    v.push_back({0.0, 0.0});
    v.push_back({w, 0.0});
    v.push_back({w, 2.0});
    for (std::size_t i = n; i >= 1; --i) {
        const double x_right = static_cast<double>(2 * i);
        const double x_left = static_cast<double>(2 * i - 1);
        v.push_back({x_right, 2.0});
        v.push_back({x_right, 1.0});
        v.push_back({x_left, 1.0});
        v.push_back({x_left, 2.0});
    }
    v.push_back({0.0, 2.0});
    return v;
}

std::uint64_t hash_loops(const std::vector<std::vector<Point2D>>& loops, std::size_t* count) {
    std::uint64_t h = kFnvOffset;
    std::size_t n = 0;
    for (const auto& loop : loops) {
        h = mix(h, loop.size());
        for (const auto& p : loop) {
            h = mix_point(h, p);
        }
        n += loop.size();
    }
    *count = n;
    return h;
}

} // namespace

BenchResult boolean_comb(std::size_t n) {
    BenchResult out;
    if (n == 0) {
        return out;
    }
    const auto subject = comb_vertices(n);
    const double w = static_cast<double>(2 * n + 1);
    const std::vector<Point2D> clip = {
        {0.0, -1.0},
        {w, -1.0},
        {w, 0.5},
        {0.0, 0.5},
    };
    const auto result = polygon_boolean(subject, clip, PolygonBoolOp::Union);
    if (result.error != KernelError::None || result.polygons.empty()) {
        return out;
    }
    out.result_checksum = hash_loops(result.polygons, &out.result_size);
    out.ok = out.result_size > 0;
    return out;
}

BenchResult offset_comb(std::size_t n) {
    BenchResult out;
    if (n == 0) {
        return out;
    }
    const Polygon2D ring(comb_vertices(n));
    const Polygon2D grown = offset(ring, -0.25);
    if (grown.empty()) {
        return out;
    }
    std::uint64_t h = kFnvOffset;
    h = mix(h, grown.size());
    for (std::size_t i = 0; i < grown.size(); ++i) {
        h = mix_point(h, grown[i]);
    }
    out.result_size = grown.size();
    out.result_checksum = h;
    out.ok = true;
    return out;
}

BenchResult round_trip(std::size_t n) {
    BenchResult out;
    if (n == 0) {
        return out;
    }
    CadDatabase db;
    for (std::size_t i = 0; i < n; ++i) {
        const double x = static_cast<double>(i);
        if (db.add_line({x, 0.0}, {x, 1.0}) == 0) {
            return out;
        }
    }
    const std::string json = db.serialize();
    if (json.empty()) {
        return out;
    }
    CadDatabase loaded;
    if (!loaded.deserialize(json) || loaded.size() != n) {
        return out;
    }
    std::uint64_t h = kFnvOffset;
    for (std::size_t i = 0; i < json.size(); ++i) {
        h = mix(h, static_cast<unsigned char>(json[i]));
    }
    out.result_size = loaded.size();
    out.result_checksum = h;
    out.ok = true;
    return out;
}

// Closed ring of n equal-angle samples on a circle of radius 100.
// Simplify_10kVertices_Correctness builds this family at 10000 vertices
// and adds a bounded radial jitter. This scenario scales the vertex count
// with n and drops the jitter, so the input is a function of n only.
// The tolerance is fixed at 0.5, matching that test. No clock is read here.
BenchResult simplify_ring(std::size_t n) {
    BenchResult out;
    if (n == 0) {
        return out;
    }
    constexpr double kRadius = 100.0;
    constexpr double kTolerance = 0.5;
    std::vector<Point2D> ring;
    ring.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double angle = nscad::kernel::TWO_PI * static_cast<double>(i) / static_cast<double>(n);
        ring.push_back({kRadius * std::cos(angle), kRadius * std::sin(angle)});
    }
    const auto simplified = nscad::kernel::simplify_dp_closed(ring, kTolerance);
    if (simplified.error != KernelError::None || simplified.points.empty()) {
        return out;
    }
    std::uint64_t h = kFnvOffset;
    h = mix(h, simplified.points.size());
    for (const Point2D& p : simplified.points) {
        h = mix_point(h, p);
    }
    out.result_size = simplified.points.size();
    out.result_checksum = h;
    out.ok = true;
    return out;
}

} // namespace nscad::bench
