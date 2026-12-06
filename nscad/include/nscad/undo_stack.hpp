// NSCAD 2D CAD Kernel - Multi-step Undo Journal Container
// Pure LIFO container: no database knowledge, no delta semantics. The
// symmetry contract is owned by the caller (CadDatabase::undo/redo):
//   push()      - commit path: journals a transaction, invalidates the
//                 redo journal (Principle 1) and front-trims beyond MAX_DEPTH
//                 or the byte budget.
// Each journal is a ring of MAX_DEPTH + 1 slots allocated once,
// when the stack is built, so journalling, trimming and popping never
// allocate (std::deque allocated a block or its map at some pushes, after
// commit had already cleared the redo journal).
//   push_redo() - undo path: journals the redo transaction produced by
//                 inverse application.
//   push_undo() - redo path: journals the re-derived undo transaction.
//                 Intentionally does NOT clear the redo journal so a chain
//                 of consecutive redos keeps working.
#ifndef NSCAD_UNDO_STACK_HPP
#define NSCAD_UNDO_STACK_HPP

#include "policy.hpp"
#include "transaction.hpp"
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace nscad::kernel {

class UndoStack {
public:
    static constexpr std::size_t MAX_DEPTH = 100;

    // The byte budget defaults to policy::MAX_UNDO_BYTES; tests
    // may pass a smaller one.
    // Allocates the slots of both journals (allocation failure is
    // fatal, see database.hpp).
    explicit UndoStack(std::size_t max_bytes = policy::MAX_UNDO_BYTES) noexcept
        : max_bytes_(max_bytes) {}

    /// Commit path: journal a transaction, clear redo (Principle 1),
    /// discard the oldest entries beyond MAX_DEPTH or the byte budget.
    /// Returns false when the transaction alone is larger than
    /// the byte budget: it is not journalled and the undo history is
    /// cleared, because older steps cannot be undone across a change that
    /// is missing from the history.
    bool push(CadTransaction tx) {
        const bool kept = journal(undo_stack_, std::move(tx));
        clear_redo();
        return kept;
    }

    /// Undo path: journal the redo transaction built by inverse application.
    /// Returns false (and clears the redo journal) when it alone
    /// is larger than the byte budget.
    bool push_redo(CadTransaction tx) {
        return journal(redo_stack_, std::move(tx));
    }

    /// Redo path: journal the re-derived undo transaction. The redo journal
    /// is preserved - consecutive redos must survive.
    /// Returns false (and clears the undo journal) when it alone
    /// is larger than the byte budget.
    bool push_undo(CadTransaction tx) {
        return journal(undo_stack_, std::move(tx));
    }

    /// LIFO pop of the most recently committed transaction.
    [[nodiscard]] std::optional<CadTransaction> pop_undo() {
        return pop_back(undo_stack_);
    }

    /// LIFO pop of the most recently journalled redo transaction.
    [[nodiscard]] std::optional<CadTransaction> pop_redo() {
        return pop_back(redo_stack_);
    }

    /// Read-only view of the transaction pop_undo() would return,
    /// or nullptr when the undo journal is empty. undo() checks it before
    /// it pops.
    [[nodiscard]] const CadTransaction* peek_undo() const noexcept {
        return undo_stack_.empty() ? nullptr : &undo_stack_.back().tx;
    }

    /// Read-only view of the transaction pop_redo() would return,
    /// or nullptr when the redo journal is empty.
    [[nodiscard]] const CadTransaction* peek_redo() const noexcept {
        return redo_stack_.empty() ? nullptr : &redo_stack_.back().tx;
    }

    void clear_redo() noexcept { redo_stack_.clear(); }

    /// Resets both journals (stale-history invalidation).
    void clear() noexcept {
        undo_stack_.clear();
        clear_redo();
    }

    [[nodiscard]] std::size_t depth() const noexcept { return undo_stack_.size(); }
    [[nodiscard]] bool can_undo() const noexcept { return !undo_stack_.empty(); }
    [[nodiscard]] bool can_redo() const noexcept { return !redo_stack_.empty(); }
    /// Estimated bytes held by both journals.
    [[nodiscard]] std::size_t bytes() const noexcept {
        return undo_stack_.bytes + redo_stack_.bytes;
    }
    [[nodiscard]] std::size_t max_bytes() const noexcept { return max_bytes_; }

private:
    struct Entry {
        CadTransaction tx;
        std::size_t bytes{0};
    };

    // A fixed ring of MAX_DEPTH + 1 entries (one more than a
    // journal keeps, for the push before the front trim), allocated by the
    // constructor. A moved-from ring is empty and has no slots; it gets
    // them again at its next push, before that push changes anything.
    class Ring {
    public:
        static constexpr std::size_t CAPACITY = MAX_DEPTH + 1;

        Ring() : slots_(CAPACITY) {}
        Ring(const Ring&) = default;
        Ring& operator=(const Ring&) = default;
        Ring(Ring&& other) noexcept
            : bytes(other.bytes),
              slots_(std::move(other.slots_)),
              head_(other.head_),
              count_(other.count_) {
            other.reset_counts();
        }
        Ring& operator=(Ring&& other) noexcept {
            if (this != &other) {
                slots_ = std::move(other.slots_);
                bytes = other.bytes;
                head_ = other.head_;
                count_ = other.count_;
                other.reset_counts();
            }
            return *this;
        }
        ~Ring() = default;

        void prepare() {
            if (slots_.size() != CAPACITY) {
                slots_.clear();
                slots_.resize(CAPACITY);
                reset_counts();
            }
        }
        [[nodiscard]] std::size_t size() const noexcept { return count_; }
        [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
        [[nodiscard]] Entry& front() noexcept { return slots_[head_]; }
        [[nodiscard]] Entry& back() noexcept { return slots_[slot(count_ - 1)]; }
        [[nodiscard]] const Entry& back() const noexcept { return slots_[slot(count_ - 1)]; }
        // Requires prepare() and size() < CAPACITY.
        void push_back(Entry entry) noexcept {
            slots_[slot(count_)] = std::move(entry);
            ++count_;
        }
        void pop_front() noexcept {
            slots_[head_] = Entry{};
            head_ = (head_ + 1) % CAPACITY;
            --count_;
        }
        void pop_back() noexcept {
            slots_[slot(count_ - 1)] = Entry{};
            --count_;
        }
        void clear() noexcept {
            while (count_ != 0) {
                pop_back();
            }
            reset_counts();
        }

        std::size_t bytes{0};   // estimated bytes of the live entries

    private:
        [[nodiscard]] std::size_t slot(std::size_t k) const noexcept {
            return (head_ + k) % CAPACITY;
        }
        void reset_counts() noexcept {
            bytes = 0;
            head_ = 0;
            count_ = 0;
        }

        std::vector<Entry> slots_;
        std::size_t head_{0};
        std::size_t count_{0};
    };

    bool journal(Ring& stack, CadTransaction tx) {
        stack.prepare();
        const std::size_t b = estimate_bytes(tx);
        if (b > max_bytes_) {
            stack.clear();
            return false;
        }
        stack.push_back(Entry{std::move(tx), b});
        stack.bytes += b;
        // Each journal keeps its own budget; together they hold at most
        // two budgets' worth (one undo, one redo).
        while (stack.size() > MAX_DEPTH || stack.bytes > max_bytes_) {
            stack.bytes -= stack.front().bytes;
            stack.pop_front();
        }
        return true;
    }

    static std::optional<CadTransaction> pop_back(Ring& stack) {
        if (stack.empty()) {
            return std::nullopt;
        }
        stack.bytes -= stack.back().bytes;
        CadTransaction tx = std::move(stack.back().tx);
        stack.pop_back();
        return tx;
    }

    Ring undo_stack_;
    Ring redo_stack_;
    std::size_t max_bytes_;
};

} // namespace nscad::kernel

#endif // NSCAD_UNDO_STACK_HPP
