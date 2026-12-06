// Coverage-guided JSON fuzz target; every input must be either
// rejected with an error code or round-trip; crashes/UB/trap are findings.

#include "kernel.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

using namespace nscad::kernel;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string_view json(reinterpret_cast<const char*>(data), size);

    CadDatabase db;
    PersistenceResult r = deserialize_database(db, json);
    if (!r.ok) {
        // Rejected input: the loader reported an error code, nothing to do.
        return 0;
    }

    // Accepted input: the document must survive a serialize/deserialize
    // round-trip. A second failure is a real finding, so trap on it.
    std::string out = db.serialize();
    if (!out.empty()) {
        CadDatabase db2;
        PersistenceResult r2 = deserialize_database(db2, out);
        if (!r2.ok) {
            __builtin_trap();
        }
    }

    return 0;
}
