// NSCAD 2D CAD Kernel - Internal block resolve helpers.
//
// The resolve walk (src/block/BlockResolve.cpp) is recursive, one level per
// nested INSERT, up to MAX_RESOLVE_DEPTH / MAX_EXPLODE_DEPTH = 64 levels.
// It used to keep two full CadEntity objects in every recursive frame (a
// copy of each nested INSERT carrying the inherited attributes, and the
// transformed primitive). With the Emscripten default 64 KB stack a -O0
// build overflowed from about 36 nesting levels on (1760 bytes per level).
// The helpers below keep CadEntity objects out of the recursive frame:
//   * InheritedAttrs carries only the effective inherited attributes, so a
//     nested INSERT is passed by const reference instead of being copied;
//   * emit_resolved builds, completes and delivers one resolved entity in
//     its own frame. It is defined in src/block/BlockMath.cpp, a different
//     translation unit, so it is never inlined into the recursive walk.
#ifndef NSCAD_INTERNAL_BLOCK_RESOLVE_HPP
#define NSCAD_INTERNAL_BLOCK_RESOLVE_HPP

#include "nscad/entities.hpp"
#include "nscad/policy.hpp"
#include "nscad/transform2d.hpp"
#include <cstdint>
#include <functional>
#include <string>

namespace nscad::kernel::detail {

// Effective inherited attributes of the INSERT being resolved,
// after the BYBLOCK / layer "0" inheritance against all of its parents.
// The strings are not copied: they point into the top-level INSERT or into
// the block table entities, which outlive the walk.
struct InheritedAttrs {
    const std::string* layer{nullptr};
    const std::string* line_type{nullptr};
    uint32_t color_rgb{COLOR_BYLAYER};
    double line_weight{LINEWEIGHT_BYLAYER};
};

// Start of a walk: the top-level INSERT's own attributes are the
// inherited values (it has no parent to inherit from).
[[nodiscard]] inline InheritedAttrs inherited_from_insert(const CadEntity& ins) noexcept {
    return InheritedAttrs{&ins.layer, &ins.line_type, ins.color_rgb, ins.line_weight};
}

// Effective attributes of a nested INSERT `sub` resolved under a
// parent with the inherited attributes `parent`. Same rules as applying the
// inheritance to a copy of `sub`: layer "0" -> parent layer, COLOR_BYBLOCK ->
// parent color, LINEWEIGHT_BYBLOCK (exactly) -> parent line
// weight, line type "BYBLOCK" -> parent line type.
[[nodiscard]] inline InheritedAttrs inherit_nested(const CadEntity& sub,
                                                   const InheritedAttrs& parent) noexcept {
    InheritedAttrs out;
    out.layer = (sub.layer == "0") ? parent.layer : &sub.layer;
    out.color_rgb = (sub.color_rgb == COLOR_BYBLOCK) ? parent.color_rgb : sub.color_rgb;
    out.line_weight = line_weight_is_byblock(sub.line_weight) ? parent.line_weight : sub.line_weight;
    out.line_type = (sub.line_type == "BYBLOCK") ? parent.line_type : &sub.line_type;
    return out;
}

// Transforms the block-local entity `sub` through `m`, applies the
// inherited attributes `inh` (same rules as inherit_nested) and delivers the
// result to `emit`. Defined in src/block/BlockMath.cpp (see the file comment).
void emit_resolved(const CadEntity& sub, const Transform2D& m,
                   const InheritedAttrs& inh,
                   const std::function<void(const CadEntity&)>& emit);

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_BLOCK_RESOLVE_HPP
