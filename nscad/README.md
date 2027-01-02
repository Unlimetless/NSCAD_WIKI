# NSCAD 2D CAD Geometric Kernel

**Version 1.1.0** - Portable C++20 2D CAD Geometric Modeling and Database Kernel.

A deterministic, dependency-free 2D CAD engine: entity database, spatial indexing, object snapping, polygon boolean operations, dimensioning, block/attribute hierarchy, geometric constraints, undo/redo, and native persistence - all in pure C++20 STL, zero third-party libraries.

---

## Table of Contents

1. [Overview & Core Guardrails](#1-overview--core-guardrails)
   - [1.5 Contract](#15-contract)
2. [Modular Architecture - Header Matrix](#2-modular-architecture---header-matrix)
   - [2.1 Source layout](#21-source-layout)
3. [Integration Guide](#3-integration-guide)
4. [Comprehensive API Handbook](#4-comprehensive-api-handbook)
   - [4.1 CadDatabase & Layer Management](#41-caddatabase--layer-management)
   - [4.2 Geometric Primitives](#42-geometric-primitives)
   - [4.3 Computational Geometry: Boolean Ops & Regions with Holes](#43-computational-geometry-boolean-ops--regions-with-holes)
   - [4.4 Dimensioning Engine](#44-dimensioning-engine)
   - [4.5 Blocks, Insert & Attributes (ATTDEF / ATTRIB)](#45-blocks-insert--attributes-attdef--attrib)
   - [4.6 Object Snap (SnapEngine) & Grip Points](#46-object-snap-snapengine--grip-points)
   - [4.7 Selection and Editing](#47-selection-and-editing)
   - [4.8 Transactions & Multi-Step Undo/Redo](#48-transactions--multi-step-undoredo)
   - [4.9 Persistence (.nscad / JSON)](#49-persistence-nscad--json)
5. [Memory & Lifetime Contracts](#5-memory--lifetime-contracts)
6. [Build, Test & Quality Gates](#6-build-test--quality-gates)
7. [Version History & License](#7-version-history--license)

---

## 1. Overview & Core Guardrails

### 1.1 Strictly 2D

NSCAD Kernel models planar (2D) CAD geometry only - points, curves, and regions in a single plane. It deliberately does not host 3D primitives, solids, or a scene graph. This keeps the mathematical core small, auditable, and fast; a 3D or BIM layer, if ever needed, belongs in a separate module built on top of this kernel, not inside it.

### 1.2 Zero External Dependencies

The kernel links against nothing but the C++20 standard library. There is no `find_package` for a third-party dependency anywhere in [CMakeLists.txt](CMakeLists.txt). Exceptions and RTTI are compiled out by default (`-fno-exceptions -fno-rtti` on Clang/GCC, `/EHs-c- /GR-` on MSVC) - all fallible operations report failure through the `KernelError` enum returned by `CadDatabase::last_error()`, never via `throw`.

### 1.3 Domain Neutrality

The kernel has no notion of "parcel," "municipality," "zoning," or any other application-specific vocabulary. It only knows about generic CAD primitives (lines, arcs, polylines, dimensions, blocks) and generic CAD concepts (layers, undo, snapping). Domain-specific standards (e.g. cadastral layer catalogs) are composed by callers via `CadDatabase::load_standard_layers()` and live in layers above the kernel.

### 1.4 Numerical Tolerance Policy

All tolerances live in [`nscad/precision.hpp`](include/nscad/precision.hpp), UB-free float/stream integer conversions live in [`nscad/checked_cast.hpp`](include/nscad/checked_cast.hpp), and document/format/work/resolve caps live in [`nscad/limits.hpp`](include/nscad/limits.hpp) ([`nscad/policy.hpp`](include/nscad/policy.hpp) is a thin umbrella combining those three headers) - nothing in the kernel hardcodes a magic epsilon. Length-, radius-, and magnitude-scaled derived predicates (`param_*`, `same_param`, `arc_angle_tol`, `length_reaches`, `clearance_slack`, `is_degenerate_length_sq`, `segment_parallel_tol`, `angle_on_arc`) live in the private headers [`src/internal/tolerance.hpp`](src/internal/tolerance.hpp) and [`src/internal/arc_angle.hpp`](src/internal/arc_angle.hpp).

#### Precision constants (`nscad/precision.hpp`, 13 constants)

| Constant | Value | Unit / Contract |
|---|---|---|
| `MAX_COORDINATE` | `1e8` | m; inclusive coordinate envelope (`|x|, |y| <= 1e8`; 1 ULP at `1e8` is `2^-26 ~ 1.49e-8 < GEOMETRIC_EPS`) |
| `GEOMETRIC_EPS` | `1e-6` | m; 1 micrometer linear coincidence floor (default `eps` for `nearly_equal` / `is_zero`) |
| `ANGLE_EPS` | `1e-9` | rad; ~5.73e-8 deg angular resolution floor |
| `ANGLE_ABS` | `GEOMETRIC_EPS / MAX_COORDINATE` (`1e-14`) | rad; lower bound on radius-scaled arc angular tolerance |
| `PARALLEL_REL_TOL` | `1e-7` | dimensionless; relative parallelism threshold (`|det| <= tol * |d1| * |d2|`) |
| `REL_TOL` | `1e-7` | dimensionless; general scale-invariant relative tolerance (BlockMath isotropic check, PolygonOffset notch tie) |
| `SCALE_EPS` | `1e-6` | dimensionless; closed lower bound on non-zero insert scale magnitude (`|scale| <= SCALE_EPS` rejected) |
| `CLEARANCE_SLACK` | `1e-9` | m; drawing-scale rounding allowance (1 nm) scaled to 64 ULPs at large coordinates by `detail::clearance_slack` |
| `MIN_LEN_SQ` | `GEOMETRIC_EPS * GEOMETRIC_EPS` (`1e-12`) | m^2; closed squared-length and degenerate polygon-area floor |
| `DET_EPS` | `1e-12` | dimensionless; `Transform2D::is_invertible` factor (`|det| > DET_EPS * scale * scale`) |
| `DENOM_EPS` | `1e-15` | m; pure divide-by-zero denominator floor in `PolygonSlice` |
| `UNDERFLOW_EPS` | `1e-300` | dimensionless; normal-range underflow guard (e.g. `BlockMath` off-diagonal `e12` eigenvector branch) |
| `TESSELLATION_CHORD_ERROR` | `0.01` | m; default arc chord sagitta error (`Geometry::tessellate_bulge` clamps steps to `[2, 256]`; bounds sagitta below the cap, not guaranteed at the 256-step cap) |

#### Checked-cast constants (`nscad/checked_cast.hpp`, 2 constants)

| Constant | Value | Unit / Contract |
|---|---|---|
| `MAX_SAFE_INTEGRAL` | `9007199254740992.0` (`2^53`) | count; exact IEEE-754 integer ceiling for `checked_{floor,ceil}_to_int64` |
| `MAX_SIZE_FROM_DOUBLE` | `min(SIZE_MAX, 2^53)` | count; platform-safe `std::size_t` ceiling (`2^32 - 1` on 32-bit, `2^53` on 64-bit) for `checked_{floor,ceil}_to_size` |

#### Document, format, resolve, and resource caps (`nscad/limits.hpp`, 21 constants)

| Constant | Value | Unit / Overflow Contract |
|---|---|---|
| `MAX_HATCH_SCANLINES_PER_PATTERN_LINE` | `10000` | scanlines; clips pattern line and flags `HatchResult::clipped_pattern_lines` / `truncated` |
| `MAX_HATCH_SEGMENTS` | `1000000` | segments; stops hatch fill, keeps emitted geometry, flags `HatchResult::output_capped` / `truncated` |
| `MAX_HATCH_EDGE_TESTS` | `100000000` | tests; stops hatch fill, keeps emitted geometry, flags `HatchResult::output_capped` / `truncated` |
| `MAX_SNAP_PAIR_TESTS` | `1000000` | pair tests; stops pair loop, keeps best hit, flags `SnapResult::truncated` (`error` stays `None`) |
| `MAX_UNDO_BYTES` | `256 MiB` | bytes; drops oldest steps to fit; a single step larger than the budget is applied but not journalled, history is cleared, and `CadDatabase::history_dropped()` is flagged |
| `MAX_ENTITIES` | `1000000` | entities; refuses adds / undo / redo with `KernelError::EntityLimitExceeded` (rollback exempt) |
| `MAX_CONSTRAINTS` | `MAX_ENTITIES` (`1000000`) | constraints; `add_constraint` refuses with `KernelError::InvalidConstraint` |
| `MAX_SIMPLE_CHECK_VERTICES` | `4096` | vertices; oversized hatch loop refused with `KernelError::EntityLimitExceeded` |
| `MAX_JSON_DEPTH` | `128` | nesting levels; load/deserialize/save fails closed with `PersistenceError::DocumentTooLarge` |
| `MAX_DOCUMENT_BYTES` | `256 MiB` | bytes; load/deserialize/save fails closed with `PersistenceError::DocumentTooLarge` |
| `MAX_JSON_VALUES` | `4194304` (`4M`) | JSON values; load/deserialize/save fails closed with `PersistenceError::DocumentTooLarge` |
| `MAX_ENTITY_ID` | `2^53 - 1` | id; exact JSON/JS integer limit; exhaustion fails automatic adds with `KernelError::InvalidEntityId` |
| `MAX_SEMANTIC_KEY_BYTES` | `64` | bytes; refused with `KernelError::InvalidSemanticField` (load: `CorruptEntity` / `CorruptBlock`) |
| `MAX_SEMANTIC_TEXT_BYTES` | `4096` | bytes; refused with `KernelError::InvalidSemanticField` (load: `CorruptEntity` / `CorruptBlock`) |
| `MAX_SEMANTIC_LIST_ITEMS` | `256` | items; refused with `KernelError::InvalidSemanticField` (load: `CorruptEntity` / `CorruptBlock`) |
| `MAX_SEMANTIC_FIELDS` | `64` | fields; refused with `KernelError::InvalidSemanticField` (load: `CorruptEntity` / `CorruptBlock`) |
| `MAX_SEMANTIC_BYTES` | `8192` | bytes; refused with `KernelError::InvalidSemanticField` (load: `CorruptEntity` / `CorruptBlock`) |
| `MAX_EXPLODE_DEPTH` | `64` | levels; `explode_insert` clamps `max_depth` to 64; only when the walk exceeds depth or budget does it stop and set `*truncated` and `KernelError::ResolveBudgetExceeded` |
| `MAX_RESOLVE_DEPTH` | `64` | levels; shared nesting cap for `visit_insert` and block bounds (`ResolveBudget::overflow`, `bounds_truncated()`) |
| `DEFAULT_RESOLVE_BUDGET` | `1000000` | work units; default sub-entity/vertex walk budget (`ResolveBudget::overflow`, `*truncated`, `ResolveBudgetExceeded`) |
| `MAX_TOPOLOGY_WORK` | `100000000` | work units; boolean, `region_boolean`, region decompose, and `offset_rings` fail closed with `KernelError::WorkBudgetExceeded` |

### 1.5 Contract

- The kernel never returns a wrong result. In rare edge cases it may return an empty result (empty polygon, empty list, or an error code) instead.
- The caller (upper layer) must handle an empty result.
- Tolerance: `policy::GEOMETRIC_EPS` = `1e-6` (1 um when units are metres).
- Valid coordinate range: `|x|`, `|y| <= policy::MAX_COORDINATE` = `1e8`.
- Kernel units are metres (`1e-6 m` = 1 um).
- No file import/export formats in the kernel (DXF and other formats live in the separate format layer). The kernel provides only its own `.nscad` JSON save/load format (`include/nscad/persistence.hpp`).
- No external libraries.
- Tested at real scale: L/U/T shapes at coordinates up to `+/-9.999e7` (`tests/geometry/concave_ortho_real_scale_*.cpp`).

### 1.6 Deterministic math

All trigonometric, inverse-trigonometric, and Euclidean norm calls in the kernel use [`include/nscad/math.hpp`](include/nscad/math.hpp) (`namespace nscad::kernel::math`) instead of platform libm transcendentals, so results are bit-identical across Linux, macOS, Windows, and WebAssembly:

- **Functions**: `sin`, `cos`, `sincos`, `sin_deg`, `cos_deg`, `sincos_deg`, `tan`, `atan`, `atan2`, `asin`, `acos`, and `hypot`.
- **Algorithms**: fdlibm-based kernels and constants (`std::bit_cast` bit patterns) built from IEEE 754 exact operations without platform libm transcendental calls.
- **Domain and large-angle guard**: `sin`, `cos`, `sincos`, and `tan` are contracted for `|x| <= 2^20` (`1048576.0`) and return quiet NaN beyond; `sin_deg`, `cos_deg`, and `sincos_deg` accept `|deg| <= 1.0e9` (exact at multiples of 90 degrees); `asin` and `acos` accept `|x| <= 1.0`. Internal call sites with stored or caller-given angles use `detail::sincos_reduced` and `detail::reduce_large_angle` ([`src/internal/angle_reduce.hpp`](src/internal/angle_reduce.hpp)), which use the Payne-Hanek reducer (`math::detail::reduce_pio2_large`) when `|a| > 1048576.0` (never calling libm `std::fmod`) and preserve every bit within `2^20`.
- **Accuracy**: `<= 1 ULP` within each function's valid range (including `atan2 <= 1 ULP` over all finite pairs), as documented in `include/nscad/math.hpp`.
- **FP build flags**: FMA contraction is disabled via `-ffp-contract=off` (GNU/Clang) and `/fp:precise` (MSVC), reinforced by `STDC FP_CONTRACT OFF` / `fp_contract(off)` pragmas in the math sources; `-ffast-math` and `-Ofast` are rejected at configure time.

---

## 2. Modular Architecture - Header Matrix

The kernel can be consumed either via the single umbrella header `kernel.h` or via the single-responsibility headers under `nscad/` directly. The matrix below lists the umbrella and every public header; public includes form a DAG: `persistence.hpp` depends on `database.hpp`, and `database.hpp` does not include `persistence.hpp`. `precision.hpp`, `checked_cast.hpp`, `limits.hpp`, `math.hpp`, `error.hpp`, `semantic.hpp`, and `styles.hpp` include no project header; `geometry.hpp` includes `error.hpp`, `precision.hpp`, `limits.hpp`, and the generated `nscad/version.hpp`.

| Header File | Responsibility | Depends On |
|---|---|---|
| [`<kernel.h>`](include/kernel.h) | Umbrella header including the complete kernel API (30 `nscad/` headers; `semantic.hpp` enters via `entities.hpp`). | all `nscad/` headers below except standalone `semantic.hpp` |
| [`<nscad/precision.hpp>`](include/nscad/precision.hpp) | Coordinate envelope, geometric/angular/algebraic tolerances, and scalar predicates (`nearly_equal`, `is_zero`). | - |
| [`<nscad/checked_cast.hpp>`](include/nscad/checked_cast.hpp) | Controlled UB-free `double` / stream-size integer conversions (`checked_*`). | - |
| [`<nscad/limits.hpp>`](include/nscad/limits.hpp) | Document, format, undo, hatch, snap, block resolve/explode, and DoS resource caps. | - |
| [`<nscad/policy.hpp>`](include/nscad/policy.hpp) | Thin policy umbrella combining `precision.hpp`, `checked_cast.hpp`, and `limits.hpp`. | `precision.hpp`, `checked_cast.hpp`, `limits.hpp` |
| [`<nscad/math.hpp>`](include/nscad/math.hpp) | Deterministic fdlibm-derived trigonometry, inverse trig, and `hypot` (`<= 1 ULP`). | - |
| [`<nscad/error.hpp>`](include/nscad/error.hpp) | Exception-free kernel error channel (`KernelError`, `to_string`). | - |
| [`<nscad/geometry.hpp>`](include/nscad/geometry.hpp) | Mathematical primitives (`Point2D`, `Bounds2D`, `Geometry`, `Polygon2D`) and kernel constants. | `error.hpp`, `precision.hpp`, `limits.hpp`, `version.hpp` (generated) |
| [`<nscad/polygon_offset.hpp>`](include/nscad/polygon_offset.hpp) | Single-loop polygon offsetting (`offset`, `offset_edges`). | `geometry.hpp` |
| [`<nscad/offset_rings.hpp>`](include/nscad/offset_rings.hpp) | Multi-ring cleaned polygon offsetting (`offset_rings`). | `geometry.hpp` |
| [`<nscad/polygon_slice.hpp>`](include/nscad/polygon_slice.hpp) | Half-plane line slicing of polygons (`slice`). | `geometry.hpp` |
| [`<nscad/transform2d.hpp>`](include/nscad/transform2d.hpp) | 2D affine transformation matrices (`Transform2D`). | `geometry.hpp`, `precision.hpp` |
| [`<nscad/spatial_index.hpp>`](include/nscad/spatial_index.hpp) | R-Tree spatial index for point/window/crossing queries (`SpatialIndex`). | `geometry.hpp` |
| [`<nscad/region.hpp>`](include/nscad/region.hpp) | Formal 2D region (outer boundary + holes, AutoCAD winding convention). | `geometry.hpp`, `precision.hpp` |
| [`<nscad/polygon_boolean.hpp>`](include/nscad/polygon_boolean.hpp) | Planar polygon clipping and well-formed Region boolean: Union, Intersection, Difference, Xor. | `geometry.hpp`, `region.hpp` |
| [`<nscad/simplify.hpp>`](include/nscad/simplify.hpp) | Douglas-Peucker polyline vertex reduction for LOD. | `geometry.hpp` |
| [`<nscad/attribute.hpp>`](include/nscad/attribute.hpp) | Block attribute definitions/values (`AttributeDef`, `AttributeValue`). | `geometry.hpp` |
| [`<nscad/semantic.hpp>`](include/nscad/semantic.hpp) | Opaque key/value extended-data records (`SemanticField`, `SemanticValue`). | - |
| [`<nscad/hatch.hpp>`](include/nscad/hatch.hpp) | Solid/pattern hatch boundary calculations (`HatchKernel`). | `geometry.hpp`, `limits.hpp`, `polygon_boolean.hpp` |
| [`<nscad/entities.hpp>`](include/nscad/entities.hpp) | Discriminated entity payload (`CadEntity`), `CadBlock`, `CadLayer`. | `geometry.hpp`, `limits.hpp`, `hatch.hpp`, `attribute.hpp`, `semantic.hpp` |
| [`<nscad/styles.hpp>`](include/nscad/styles.hpp) | Symbol tables: linetypes, text styles, dimension styles. | - |
| [`<nscad/dimensions.hpp>`](include/nscad/dimensions.hpp) | Aligned, radial, diameter, angular, and ordinate dimension geometry (`Dimension`). | `entities.hpp` |
| [`<nscad/leader.hpp>`](include/nscad/leader.hpp) | Leader arrow, landing, and note (`Leader::explode`). | `entities.hpp` |
| [`<nscad/mtext.hpp>`](include/nscad/mtext.hpp) | Multiline text wrap and line stack (`MText`). | `entities.hpp` |
| [`<nscad/grip.hpp>`](include/nscad/grip.hpp) | Entity grip points and stretch primitives. | `geometry.hpp`, `entities.hpp` |
| [`<nscad/snap_engine.hpp>`](include/nscad/snap_engine.hpp) | Object snap (`SnapEngine`) plus ortho, polar, grid, and tangent helpers. | `geometry.hpp`, `entities.hpp` |
| [`<nscad/selection.hpp>`](include/nscad/selection.hpp) | Selection sets and bulk atomic transformations (`SelectionSet`). | `geometry.hpp` |
| [`<nscad/transaction.hpp>`](include/nscad/transaction.hpp) | Inverse-delta journaling and single-step transaction guard. | `entities.hpp`, `styles.hpp`, `dimensions.hpp`, `constraint.hpp` |
| [`<nscad/undo_stack.hpp>`](include/nscad/undo_stack.hpp) | Bounded (100-deep and by `policy::MAX_UNDO_BYTES`, 256 MiB) multi-step Undo/Redo journal container. | `limits.hpp`, `transaction.hpp` |
| [`<nscad/constraint.hpp>`](include/nscad/constraint.hpp) | Closed-form 2D geometric constraint solver. | `geometry.hpp` |
| [`<nscad/persistence.hpp>`](include/nscad/persistence.hpp) | Native `.nscad` streaming JSON save/load with schema validation. | `database.hpp`, `limits.hpp` |
| [`<nscad/database.hpp>`](include/nscad/database.hpp) | `CadDatabase` - entity CRUD, draw order, spatial/undo/constraint orchestration. | `entities.hpp`, `geometry.hpp`, `limits.hpp`, `hatch.hpp`, `grip.hpp`, `selection.hpp`, `transform2d.hpp`, `styles.hpp`, `dimensions.hpp`, `transaction.hpp`, `undo_stack.hpp`, `constraint.hpp`, `spatial_index.hpp` |

Every header in this table is independently `#include`-able with no hidden ordering requirement - enforced at build time by the CMake `kernel_header_checks` target (which compiles each header in `KERNEL_HEADERS` in its own isolated translation unit under `-Werror`). Functional API smoke tests for the main public headers live in [`tests/test_includes.cpp`](tests/test_includes.cpp).

### 2.1 Source layout

Directories under `src/`:
- `src/block/`: block definitions, transforms, resolution, and attributes.
- `src/boolean/`: analytical 2D CSG polygon boolean operations.
- `src/constraint/`: closed-form 2D geometric constraint solver.
- `src/database/`: `CadDatabase` entity CRUD, validation, bounds, layers, and draw order.
- `src/dimension/`: aligned, radial, diameter, angular, and ordinate dimension geometry.
- `src/edit/`: entity offset, trim/extend, fillet/chamfer, and grip editing.
- `src/entity/`: document-free `CadEntity` bounding boxes.
- `src/format/`: `.nscad` JSON persistence and attribute serialization.
- `src/geometry/`: `Point2D`, `Bounds2D`, `Geometry`, and `Transform2D`.
- `src/hatch/`: hatch boundary loops and pattern/solid fill generation.
- `src/internal/`: private headers shared only across `src/` translation units.
- `src/math/`: deterministic fdlibm-derived trigonometry, inverse trigonometry, and `hypot`.
- `src/polygon/`: `Polygon2D` measurements, validation, offset, offset rings, slicing, `Region`, and simplification.
- `src/selection/`: selection sets and R-tree spatial index.
- `src/snap/`: object snap engine and intersection/tangent helpers.
- `src/tables/`: linetype, text style, and dimension style tables.
- `src/text/`: leader and multiline text layout.
- `src/undo/`: inverse-delta transactions and bounded undo/redo stack.

Algorithm files under `src/polygon/`, `src/boolean/`, and `src/edit/` (mirrored by `tests/`):
- `src/polygon/Polygon.cpp`: core `Polygon2D` measurements, winding, containment, and bounds.
- `src/polygon/PolygonValidate.cpp`: `Polygon2D` simplicity and validity checks.
- `src/polygon/PolygonOffset.cpp`: single-ring `Polygon2D` uniform and per-edge mitered offset.
- `src/polygon/OffsetRings.cpp`: multi-ring `Polygon2D` offset via one arrangement of the source and every strip.
- `src/polygon/OffsetRingsCheck.cpp`: exact/conservative output check for the `offset_rings` construction. `ACT-GEOMETRY-037` stays OPEN; exact predicates are not loosened here.
- `src/polygon/PolygonSlice.cpp`: `Polygon2D` half-plane slicing by an infinite line.
- `src/polygon/Region.cpp`: `Region` (outer boundary + holes) geometry helpers.
- `src/polygon/Simplify.cpp`: iterative Douglas-Peucker polyline vertex reduction.
- `src/geometry/Ellipse.cpp`: ellipse point, box, closest point, tessellation, and line hits.
- `src/geometry/EllipseIntersect.cpp`: circle/arc/ellipse intersections and the degree-4 root solver.
- `src/geometry/SegmentSweep.cpp`: shared 1D x-sweep and y-interval candidate pairs.
- `src/boolean/ArrangementGraph.cpp`: clustering, snap, crossings, and graph build of the shared N-ring arrangement.
- `src/boolean/ArrangementWinding.cpp`: winding, ray classification, and boolean boundary selection.
- `src/boolean/ArrangementTrace.cpp`: tracing, thin-part cuts, loop nesting, and the two-ring boolean loops.
- `src/boolean/HoleValidation.cpp`: one owner of hole and well-formed `Region` checks.
- `src/boolean/PolygonBoolean.cpp`: analytical 2D CSG operations (Union, Intersection, Difference, Xor).
- `src/edit/EditTrim.cpp`: trim operations on Line, Polyline, Arc, Circle, and Ellipse entities.
- `src/edit/EditExtend.cpp`: extend a Line or open Polyline endpoint to the nearest cutter intersection.
- `src/edit/EditOffset.cpp`: entity offset operations for Line, Polyline, Arc, and Circle.
- `src/edit/EditFillet.cpp`: fillet and chamfer operations on two intersecting Line entities.
- `src/edit/Grip.cpp`: entity grip points and stretch primitives.

---

## 3. Integration Guide

Downstream projects should never vendor the kernel's source tree. Consume it through one of the following three paths.

### Method 1 - Prebuilt Universal SDK (`kernel-dist/`)

`./build.sh Release` (macOS/Linux) and `build.bat Release` (Windows) write the package beside this repository, in `kernel-dist/`. They do not create a `dist/` folder inside the source tree.

```
kernel-dist/
|-- include/
|   |-- kernel.h
|   `-- nscad/            # modular nscad/ headers plus generated version.hpp
`-- lib/
    |-- libnscad_kernel.a             # host archive used by find_package (macOS or Linux)
    |-- macos/libnscad_kernel.a     # produced by ./build.sh on macOS
    |-- linux/libnscad_kernel.a     # produced by ./build.sh on Linux; the folder stays empty until then
    |-- wasm/libnscad_kernel.a      # web archive, produced by ./build.sh when emsdk is installed
    `-- windows/nscad_kernel.lib    # produced by build.bat / build.ps1 on Windows; the folder stays empty until then
```

> **Platform note:** a single invocation of `build.sh` only fills the libraries for the host it runs on, plus `lib/wasm/libnscad_kernel.a` when emsdk is installed. `lib/linux/` and `lib/windows/` are created and left empty on a machine that cannot build them. `nscad_kernel.lib` comes from a Windows build (`build.bat` / `build.ps1`).

Link against it directly. For the web build, `${PLATFORM}` is `wasm`.

```cmake
target_include_directories(your_app PRIVATE /path/to/kernel-dist/include)
target_link_libraries(your_app PRIVATE /path/to/kernel-dist/lib/${PLATFORM}/libnscad_kernel.a)
```

### Method 2 - Modern CMake `find_package`

After `cmake --install`, the kernel exports a proper CMake package:

```cmake
find_package(nscadKernel 1.0 REQUIRED)
target_link_libraries(your_app PRIVATE nscad::kernel)
```

### Method 3 - `add_subdirectory` / `FetchContent`

For monorepo or vendored-source consumption:

```cmake
add_subdirectory(path/to/kernel)
target_link_libraries(your_app PRIVATE nscad::kernel)
```

```cmake
include(FetchContent)
FetchContent_Declare(nscadKernel
    GIT_REPOSITORY <kernel-repo-url>
    GIT_TAG <kernel-revision>
)
FetchContent_MakeAvailable(nscadKernel)
target_link_libraries(your_app PRIVATE nscad::kernel)
```

### Required Compiler Flags

The kernel is built with exceptions and RTTI disabled; consumers calling into it should match these settings (or at minimum not rely on the kernel throwing/using `dynamic_cast`):

| Toolchain | Flags |
|---|---|
| Clang / GCC | `-std=c++20 -fno-exceptions -fno-rtti` |
| MSVC | `/std:c++20 /EHs-c- /GR- /utf-8 /DNOMINMAX` |
| Emscripten | same as Clang, `emcc` via emsdk |

---

## 4. Comprehensive API Handbook

Every example below is a real, compiling call against the current API - cross-checked against the unit test suite under `tests/`, not hand-waved pseudocode.

### 4.1 CadDatabase & Layer Management

```cpp
#include <kernel.h>
using namespace nscad::kernel;

CadDatabase db;

// Layers default to "0"; add a custom one (name, color, lineweight, linetype, visible, locked)
db.add_layer(CadLayer{"OUTLINE", 0xFF0000, 0.50, "CONTINUOUS", true, false});
db.set_layer_locked("OUTLINE", true);

const CadLayer* layer = db.get_layer("OUTLINE");
if (layer && layer->is_selectable()) {
    // visible && !frozen && !locked
}
```

### 4.2 Geometric Primitives

```cpp
uint64_t line_id   = db.add_line({0.0, 0.0}, {30.0, 0.0}, "OUTLINE");
uint64_t circle_id = db.add_circle({15.0, 10.0}, 2.5, "0");
uint64_t arc_id    = db.add_arc({0.0, 0.0}, 5.0, 0.0, PI, "0");     // half circle, angles in RADIANS
uint64_t ellipse_id = db.add_ellipse({15.0, 10.0}, {4.0, 0.0}, 0.5); // full ellipse (major axis, axis ratio)

uint64_t text_id = db.add_text({15.0, 10.0}, "LABEL", 0.5, 0.0,
                                TextHAlign::Center, TextVAlign::Middle, "0");

// Multiline text. width is the wrap box in drawing units; 0 wraps only on
// newline characters. height <= 0 stores the 0.60 drawing-unit fallback.
// Lines stack one height apart. explode() returns one single-line text per line.
uint64_t mtext_id = db.add_mtext({0.0, 10.0}, "AAAA BBBB CCCC", 1.0, 6.0);

// Leader: arrow tip, elbows, landing end. arrow_size <= 0 stores 0.20.
// text_height <= 0 stores 0.60. The note sits on the landing.
uint64_t leader_id = db.add_leader({{0.0, 0.0}, {10.0, 0.0}, {14.0, 0.0}}, "NOTE");

// Bulge polyline: DXF-style per-segment bulge (tan(included-angle / 4));
// bulge = 1.0 is an exact 180-degree CCW semicircular segment. bulges is
// empty or holds one value per point; the last one is used only when closed.
std::vector<Point2D> pts    = {{0.0, 0.0}, {10.0, 0.0}};
std::vector<double>  bulges = {1.0, 0.0};
uint64_t poly_id = db.add_polyline(pts, bulges, /*closed=*/false, "0");

// All add_* functions return 0 on failure - check db.last_error() for the reason.
if (line_id == 0) {
    std::string reason = db.last_error_message();
}
```

### 4.3 Computational Geometry: Boolean Ops & Regions with Holes

```cpp
#include <nscad/polygon_boolean.hpp>
#include <nscad/region.hpp>
using namespace nscad::kernel;

std::vector<Point2D> subject = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
std::vector<Point2D> clip    = {{5.0, 0.0}, {15.0, 0.0}, {15.0, 10.0}, {5.0, 10.0}};

PolyBoolResult result = polygon_boolean(subject, clip, PolygonBoolOp::Union);
// result.polygons: 0..N disjoint output loops (plain point lists)
// result.shapes:   same result as formal Region objects (outer + holes)

// A Region: one outer boundary (CCW) plus 0..N interior holes (CW).
Region donut;
donut.outer = Polygon2D{{0,0}, {10,0}, {10,10}, {0,10}};              // CCW
donut.holes.push_back(Polygon2D{{3,3}, {3,7}, {7,7}, {7,3}});          // CW hole

double material_area = donut.area();                 // outer area minus hole area
bool inside = is_point_inside(donut, Point2D{1.0, 1.0});
```

#### Math contract

`polygon_boolean` has no separate collinearity rule, and no coincidence decision uses an edge's infinite supporting line. Two edges overlap along the part between the nodes that are coincident with both of them (see the predicate below). Two edges cross at a new node only when the crossing parameters are strictly inside (0, 1) on both edges and the rebuilt point is coincident with both finite segments; parallel edges (zero cross product) have no crossing. The result is the exact boolean of the stored doubles under those `GEOMETRIC_EPS` decisions. It is not bitwise translation-invariant: input coordinates are rounded on storage, so the location of a crossing between near-parallel edges may differ by up to about `ULP(|coordinate|) / sin(theta)`.

Polygon boolean: every decision about a point and an edge uses one predicate, `coincident(p, a, b)`: the Euclidean distance from the point to the finite segment is at most `GEOMETRIC_EPS`, compared as `length_sq <= eps*eps` (closed). A vertex is that test on a zero-length segment. The nearest point of a segment to a point past its end is that end as stored, so a point more than `GEOMETRIC_EPS` past an end is not on the segment, however long the edge is, and "on the segment past its end" is the same test as "on that end vertex". Coincident vertices are one node without chaining: the vertices of both operands are visited in decreasing lexicographic order of their coordinates (for Difference, subject vertices first), and each joins the nearest earlier representative within `GEOMETRIC_EPS` or becomes one. A vertex of one operand only that is coincident with an edge of the other operand moves to its nearest point on that edge only when the move keeps every vertex of its node within `GEOMETRIC_EPS` of its input position; nodes that then coincide are merged under the same condition, otherwise the move is undone. Proven bound for one boolean: every input vertex ends within `GEOMETRIC_EPS` of its input position (as `coincident` decides it), and every boundary piece of the result lies within `2*GEOMETRIC_EPS` of the input edge it came from (its end nodes are within `GEOMETRIC_EPS` of the edge's input ends, its members within `GEOMETRIC_EPS` of the edge between them). The bound is per call; a chain of booleans can add it up. Nodes are numbered in lexicographic order and crossings are computed from a canonical order of the four ends, so the result does not depend on where a ring starts, its direction, or (Union, Intersection, Xor) which operand is the subject. A proper crossing is a new node unless it is coincident with an existing node (an end of either crossing edge first, else the nearest node); crossings that are coincident with each other are one node. So no two nodes are coincident and every edge member lies strictly between the edge's ends. Every edge is cut at the nodes coincident with it, so both operands share each meeting point exactly, and output vertices are those stored nodes. A node the result passes once between two boundary segments on one common input edge is not an output vertex. Each operand covers the faces where its winding number is not 0; the winding number of one side of a segment is a signed ray count across the operand's pieces, and the other side differs by the operand's net direction on the segment. Routing edges through nodes within `GEOMETRIC_EPS` can fold a ring over itself in a sliver (winding 2 or -1); the winding rule keeps the result one labelling of the faces. A face of the complement no wider than `GEOMETRIC_EPS` is closed (two shapes `GEOMETRIC_EPS` apart are one region). A part of a result loop that hangs on a chord of at most `2*GEOMETRIC_EPS` between two of its nodes and is itself no wider than that, while the rest of the loop is wider, is a needle and is cut off at the chord, as a loop no wider than `2*GEOMETRIC_EPS` is dropped; a thin slot of the complement is not filled. The bow-tie guard uses the same predicate: an endpoint coincident with another edge of the ring is a touch, not a crossing, and two edges cross only when each separates the ends of the other and the meeting point of their lines is coincident with both (`Polygon2D::is_simple` uses the same crossing rule).

### 4.4 Dimensioning Engine

The high-level, fully wired workflow creates `Dimension` entities directly on the database:

```cpp
#include <nscad/dimensions.hpp>
using namespace nscad::kernel;

// The unit suffix and the text height come from the caller. An empty suffix
// stays empty. text_height 0.60 is a drawing-unit fallback, not a metre.
DimStyle style;
style.name = "STANDARD";
style.unit_suffix = " m";
style.text_height = 0.60;

// Single linear dimension, offset 1.5 units from the measured segment.
uint64_t dim_id = Dimension::measure_segment(db, {0.0, 0.0}, {15.0, 0.0}, 1.5, style);

// Diameter along the chord. The text is prefixed with the diameter sign
// (U+00D8). That prefix is dimension notation and is separate from unit_suffix.
uint64_t dia_id = Dimension::measure_diameter(db, {0.0, 0.0}, {10.0, 0.0}, style);

// Ordinate. The text is the feature coordinate measured from the datum.
uint64_t ord_id = Dimension::measure_ordinate(db, {100.0, 200.0}, {130.0, 250.0},
                                               {150.0, 280.0}, OrdinateAxis::X, style);

// Continuous dimension chain across an ordered list of points -
// produces N-1 Dimension entities, one per adjacent pair.
std::vector<Point2D> chain_pts = {{0.0, 0.0}, {10.0, 0.0}, {30.0, 0.0}};
std::vector<uint64_t> ids = Dimension::measure_chain(db, chain_pts, /*offset=*/1.5, style);
```

`Dimension::explode` is the graphic source for an aligned, radial, diameter, or ordinate entity. Radial text keeps the `R` prefix. Angular geometry is available from `calculate_angular`; an entity stored as `DimensionType::Angular` still draws through the aligned picture, because the record holds two points rather than an apex and two rays. A named style is written into the style table when `measure_segment` (and the other measure helpers) receive a non-empty `style.name`. `add_dimension` stores the record and does not compute the offset or the text.

A hatch whose pattern name is missing from the pattern table produces an empty fill and sets `UnknownPattern`. A known pattern with no lines is treated as solid.

### 4.5 Blocks, Insert & Attributes (ATTDEF / ATTRIB)

```cpp
using namespace nscad::kernel;

// Define a block with one ATTDEF template ("MARK_NO").
CadBlock mark_block;
mark_block.name = "MARK_001";
AttributeDef def{"MARK_NO", "Mark Number", "000", /*flags=*/0};
def.text_height = 0.20;                  // 0 = not given -> default 2.5
def.text_halign = TextHAlign::Center;    // anchor text_point at the glyph center
def.text_valign = TextVAlign::Middle;
uint64_t attr_def_id = mark_block.add_attribute_def(def);
db.add_block(std::move(mark_block));

// Insert the block and attach an ATTRIB instance value.
uint64_t insert_id = db.add_insert("MARK_001", {5.0, 5.0});
CadEntity insert = *db.get_entity(insert_id);   // edit a copy

AttributeValue value;
value.tag_def_id = attr_def_id;
value.value      = "101";
value.text_point = {1.0, 2.0};   // block-local position (definition metrics apply)
insert.attribute_values.push_back(value);
db.update_entity(insert);        // validated, layer-lock checked, undoable

// Resolve nested block geometry (including rendered attribute text) to world space.
std::vector<CadEntity> world_entities = db.explode_insert(insert);
```

### 4.6 Object Snap (SnapEngine) & Grip Points

`SnapEngine` supports `Endpoint`, `Midpoint`, `Center`, `Intersection`, `Perpendicular`, `Nearest`, and `Grip`. `SNAP_ALL` is those object snaps except `Grip` (`0x3F`). `Tangent` is a separate flag (`SNAP_TANGENT`) and is honored on circles and arcs.

```cpp
#include <nscad/snap_engine.hpp>
using namespace nscad::kernel;

SnapEngine engine(SNAP_ENDPOINT | SNAP_MIDPOINT | SNAP_CENTER, /*tolerance=*/10.0);

// Convenience overload: queries the database's spatial index around the cursor.
SnapResult res = engine.snap(Point2D{51.0, 1.0}, db);
if (res.snapped) {
    // res.point, res.mode, res.entity_id, res.distance
}
```

Grip points support interactive stretching without leaving the kernel:

```cpp
#include <nscad/grip.hpp>

std::vector<GripPoint> grips = grip_points(db, line_id);
StretchResult sr = db.stretch_grip(line_id, grips.front(), Point2D{5.0, 5.0});
```

Drafting aids take their step from the caller. Angles are radians.

```cpp
Point2D ortho = snap_ortho(base, cursor);                 // nearer axis; a tie stays horizontal
Point2D polar = snap_polar(base, cursor, PI / 12.0);      // 15 degree increment, distance kept
Point2D grid  = snap_grid(cursor, 1.0, Point2D{0.5, 0.5});
SnapResult tan = snap_tangent(from, cursor, *db.get_entity(circle_id), 0.5);
```

A non-positive polar increment or grid spacing leaves the cursor where it is. `snap_tangent` returns a point on the circle or arc. A point inside the circle is left unsnapped.

### 4.7 Selection and Editing

#### Layer Lock and Validation Policy
A locked layer (`layer.locked == true`) protects entities from modification across all operations:
- **Creation**: Adding entities to locked layers is rejected (`add_*` or `add_entity` returns `0` and sets `KernelError::LayerLocked`).
- **Deletion**: Removing entities on locked layers is rejected (`remove_entity` returns `false` and sets `KernelError::LayerLocked`).
- **Transformation & Editing**: `update_entity`, `move_entity`, `move_selection`, `copy_selection`, and `transform_selection` fail if any affected entity resides on a locked layer (`KernelError::LayerLocked`).
- **Unified Validation**: Unknown layers (`!has_layer(layer)`) are rejected with `KernelError::UnknownLayer` across all entry paths. Degenerate lines (`start_pt == end_pt`) are rejected with `KernelError::DegenerateLine`.

`copy_selection` and `transform_selection` each open one undo entry when the caller is not already inside a transaction. A locked layer or a coordinate outside `MAX_COORDINATE` aborts the whole operation. Inserts stay inserts: the insert point, rotation, and scale change, and the block is not exploded. An associative hatch whose boundary entities are all selected rebuilds its loops; otherwise the baked loops are transformed.

```cpp
db.set_selection(sel);
std::size_t copies = db.copy_selection({10.0, 0.0});   // sources stay selected
std::size_t moved  = db.transform_selection(Transform2D::rotation(PI / 2.0));
```

Offset, trim, extend, fillet, and chamfer also own one undo entry. Offset accepts a line, polyline, arc, or circle. A positive line offset lies to the left of the direction of travel; a positive offset of a closed polyline follows the same left-of-travel rule. A closed polyline that separates returns one id per ring and keeps the source. Clearance contract for the rings of a separating closed offset (`Polygon2D::offset_rings` when `offset()` is empty): every ring is at least `|d| - GEOMETRIC_EPS` from the source, so it may come closer than `|d|` by at most `GEOMETRIC_EPS` (1e-6), the kernel equality tolerance; a single ring that `offset()` returns keeps its own clearance rule. The multi-ring construction is one arrangement of the source and every strip and corner piece. Every list it builds is checked against the original source, exactly or with a provably conservative bound (simple rings, clearance at least `|d| - GEOMETRIC_EPS`, offset side, disjoint interiors), and a list that fails is not returned: the offset fails with `DegeneratePolyline` and no rings are written. One undo removes those rings together. Trim accepts a line, an arc, or a polyline. Extend accepts a line or an open polyline. Fillet and chamfer take two lines and return the new arc or chamfer line.

```cpp
std::vector<uint64_t> parallel = db.offset_entity(line_id, 1.0);
bool trimmed = db.trim_entity(line_id, {cutter_id}, pick);
bool extended = db.extend_entity(line_id, {cutter_id}, pick);
uint64_t fillet = db.fillet_lines(line_a, line_b, 1.0);
uint64_t chamfer = db.chamfer_lines(line_a, line_b, 0.5, 0.5);
```

### 4.8 Transactions & Multi-Step Undo/Redo

```cpp
db.begin_transaction();
uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
db.move_entity(id, {5.0, 0.0});
db.commit_transaction();          // journals one undo-able transaction

db.undo();                        // reverts the whole transaction atomically
bool ok = db.undo();              // false: nothing left to undo -> check db.last_error()
db.redo();                        // re-applies it

// undo()/redo() return false both when the journal is empty (last_error()
// is HistoryEmpty) AND when the step is refused, e.g. LayerLocked when it would
// change an entity on a locked layer. A refused step changes nothing and
// stays in the journal - always check last_error() to tell them apart.
```

`TransactionGuard` provides RAII rollback-on-scope-exit for single-step edits:

```cpp
{
    TransactionGuard guard(db);
    db.add_circle({0.0, 0.0}, 5.0);
    guard.commit();   // omit this line and the guard rolls back on destruction
}
```

A guard ends only what it opened. Built while a transaction is
already open, it opens a savepoint inside it instead: `commit()` keeps its
work in the outer transaction (journalled, or rolled back, with it), and
`rollback()` or leaving the scope without `commit()` reverts only the work
done since the savepoint. The outer transaction stays open either way, so a
helper may use its own guard without touching the caller's edits:

```cpp
db.begin_transaction();
db.add_line({0.0, 0.0}, {10.0, 0.0});    // the caller's line
{
    TransactionGuard guard(db);          // nested: a savepoint
    db.add_circle({5.0, 0.0}, 1.0);
}                                        // reverts only the circle
db.commit_transaction();                 // the line is one undo step
```

`begin_transaction()` itself still refuses nesting (`NestedTransaction`).

### 4.9 Persistence (.nscad / JSON)

```cpp
#include <nscad/persistence.hpp>
using namespace nscad::kernel;

// File-based
PersistenceResult saved = save_database(db, "drawing.nscad");
if (!saved) { /* saved.error, saved.message */ }

CadDatabase loaded;
PersistenceResult res = load_database(loaded, "drawing.nscad");

// In-memory (e.g. for network transport)
std::string json = db.serialize();
CadDatabase copy;
bool ok = copy.deserialize(json);
```

The on-disk schema version (`NSCAD_FORMAT_VERSION`, currently `"0.11.0"`) is deliberately decoupled from the kernel's own `NSCAD_KERNEL_VERSION` (`"1.1.0"`). The file format only changes when the schema itself changes, not on every kernel release. The writer always writes the current format version. The reader accepts exactly the versions in `NSCAD_FORMAT_VERSIONS_ACCEPTED` (`"0.11.0"`, `"0.10.0"`, `"0.9.0"`, `"0.8.0"`, `"0.7.0"`, `"0.6.0"`); any other version is a `VersionMismatch` (no silent best-effort loading of unknown schemas).

A dimension stores `dim_style_name`, `text_height`, `rotation_rad`, and `unit_suffix` (a missing suffix loads as `""`). An ordinate record also stores `ordinate_axis` and `ordinate_datum`; other dimension kinds omit those keys. Leader records store the path, optional extra tips, the note, the arrow size, and the text height. MText records store the string, the wrap width, the height, the rotation, and the alignment. Entity type strings include `"Leader"` / `"9"` and `"MText"` / `"10"`. The 0.8.0 writer always writes a `"constraints"` key; a file older than 0.8.0 has no constraints.

Format 0.9.0 writes a `"fields"` record (the semantic fields) on every entity and every block. A 0.6.0, 0.7.0 or 0.8.0 file has no such key, and the key in it is refused.

Format 0.10.0 writes `next_attribute_def_id` on every block: the attribute-definition high-water, the id the next attribute definition in that block will get. An older file (0.6.0, 0.7.0, 0.8.0 or 0.9.0) has no such key and the key in it is refused; the reader derives the high-water there as one past the highest attribute definition id stored in that block. In a 0.10.0 or 0.11.0 file the key is required: a value below that derived floor, a missing key, a value that is not an integer, or a value above 2^53 is `CorruptBlock`.

Format 0.11.0 writes optional hatch `"curve_loops"` (`outer`, `outer_bulges`, `holes`, `hole_bulges`) when a boundary has an arc. A straight hatch omits the key. A 0.10.0 or older file has no such key, and the key in it is refused. `boundary_loops` stays the tessellated view.

---

## 5. Memory & Lifetime Contracts

- **ID-stable, pointer-unstable access.** `CadDatabase::get_entity(id)` returns a raw, non-owning `const` pointer into the database's internal `std::vector<CadEntity>`. Entity **IDs** are stable for the entity's lifetime, but the **pointer** is only valid until the next mutating call on the database (any `add_*`, `remove_entity`, `undo`, `redo`, etc., may reallocate or reorder the backing storage). Re-fetch by ID after any mutation; never cache the raw pointer across one. To change a stored entity, edit a copy and pass it to `update_entity()` (validated, layer-lock checked, undoable); there is no public mutable entity pointer.
- **R-Tree is rebuild-on-mutation, not incremental.** `CadDatabase` marks its spatial index dirty on every structural mutation and performs a full `clear()` + re-`insert()` of every entity lazily, the next time a spatial query (`query_point`/`query_window`/`query_crossing`) is made. This is correct and simple but O(N log N) per rebuild; a truly incremental R-tree update is not implemented.
- **Single-threaded by design.** `CadDatabase` and `CadBlock` maintain internal mutable caches (bounds, spatial index, layer index) with no synchronization. Concurrent access from multiple threads - even read-only access interleaved with a writer - requires external locking. The kernel does not claim or provide thread safety.
- **No exceptions on the hot path.** Built with `-fno-exceptions`/`-EHs-c-` by default; fallible operations return a sentinel (`0` for entity ids, `false` for boolean operations) and set `last_error()`. The kernel never throws.
- **Allocation failure is fatal.** There is no out-of-memory error code. In the default WASM build the runtime aborts. A native host must make a failed allocation terminate, for example with `std::set_new_handler([] { std::abort(); })` before it uses the kernel. If a host lets `std::bad_alloc` unwind through a kernel call and catches it, the objects that call touched are in an unspecified state (a partly applied edit, undo or rollback, an open transaction, a used-up id) and may only be destroyed. `noexcept` does not mean allocation-free: `undo()`, `redo()`, `commit_transaction()`, `rollback_transaction()`, `clear()`, `compute_hatch_fill()` and `polygon_boolean()` allocate. The full policy is in `database.hpp` ("Allocation Failure Policy").

---

## 6. Build, Test & Quality Gates

### Windows (MSVC)

```powershell
.\build.ps1 -Config Release
```
```cmd
build.bat Release
```
```cmd
cmake -B build/Release -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release
ctest --test-dir build/Release --output-on-failure
```

### macOS & Linux

```bash
./build.sh Release
```
```bash
cmake -B build/Release -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release
ctest --test-dir build/Release --output-on-failure
```

### WebAssembly (Emscripten)

`./build.sh Release` also builds a `wasm32` static library with Emscripten when `EMSDK_PATH` (default `~/emsdk`) points at an emsdk installation. The archive is copied to `kernel-dist/lib/wasm/libnscad_kernel.a`. If emsdk is absent, that step is skipped and `kernel-dist/lib/wasm/` stays empty. `kernel-dist/lib/linux/` and `kernel-dist/lib/windows/` stay empty on a host that did not build them.

### Test Suite

`NSCAD_BUILD_TESTS` defaults to ON. After a Release configure and build, run the main suite, the allocation-failure probe, and the CMake-registered tests:

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kernel_tests
./build/kernel_alloc_probe_tests
ctest --test-dir build --output-on-failure
```

The default `ctest` run includes `kernel_tests`, `kernel_alloc_probe_tests`, and the tolerance-literal gates. It does not include the opt-in UB characterization binary (`kernel_ub_characterization`, enabled with `-DNSCAD_BUILD_UB_CHARACTERIZATION=ON`) or the fuzz and consumer-probe targets (those CMake options default to OFF).

### Sanitizers (ASan / UBSan)

```bash
cmake -B build/asan -S . -DNSCAD_ENABLE_SANITIZERS=ON
cmake --build build/asan
./build/asan/kernel_tests
```

Additional verification builds are available through CMake options: `-DNSCAD_BUILD_CONSUMER_PROBE=ON` (downstream consumer probe), `-DNSCAD_BUILD_FUZZ=ON` (fixed-seed fuzz tools), `-DNSCAD_BUILD_LIBFUZZER=ON` (libFuzzer JSON target, clang only), and `-DNSCAD_ENABLE_COVERAGE=ON` (coverage instrumentation). Static analysis uses the repository `.clang-tidy`.

---

## 7. Version History & License

### Version History

See [CHANGELOG.md](CHANGELOG.md) for the release history. Version 1.0.0 is the first public release and declares the API surface stable (Semantic Versioning: breaking changes will bump the major version). Version 1.1.0 adds the deterministic math module (same results on every platform).

### License

Copyright (c) 2026 Neural Spaces. All rights reserved.
This software and its source code are proprietary and confidential to Neural Spaces.
Licensed strictly in accordance with the accompanying [`LICENSE`](LICENSE) agreement.
