#include "bench_alloc.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

namespace {

struct alignas(std::max_align_t) BlockHeader {
    void* raw;
    std::size_t bytes;
    std::uint32_t tag;
};

struct Counters {
    bool armed = false;
    std::uint32_t generation = 1;
    std::uint64_t allocs = 0;
    std::uint64_t alloc_bytes = 0;
    std::uint64_t live = 0;
    std::uint64_t peak = 0;
};

Counters g_counters;

void* allocate_counted(std::size_t n, std::size_t align) {
    const std::size_t requested = n;
    if (n == 0) {
        n = 1;
    }
    if (align < alignof(std::max_align_t)) {
        align = alignof(std::max_align_t);
    }
    void* raw = std::malloc(n + sizeof(BlockHeader) + align);
    if (raw == nullptr) {
        std::abort();
    }
    const auto base = reinterpret_cast<std::uintptr_t>(raw);
    std::uintptr_t user = (base + sizeof(BlockHeader) + align - 1) &
                          ~(static_cast<std::uintptr_t>(align) - 1);
    if (user < base + sizeof(BlockHeader)) {
        user += align;
    }
    auto* header = reinterpret_cast<BlockHeader*>(user - sizeof(BlockHeader));
    header->raw = raw;
    header->bytes = n;
    header->tag = g_counters.armed ? g_counters.generation : 0;
    if (g_counters.armed) {
        g_counters.allocs += 1;
        g_counters.alloc_bytes += requested;
        g_counters.live += n;
        if (g_counters.live > g_counters.peak) {
            g_counters.peak = g_counters.live;
        }
    }
    return reinterpret_cast<void*>(user);
}

void release_counted(void* p) noexcept {
    if (p == nullptr) {
        return;
    }
    auto* header = reinterpret_cast<BlockHeader*>(
        static_cast<unsigned char*>(p) - sizeof(BlockHeader));
    if (header->tag != 0 && header->tag == g_counters.generation) {
        if (g_counters.live >= header->bytes) {
            g_counters.live -= header->bytes;
        } else {
            g_counters.live = 0;
        }
    }
    std::free(header->raw);
}

} // namespace

void* operator new(std::size_t n) { return allocate_counted(n, alignof(std::max_align_t)); }
void* operator new[](std::size_t n) { return allocate_counted(n, alignof(std::max_align_t)); }
void* operator new(std::size_t n, std::align_val_t a) {
    return allocate_counted(n, static_cast<std::size_t>(a));
}
void* operator new[](std::size_t n, std::align_val_t a) {
    return allocate_counted(n, static_cast<std::size_t>(a));
}
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    return allocate_counted(n, alignof(std::max_align_t));
}
void* operator new[](std::size_t n, const std::nothrow_t&) noexcept {
    return allocate_counted(n, alignof(std::max_align_t));
}
void* operator new(std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept {
    return allocate_counted(n, static_cast<std::size_t>(a));
}
void* operator new[](std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept {
    return allocate_counted(n, static_cast<std::size_t>(a));
}

void operator delete(void* p) noexcept { release_counted(p); }
void operator delete[](void* p) noexcept { release_counted(p); }
void operator delete(void* p, std::align_val_t) noexcept { release_counted(p); }
void operator delete[](void* p, std::align_val_t) noexcept { release_counted(p); }
void operator delete(void* p, std::size_t) noexcept { release_counted(p); }
void operator delete[](void* p, std::size_t) noexcept { release_counted(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { release_counted(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { release_counted(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { release_counted(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { release_counted(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { release_counted(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { release_counted(p); }

namespace nscad::bench {

void alloc_reset() noexcept {
    g_counters.allocs = 0;
    g_counters.alloc_bytes = 0;
    g_counters.live = 0;
    g_counters.peak = 0;
    g_counters.armed = false;
    g_counters.generation += 1;
    if (g_counters.generation == 0) {
        g_counters.generation = 1;
    }
}

void alloc_arm(bool armed) noexcept { g_counters.armed = armed; }

AllocTally alloc_tally() noexcept {
    AllocTally tally;
    tally.allocs = g_counters.allocs;
    tally.alloc_bytes = g_counters.alloc_bytes;
    tally.peak_live_bytes = g_counters.peak;
    return tally;
}

bool alloc_counting() noexcept { return true; }

} // namespace nscad::bench
