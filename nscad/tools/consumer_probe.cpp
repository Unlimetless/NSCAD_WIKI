// NSCAD Kernel - downstream consumer probe.
// Minimal stand-in for a real consumer: links the kernel through the normal
// CMake target path and calls into it. Under NSCAD_ENABLE_SANITIZERS this
// verifies that the sanitizer runtime reaches consumer executables via the
// kernel's INTERFACE link options (a raw instrumented static library would
// fail to link with undefined __asan_* symbols).
#include "kernel.h"

int main() {
    nscad::kernel::CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 1.0});
    if (id == 0) {
        return 1;
    }
    const std::string json = db.serialize();
    return json.empty() ? 2 : 0;
}
