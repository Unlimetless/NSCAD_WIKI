// NSCAD 2D CAD Kernel - Persistence & Serialization (.nscad / JSON)
// Single-responsibility header: native file I/O and serialization API.
#ifndef NSCAD_PERSISTENCE_HPP
#define NSCAD_PERSISTENCE_HPP

#include "database.hpp"
#include "limits.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace nscad::kernel {

enum class PersistenceError : uint8_t {
    None = 0,
    FileNotFound,
    FileWriteError,
    InvalidJson,
    VersionMismatch,
    CorruptEntity,
    CorruptLayer,
    CorruptBlock,
    // load/deserialize called while a transaction is open
    TransactionActive,
    // file size could not be read, or reading the bytes failed
    FileReadError,
    // document size, JSON value count or JSON nesting depth over the
    // corresponding policy::MAX_* limit
    DocumentTooLarge,
    // a NaN or infinite value was found while writing; nothing was written
    NonFiniteValue,
    // a linetype, text style or dim style record was refused on
    // load; the message names the table, the record index and the reason
    CorruptStyle,
    // a constraint record was refused on load; the message names
    // the record index and the reason
    CorruptConstraint
};

[[nodiscard]] const char* to_string(PersistenceError err) noexcept;

// On-disk schema version - deliberately INDEPENDENT of
// NSCAD_KERNEL_VERSION: patch releases must not churn the file format.
// The writer always writes NSCAD_FORMAT_VERSION. The reader accepts exactly
// the versions listed below; anything else is a
// VersionMismatch (no silent best-effort loading of unknown schemas).
// 0.7.0: numbers are written in the shortest round-trip form, tiny
// values are no longer clipped to zero and non-finite values are refused.
// A 0.6.0, 0.7.0, 0.8.0, 0.9.0 or 0.10.0 file is upgraded to 0.11.0 on its next save.
// 0.8.0, 0.9.0, 0.10.0 and 0.11.0 write "constraints". A 0.6.0 or 0.7.0 file has no
// constraints (the key in it is refused). 0.9.0, 0.10.0 and 0.11.0 write "fields" on
// every entity and every block. A 0.6.0, 0.7.0 or 0.8.0 file has no fields
// (the key in it is refused). 0.10.0 and 0.11.0 write "next_attribute_def_id" on every
// block. A 0.6.0, 0.7.0, 0.8.0 or 0.9.0 file has no such key (the key in it
// is refused); the reader derives the high-water as one past the highest
// attribute definition id in that block. 0.11.0 writes optional hatch
// "curve_loops" when a boundary has an arc. A 0.10.0 or older file has no
// such key (the key in it is refused).
// The reader refuses every key the writer never writes (the key
// lists in src/format/Persistence.cpp, src/format/PersistenceEntity.cpp and
// src/format/AttributePersistence.cpp); the lists also hold the older spellings
// the reader still accepts. Rule: adding a key to the writer requires
// bumping NSCAD_FORMAT_VERSION. Readers of the current version refuse the
// new key, so a file that has it is of a newer schema and must say so;
// those readers then report VersionMismatch instead of a corrupt record.
// A key stays in its list while any accepted version can contain it.
inline constexpr const char* NSCAD_FORMAT_VERSION = "0.11.0";
inline constexpr const char* NSCAD_FORMAT_VERSION_PREVIOUS = "0.10.0";
inline constexpr const char* NSCAD_FORMAT_VERSIONS_ACCEPTED[] = {
    "0.11.0", "0.10.0", "0.9.0", "0.8.0", "0.7.0", "0.6.0"};

struct PersistenceResult {
    bool ok{true};
    PersistenceError error{PersistenceError::None};
    std::string message{};

    explicit operator bool() const noexcept { return ok; }
};

namespace detail {
// Test seam, not public API: the single size/value/depth check
// shared by save_database and the load limits.
[[nodiscard]] PersistenceError check_document_limits(
    std::string_view json, std::uint64_t max_bytes, std::size_t max_values);
} // namespace detail

