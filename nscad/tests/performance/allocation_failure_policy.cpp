// NSCAD 2D CAD Kernel - allocation failure policy
//
// Contract (database.hpp, "Allocation Failure Policy"):
// a failed allocation is fatal and is never reported as a KernelError. The
// kernel cannot observe a throwing allocation in the default build
// (-fno-exceptions): WASM aborts, and natively the host must make it
// terminate. The only allocations the kernel survives are the optional
// nothrow requests the standard library makes for itself, the temporary
// buffer of std::stable_sort. Those must stay invisible: when they fail the
// algorithm falls back to a buffer-free merge path, and the kernel result must be
// bit-identical to the result with the buffer.
//
// A fatal outcome cannot be asserted inside this process, and the test
// binary is built without exceptions, so these tests cover the survivable
// part only. The hook below is test-only and it is the nothrow operator new
// the library calls for that buffer, both the scalar and the array form.
// Armed, each returns nullptr, so the library's temporary-buffer request
// fails. libstdc++ and libc++ then sort with no buffer. Current MSVC
// stable_sort asks operator new only when ceil(n/2) elements do not fit in
// a 4096-byte stack buffer; a failed or smaller heap request is discarded
// and that stack buffer is used, not an empty one. The result must still
// match the successful sort. Disarmed, the call reaches the real operator.
// Where the linker accepts --wrap, this file does not define the operators:
// the test executable redirects the two symbols, which keeps a sanitizer
// runtime's own definitions. A linker without --wrap keeps the definitions
// in this file, which is the replacement those libraries call.
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace {
bool g_fail_nothrow = false;
std::size_t g_nothrow_failures = 0;
} // namespace

#if defined(NSCAD_NOTHROW_NEW_WRAP)
extern "C" {
void* __real__ZnwmRKSt9nothrow_t(std::size_t, const std::nothrow_t&);
void* __real__ZnamRKSt9nothrow_t(std::size_t, const std::nothrow_t&);

void* __wrap__ZnwmRKSt9nothrow_t(std::size_t n, const std::nothrow_t& tag) {
    if (g_fail_nothrow) {
        ++g_nothrow_failures;
        return nullptr;
    }
    return __real__ZnwmRKSt9nothrow_t(n, tag);
}

void* __wrap__ZnamRKSt9nothrow_t(std::size_t n, const std::nothrow_t& tag) {
    if (g_fail_nothrow) {
        ++g_nothrow_failures;
        return nullptr;
    }
    return __real__ZnamRKSt9nothrow_t(n, tag);
}
}
#else
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    if (g_fail_nothrow) {
        ++g_nothrow_failures;
        return nullptr;
    }
    return ::operator new(n);
}

void* operator new[](std::size_t n, const std::nothrow_t&) noexcept {
    if (g_fail_nothrow) {
        ++g_nothrow_failures;
        return nullptr;
    }
    return ::operator new[](n);
}
#endif

using namespace nscad::kernel;

