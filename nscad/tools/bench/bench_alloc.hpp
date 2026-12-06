#ifndef NSCAD_BENCH_ALLOC_HPP
#define NSCAD_BENCH_ALLOC_HPP

#include <cstdint>

namespace nscad::bench {

struct AllocTally {
    std::uint64_t allocs = 0;
    std::uint64_t alloc_bytes = 0;
    std::uint64_t peak_live_bytes = 0;
};

void alloc_reset() noexcept;
void alloc_arm(bool armed) noexcept;
[[nodiscard]] AllocTally alloc_tally() noexcept;
[[nodiscard]] bool alloc_counting() noexcept;

} // namespace nscad::bench

#endif
