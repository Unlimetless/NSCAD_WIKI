// NSCAD 2D CAD Kernel - the hatch pattern table holds the built-ins only
// No pattern can be registered and no table but instance() can be
// made, so the names a document may use are exactly the built-ins.
#include "test_framework.h"
#include "kernel.h"
#include <type_traits>

using namespace nscad::kernel;

namespace {

template <typename T>
concept Registers = requires(T& t, HatchPattern p) { t.register_pattern(p); };

static_assert(!Registers<PatternTable>);
static_assert(!std::is_default_constructible_v<PatternTable>);

} // namespace

TEST_CASE(PatternTable_HoldsBuiltinsOnly) {
    const PatternTable& table = PatternTable::instance();
    for (const char* name : {"SOLID", "ANSI31", "ANSI32", "ANSI37", "GRID", "ansi31"}) {
        ASSERT_TRUE(table.has(name));
        ASSERT_TRUE(table.get(name) != nullptr);
    }
    ASSERT_FALSE(table.has("CROSS"));
    ASSERT_TRUE(table.get("CROSS") == nullptr);
    return true;
}
