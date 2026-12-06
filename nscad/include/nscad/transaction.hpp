// NSCAD 2D CAD Kernel - Transaction & Undo System
// Defines atomic delta operations and RAII guard for single-step transactional rollback.
#ifndef NSCAD_TRANSACTION_HPP
#define NSCAD_TRANSACTION_HPP

#include "entities.hpp"
#include "styles.hpp"
#include "dimensions.hpp"
#include "constraint.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace nscad::kernel {

class CadDatabase;

/// Elementary operation recorded for atomic transaction rollback.
enum class DeltaOp : uint8_t {
    Add = 0,
    Remove,
    Update,
    Move,
    LayerState,
    LayerTable,
    LinetypeTable,
    TextStyleTable,
    DimStyleTable,
    BlockDefs,
    DrawOrder,
    ConstraintTable
};

/// Inverse delta recording exact inverse operations to restore database state.
struct InverseDelta {
    DeltaOp op{DeltaOp::Add};
    uint64_t entity_id{0};
    Point2D delta{0.0, 0.0};              // For Op::Move: forward delta (inverse is -delta)
    // For Op::Remove, Op::Update and Op::Move: entity prior to
    // mutation. Undo and rollback of a Move restore it exactly.
    std::optional<CadEntity> pre_entity;
    std::string layer_name;               // For Op::LayerState: name of modified layer
    std::optional<CadLayer> pre_layer;    // For Op::LayerState: layer state prior to mutation
    std::optional<std::vector<CadLayer>> pre_layers{};  // For Op::LayerTable: whole layer table before the first table change in the transaction
    std::optional<std::vector<CadLinetype>> pre_linetypes{};     // For Op::LinetypeTable
    std::optional<std::vector<CadTextStyle>> pre_text_styles{};  // For Op::TextStyleTable
    std::optional<std::vector<DimStyle>> pre_dim_styles{};       // For Op::DimStyleTable
    // For Op::BlockDefs: a PER-BLOCK delta.
    // The old snapshot copied the WHOLE block table (all blocks and
    // their entities) into the journal once per transaction, so both the cost
    // and the undo memory grew with the table size instead of with the number
    // of changed blocks. A block delta now carries only the affected block:
    // the lookup name (any case) plus its previous state - the original map
    // key spelling and the previous value. An empty pre_block means the block
    // did not exist before the change.
    std::string block_name{};                                   // For Op::BlockDefs: lookup name (any case)
    std::optional<std::pair<std::string, CadBlock>> pre_block{};  // For Op::BlockDefs: prior map key + value; nullopt = block did not exist
    std::optional<std::vector<uint64_t>> pre_order{};  // For Op::DrawOrder: entity id order to restore (before the first reorder of the transaction, or before an undo/redo)
    // For Op::ConstraintTable: the whole constraint table before
    // its first change in the transaction (as pre_layers).
    std::optional<std::vector<Constraint>> pre_constraints{};
};

/// A committed transaction: an ordered sequence of inverse deltas forming
/// one entry of the multi-step undo/redo journal.
struct CadTransaction {
    std::vector<InverseDelta> deltas;
};

/// Estimated journal size of a transaction in bytes: the delta
/// objects plus the heap content they own (points, strings, hatch loops,
/// table and block snapshots, draw order). Allocator overhead and spare
/// capacity are not counted, so the estimate is a lower bound of the real
/// memory use. Used by UndoStack for its byte budget.
[[nodiscard]] std::size_t estimate_bytes(const CadTransaction& tx) noexcept;

/// Scoped RAII guard for CadDatabase transaction rollback on early exit / uncommitted scope.
///
/// A guard ends only the work it opened itself:
/// - No transaction open: the guard begins one. commit() commits it to the
///   undo journal, rollback() or leaving the scope without commit() rolls
///   it back.
/// - A transaction already open (a nested guard): the guard opens a
///   savepoint inside it instead of a new transaction. commit() keeps the
///   work done since the savepoint as part of the outer transaction (it is
///   journalled, or rolled back, with the outer transaction); rollback() or
///   leaving the scope without commit() reverts only the work done since
///   the savepoint. The outer transaction stays open in both cases.
/// - commit() and rollback() do nothing after the first of them, and do
///   nothing once the transaction or savepoint of the guard was already
///   ended by other code (for example a direct commit_transaction()).
/// Nested guards must end in the reverse order of their construction, which
/// scoped guards do by themselves.
class TransactionGuard {
public:
    explicit TransactionGuard(CadDatabase& db);
    ~TransactionGuard();

    void commit() noexcept;
    void rollback() noexcept;

    TransactionGuard(const TransactionGuard&) = delete;
    TransactionGuard& operator=(const TransactionGuard&) = delete;
    TransactionGuard(TransactionGuard&&) = delete;
    TransactionGuard& operator=(TransactionGuard&&) = delete;

private:
    // True while the transaction (or, for a nested guard, the
    // savepoint) this guard opened is still the innermost open one.
    [[nodiscard]] bool owns_open_scope() const noexcept;

    CadDatabase& db_;
    uint64_t serial_{0};   // transaction the guard belongs to; 0 = none
    std::size_t mark_{0};  // nested guard: journal length at the savepoint
    std::size_t outer_mark_{0};  // nested guard: savepoint it replaced
    bool nested_{false};
    bool ended_{false};
};

} // namespace nscad::kernel

#endif // NSCAD_TRANSACTION_HPP