namespace {

// Arms the hook for one scope and records how many requests it refused.
class NothrowFailure {
public:
    NothrowFailure() noexcept : start_(g_nothrow_failures) {
        g_fail_nothrow = true;
        // operator new(nothrow) is a compiler builtin. It does not read this
        // flag, so an inlined std::stable_sort in this file can otherwise be
        // moved ahead of the store. The fence keeps every later request inside
        // the armed window. The request itself is still the library's.
        std::atomic_signal_fence(std::memory_order_seq_cst);
    }
    ~NothrowFailure() {
        std::atomic_signal_fence(std::memory_order_seq_cst);
        g_fail_nothrow = false;
    }
    NothrowFailure(const NothrowFailure&) = delete;
    NothrowFailure& operator=(const NothrowFailure&) = delete;
    [[nodiscard]] std::size_t refused() const noexcept { return g_nothrow_failures - start_; }

private:
    std::size_t start_;
};

// libc++ sorts up to 128 trivially copyable elements by insertion and does
// not ask for a buffer. Current MSVC stable_sort
// (_Optimistic_temporary_buffer2) uses a 4096-byte stack buffer when
// (n - n/2) <= 4096/sizeof(T), and only then skips operator new. Each case
// below puts one kernel sort just past that byte line. The checks are
// unchanged: a refused buffer must leave the successful result.
//
// CrossHit is double+int, 16 bytes, so one scanline needs 514 hits
// (257 > 4096/16). double is 8 bytes, so one vector needs 1026 elements
// (513 > 512). Hit is 24 bytes, so one collect_hits needs 342 hits
// (171 > 4096/24).

// Closed comb. A horizontal line through the teeth crosses two edges per tooth.
std::vector<Point2D> comb(int teeth, double height) {
    std::vector<Point2D> p;
    p.push_back({0.0, 0.0});
    p.push_back({2.0 * teeth - 1.0, 0.0});
    for (int i = teeth - 1; i >= 0; --i) {
        p.push_back({2.0 * i + 1.0, height});
        p.push_back({2.0 * i, height});
        if (i > 0) {
            p.push_back({2.0 * i, 1.0});
            p.push_back({2.0 * i - 1.0, 1.0});
        }
    }
    return p;
}

bool same_bits(double a, double b) { return std::memcmp(&a, &b, sizeof a) == 0; }
bool same_point(const Point2D& a, const Point2D& b) { return same_bits(a.x, b.x) && same_bits(a.y, b.y); }

bool same_segments(const HatchResult& a, const HatchResult& b) {
    if (a.segments.size() != b.segments.size()) return false;
    for (std::size_t i = 0; i < a.segments.size(); ++i) {
        if (!same_point(a.segments[i].p1, b.segments[i].p1)) return false;
        if (!same_point(a.segments[i].p2, b.segments[i].p2)) return false;
    }
    return a.error == b.error && a.truncated == b.truncated && a.output_capped == b.output_capped;
}

bool same_loops(const PolyBoolResult& a, const PolyBoolResult& b) {
    if (a.error != b.error || a.polygons.size() != b.polygons.size()) return false;
    for (std::size_t i = 0; i < a.polygons.size(); ++i) {
        if (a.polygons[i].size() != b.polygons[i].size()) return false;
        for (std::size_t j = 0; j < a.polygons[i].size(); ++j) {
            if (!same_point(a.polygons[i][j], b.polygons[i][j])) return false;
        }
    }
    return a.shapes.size() == b.shapes.size();
}

HatchKernel comb_hatch() {
    // ANSI31 is 45 degrees. Cancelling that makes the scan horizontal, so
    // one scanline crosses both vertical edges of each of 257 teeth (514
    // CrossHits). Height 20 and scale 1 keep several of those scanlines,
    // enough segments to satisfy the existing > 1000 check, and no more.
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    hk.angle_rad = -std::atan(1.0);
    PolygonWithHoles w;
    w.outer = Polygon2D(comb(257, 20.0));
    hk.boundary_loops.push_back(w);
    return hk;
}

// A horizontal line through 342 vertical cutters, one collect_hits sort.
// Every cutter lies on the segment.
CadDatabase trim_fixture(uint64_t& target, std::vector<uint64_t>& cutters) {
    CadDatabase db;
    target = db.add_line({0.0, 0.0}, {1800.0, 0.0});
    for (int i = 0; i < 342; ++i) {
        const double x = 2.5 + 5.0 * i;
        cutters.push_back(db.add_line({x, -1.0}, {x, 1.0}));
    }
    return db;
}

std::vector<Point2D> tier_points() {
    // One sort of `along`: the kernel inserts the two ends, and these 1024
    // points lie on the segment. 1026 doubles is one past the MSVC stack
    // count (513 > 4096/8). The points sit in a 0.5 mm cluster, under the
    // 1 mm merge, so the published chain stays a handful of dimensions.
    std::vector<Point2D> pts;
    constexpr int kCount = 1024;
    for (int i = 0; i < kCount; ++i) {
        pts.push_back({4.0 + 0.0005 * static_cast<double>(i) / static_cast<double>(kCount), 0.0});
    }
    return pts;
}

} // namespace

TEST_CASE(AllocationFailure_TestHookRefusesOnlyWhenArmed) {
    void* p = ::operator new(64, std::nothrow);
    ASSERT_TRUE(p != nullptr);
    ::operator delete(p);
    {
        NothrowFailure armed;
        ASSERT_TRUE(::operator new(64, std::nothrow) == nullptr);
        ASSERT_TRUE(::operator new[](64, std::nothrow) == nullptr);
        ASSERT_EQ(armed.refused(), 2u);
    }
    p = ::operator new[](64, std::nothrow);
    ASSERT_TRUE(p != nullptr);
    ::operator delete[](p);
    return true;
}

