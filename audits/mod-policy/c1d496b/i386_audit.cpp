// Syntax-only probe. On an ILP32 target, MAX_SIZE_FROM_DOUBLE must be SIZE_MAX.
#include "nscad/policy.hpp"
#include <cstddef>
#include <cstdint>

static_assert(sizeof(std::size_t) == 4, "expected 32-bit size_t");
static_assert(static_cast<std::uint64_t>(nscad::kernel::policy::MAX_SIZE_FROM_DOUBLE) ==
                  4294967295ull,
              "32-bit MAX_SIZE_FROM_DOUBLE must be 4294967295");
static_assert(nscad::kernel::policy::MAX_SIZE_FROM_DOUBLE <=
                  nscad::kernel::policy::MAX_SAFE_INTEGRAL,
              "size bound must not exceed 2^53");

int main() { return 0; }
