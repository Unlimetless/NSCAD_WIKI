#ifndef NSCAD_BENCH_SCENARIOS_HPP
#define NSCAD_BENCH_SCENARIOS_HPP

#include <cstddef>
#include <cstdint>

namespace nscad::bench {

struct BenchResult {
    std::size_t result_size = 0;
    std::uint64_t result_checksum = 0;
    bool ok = false;
};

// Union of an orthogonal comb of n teeth with a rectangle over the base.
BenchResult boolean_comb(std::size_t n);

// Outward offset of that comb by 0.25.
BenchResult offset_comb(std::size_t n);

// Serialize and deserialize n line segments.
BenchResult round_trip(std::size_t n);

// Simplify a closed circular ring of n vertices at a fixed tolerance.
BenchResult simplify_ring(std::size_t n);

} // namespace nscad::bench

#endif
