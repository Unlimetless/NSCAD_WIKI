// NSCAD 2D CAD Kernel - Document, Format, Resolve, and Resource Caps
// Single-responsibility header: denial-of-service, memory, work, block
// resolve/explode, entity-id, JSON, and semantic payload limits. Pure
// compile-time constants; no math dependency and no functions.
#ifndef NSCAD_LIMITS_HPP
#define NSCAD_LIMITS_HPP

#include <cstddef>
#include <cstdint>

namespace nscad::kernel::policy {

// Maximum number of scanlines generated for a single hatch pattern line.
// This is the denial-of-service guard for minute pattern scales (a hatch
// pattern with a very small spacing would otherwise ask for millions of
// scanlines). Hitting the cap clips the pattern line; the clipping is
// reported through HatchResult (clipped_pattern_lines / truncated), it is
// never silent.
inline constexpr std::int64_t MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000;

// Whole-hatch output and work caps. The per-pattern-line
// scanline cap above does not bound the total: every scanline tests every
// boundary edge and emits one segment per inside interval, so a comb shaped
// or many-vertex boundary could still ask for tens of millions of segments
// (24.75M segments / 1 GB measured at a 10k vertex comb). A typical
// hatch stays far below both caps.
//   MAX_HATCH_SEGMENTS   : total segments in one HatchResult (~32 MB).
//   MAX_HATCH_EDGE_TESTS : total scanline x boundary edge tests (~0.3 s).
// Hitting either cap stops the fill; the geometry emitted so far is kept
// and the cut is reported through HatchResult (output_capped / truncated).
inline constexpr std::size_t MAX_HATCH_SEGMENTS   = 1000000;
inline constexpr std::size_t MAX_HATCH_EDGE_TESTS = 100000000;

// Intersection snap work cap. SnapEngine::snap tests each unordered pair
// of candidates whose conservative box contains the cursor. That is
// C(n_near, 2) tests, about 5-12 ns each (1000 crossing lines measured
// at 5.8 ms, 10000 lines at 0.54 s). MAX_SNAP_PAIR_TESTS is the most
// pair tests one snap() call performs. Before the loop the candidates
// are ordered by squared distance from the cursor to that box, then by
// ascending entity id, and the loop stops before the next test would
// pass the cap. The best point found so far is kept. The cut is reported
// on SnapResult::truncated (pair_tests is the number performed). It is
// not a KernelError: error stays None.
inline constexpr std::size_t MAX_SNAP_PAIR_TESTS = 1000000;

// Undo/redo history byte budget (estimated journal size, see
// estimate_bytes(CadTransaction)). The 100 step depth alone did not bound
// memory: one step that removes 1M entities kept ~2 GB. The oldest steps are
// dropped until the history fits; a single step larger than the budget is
// applied but not journalled, and the history it would invalidate is
// cleared and reported (CadDatabase::history_dropped()).
inline constexpr std::size_t MAX_UNDO_BYTES = std::size_t{256} * 1024u * 1024u;

// Maximum number of entities in one document. Without it an
// array copy or explode could grow the entity table until the process runs
// out of memory. Adds beyond the limit are refused with
// KernelError::EntityLimitExceeded. Transaction rollback is exempt; undo
// and redo are refused before any change when they would exceed it.
// Note: this is a memory guard, not a save guarantee; the save limits
// (MAX_DOCUMENT_BYTES, MAX_JSON_VALUES) are checked separately on save.
inline constexpr std::size_t MAX_ENTITIES = 1000000;
// add_constraint refuses a constraint beyond it
// (InvalidConstraint), so save never writes a table load refuses.
inline constexpr std::size_t MAX_CONSTRAINTS = MAX_ENTITIES;

// Most vertices in one hatch boundary loop (outer loop or hole).
// Every loop is checked to be simple on add, edit, undo and load, and
// Polygon2D::is_simple_ignoring_zero_length_edges compares every pair of
// edges: a 4096-vertex loop costs about 0.13 s in a Release build
// (measured on a 4096-gon). A bigger loop is refused with
// KernelError::EntityLimitExceeded. The count leaves out each vertex
// followed by a zero-length edge (a repeated vertex or a closing
// duplicate), as the check ignores those edges. A typical
// outline stays far below the cap; note that each arc of a bulged
// boundary adds up to 256 loop points (Geometry::tessellate_bulge).
inline constexpr std::size_t MAX_SIMPLE_CHECK_VERTICES = 4096;

// Maximum nesting depth of objects/arrays accepted by the JSON reader.
// Real .nscad files nest a few levels; this stays far below the wasm stack limit.
// Exceeding it stops parsing and reports PersistenceError::DocumentTooLarge
// (leaving the open document unchanged; save checks the same limits before
// opening the target file).
inline constexpr std::size_t MAX_JSON_DEPTH = 128;

// Maximum size in bytes of a .nscad document accepted by load/deserialize/save.
// Exceeding it fails closed with PersistenceError::DocumentTooLarge (leaving
// the open document or existing target file unchanged).
inline constexpr std::uint64_t MAX_DOCUMENT_BYTES = 256ull * 1024ull * 1024ull;

// Maximum number of JSON values (scalars + containers) in one document.
// Measured: 50k entities = 650k values; 4M allows ~300k entities and caps
// parser memory near 500 MB. Exceeding it fails closed with
// PersistenceError::DocumentTooLarge on load/deserialize and save (leaving
// the open document or existing target file unchanged).
inline constexpr std::size_t MAX_JSON_VALUES = std::size_t{4} * 1024u * 1024u;

// Largest valid entity id: 2^53 - 1. A .nscad file
// stores ids as JSON numbers, which the reader (and every JavaScript
// consumer of the wasm build) holds as doubles; a double holds every integer
// up to 2^53 exactly, so every id up to 2^53 - 1 survives save and load
// unchanged (it is also Number.MAX_SAFE_INTEGER). The id counter may reach
// MAX_ENTITY_ID + 1 (2^53, also exact): the id space is then exhausted and
// the next automatic add fails with InvalidEntityId (no wrap to 0).
inline constexpr std::uint64_t MAX_ENTITY_ID = (std::uint64_t{1} << 53) - 1;

// Opaque semantic field payload caps. The byte cap is an upper bound on a
// later extended-data payload, not a count of heap bytes. Exceeding any of
// these caps is refused with KernelError::InvalidSemanticField on entity/block
// add or update, and PersistenceError::CorruptEntity / CorruptBlock on load.
inline constexpr std::size_t MAX_SEMANTIC_KEY_BYTES = 64;
inline constexpr std::size_t MAX_SEMANTIC_TEXT_BYTES = 4096;
inline constexpr std::size_t MAX_SEMANTIC_LIST_ITEMS = 256;
inline constexpr std::size_t MAX_SEMANTIC_FIELDS = 64;
inline constexpr std::size_t MAX_SEMANTIC_BYTES = 8192;

// Resolve safety rails.
// Single resolve-depth contract: the bounds/visit walker and the explode
// walker share one nesting cap, so one graph resolves identically through
// every API (the AABB never misses exploded geometry).
//   MAX_EXPLODE_DEPTH      : explode_insert clamps max_depth to this cap.
//   MAX_RESOLVE_DEPTH      : nesting cap for visit_insert and block bounds.
//   DEFAULT_RESOLVE_BUDGET : default sub-entity/vertex work budget per walk
//                            (configurable via CadDatabase::set_resolve_budget).
// Exceeding depth or budget stops the walk and sets ResolveBudget::overflow,
// reports *truncated = true and KernelError::ResolveBudgetExceeded on
// visit_insert / explode_insert, and flags bounds_truncated() with insertion-
// point containment fallback on bounds walks.
inline constexpr std::size_t MAX_EXPLODE_DEPTH = 64;
inline constexpr std::size_t MAX_RESOLVE_DEPTH = 64;
inline constexpr std::size_t DEFAULT_RESOLVE_BUDGET = 1'000'000;

// Cumulative topology work cap for polygon_boolean, region_boolean,
// region decomposition, region_union_polygon, and offset_rings. One work
// unit is one closed
// edge-pair test, one ray/edge winding test, or one arrangement node
// insertion or edge split. Measured on this machine, Release -O2:
// is_simple of a 4096-gon is 8386560 pair tests and 178 ms; boolean_comb
// n=32 is 0.71 ms; offset_comb n=32 is 1.6 ms. The cap is the same order
// as MAX_HATCH_EDGE_TESTS. Hitting it returns an empty result and
// KernelError::WorkBudgetExceeded. A partial ring list is never returned.
inline constexpr std::size_t MAX_TOPOLOGY_WORK = 100000000;

} // namespace nscad::kernel::policy

#endif // NSCAD_LIMITS_HPP
