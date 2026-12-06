// NSCAD 2D CAD Kernel - INTERNAL capacity helper.
//
// Prepare-then-commit: a mutating call reserves capacity in every vector
// it will push to before its first visible write, so the pushes after that
// write cannot allocate. reserve_extra() changes only the capacity, never the
// contents, and grows geometrically (like push_back), so a run of calls that
// each reserve one more element stays amortized O(1).
//
// Used by:
//   - src/database/DatabaseValidation.cpp (register_entity)
//   - src/database/CadDatabase.cpp (update_entity, remove_entity, add_layer)
//   - src/edit/Grip.cpp (move_entity)
//   - src/block/BlockApi.cpp (record_block)
//   - src/tables/StyleTables.cpp (add_linetype, add_text_style, add_dim_style)
//
// reserve_buckets() is the same for a hash map: it only ever
// grows the bucket array. Used by src/database/DatabaseValidation.cpp
// (register_entities).
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_RESERVE_HPP
#define NSCAD_SRC_INTERNAL_RESERVE_HPP

#include <cstddef>
#include <vector>

namespace nscad::kernel::detail {

// Reserves capacity for `n` more elements without changing the contents. Does
// nothing while the spare capacity is enough.
template <typename T>
void reserve_extra(std::vector<T>& v, std::size_t n) {
    if (v.capacity() - v.size() >= n) {
        return;
    }
    std::size_t want = v.empty() ? std::size_t{8} : v.size() * 2;
    if (want < v.size() + n) {
        want = v.size() + n;
    }
    v.reserve(want);
}

// Makes space for `n` entries in total without rehashing. A plain
// reserve(n) may also SHRINK the bucket array (libc++ does when n is below
// the current bucket count). Rollback re-inserts parked nodes and must not
// rehash: that holds only if the bucket array never shrinks during a
// transaction, so it is grown here and never shrunk.
template <typename Map>
void reserve_buckets(Map& m, std::size_t n) {
    const double capacity = static_cast<double>(m.bucket_count()) * static_cast<double>(m.max_load_factor());
    if (static_cast<double>(n) <= capacity) {
        return;
    }
    m.reserve(n);
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_RESERVE_HPP
