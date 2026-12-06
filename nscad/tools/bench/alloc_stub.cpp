#include "bench_alloc.hpp"

namespace nscad::bench {

void alloc_reset() noexcept {}

void alloc_arm(bool armed) noexcept { (void)armed; }

AllocTally alloc_tally() noexcept { return {}; }

bool alloc_counting() noexcept { return false; }

} // namespace nscad::bench