/// \brief Serializes database to disk in .nscad format (UTF-8 JSON).
/// \param db       Source database to serialize.
/// \param filepath Destination filesystem path.
/// \return PersistenceResult with ok=true on success; FileNotFound, FileWriteError or
///         NonFiniteValue on failure.
/// \note NonFiniteValue: the document contains a NaN or an infinite value. The file is not
///       touched in that case, so the previous content of the file is kept.
/// \note DocumentTooLarge: the document exceeds the load limits (size, JSON value
///       count or JSON nesting depth). Every document save_database writes is
///       accepted by load_database; a document over a limit is refused before
///       the file is opened, so the previous content of the file is kept and no
///       file that load_database would reject is ever written.
/// \note The document is written in binary mode (identical bytes on every platform,
///       no CRLF) to the temporary path "<filepath>.tmp", flushed and closed, then
///       renamed over filepath with std::filesystem::rename. On any failure the
///       temporary file is removed and the existing file is left unchanged
///       (FileWriteError).
/// \note Limit: standard C++ has no fsync, so durability across a power loss is not
///       guaranteed.
/// \note An existing "<filepath>.tmp" is overwritten.
[[nodiscard]] PersistenceResult save_database(const CadDatabase& db, const std::string& filepath);

/// \brief Loads document from disk in .nscad format.
/// \param db       Target database to populate.
/// \param filepath Source filesystem path.
/// \return PersistenceResult with ok=true on success; FileNotFound, FileReadError, InvalidJson, VersionMismatch, DocumentTooLarge,
///         CorruptEntity, CorruptLayer, CorruptBlock or CorruptStyle on failure.
/// \note Atomic: on any failure db is left unchanged.
/// \note Fails with TransactionActive (document unchanged) if db has an open transaction.
[[nodiscard]] PersistenceResult load_database(CadDatabase& db, const std::string& filepath);

/// \brief Serializes database into standard .nscad JSON string representation.
/// \return The JSON document, or an empty string if any value in the document is
///         non-finite (a NaN or an infinity has no JSON representation, so the
///         document is refused instead of being written with a false zero).
/// \note This function does NOT check the load limits (document size, JSON value
///       count, JSON nesting depth). A document it returns can be too large for
///       load_database to accept. Use save_database when the document is going
///       to be written to disk: it refuses such a document instead of writing a
///       file the reader would reject.
[[nodiscard]] std::string serialize_database(const CadDatabase& db);

/// \brief Deserializes from .nscad JSON string into the database.
/// \param db   Target database to populate.
/// \param json Valid .nscad JSON string.
/// \return PersistenceResult with ok=true on success; DocumentTooLarge if the document exceeds
///         policy::MAX_DOCUMENT_BYTES, policy::MAX_JSON_VALUES or policy::MAX_JSON_DEPTH.
/// \note Atomic: parses into a temporary database and replaces `db` only on success. On any error `db` is left unchanged. The resolve budget is preserved.
/// \note Fails with TransactionActive (document unchanged) if db has an open transaction.
/// \note Any other failure sets db.last_error() to KernelError::PersistenceFailed.
///       Every id (entity id, hatch boundary_ids, ATTDEF id, tagDefId) must be an integer
///       <= policy::MAX_ENTITY_ID (2^53 - 1), and next_id must lie in
///       [max entity id + 1, 2^53]; otherwise the document is rejected.
/// Also rejected: two layers, linetypes, text styles, dim styles or blocks
///       whose names are equal without ASCII case (the comparison the
///       get_* lookups use); the error is CorruptLayer, CorruptStyle or
///       CorruptBlock and the message names both records.
/// Also rejected (CorruptBlock): a nested insert of a block the
///       file does not define, or blocks that nest each other in a cycle.
///       The check runs once all blocks are read, so their order is free.
/// Also rejected: an attribute value naming no definition of its
///       block (CorruptBlock when nested, CorruptEntity in the model).
[[nodiscard]] PersistenceResult deserialize_database(CadDatabase& db, std::string_view json);

} // namespace nscad::kernel

#endif // NSCAD_PERSISTENCE_HPP
