// Umbrella compile probe for nscad/include/kernel.h.
// Proves the transitive public headers parse, including semantic.hpp
// (included by entities.hpp) and the generated version.hpp.
#include "kernel.h"

#include <cstdio>
#include <cstddef>

int main() {
    nscad::kernel::SemanticField field;
    field.value.kind = nscad::kernel::SemanticKind::Real;
    const int version_ok =
        (NSCAD_KERNEL_VERSION_MAJOR == 1 && NSCAD_KERNEL_VERSION_MINOR == 1 &&
         NSCAD_KERNEL_VERSION_PATCH == 0)
            ? 1
            : 0;
    std::printf("umbrella_parsed=1\n");
    std::printf("version_macros_1_1_0=%d\n", version_ok);
    std::printf("semantic_kind=%d\n", static_cast<int>(field.value.kind));
    std::printf("hatch_segment_bytes=%zu\n", sizeof(nscad::kernel::HatchSegment));
    std::printf("hatch_segment_cap_bytes=%zu\n",
                sizeof(nscad::kernel::HatchSegment) * static_cast<std::size_t>(1000000));
    std::printf("max_entities=%zu\n", nscad::kernel::policy::MAX_ENTITIES);
    return field.key.empty() ? 0 : 1;
}
