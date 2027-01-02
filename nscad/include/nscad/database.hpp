// NSCAD 2D CAD Kernel - Core Database Definitions & Public API Contracts.
// Single-responsibility header: CadDatabase class definition.
// Layer, style, and entity storage, spatial indexing, transaction journal.
#ifndef NSCAD_DATABASE_HPP
#define NSCAD_DATABASE_HPP

#include "entities.hpp"
#include "geometry.hpp"
#include "limits.hpp"
#include "hatch.hpp"
#include "grip.hpp"
#include "selection.hpp"
#include "transform2d.hpp"
#include "styles.hpp"
#include "dimensions.hpp"
#include "transaction.hpp"
#include "undo_stack.hpp"
#include "constraint.hpp"
#include "spatial_index.hpp"
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nscad::kernel {

struct PersistenceResult;

/// \class CadDatabase
/// \brief Central in-memory CAD document model managing entities, layers, blocks, and styles.
///
/// \par Error & Mutation Contracts:
/// - All mutating operations reset `last_error()` to `KernelError::None` on entry.
/// - If an operation fails (returns 0, false, empty vector, or nullopt), `last_error()`
///   is set to a specific error code describing the failure.
/// - Strong Mutation Guarantee: On failure, the database state (entities, layers,
///   blocks, indices, and transaction logs) remains completely unchanged.
///
/// \par Allocation Failure Policy:
/// An allocation failure is fatal. The error contracts
/// above cover input and state errors only: there is no OutOfMemory error
/// code, and no guarantee in this documentation (including the strong
/// mutation guarantee) holds across a failed allocation.
/// - The kernel is built without C++ exceptions by default
///   (NSCAD_ENABLE_EXCEPTIONS=OFF, -fno-exceptions), including the WASM
///   build. It never throws and never catches; it allocates through the
///   global operator new of the program.
/// - WASM built without exceptions (the default): the runtime aborts the
///   module ("Aborted(OOM)").
/// - Native, or a WASM host built with exceptions: the host decides what a
///   failed allocation does. A host must make it terminate, for example by installing a new-handler that calls
///   std::abort() before it uses the kernel. With the default throwing
///   operator new, std::bad_alloc unwinds through kernel frames without
///   running their destructors. Depending on the toolchain and the calling
///   code it reaches the host or ends in std::terminate. The kernel does not
///   catch it.
/// - If a host catches std::bad_alloc that left a kernel call anyway, every
///   kernel object that call touched is in an unspecified state: an edit,
///   undo(), redo(), commit_transaction(), rollback_transaction() or clear()
///   may be partly applied, a transaction may stay open, an entity id may be
///   used up, and memory may leak. Such an object may only be destroyed.
/// - noexcept on a kernel function means that the function reports no error
///   by exception. It does not mean that the function cannot allocate:
///   undo(), redo(), commit_transaction(), rollback_transaction(), clear(),
///   bounds(), set_undo_byte_budget() and free functions such as
///   compute_hatch_fill() and polygon_boolean() allocate. Under this policy
///   their allocation failure is fatal like any other.
/// - The kernel itself survives only the optional requests that the
///   standard library makes with nothrow new (the temporary buffer of
///   std::stable_sort); the result is then identical. A failure inside the
///   standard stream library may also be caught by that library: load() and
///   deserialize() then fail with PersistenceFailed, save() returns
///   false with PersistenceFailed, and the open document is unchanged.
class CadDatabase {
public:
    /// \brief Constructs an empty database initialized with default tables (layer "0", styles).
    CadDatabase();

    // =========================================================================
    // Layer Management
    // =========================================================================

    /// \brief Adds a new layer or updates an existing layer (case-insensitive upsert).
    /// \param layer Layer definition. layer.name must not be empty;
    /// color_rgb is at most 0xFFFFFF, line_weight is finite
    ///        and in [0, 2.11] mm, line_type is not empty, BYLAYER or
    ///        BYBLOCK (any case), and transparency is finite. Whether
    ///        line_type names a known linetype is not checked.
    /// \return true on success; false if layer.name is empty
    /// (KernelError::EmptyLayerName), has a control
    ///         character (0x00-0x1F), DEL (0x7F) or more than 255 bytes
    /// (KernelError::InvalidLayerName), or a
    ///         property breaks the rule above (KernelError::InvalidLayerProperty).
    /// \note transparency is clamped to [0.0, 1.0], as in
    ///       set_layer_transparency().
    /// \note Guarantee: Layer table is unchanged on failure.
    bool add_layer(CadLayer layer);

    /// \brief Finds a layer by name (case-insensitive).
    /// \return Pointer to layer if found; nullptr otherwise.
    [[nodiscard]] const CadLayer* get_layer(const std::string& name) const noexcept;

    /// \brief Checks if a layer exists (case-insensitive).
    [[nodiscard]] bool has_layer(const std::string& name) const noexcept;

    /// \brief Returns read-only reference to all registered layers.
    [[nodiscard]] const std::vector<CadLayer>& layers() const noexcept { return layers_; }

    /// \brief Sets layer visibility.
    /// \return true on success; false if layer does not exist (sets KernelError::UnknownLayer).
    bool set_layer_visible(const std::string& name, bool visible);

    /// \brief Sets layer lock state. Entities on locked layers cannot be modified or deleted.
    /// \return true on success; false if layer does not exist (sets KernelError::UnknownLayer).
    bool set_layer_locked(const std::string& name, bool locked);

    /// \brief Sets layer frozen state. Frozen layers are invisible and unselectable.
    /// \return true on success; false if layer does not exist (sets KernelError::UnknownLayer).
    bool set_layer_frozen(const std::string& name, bool frozen);

    /// \brief Sets layer plottability for print/export output.
    /// \return true on success; false if layer does not exist (sets KernelError::UnknownLayer).
    bool set_layer_plottable(const std::string& name, bool plottable);

    /// \brief Sets layer opacity transparency in [0.0 (opaque), 1.0 (fully transparent)].
    /// \return true on success; false if layer does not exist (sets KernelError::UnknownLayer)
    ///         or transparency is NaN or infinite (sets
    ///         KernelError::InvalidLayerProperty; the layer is unchanged).
    ///         A finite value is clamped to [0.0, 1.0].
    bool set_layer_transparency(const std::string& name, double transparency);

    // =========================================================================
    // Style Tables (Linetypes, Text Styles, Dimension Styles)
    // =========================================================================

    /// \brief Adds or replaces a linetype definition by name (case-insensitive).
    /// \note Style names (linetype, text style, dim style) must not
    ///       be empty, have a control character (0x00-0x1F) or DEL, or have
    ///       more than 255 bytes; punctuation and UTF-8 are allowed.
    /// \note Resets last_error() on entry; on rejection sets it to InvalidLinetype.
    bool add_linetype(CadLinetype linetype);
    [[nodiscard]] const CadLinetype* get_linetype(const std::string& name) const noexcept;
    [[nodiscard]] bool has_linetype(const std::string& name) const noexcept;
    [[nodiscard]] const std::vector<CadLinetype>& linetypes() const noexcept { return linetypes_; }

    /// \brief Adds or replaces a text style definition by name (case-insensitive).
    /// \note Resets last_error() on entry; on rejection sets it to InvalidTextStyle.
    bool add_text_style(CadTextStyle style);
    [[nodiscard]] const CadTextStyle* get_text_style(const std::string& name) const noexcept;
    [[nodiscard]] bool has_text_style(const std::string& name) const noexcept;
    [[nodiscard]] const std::vector<CadTextStyle>& text_styles() const noexcept { return text_styles_; }

    /// \brief Adds or replaces a dimension style definition by name (case-insensitive).
    /// \note Resets last_error() on entry; on rejection sets it to InvalidDimStyle.
    bool add_dim_style(DimStyle style);
    [[nodiscard]] const DimStyle* get_dim_style(const std::string& name) const noexcept;
    [[nodiscard]] bool has_dim_style(const std::string& name) const noexcept;
    [[nodiscard]] const std::vector<DimStyle>& dim_styles() const noexcept { return dim_styles_; }

    /// \brief Loads a user-supplied catalog of standard layers (e.g. ISO 13567 / AIA NCS).
    /// \param std_layers Layer list to apply. Only missing layers
    ///        are added; a layer that already exists is kept unchanged.
    ///        Names match case-insensitively, as in add_layer() and
    ///        get_layer(); when the list names a layer twice (LAYER_A and
    ///        layer_a), the first entry wins and the later one is skipped.
    /// \return Number of layers added; 0 when the list is refused or every
    ///         layer already exists (then nothing is journalled).
    /// \note All or nothing: if any entry
    ///       breaks the add_layer() rule (name or property), the whole list
    ///       is refused and the layer table and the open transaction (no
    ///       delta) are left unchanged. Entries that name an existing layer
    ///       are checked too. last_error() is set to the code add_layer()
    ///       would give for the first bad entry in list order
    ///       (EmptyLayerName, InvalidLayerName or InvalidLayerProperty).
    ///       Otherwise last_error() is reset to KernelError::None.
    /// \note Transparency is clamped to [0.0, 1.0], as in add_layer().
    std::size_t load_standard_layers(const std::vector<CadLayer>& std_layers);

    // =========================================================================
    // Property Resolution
    // =========================================================================

    /// \brief Resolves effective 24-bit RGB color considering COLOR_BYLAYER and layer table.
    [[nodiscard]] uint32_t resolve_color(const CadEntity& ent) const noexcept;

    /// \brief Resolves effective lineweight in mm considering LINEWEIGHT_BYLAYER.
    [[nodiscard]] double resolve_line_weight(const CadEntity& ent) const noexcept;

    /// \brief Resolves effective linetype name considering BYLAYER sentinel.
    [[nodiscard]] std::string resolve_line_type(const CadEntity& ent) const noexcept;

    // =========================================================================
    // Entity Creation (Returns entity ID on success, 0 on failure)
    // Guarantee: On failure (return 0), database is untouched.
    // =========================================================================

    /// \brief Adds a line segment between start and end.
    /// \param start Start point coordinates.
    /// \param end   End point coordinates. Must not coincide with start (length > GEOMETRIC_EPS).
    /// \param layer Target layer name. Layer must exist and must not be locked.
    /// \param color 24-bit RGB or COLOR_BYLAYER.
    /// \return Non-zero entity ID on success; 0 on failure.
    /// \note Sets last_error() to DegenerateLine, UnknownLayer, LayerLocked, InvalidCoordinates, or CoordinateOutOfRange.
    uint64_t add_line(const Point2D& start, const Point2D& end,
                      const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds an open or closed polyline with straight segments.
    /// \param points Vertex list. Must contain at least 2 valid points.
    /// \param closed Whether the polyline is closed.
    /// \return Non-zero entity ID on success; 0 on failure.
    /// \note Sets last_error() to DegeneratePolyline, UnknownLayer, or LayerLocked.
    uint64_t add_polyline(std::vector<Point2D> points, bool closed = false,
                          const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds an open or closed polyline with per-vertex bulges (arc segments).
    /// \param points  Vertex list (size >= 2).
    /// \param bulges  Bulge values for arc segments (bulge = tan(included_angle / 4)).
    ///                Empty (all segments straight) or one value per point; the
    ///                value of the last point is used only when closed.
    /// \param closed  Whether the polyline is closed.
    /// \return Non-zero entity ID on success; 0 on failure.
    /// Sets last_error() to DegeneratePolyline when the bulge count
    /// is neither 0 nor the point count, or when a closed polyline has 2 points
    /// and no arc segment (a closed donut of 2 points and bulges 1 and 1 is
    /// valid). Sets CoordinateOutOfRange when an arc segment leaves the
    /// coordinate range of policy::MAX_COORDINATE.
    /// A closed polyline whose points all coincide is
    /// DegeneratePolyline as well. So is a segment whose
    /// Geometry::bulge_kind is Degenerate.
    uint64_t add_polyline(std::vector<Point2D> points, std::vector<double> bulges, bool closed = false,
                          const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds polyline from Vertex2D list (point + bulge pair).
    uint64_t add_polyline_vertices(const std::vector<Vertex2D>& vertices, bool closed = false,
                                   const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a circular arc.
    /// \param center      Center point.
    /// \param radius      Positive radius (radius > 0).
    /// \param start_angle Start angle in radians.
    /// \param end_angle   End angle in radians. Span must be > ANGLE_EPS.
    /// \return Non-zero entity ID on success; 0 on failure.
    /// \note Sets last_error() to DegenerateArc, InvalidRadius, UnknownLayer, or LayerLocked.
    uint64_t add_arc(const Point2D& center, double radius,
                     double start_angle, double end_angle,
                     const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a full circle.
    /// \param center Center point.
    /// \param radius Positive radius (radius > 0).
    /// \return Non-zero entity ID on success; 0 on failure.
    uint64_t add_circle(const Point2D& center, double radius,
                        const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds formatted multi-line text (MText).
    /// height exactly +0.0 selects MText::DEFAULT_TEXT_HEIGHT (0.60);
    /// width 0 means no wrap. -0.0, NaN, Inf or a negative value is refused
    /// (height InvalidTextHeight, width InvalidCoordinates).
    uint64_t add_mtext(const Point2D& insert, const std::string& text,
                       double height, double width, double rotation = 0.0,
                       TextHAlign halign = TextHAlign::Left,
                       TextVAlign valign = TextVAlign::Top,
                       const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds single-line text entity.
    uint64_t add_text(const Point2D& insert, const std::string& text,
                      double height, double rotation = 0.0,
                      TextHAlign halign = TextHAlign::Left,
                      TextVAlign valign = TextVAlign::Baseline,
                      const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a leader annotation line with arrow and text note.
    /// arrow_size or text_height exactly +0.0 selects the default
    /// (0.20, 0.60). -0.0, NaN, Inf or a negative value is refused (arrow
    /// InvalidCoordinates, height InvalidTextHeight).
    uint64_t add_leader(std::vector<Point2D> vertices, const std::string& note,
                        double arrow_size = 0.20, double text_height = 0.60,
                        const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a branched leader annotation with multiple arrow tips sharing a landing.
    /// arrow_size and text_height as for add_leader above.
    uint64_t add_leader(std::vector<Point2D> vertices, std::vector<Point2D> extra_tips,
                        const std::string& note, double arrow_size = 0.20,
                        double text_height = 0.60, const std::string& layer = "0",
                        uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a linear or aligned dimension entity.
    /// \param p1            First measurement point.
    /// \param p2            Second measurement point. Must not coincide with p1.
    /// \param text_pt       Dimension text position.
    /// \param text_override Optional custom text (empty for automatic measurement).
    /// \param dim_type      Dimension type enum.
    /// \return Non-zero entity ID on success; 0 on failure (DegenerateDimension if p1 == p2).
    uint64_t add_dimension(const Point2D& p1, const Point2D& p2, const Point2D& text_pt,
                           const std::string& text_override = {},
                           DimensionType dim_type = DimensionType::Aligned,
                           const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds an elliptical arc or full ellipse.
    /// \param center      Center point.
    /// \param major_axis  Vector representing the major semi-axis. Length must be > 0.
    /// \param axis_ratio  Minor-to-major axis ratio in (0.0, 1.0].
    /// \param start_angle Start parameter angle in radians.
    /// \param end_angle   End parameter angle in radians.
    /// \return Non-zero entity ID on success; 0 on failure (DegenerateEllipse if ratio or axis invalid).
    uint64_t add_ellipse(const Point2D& center, const Point2D& major_axis, double axis_ratio,
                         double start_angle = 0.0, double end_angle = 0.0,
                         const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds an insert (block reference).
    /// \param block_name   Name of block to insert. Block must exist in block table.
    /// \param insert_pt    Placement location in drawing coordinates.
    /// \param scale        Non-zero X and Y scale factors.
    /// \param rotation_rad Rotation angle in radians.
    /// \return Non-zero entity ID on success; 0 on failure (UnknownBlock if block does not exist).
    uint64_t add_insert(const std::string& block_name, const Point2D& insert_pt = {0.0, 0.0},
                        const Point2D& scale = {1.0, 1.0}, double rotation_rad = 0.0,
                        const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a hatch fill entity with associative or baked boundary geometry.
    /// Every boundary loop (outer loop and hole) must be simple.
    /// Zero-length edges (a vertex repeated next to itself, a last vertex
    /// equal to the first) are ignored and stored unchanged. A loop with
    /// fewer than 3 distinct vertices is DegeneratePolygon, a loop of more
    /// than policy::MAX_SIMPLE_CHECK_VERTICES vertices (zero-length edges
    /// not counted) is EntityLimitExceeded, and a loop whose edges cross,
    /// touch or overlap (Polygon2D::is_simple_ignoring_zero_length_edges)
    /// is SelfIntersectingPolygon.
    uint64_t add_hatch(HatchKernel hk,
                       const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a baked (static boundary loops) hatch fill entity.
    uint64_t add_hatch_baked(HatchKernel hk,
                             const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds an associative hatch fill tracking boundary entity IDs.
    /// add_entity(), update_entity() and copy_selection() refuse
    /// a hatch whose boundary id names no entity (UnknownEntity).
    /// So do this call and add_hatch().
    /// Each id names a closed polyline with at least 3 vertices
    /// and no id repeats, or the call is refused (InvalidEntityProperty).
    /// A load applies the same rule (CorruptEntity).
    uint64_t add_hatch_associative(HatchKernel hk,
                                   std::vector<uint64_t> boundary_ids,
                                   const std::string& layer = "0", uint32_t color = COLOR_BYLAYER);

    /// \brief Adds a pre-constructed entity passing unified validation and layer lock checks.
    /// \param entity CadEntity instance.
    /// \return Assigned entity ID on success; 0 on validation failure.
    /// Every entity, whatever its type and whichever call adds,
    /// updates, loads or replays it, needs a color that is 24-bit RGB,
    /// COLOR_BYLAYER or COLOR_BYBLOCK and a line weight that is
    /// LINEWEIGHT_BYLAYER, LINEWEIGHT_BYBLOCK or finite in [0, 2.11] mm, and
    /// its type and enum fields (dim_type, ordinate_axis, text_halign,
    /// text_valign, hatch rule and flag bits) must name defined values.
    /// An unknown type is InvalidEntityType, any other fault is
    /// InvalidEntityProperty, and nothing changes.
    /// A dimension also needs a finite rotation and measured value,
    /// a text height of 0 (the style height) or finite above 0, and on an
    /// ordinate dimension a datum point inside the coordinate envelope. A
    /// Text or MText needs a non-empty string. Every attribute value of an
    /// Insert needs a text point inside the envelope and a definition id
    /// above 0 (InvalidEntityId) that no other value of the Insert uses.
    /// That id names a definition of the block
    /// (InvalidEntityProperty); update_entity() checks the same.
    uint64_t add_entity(CadEntity entity);

    // =========================================================================
    // Mutation & Draw Order
    // =========================================================================

    /// \brief Replaces an existing entity by ID with updated properties and geometry.
    /// \param entity Updated entity descriptor. ID must match an existing entity.
    ///                Target and original layers must exist and must not be locked.
    /// \return true on success; false on failure.
    /// \note Guarantee: On failure, the existing entity is unmodified.
    /// \note This is the only public way to change a
    ///       stored entity. entity.id selects the target, so the id of a
    ///       stored entity can never change; a type change is a validated
    ///       full replacement. Read with get_entity(), edit a copy, then
    ///       call update_entity(copy).
    bool update_entity(const CadEntity& entity);

private:
    // Kernel-internal in-place access; it was public.
    // A caller-held CadEntity* could change the id (id_index_ then pointed
    // at the wrong slot or past the end after a remove, and two entities
    // could share an id), skip valid_entity(), the layer lock and the undo
    // journal, and leave the bounds/spatial/layer caches stale (they are
    // only marked dirty when the pointer is handed out).
    [[nodiscard]] CadEntity* get_entity_mut(uint64_t id) noexcept;

public:
    /// \brief Moves entity to the top of the drawing order.
    bool move_to_front(uint64_t id);

    /// \brief Moves entity to the bottom of the drawing order.
    bool move_to_back(uint64_t id);

    /// \brief Re-orders entity immediately above ref_id.
    bool move_above(uint64_t target_id, uint64_t ref_id);

    /// \brief Re-orders entity immediately below ref_id.
    bool move_below(uint64_t target_id, uint64_t ref_id);
    // After any of these moves find_by_layer() lists the ids in the
    // new draw order.
    // An entity on a locked layer is not moved (LayerLocked); the
    // reference of move_above() and move_below() may be on a locked layer.

    // =========================================================================
    // Grip Editing & Transformation
    // =========================================================================

    /// \brief Translates entity geometry by delta. Layer must exist
    ///        (UnknownLayer) and must not be locked (LayerLocked), the rule
    /// update_entity() applies.
    /// \note Inside a transaction the journal entry keeps the
    ///       entity as it was: rollback and undo restore it exactly.
    /// \note Copies the entity before changing it, so it allocates. An
    /// allocation failure is fatal; see the allocation failure policy in the
    /// class documentation.
    bool move_entity(uint64_t id, const Point2D& delta);

    /// \brief Stretches a specific grip point to new_pos.
    /// \note Edits a copy and commits it through
    ///       update_entity(): validated, refused on a locked layer
    ///       (LayerLocked), recorded for undo inside a transaction like
    ///       move_entity(). On any result other than Ok the stored entity is
    ///       unchanged. A result that fails validation is DegenerateShape
    ///       (degenerate geometry) or InvalidResult (e.g. a point beyond
    ///       policy::MAX_COORDINATE, last_error() CoordinateOutOfRange).
    // A stretched vertex of an associative hatch dissociates it in
    // the same step (ids and flag cleared, the stretched loops kept).
    StretchResult stretch_grip(uint64_t id, const GripPoint& grip, const Point2D& new_pos);

    // =========================================================================
    // Selection Set Management & Bulk Mutation
    // =========================================================================

    [[nodiscard]] const SelectionSet& selection() const noexcept { return selection_; }
    /// Invariant S: the selection holds only live ids. A set
    ///       naming an id that is not live is refused (false, UnknownEntity)
    ///       and the selection is unchanged. remove_entity, undo, redo and
    ///       rollback drop the ids they remove; the selection is view state,
    ///       not journaled, so redo does not select again.
    bool set_selection(SelectionSet sel) noexcept;
    void clear_selection() noexcept { selection_.clear(); }

    /// \brief Moves all selected entities by delta. Refuses if any selected entity is on a locked layer.
    /// \note All or nothing, and one undo step. Every moved entity
    ///       is checked like move_entity() checks it before the first write;
    ///       if one fails (e.g. DegenerateLine, UnknownLayer), 0 is returned
    ///       and nothing moves. Outside a transaction the call commits its own
    ///       transaction (undo() reverts it; the redo history is cleared).
    ///       Inside a caller's transaction a failure reverts only this call.
    std::size_t move_selection(const Point2D& delta);

    /// \brief Removes all selected entities. Refuses if any selected entity is on a locked layer.
    /// \note All or nothing: every selected entity is checked
    ///       first. If one is unknown (UnknownEntity) or on a locked layer
    ///       (LayerLocked), 0 is returned and the document and the selection
    ///       are unchanged. On success the selection is cleared.
    /// \note One undo step: outside a transaction the call commits
    ///       its own transaction, so undo() restores the removed entities.
    std::size_t remove_selection();

    /// \brief Copies every selected entity by delta, assigning new IDs.
    /// \note All or nothing, inside a caller's transaction too:
    ///       every copy is checked like add_entity() checks it (the entity
    ///       limit counts all copies) before the first write. A refused copy
    ///       returns 0, adds nothing and uses up no entity id.
    std::size_t copy_selection(const Point2D& delta);

    /// \brief Applies matrix transform to all selected entities.
    /// \note All or nothing, inside a caller's transaction too:
    ///       every result is checked like update_entity() checks it before
    ///       the first write, and the entities are written in selection order.
    ///       A hatch selected with all its boundaries is rebuilt
    ///       to f of them: the loops nest by containment, outer loops
    ///       counter-clockwise and holes clockwise. Boundaries that cross
    ///       or touch are refused (SelfIntersectingPolygon).
    std::size_t transform_selection(const Transform2D& xform);

    /// \brief Collects all grip points across currently selected entities.
    [[nodiscard]] std::vector<GripPoint> selection_grips() const;

    // =========================================================================
    // Editing Operations (Offset, Trim, Extend, Fillet, Chamfer)
    // =========================================================================

    /// \brief Creates the parallel curves at distance.
    /// One curve is a one-element list. A closed polyline whose offset
    /// separates is one id per ring, in offset_rings order. The source
    /// stays. Those rings are one undo step. Empty on error: an empty
    /// closed offset is DegeneratePolyline, a topology work-budget
    /// overflow is WorkBudgetExceeded, and one free entity slot with
    /// two rings is EntityLimitExceeded. Nothing is written in either case.
    std::vector<uint64_t> offset_entity(uint64_t id, double distance);

    /// \brief Trims entity against cutter entities at pick point.
    /// No cutter crossing inside the picked part: NoIntersection.
    bool trim_entity(uint64_t id, const std::vector<uint64_t>& cutter_ids, const Point2D& pick);

    /// \brief Extends entity to boundary cutter entities at pick point.
    /// No cutter ahead of the picked end: NoIntersection.
    bool extend_entity(uint64_t id, const std::vector<uint64_t>& cutter_ids, const Point2D& pick);

    /// \brief Fillets two line entities with connecting arc of specified radius.
    /// \note All or nothing: both trimmed lines and the arc are
    ///       checked like update_entity() and add_entity() before the first
    ///       write. On failure 0 is returned, nothing changes (also inside an
    ///       open transaction) and last_error() is the error of the first
    ///       failing check, e.g. LayerLocked or EntityLimitExceeded.
    /// Lines that are parallel or meet at the midpoint of one of
    /// them: NoIntersection. A radius whose tangent point lies past the far
    /// end of a line: OutOfReach.
    uint64_t fillet_lines(uint64_t id_a, uint64_t id_b, double radius);

    /// \brief Chamfers two line entities with connecting straight bevel segment.
    /// \note All or nothing, like fillet_lines().
    /// NoIntersection and OutOfReach as in fillet_lines(), for a
    /// distance instead of the tangent length.
    uint64_t chamfer_lines(uint64_t id_a, uint64_t id_b, double dist_a, double dist_b);

    // =========================================================================
    // Transactions & Undo/Redo System
    // =========================================================================

    /// \brief Begins an atomic transaction scope. Nested transactions return false + NestedTransaction.
    /// \note To nest, use TransactionGuard: a guard built while a
    ///       transaction is open opens a savepoint inside it (see
    ///       transaction.hpp) and never ends the outer transaction.
    bool begin_transaction() noexcept;

    /// \brief Commits the active transaction to undo journal. Returns false if no transaction active.
    bool commit_transaction() noexcept;

    /// \brief Reverts all mutations made during the active transaction.
    bool rollback_transaction() noexcept;

    [[nodiscard]] bool in_transaction() const noexcept { return in_transaction_; }
    [[nodiscard]] std::size_t transaction_delta_count() const noexcept { return active_deltas_.size(); }

    /// \brief Rewinds the last committed transaction. Returns false if nothing to undo or transaction active.
    /// With no step to undo, false comes with HistoryEmpty.
    /// \note All or nothing: before the transaction leaves the
    ///       undo journal, every delta is checked in apply order against the
    ///       state the earlier deltas leave. undo() is refused (false, and
    ///       the document and both journals are unchanged) when a target
    ///       entity is missing (UnknownEntity) or already present
    ///       (DuplicateEntityId), when it would change an entity whose old or
    ///       new layer is locked, change a locked layer record other than by
    ///       only unlocking it, or drop a locked layer (LayerLocked), when a
    ///       restored entity would exceed the entity limit
    ///       (EntityLimitExceeded), when a restored layer table lacks a layer
    ///       an entity or block content still uses (LayerInUse), or when an entity would
    ///       become invalid (e.g. CoordinateOutOfRange). Unlike rollback,
    ///       undo and redo are not exempt from layer locks.
    ///       Also refused when it would remove or reshape a
    ///       boundary that a live hatch it does not restore still names
    ///       (EntityInUse), or restore a hatch whose boundary ids break the
    ///       rule of add_hatch_associative() (UnknownEntity or
    ///       InvalidEntityProperty).
    ///       Also refused when it would remove a block that a
    ///       block or insert it leaves alone still names (BlockInUse), or
    ///       restore a block or insert naming a missing block
    ///       (UnknownBlock) or a block that reaches itself (BlockCycle).
    ///       And when a restored value names no definition of its
    ///       block (InvalidEntityProperty, or InvalidAttributeDefId when
    ///       nested), or a value it leaves alone loses its definition
    ///       (InvalidAttributeDefId).
    ///       And when a constraint would name an entity the step
    ///       removes (EntityInUse).
    bool undo() noexcept;

    /// \brief Re-applies the most recently undone transaction.
    /// \note Checked and refused like undo().
    /// With no step to redo, false comes with HistoryEmpty.
    bool redo() noexcept;

    [[nodiscard]] bool can_undo() const noexcept { return undo_stack_.can_undo(); }
    [[nodiscard]] bool can_redo() const noexcept { return undo_stack_.can_redo(); }
    [[nodiscard]] std::size_t undo_depth() const noexcept { return undo_stack_.depth(); }

    /// True when the last commit, undo or redo produced a step
    /// larger than the undo byte budget (policy::MAX_UNDO_BYTES): the change
    /// itself is applied, but it could not be journalled, so the history it
    /// would have joined was cleared (commit and redo: the undo history;
    /// undo: the redo history). Reset by every commit, undo and redo, and
    /// by clear().
    [[nodiscard]] bool history_dropped() const noexcept { return history_dropped_; }

    /// Estimated bytes held by the undo and redo journals.
    [[nodiscard]] std::size_t undo_bytes() const noexcept { return undo_stack_.bytes(); }

    /// Test seam: replaces the undo byte budget. Clears the undo
    /// and redo history.
    void set_undo_byte_budget(std::size_t max_bytes) noexcept {
        undo_stack_ = UndoStack(max_bytes);
        history_dropped_ = false;
    }

    /// Test seam: replaces the entity count limit
    /// (default policy::MAX_ENTITIES). Existing entities are kept.
    void set_entity_limit(std::size_t max_entities) noexcept { max_entities_ = max_entities; }

    // =========================================================================
    // Geometric Constraints Engine
    // =========================================================================

    /// The constraint table is document state: inside a
    /// transaction each change is journaled. A refused call changes nothing
    /// (InvalidConstraint).
    /// add_constraint also refuses an id that names no entity
    /// (UnknownEntity), a type the kind does not act on, or the same id
    /// twice (InvalidConstraint).
    [[nodiscard]] const ConstraintSolver& constraints() const noexcept { return constraints_; }
    bool add_constraint(Constraint c);
    bool remove_constraint(std::size_t index);
    void clear_constraints();
    bool solve_constraints();

    // =========================================================================
    // Deletion & Entity Queries
    // =========================================================================

    /// \brief Deletes an entity by ID. Refuses deletion if layer is locked (returns false + LayerLocked).
    /// \note Guarantee: Database is unchanged on failure.
    /// Every hatch that names the entity as a boundary is
    /// dissociated in the same step (ids and flag cleared, the drawn loops
    /// kept), so undo restores both. A dependent hatch on a locked layer
    /// refuses the removal (LayerLocked).
    /// Every constraint that names the entity is dropped in the
    /// same step, so undo restores both.
    bool remove_entity(uint64_t id);

    /// \brief Deletes a block definition from block table. Refuses if referenced by any INSERT.
    /// That includes an insert inside another block (BlockInUse).
    bool remove_block(const std::string& name);

    /// \brief Returns read-only entity pointer by ID, or nullptr if not found.
    [[nodiscard]] const CadEntity* get_entity(uint64_t id) const noexcept;

    /// \brief Finds all entity IDs residing on specified layer (case-insensitive).
    [[nodiscard]] std::vector<uint64_t> find_by_layer(const std::string& layer) const;

    /// \brief Finds all entity IDs on visible layers.
    [[nodiscard]] std::vector<uint64_t> find_visible() const;

    /// \brief Finds all entity IDs on selectable layers (visible, unfrozen, unlocked).
    [[nodiscard]] std::vector<uint64_t> find_selectable() const;

    /// \brief Finds all entity IDs on plottable layers.
    [[nodiscard]] std::vector<uint64_t> find_plottable() const;

    /// \brief Returns total entity count.
    [[nodiscard]] std::size_t size() const noexcept { return entities_.size(); }
    [[nodiscard]] bool empty() const noexcept { return entities_.empty(); }

    /// \brief Removes all entities, clears undo/redo journals and resets block tables.
    ///
    /// Returns false and sets last_error() to KernelError::TransactionActive
    /// when a transaction is open; the document is left unchanged in that
    /// case. Otherwise all document state is reset (entities, selection,
    /// constraints, transaction state, undo/redo journals, history_dropped(),
    /// block tables) and true is returned.
    bool clear() noexcept;

    // =========================================================================
    // Spatial Queries (R-Tree Accelerated)
    // =========================================================================

    /// \brief Queries entity IDs intersecting or within tolerance of point pt.
    /// Returns an empty list for a non-finite or negative tolerance.
    [[nodiscard]] std::vector<uint64_t> query_point(const Point2D& pt, double tolerance = 0.0) const;

    /// \brief Queries entity IDs completely enclosed within the given box.
    [[nodiscard]] std::vector<uint64_t> query_window(const Bounds2D& box) const;

    /// \brief Queries entity IDs enclosed within or intersecting boundary of crossing box.
    [[nodiscard]] std::vector<uint64_t> query_crossing(const Bounds2D& box) const;

    /// \brief Returns cached axis-aligned bounding box enclosing all visible geometry.
    [[nodiscard]] Bounds2D bounds() const noexcept;

    /// Resolved entity box: INSERT walks the block table; an associative
    /// hatch with empty baked loops resolves boundary_ids one level deep.
    /// Other types return CadEntity::bounds(). Does not change last_error().
    [[nodiscard]] Bounds2D entity_bounds(const CadEntity& ent) const noexcept;
    /// Same as entity_bounds(*get_entity(id)). Unknown id returns an empty
    /// box and leaves last_error() unchanged.
    [[nodiscard]] Bounds2D entity_bounds(uint64_t id) const noexcept;
    /// One level of nested INSERT resolution for a stored block. Unknown
    /// name returns an empty box and leaves last_error() unchanged. Does
    /// not write CadBlock::cached_bounds_.
    [[nodiscard]] Bounds2D block_bounds(const std::string& name) const noexcept;

    // =========================================================================
    // Block Table & Instancing
    // =========================================================================

    /// \brief Registers or redefines a block definition. Validates sub-entity geometry.
    /// \note The name must not be empty, have more than 255 bytes, a
    ///       control character (0x00-0x1F), DEL or any of < > / \ " : ; ? * | = `
    ///       and comma (KernelError::InvalidBlockName).
    /// Every attribute definition must have a non-empty tag of at
    /// most 255 bytes without a space, an exclamation mark or a control
    /// character, unique in the block ignoring letter case (the case is
    /// kept), only the ATTRIB_CONST, ATTRIB_VERIFY and ATTRIB_PRESET flag
    /// bits, a text height of 0 or finite and positive, defined alignments
    /// and no NUL in prompt or default value (KernelError::InvalidAttributeDef).
    /// Every entity of the block is on an existing layer
    /// (UnknownLayer), so its explode output can be added; a locked layer is
    /// accepted. A load checks the same (CorruptBlock).
    /// Breaking (RFC v3.0 Section2.5 allowed forward references):
    /// every nested insert names an existing block (UnknownBlock), so inner
    /// blocks are defined first, and no nested path leads back to the block
    /// itself (BlockCycle): the content of a cycle is infinite.
    /// Each attribute value of a nested insert names a definition
    /// of its block (InvalidAttributeDefId).
    /// A redefinition gives each value of every model or nested
    /// insert of the block the id of the new definition of its tag (ignoring
    /// case), in the same journaled step. A value whose tag is gone is
    /// dropped when empty and refused when not (AttributeDefInUse).
    /// \note Guarantee: Block table is unchanged if validation fails.
    bool add_block(CadBlock block);

    [[nodiscard]] const CadBlock* get_block(const std::string& name) const noexcept;
    [[nodiscard]] bool has_block(const std::string& name) const noexcept;
    [[nodiscard]] const BlockTable& blocks() const noexcept { return block_table_; }

    using EntityVisitor = std::function<void(const CadEntity& resolved)>;
    void visit_insert(const CadEntity& insert_ent, const EntityVisitor& visitor,
                      std::size_t depth = 0, bool* truncated = nullptr) const;
    [[nodiscard]] std::vector<CadEntity> explode_insert(const CadEntity& insert_ent,
                                                         std::size_t max_depth = 16,
                                                         bool* truncated = nullptr) const;
    [[nodiscard]] std::vector<CadEntity> explode_insert_all(const CadEntity& insert_ent,
                                                            std::size_t max_depth = 16) const;

    // =========================================================================
    // Budget & Diagnostics
    // =========================================================================

    void set_resolve_budget(std::size_t max_nodes) noexcept { resolve_budget_ = max_nodes ? max_nodes : 1; }
    [[nodiscard]] std::size_t resolve_budget() const noexcept { return resolve_budget_; }
    [[nodiscard]] bool bounds_truncated() const noexcept { return bounds_overflow_; }
    [[nodiscard]] uint64_t block_epoch() const noexcept { return block_epoch_; }

    /// \brief Returns the status/error code of the most recent mutating operation.
    [[nodiscard]] KernelError last_error() const noexcept { return last_error_; }
    [[nodiscard]] const char* last_error_message() const noexcept { return to_string(last_error_); }

    /// References that name no stored entity. A ref of 0 is empty and is
    /// not listed. Model entities come first, in storage order; then each
    /// block in table order, its own records before its entities. Keys stay
    /// in stored order, and refs inside a list stay in item order. The
    /// document and last_error() are left unchanged.
    [[nodiscard]] std::vector<SemanticDanglingRef> dangling_semantic_refs() const;

    /// \brief Returns read-only reference to entity storage vector.
    [[nodiscard]] const std::vector<CadEntity>& entities() const noexcept { return entities_; }

    // =========================================================================
    // Native Persistence (.nscad JSON)
    // =========================================================================

    /// A failure sets last_error(): TransactionActive when load()
    /// or deserialize() is refused because a transaction is open, otherwise
    /// PersistenceFailed (serialize() fails with an empty string). A
    /// successful load() or deserialize() sets None; a successful save() or
    /// serialize() is a read and leaves last_error() unchanged. The free
    /// functions report through PersistenceResult only.
    [[nodiscard]] bool save(const std::string& filepath) const;
    [[nodiscard]] bool load(const std::string& filepath);
    [[nodiscard]] std::string serialize() const;
    [[nodiscard]] bool deserialize(std::string_view json);

    void expand_insert_bounds(const CadEntity& ins, Bounds2D& out) const noexcept;
    void expand_insert_bounds(const CadEntity& ins, Bounds2D& out, ResolveBudget& budget) const noexcept;

private:
    friend std::string serialize_database(const CadDatabase& db);
    friend PersistenceResult deserialize_database(CadDatabase& db, std::string_view json);
    friend class ConstraintSolver;
    // measure_* records its own rejection reason in last_error_
    friend class Dimension;
    // A nested guard opens and ends a savepoint.
    friend class TransactionGuard;
    bool valid_point(const Point2D& p) noexcept;
    bool valid_radius(double r) noexcept;
    bool valid_text_height(double h) noexcept;
    bool valid_arc_angles(double start_angle, double end_angle) noexcept;
    bool valid_block_name(const std::string& name) noexcept;
    bool valid_entity(const CadEntity& entity, bool blocks_must_exist) noexcept;
    // Single source for "may an entity be placed on this layer": the layer
    // must exist and must not be locked. Sets UnknownLayer / LayerLocked.
    bool layer_accepts_entities(const std::string& layer) noexcept;
    // The single insert path of every add_*, add_entity, undo,
    // redo and rollback. Checks register_error(), then prepares (id in a
    // local, space in entities_ and the journal, id_index_ entry) before the
    // first visible write; next_id_ moves only once nothing can fail.
    bool register_entity(CadEntity& entity);
    // The same for a batch of new entities (all with id 0; entity
    // k gets next_id_ + k): every allocation for the whole batch happens
    // before the first visible write. Used by copy_selection().
    bool register_entities(std::vector<CadEntity>& batch);
    // Pure validators. Each returns the error the matching
    // mutating call would report, or None, and changes nothing (not even
    // last_error_). The mutating calls run the same functions, so the checks
    // and their order exist only once:
    // - entity_error: the per-type checks of valid_entity(), and
    //   the type, color, line weight and enum fields of every entity, and
    //   the per-type numbers, strings and attribute values.
    // - layer_error: the checks of layer_accepts_entities().
    // - register_error: the checks of register_entity() (layer, entity
    //   limit, id space); pending_adds is the number of entities the same
    //   operation inserts before this one.
    // - check_insert: everything add_entity(entity) checks.
    // - check_update: everything update_entity(next) checks.
    // An operation that changes several entities runs them on every planned
    // change before its first write, so a refused operation changes nothing.
    [[nodiscard]] KernelError entity_error(const CadEntity& entity, bool blocks_must_exist) const noexcept;
    [[nodiscard]] KernelError layer_error(const std::string& layer) const noexcept;
    [[nodiscard]] KernelError register_error(const CadEntity& entity, std::size_t pending_adds) const noexcept;
    [[nodiscard]] KernelError check_insert(const CadEntity& entity, std::size_t pending_adds = 0) const noexcept;
    [[nodiscard]] KernelError check_update(const CadEntity& next) const noexcept;
    // The checks of add_dim_style(style), pure like the above.
    [[nodiscard]] KernelError dim_style_error(const DimStyle& style) const noexcept;
    // Ends the scope of one edit operation, a TransactionGuard
    // built on *this before its first write: its own transaction when none
    // was open, else a savepoint inside the caller's transaction. Keeps the
    // work when ok; otherwise reverts all of it (and only it) and keeps
    // last_error_, which the rollback would reset to None.
    void end_op_scope(TransactionGuard& scope, bool ok) noexcept;
    // Reverts active_deltas_[from, end) in reverse order and drops
    // them; earlier deltas stay. rollback_transaction() uses from == 0, a
    // nested TransactionGuard its savepoint mark.
    void rollback_deltas(std::size_t from) noexcept;
    // True when a delta of kind `op` was recorded since the
    // innermost savepoint (the whole transaction when there is none). The
    // record-once snapshots (tables, draw order) use it, so a savepoint gets
    // its own first snapshot and can be reverted alone.
    [[nodiscard]] bool recorded_since_savepoint(DeltaOp op) const noexcept;
    // The same for the per-block delta of `name`.
    [[nodiscard]] bool block_recorded_since_savepoint(const std::string& name) const noexcept;
    // Undo and redo run in two phases (src/undo/Undo.cpp).
    // prepare_replay() makes every allocation of a step and changes nothing
    // visible; apply_replay() then moves the prepared values in and cannot
    // fail. replay() is the body of undo() (redo false) and redo().
    struct ReplayPlan;
    [[nodiscard]] KernelError prepare_replay(const CadTransaction& tx, ReplayPlan& plan);
    void apply_replay(ReplayPlan& plan) noexcept;
    bool replay(bool redo) noexcept;
    // Pure check of an undo or redo step: runs the checks of
    // applying it over tx.deltas in apply order (last to first) on a
    // simulated state and returns the first error, or None. Changes nothing.
    [[nodiscard]] KernelError replay_error(const CadTransaction& tx) const;
    // The geometry change of move_entity(), without any check.
    static void translate_entity(CadEntity& moved, const Point2D& delta) noexcept;
    // The hatches naming id whose loops are not f of their
    // boundaries once id is next (nullptr: id removed), dissociated.
    [[nodiscard]] KernelError dissociated_users(uint64_t id, const CadEntity* next,
                                                std::vector<std::pair<std::size_t, CadEntity>>& baked) const;

    std::vector<CadEntity> entities_;
    std::unordered_map<uint64_t, std::size_t> id_index_;
    std::vector<CadLayer> layers_;
    BlockTable block_table_;
    uint64_t next_id_{1};
    uint64_t block_epoch_{1};
    std::size_t resolve_budget_{policy::DEFAULT_RESOLVE_BUDGET};
    mutable Bounds2D cached_bounds_{};

    void ensure_spatial_index() const;
    mutable SpatialIndex spatial_index_{};

    void ensure_layer_index() const;
    mutable std::unordered_map<std::string, std::vector<uint64_t>> layer_index_{};

    std::vector<CadLinetype> linetypes_;
    std::vector<CadTextStyle> text_styles_;
    std::vector<DimStyle> dim_styles_;
    SelectionSet selection_{};
    std::vector<InverseDelta> active_deltas_{};
    // Names whose original state was already recorded in the active
    // transaction. A set lookup replaces the old linear scan over
    // active_deltas_, and the per-block delta keeps the first state of every
    // changed block.
    std::set<std::string, BlockNameLess> recorded_block_names_{};
    // Nodes parked by the removals of the active transaction: an
    // entity or block removed inside a transaction keeps its node here, so
    // rolling the removal back re-inserts the node without allocating.
    // Released when the transaction ends.
    std::vector<std::unordered_map<uint64_t, std::size_t>::node_type> parked_index_nodes_{};
    std::vector<BlockTable::node_type> parked_block_nodes_{};
    // Incremented by every successful begin_transaction(), so a
    // TransactionGuard can tell its own transaction from a later one. Kept
    // across load() and deserialize().
    uint64_t transaction_serial_{0};
    // Journal length at the innermost open savepoint of a nested
    // TransactionGuard; 0 when there is none (the savepoint is then the
    // whole transaction). Reset by begin, commit and rollback.
    std::size_t savepoint_mark_{0};
    UndoStack undo_stack_{};
    bool history_dropped_{false};
    std::size_t max_entities_{policy::MAX_ENTITIES};
    // The solver holds no back-pointer to its owner; the target database is
    // always passed to solve() explicitly (see ConstraintSolver::solve).
    ConstraintSolver constraints_{};
    // The selection that move_selection() or transform_selection()
    // is writing: a hatch rebuilt with it keeps its association.
    const SelectionSet* rebuild_scope_{nullptr};
    // The hatches a running bulk edit can dissociate, so each of
    // its k writes scans these instead of all n entities (k times n).
    const std::vector<uint64_t>* users_scope_{nullptr};
    // Small fields grouped at the end to minimize padding.
    mutable KernelError last_error_{KernelError::None};
    mutable bool bounds_dirty_{true};
    mutable bool bounds_overflow_{false};
    mutable bool spatial_index_dirty_{true};
    mutable bool layer_index_dirty_{true};
    bool in_transaction_{false};
    bool rollback_in_progress_{false};
    // Adds each missing built-in default (layer "0", linetype CONTINUOUS,
    // text style STANDARD, dim style STANDARD) without touching existing
    // records. The loader calls it, so a loaded document always has the same
    // minimal tables as a new one.
    void ensure_defaults();
    void record_layer_table();
    void record_constraint_table();
    void record_style_table(DeltaOp op);
    // Records the CURRENT state of a single block as the first
    // change of that block inside the active transaction. The whole table is
    // never copied, so the journal size scales with the number of changed
    // blocks, not with the table size.
    void record_block(const std::string& name);
    void record_draw_order();
    // One compaction for a single id (remove_entity) or the whole
    // selection (remove_selection). remove_entity does not open a
    // transaction. Rollback calls this for one id and only erases.
    bool remove_entities(const uint64_t* ids, std::size_t count);
    // Drops rows whose ids are already absent from id_index_ and
    // rewrites the remaining indexes once. No second entity vector.
    void compact_entities();
    // Shared body of move_to_front(), move_to_back(), move_above()
    // and move_below(): moves the entity in slot from to slot to.
    bool move_in_draw_order(std::size_t from, std::size_t to);
    // Rollback helpers. None of them allocates: values are moved
    // out of the journal entry, index and block nodes come from the nodes
    // parked by the removals of the transaction, and the draw order is
    // restored by swapping entities in place.
    void restore_entity(CadEntity&& entity) noexcept;
    void restore_block(InverseDelta& d) noexcept;
    void restore_draw_order(const std::vector<uint64_t>& order) noexcept;
    void release_parked_nodes() noexcept;
    // The built-in default tables, built apart from the database
    // so clear() can make them before it changes anything.
    struct DefaultTables {
        std::vector<CadLayer> layers;
        std::vector<CadLinetype> linetypes;
        std::vector<CadTextStyle> text_styles;
        std::vector<DimStyle> dim_styles;
    };
    static DefaultTables default_tables();
    void swap_tables(DefaultTables& tables) noexcept;
};

} // namespace nscad::kernel

#endif // NSCAD_DATABASE_HPP
