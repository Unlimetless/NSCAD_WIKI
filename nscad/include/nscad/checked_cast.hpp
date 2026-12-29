// NSCAD 2D CAD Kernel - Checked Float & Stream Integer Conversions
// Single-responsibility header: total, UB-free conversions from double and
// stream sizes to int64_t / std::size_t (C++20 [conv.fpint]).
#ifndef NSCAD_CHECKED_CAST_HPP
#define NSCAD_CHECKED_CAST_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace nscad::kernel::policy {

// ---------------------------------------------------------------------------
// Controlled float -> integer conversions.
//
// Converting a floating-point value to an integer type whose range the value
// does not fit is undefined behaviour (C++20 [conv.fpint]). These helpers
// make the conversion explicit and total: they succeed only for finite values
// whose rounded result stays inside the exactly representable integer range,
// and they leave `out` untouched when they fail.
// ---------------------------------------------------------------------------

// Largest magnitude that a double can represent as an integer exactly
// (2^53). Beyond this, doubles can no longer represent consecutive integers,
// so an integral conversion would silently lose information.
inline constexpr double MAX_SAFE_INTEGRAL = 9007199254740992.0;

// Rounds `v` towards -inf and stores the result in `out`.
// Returns false (without touching `out`) when `v` is not finite or when the
// rounded value falls outside +/- MAX_SAFE_INTEGRAL.
[[nodiscard]] inline bool checked_floor_to_int64(double v, std::int64_t& out) noexcept {
    if (!std::isfinite(v)) return false;
    const double r = std::floor(v);
    if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;
    out = static_cast<std::int64_t>(r);
    return true;
}

// Rounds `v` towards +inf and stores the result in `out`.
// Returns false (without touching `out`) under the same rules as
// checked_floor_to_int64.
[[nodiscard]] inline bool checked_ceil_to_int64(double v, std::int64_t& out) noexcept {
    if (!std::isfinite(v)) return false;
    const double r = std::ceil(v);
    if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;
    out = static_cast<std::int64_t>(r);
    return true;
}

// Largest double that is converted to std::size_t: the
// smaller of MAX_SAFE_INTEGRAL and SIZE_MAX. On a 64-bit target this is 2^53
// (static_cast<double>(SIZE_MAX) rounds up to 2^64, the minimum still picks
// 2^53). On a 32-bit target such as wasm32 it is SIZE_MAX = 4294967295, which
// a double represents exactly. Checking only against MAX_SAFE_INTEGRAL let
// values in (SIZE_MAX, 2^53] reach static_cast<std::size_t>, which is
// undefined behavior on a 32-bit target.
inline constexpr double MAX_SIZE_FROM_DOUBLE =
    (static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX)
                                                        : MAX_SAFE_INTEGRAL;
// The bound itself must be a valid std::size_t, or the cast below is UB.
static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,
              "MAX_SIZE_FROM_DOUBLE out of the exact integer range");
static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),
              "MAX_SIZE_FROM_DOUBLE does not fit std::size_t");

// Rounds `v` towards -inf and stores the result in `out` as a size.
// Non-negative count-input contract: returns false (without touching `out`)
// when `v` is not finite, when `v < 0.0` (signed -0.0 is accepted as 0), or
// when the rounded value exceeds MAX_SIZE_FROM_DOUBLE.
[[nodiscard]] inline bool checked_floor_to_size(double v, std::size_t& out) noexcept {
    if (!std::isfinite(v) || v < 0.0) return false;
    const double r = std::floor(v);
    if (!(r >= 0.0 && r <= MAX_SIZE_FROM_DOUBLE)) return false;
    out = static_cast<std::size_t>(r);
    return true;
}

// Rounds `v` towards +inf and stores the result in `out` as a size.
// Non-negative count-input contract: returns false (without touching `out`)
// when `v` is not finite, when `v < 0.0` -- including (-1.0, 0.0) where
// mathematical ceil is 0 (signed -0.0 is accepted as 0) -- or when the
// rounded value exceeds MAX_SIZE_FROM_DOUBLE.
[[nodiscard]] inline bool checked_ceil_to_size(double v, std::size_t& out) noexcept {
    if (!std::isfinite(v) || v < 0.0) return false;
    const double r = std::ceil(v);
    if (!(r >= 0.0 && r <= MAX_SIZE_FROM_DOUBLE)) return false;
    out = static_cast<std::size_t>(r);
    return true;
}

// Converts a stream size to size_t. Returns false (out untouched) if size is
// negative (tellg failure), larger than max_bytes, or not representable in size_t.
[[nodiscard]] inline bool checked_stream_size(long long size, std::uint64_t max_bytes, std::size_t& out) noexcept {
    if (size < 0) return false;
    const auto u = static_cast<std::uint64_t>(size);
    if (u > max_bytes) return false;
    if (u > static_cast<std::uint64_t>(SIZE_MAX)) return false;
    out = static_cast<std::size_t>(u);
    return true;
}

} // namespace nscad::kernel::policy

#endif // NSCAD_CHECKED_CAST_HPP
