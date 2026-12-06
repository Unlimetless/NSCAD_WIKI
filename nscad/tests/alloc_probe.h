// NSCAD 2D CAD Kernel - allocation-order probe shared by the probe tests
//
// Moved here from tests/test_fix130_alloc_order.cpp so that more
// than one file of kernel_alloc_probe_tests can use it. That file still
// holds the replaced global operator new and operator delete, which call
// probe_alloc(); see its header comment for what the probe measures.
// The observable state also holds the undo depth, the redo flag
// and the journal size, so taking a step off the journal is a change too.
#ifndef NSCAD_TESTS_ALLOC_PROBE_H
#define NSCAD_TESTS_ALLOC_PROBE_H

#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace nscad_alloc_probe {

using nscad::kernel::CadDatabase;

struct AllocProbe {
    const CadDatabase* db = nullptr;
    uint64_t watch_id = 0;
    std::string before{};
    std::size_t allocations = 0;
    std::size_t late = 0;
    bool armed = false;
    bool busy = false;
};

inline AllocProbe g_probe;

inline std::string observable_state(const CadDatabase& db, uint64_t watch_id) {
    return db.serialize() + "|n" + std::to_string(db.size()) +
           "|d" + std::to_string(db.transaction_delta_count()) +
           "|i" + std::to_string(db.get_entity(watch_id) != nullptr ? 1 : 0) +
           "|u" + std::to_string(db.undo_depth()) + "|r" + std::to_string(db.can_redo() ? 1 : 0) +
           "|b" + std::to_string(db.undo_bytes());
}

inline void on_allocation() noexcept {
    if (!g_probe.armed || g_probe.busy) return;
    g_probe.busy = true;   // the comparison itself allocates
    ++g_probe.allocations;
    if (observable_state(*g_probe.db, g_probe.watch_id) != g_probe.before) {
        ++g_probe.late;
    }
    g_probe.busy = false;
}

inline void* probe_alloc(std::size_t n) noexcept {
    on_allocation();
    void* p = std::malloc(n != 0 ? n : 1);
    if (p == nullptr) {
        std::abort();   // fatal, as the kernel policy requires
    }
    return p;
}

// Arms the probe for one scope.
class ProbeScope {
public:
    ProbeScope(const CadDatabase& db, uint64_t watch_id) {
        g_probe.db = &db;
        g_probe.watch_id = watch_id;
        g_probe.before = observable_state(db, watch_id);
        g_probe.allocations = 0;
        g_probe.late = 0;
        g_probe.armed = true;
    }
    ~ProbeScope() { g_probe.armed = false; }
    ProbeScope(const ProbeScope&) = delete;
    ProbeScope& operator=(const ProbeScope&) = delete;
};

} // namespace nscad_alloc_probe

#endif // NSCAD_TESTS_ALLOC_PROBE_H