TEST_CASE(AllocationFailure_StableSortWithoutBufferStaysStable) {
    // The library property the kernel relies on: no buffer, same order.
    std::vector<std::pair<int, int>> v;
    // 1026 pairs of 8 bytes: the MSVC request is 513 elements, one past
    // 4096/8. Equal keys still share the first component.
    for (int i = 0; i < 1026; ++i) v.push_back({(i * 7919) % 13, i});
    std::vector<std::pair<int, int>> with = v;
    std::stable_sort(with.begin(), with.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    NothrowFailure armed;
    std::stable_sort(v.begin(), v.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    ASSERT_TRUE(armed.refused() > 0u);
    ASSERT_TRUE(v == with);
    return true;
}

TEST_CASE(AllocationFailure_HatchFillUnchangedWithoutSortBuffer) {
    const HatchKernel hk = comb_hatch();
    const HatchResult normal = compute_hatch_fill(hk);
    ASSERT_TRUE(normal.error == KernelError::None);
    ASSERT_TRUE(normal.segments.size() > 1000u);
    NothrowFailure armed;
    const HatchResult starved = compute_hatch_fill(hk);
    ASSERT_TRUE(armed.refused() > 0u);
    ASSERT_TRUE(same_segments(normal, starved));
    return true;
}

TEST_CASE(AllocationFailure_BooleanUnchangedWithoutSortBuffer) {
    // One edge of the bar, y = 5, is one split_t: both verticals of each
    // of 512 teeth, 1026 values including the two ends. 513 > 4096/8.
    constexpr int kTeeth = 512;
    const std::vector<Point2D> teeth = comb(kTeeth, 20.0);
    const std::vector<Point2D> bar{{-1.0, 5.0}, {2.0 * kTeeth, 5.0},
                                   {2.0 * kTeeth, 8.0}, {-1.0, 8.0}};
    const PolyBoolResult normal = polygon_boolean(teeth, bar, PolygonBoolOp::Union);
    ASSERT_TRUE(normal.error == KernelError::None);
    ASSERT_FALSE(normal.polygons.empty());
    NothrowFailure armed;
    const PolyBoolResult starved = polygon_boolean(teeth, bar, PolygonBoolOp::Union);
    ASSERT_TRUE(armed.refused() > 0u);
    ASSERT_TRUE(same_loops(normal, starved));
    return true;
}

TEST_CASE(AllocationFailure_TrimUnchangedWithoutSortBuffer) {
    uint64_t id_a = 0;
    uint64_t id_b = 0;
    std::vector<uint64_t> cut_a;
    std::vector<uint64_t> cut_b;
    CadDatabase a = trim_fixture(id_a, cut_a);
    CadDatabase b = trim_fixture(id_b, cut_b);
    ASSERT_TRUE(a.serialize() == b.serialize());
    const Point2D pick{501.0, 0.0};
    ASSERT_TRUE(a.trim_entity(id_a, cut_a, pick));
    bool ok = false;
    {
        NothrowFailure armed;
        ok = b.trim_entity(id_b, cut_b, pick);
        ASSERT_TRUE(armed.refused() > 0u);
    }
    ASSERT_TRUE(ok);
    ASSERT_TRUE(b.last_error() == KernelError::None);
    ASSERT_TRUE(a.serialize() == b.serialize());
    return true;
}

TEST_CASE(AllocationFailure_StackedTiersUnchangedWithoutSortBuffer) {
    const std::vector<Point2D> pts = tier_points();
    CadDatabase a;
    CadDatabase b;
    const std::vector<uint64_t> ids_a =
        Dimension::measure_stacked_tiers(a, {0.0, 0.0}, {10.0, 0.0}, pts, 10.0);
    ASSERT_FALSE(ids_a.empty());
    std::vector<uint64_t> ids_b;
    {
        NothrowFailure armed;
        ids_b = Dimension::measure_stacked_tiers(b, {0.0, 0.0}, {10.0, 0.0}, pts, 10.0);
        ASSERT_TRUE(armed.refused() > 0u);
    }
    ASSERT_TRUE(ids_a == ids_b);
    ASSERT_TRUE(a.serialize() == b.serialize());
    return true;
}
