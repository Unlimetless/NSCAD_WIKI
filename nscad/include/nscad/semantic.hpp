// NSCAD 2D CAD Kernel - opaque per-entity and per-block records.
// The kernel stores, checks, and copies these values. It does not read a key.
#ifndef NSCAD_SEMANTIC_HPP
#define NSCAD_SEMANTIC_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace nscad::kernel {

enum class SemanticKind : uint8_t {
    Int = 0,
    Real,
    Text,
    Ref,
    List
};

struct SemanticValue {
    SemanticKind kind{SemanticKind::Int};
    double r{0.0};
    std::int64_t i{0};
    std::string text{};
    std::uint64_t ref{0};
    std::vector<SemanticValue> items{};
};

struct SemanticField {
    std::string key{};
    SemanticValue value{};
};

// Who holds a reference that names no stored entity.
enum class SemanticOwner : uint8_t {
    Entity = 0,
    Block
};

// One dangling reference. block_name is empty for a model entity.
// entity_id is 0 when owner is Block.
struct SemanticDanglingRef {
    SemanticOwner owner{SemanticOwner::Entity};
    std::string block_name{};
    std::uint64_t entity_id{0};
    std::string key{};
    std::uint64_t ref{0};
};

} // namespace nscad::kernel

#endif // NSCAD_SEMANTIC_HPP
