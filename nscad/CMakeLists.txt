cmake_minimum_required(VERSION 3.20)

project(NSCADKernel
    VERSION 1.1.0
    DESCRIPTION "NSCAD 2D CAD Geometric Kernel"
    LANGUAGES CXX
)

# Standard C++20 requirement
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Single source of truth for the kernel version: the
# project VERSION above. The public version macros are generated into the
# build tree (include/nscad/version.hpp); geometry.hpp includes that header,
# so no version is ever hand-mirrored in two places again.
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/include/nscad/version.hpp
    @ONLY
)

# Export compile commands for language servers (clangd, etc.)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# Permanent strict warning set.
#
# The kernel, the tests and the fuzz tools are built with a hard warning
# policy: every warning below is promoted to an error (-Werror). The flags
# are probed with check_cxx_compiler_flag instead of being hard-coded per
# compiler, so a GCC build never fails on a Clang-only option such as
# -Wcomma, -Wshorten-64-to-32 or -Wextra-semi. Flags the active compiler
# does not understand are silently skipped (and therefore not enforced).
#
# MSVC is not covered by this list: it uses its own spelling (/W4 /WX
# /permissive-), set per target below, and is built in CI (windows-msvc).
# ==============================================================================
include(CheckCXXCompilerFlag)

# Base warning set shared by the kernel, the tests and the
# fuzz targets. This is the single source of truth for the non-MSVC warning
# policy, so no target can drift away from the others. MSVC uses its own
# spelling (/W4 /WX) and is not covered by this list.
set(NSCAD_BASE_STRICT_WARNING_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wfloat-equal
    -Werror
)

# Warning options understood by every compiler we support (GCC and Clang).
set(NSCAD_COMMON_STRICT_WARNING_FLAGS
    -Wdouble-promotion
    -Wold-style-cast
    -Wnull-dereference
    -Wcast-align
    -Wimplicit-fallthrough
    -Wunreachable-code
)

# Warning options that only exist in Clang (AppleClang included).
set(NSCAD_CLANG_ONLY_STRICT_WARNING_FLAGS
    -Wextra-semi
    -Wcomma
    -Wshorten-64-to-32
)

# Probes a single warning option and reports whether the active compiler
# accepts it. The compile check is done as a static library so cross
# toolchains (WASI-SDK, Emscripten) never need a working linker here.
function(nscad_probe_warning_flag flag out_var)
    string(REGEX REPLACE "^-+" "" _flag_id "${flag}")
    string(TOUPPER "${_flag_id}" _flag_id)
    string(REGEX REPLACE "[^A-Z0-9]" "_" _flag_id "${_flag_id}")
    set(_cache_name "NSCAD_HAVE_${_flag_id}")
    set(_saved_try_compile_target_type "${CMAKE_TRY_COMPILE_TARGET_TYPE}")
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    check_cxx_compiler_flag("${flag}" ${_cache_name})
    set(CMAKE_TRY_COMPILE_TARGET_TYPE "${_saved_try_compile_target_type}")
    if(${_cache_name})
        set(${out_var} "${flag}" PARENT_SCOPE)
    else()
        set(${out_var} "" PARENT_SCOPE)
    endif()
endfunction()

set(NSCAD_STRICT_WARNING_FLAGS "")
foreach(_flag IN LISTS NSCAD_COMMON_STRICT_WARNING_FLAGS)
    nscad_probe_warning_flag("${_flag}" _supported_flag)
    if(NOT _supported_flag STREQUAL "")
        list(APPEND NSCAD_STRICT_WARNING_FLAGS "${_supported_flag}")
    endif()
endforeach()

# The Clang-only options are probed only on a Clang compiler (AppleClang
# matches "Clang" as well) and additionally pass the check_cxx_compiler_flag
# probe, so a GCC build can never receive an option it does not know.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    foreach(_flag IN LISTS NSCAD_CLANG_ONLY_STRICT_WARNING_FLAGS)
        nscad_probe_warning_flag("${_flag}" _supported_flag)
        if(NOT _supported_flag STREQUAL "")
            list(APPEND NSCAD_STRICT_WARNING_FLAGS "${_supported_flag}")
        endif()
    endforeach()
endif()

message(STATUS "NSCAD strict warning set: ${NSCAD_STRICT_WARNING_FLAGS}")

# Applies the probed strict warning set to a target. Callers must add
# -Werror themselves so the MSVC branch stays untouched.
function(nscad_apply_strict_warnings target)
    if(NSCAD_STRICT_WARNING_FLAGS)
        target_compile_options(${target} PRIVATE ${NSCAD_STRICT_WARNING_FLAGS})
    endif()
endfunction()

# Options
option(NSCAD_BUILD_TESTS "Build NSCAD Kernel unit tests" ON)
option(NSCAD_BUILD_UB_CHARACTERIZATION "Build the opt-in UB characterization suite (deliberate UB/memory-error cases; NOT part of the default ctest run)" OFF)
option(NSCAD_ENABLE_EXCEPTIONS "Enable C++ exceptions" OFF)
option(NSCAD_ENABLE_RTTI "Enable C++ RTTI" OFF)
option(NSCAD_ENABLE_SANITIZERS "Enable Address and Undefined Behavior Sanitizers" OFF)
option(NSCAD_ENABLE_COVERAGE "Enable code coverage instrumentation (gcov/clang)" OFF)
option(NSCAD_BUILD_CONSUMER_PROBE "Build the downstream consumer probe executable (verifies sanitizer runtimes reach consumers)" OFF)
option(NSCAD_ENABLE_STDLIB_HARDENING "Enable libc++/libstdc++ hardening assertions (test builds)" OFF)

# CMake's MSVC defaults put /EHsc and /GR in CMAKE_CXX_FLAGS. When
# exceptions or RTTI are disabled, the per-target /EHs-c- and /GR- then
# override them and MSVC warns D9025. Remove the defaults at the source.
if(MSVC)
    if(NOT NSCAD_ENABLE_EXCEPTIONS)
        string(REGEX REPLACE "/EH[a-z]*" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    endif()
    if(NOT NSCAD_ENABLE_RTTI)
        string(REGEX REPLACE "/GR( |$)" " " CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    endif()
endif()

# Sanitizer options are target-scoped on `kernel` and `kernel_tests` below
# so they never leak into downstream consumers.

# ==============================================================================
# Standard library hardening mode for test builds.
#
# With this option ON the standard library's own precondition checks are
# compiled in, so an out-of-range container access aborts instead of silently
# corrupting memory:
#   libc++    : _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG
#   libstdc++ : _GLIBCXX_ASSERTIONS
#
# The library in use is DETECTED with a compile probe (never guessed from the
# operating system), because the same OS can be built against either one.
# The detection results are the single source of truth for the definition
# list below, and nscad_apply_stdlib_hardening() is the single place where
# that list is attached to a target, so no target can drift away from the
# others.
# ==============================================================================
include(CheckCXXSourceCompiles)

set(NSCAD_STDLIB_HARDENING_DEFINITIONS "")

if(NSCAD_ENABLE_STDLIB_HARDENING)
    if(MSVC)
        # MSVC has no libc++/libstdc++ hardening macro equivalent; there is
        # nothing to turn on there.
        message(STATUS
            "NSCAD stdlib hardening: skipped on MSVC (no libc++/libstdc++ hardening macros).")
    else()
        # The probes only need to compile a translation unit, so no working
        # linker is required (same trick as the warning-flag probes above).
        set(_saved_try_compile_target_type "${CMAKE_TRY_COMPILE_TARGET_TYPE}")
        set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

        # libc++ exposes _LIBCPP_VERSION from <version>.
        check_cxx_source_compiles("
#include <version>
#if defined(_LIBCPP_VERSION)
int main() { return 0; }
#else
#error not libc++
#endif
" NSCAD_STDLIB_IS_LIBCXX)

        # libstdc++ exposes __GLIBCXX__ from <version>.
        check_cxx_source_compiles("
#include <version>
#if defined(__GLIBCXX__)
int main() { return 0; }
#else
#error not libstdc++
#endif
" NSCAD_STDLIB_IS_LIBSTDCXX)

        unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
        set(CMAKE_TRY_COMPILE_TARGET_TYPE "${_saved_try_compile_target_type}")

        if(NSCAD_STDLIB_IS_LIBCXX)
            set(_nscad_stdlib_name "libc++")
            set(_nscad_stdlib_definitions "_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG")
        elseif(NSCAD_STDLIB_IS_LIBSTDCXX)
            set(_nscad_stdlib_name "libstdc++")
            set(_nscad_stdlib_definitions "_GLIBCXX_ASSERTIONS")
        else()
            set(_nscad_stdlib_name "unknown")
            set(_nscad_stdlib_definitions "")
            message(WARNING
                "NSCAD_ENABLE_STDLIB_HARDENING is ON but neither libc++ "
                "(_LIBCPP_VERSION) nor libstdc++ (__GLIBCXX__) was detected; "
                "no hardening definitions are applied.")
        endif()

        # Verify that the detected definition is actually accepted by the
        # active standard library before it is used.
        if(NOT _nscad_stdlib_definitions STREQUAL "")
            # NOTE: try_compile passes COMPILE_DEFINITIONS verbatim to the
            # compiler, so each entry needs its own -D prefix.
            set(CMAKE_REQUIRED_DEFINITIONS "-D${_nscad_stdlib_definitions}")
            check_cxx_source_compiles("
#include <vector>
int main() { std::vector<int> v; return v.empty() ? 0 : 1; }
" NSCAD_STDLIB_HARDENING_USABLE)
            unset(CMAKE_REQUIRED_DEFINITIONS)
            if(NSCAD_STDLIB_HARDENING_USABLE)
                set(NSCAD_STDLIB_HARDENING_DEFINITIONS "${_nscad_stdlib_definitions}")
                message(STATUS
                    "NSCAD stdlib hardening: enabled for ${_nscad_stdlib_name} (${NSCAD_STDLIB_HARDENING_DEFINITIONS}).")
            else()
                message(WARNING
                    "NSCAD stdlib hardening: ${_nscad_stdlib_name} rejected "
                    "${_nscad_stdlib_definitions}; hardening stays off.")
            endif()
        endif()
    endif()
endif()

# Applies the detected standard library hardening definitions to a target.
# This is the single place the definition list is attached; every target
# (kernel, tests, UB characterization, fuzz tools, consumer probe) goes
# through it, so no duplicated per-target lists exist.
function(nscad_apply_stdlib_hardening target)
    if(NSCAD_STDLIB_HARDENING_DEFINITIONS)
        target_compile_definitions(${target} PRIVATE ${NSCAD_STDLIB_HARDENING_DEFINITIONS})
    endif()
endfunction()

# ==============================================================================
# Library: kernel
# ==============================================================================
set(KERNEL_SOURCES
    src/geometry/Point.cpp
    src/geometry/Bounds.cpp
    src/geometry/Geometry.cpp
    src/geometry/Ellipse.cpp
    src/geometry/EllipseIntersect.cpp
    src/geometry/SegmentSweep.cpp
    src/polygon/Simplify.cpp
    src/polygon/Region.cpp
    src/polygon/RegionDecompose.cpp
    src/polygon/RegionBoolean.cpp
    src/polygon/Polygon.cpp
    src/polygon/PolygonValidate.cpp
    src/polygon/PolygonOffset.cpp
    src/polygon/OffsetRings.cpp
    src/polygon/OffsetCurveRings.cpp
    src/polygon/PolygonSlice.cpp
    src/polygon/OffsetRingsCheck.cpp
    src/entity/EntityBounds.cpp
    src/database/CadDatabase.cpp
    src/database/DatabaseCrud.cpp
    src/database/DatabaseValidation.cpp
    src/database/DatabaseBounds.cpp
    src/database/DatabaseLayers.cpp
    src/database/DatabaseDrawOrder.cpp
    src/dimension/Dimension.cpp
    src/block/BlockMath.cpp
    src/block/BlockResolve.cpp
    src/block/BlockApi.cpp
    src/geometry/Transform2D.cpp
    src/selection/SpatialIndex.cpp
    src/snap/SnapEngine.cpp
    src/boolean/PolygonBoolean.cpp
    src/boolean/CurveBoolean.cpp
    src/boolean/ArrangementGraph.cpp
    src/boolean/ArrangementArc.cpp
    src/boolean/ArrangementWinding.cpp
    src/boolean/ArrangementTrace.cpp
    src/boolean/HoleValidation.cpp
    src/mesh/Delaunay.cpp
    src/tables/StyleTables.cpp
    src/edit/Grip.cpp
    src/hatch/HatchEngine.cpp
    src/hatch/HatchLoops.cpp
    src/selection/Selection.cpp
    src/edit/EditTrim.cpp
    src/edit/EditExtend.cpp
    src/edit/EditOffset.cpp
    src/edit/EditFillet.cpp
    src/text/Leader.cpp
    src/text/MText.cpp
    src/undo/Transaction.cpp
    src/undo/Undo.cpp
    src/block/Attribute.cpp
    src/format/AttributePersistence.cpp
    src/format/Persistence.cpp
    src/format/PersistenceEntity.cpp
    src/constraint/Constraint.cpp
    src/math/TrigSinCos.cpp
    src/math/TrigTan.cpp
    src/math/TrigInverse.cpp
    src/math/TrigArc.cpp
    src/math/Hypot.cpp
)

set(KERNEL_HEADERS
    include/kernel.h
    include/nscad/error.hpp
    include/nscad/geometry.hpp
    include/nscad/polygon_offset.hpp
    include/nscad/offset_rings.hpp
    include/nscad/polygon_slice.hpp
    include/nscad/entities.hpp
    include/nscad/dimensions.hpp
    include/nscad/database.hpp
    include/nscad/precision.hpp
    include/nscad/checked_cast.hpp
    include/nscad/limits.hpp
    include/nscad/policy.hpp
    include/nscad/transform2d.hpp
    include/nscad/spatial_index.hpp
    include/nscad/snap_engine.hpp
    include/nscad/polygon_boolean.hpp
    include/nscad/region.hpp
    include/nscad/triangulate.hpp
    include/nscad/simplify.hpp
    include/nscad/attribute.hpp
    include/nscad/styles.hpp
    include/nscad/grip.hpp
    include/nscad/hatch.hpp
    include/nscad/selection.hpp
    include/nscad/semantic.hpp
    include/nscad/transaction.hpp
    include/nscad/undo_stack.hpp
    include/nscad/constraint.hpp
    include/nscad/persistence.hpp
    include/nscad/leader.hpp
    include/nscad/mtext.hpp
    include/nscad/math.hpp
)

# The public header list must exactly match the source
# headers on disk; a mismatch fails configuration instead of silently
# shipping an incomplete header list (leader.hpp and mtext.hpp were
# previously missing - installation only stayed correct because of the
# blanket install(DIRECTORY include/nscad ...) rule). The generated
# nscad/version.hpp is intentionally not part of this check: it does not
# exist in the source tree.
file(GLOB _nscad_disk_headers RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/kernel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/nscad/*.hpp)
list(SORT _nscad_disk_headers)
set(_nscad_listed_headers ${KERNEL_HEADERS})
list(SORT _nscad_listed_headers)
if(NOT _nscad_listed_headers STREQUAL _nscad_disk_headers)
    message(FATAL_ERROR
        "KERNEL_HEADERS does not match the headers on disk.\n"
        "On disk: ${_nscad_disk_headers}\n"
        "Listed : ${_nscad_listed_headers}\n"
        "Update KERNEL_HEADERS in CMakeLists.txt so the two sets are identical.")
endif()

# Static by default (BUILD_SHARED_LIBS=OFF); honoring BUILD_SHARED_LIBS
# keeps the documented CMake option functional.
add_library(kernel
    ${KERNEL_SOURCES}
    ${KERNEL_HEADERS}
)

# Output artifact name is nscad_kernel (producing
# libnscad_kernel.a / nscad_kernel.lib). EXPORT_NAME keeps the exported
# CMake target named "kernel", which under NAMESPACE nscad:: resolves to
# nscad::kernel.
set_target_properties(kernel PROPERTIES
    OUTPUT_NAME nscad_kernel
    EXPORT_NAME kernel
)

# Alias for modern namespace consumption
add_library(nscad::kernel ALIAS kernel)

target_include_directories(kernel
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)

target_compile_features(kernel PUBLIC cxx_std_20)

# Compiler-specific flags and cross-platform compatibility
# Fast-math is strictly forbidden for cross-compiler determinism
if(CMAKE_CXX_FLAGS MATCHES "(-ffast-math|-Ofast)")
    message(FATAL_ERROR "-ffast-math and -Ofast are prohibited for numerical determinism.")
endif()

if(MSVC)
    target_compile_options(kernel PRIVATE
        /W4
        /WX
        /permissive-
        /utf-8
        /DNOMINMAX
        /D_CRT_SECURE_NO_WARNINGS
        /fp:precise
    )
    # /EHs-c- alone makes the MSVC STL emit C4530
    # warnings; _HAS_EXCEPTIONS=0 tells the STL headers we really are
    # building without exceptions so the warning situation is clean.
    if(NOT NSCAD_ENABLE_EXCEPTIONS)
        target_compile_options(kernel PRIVATE /EHs-c-)
        target_compile_definitions(kernel PRIVATE _HAS_EXCEPTIONS=0)
    endif()
    if(NOT NSCAD_ENABLE_RTTI)
        target_compile_options(kernel PRIVATE /GR-)
    endif()
else()
    target_compile_options(kernel PRIVATE
        ${NSCAD_BASE_STRICT_WARNING_FLAGS}
        -ffp-contract=off
    )
    # Permanent strict warning set (all of it under -Werror).
    nscad_apply_strict_warnings(kernel)
    # Standard library hardening assertions (opt-in).
    nscad_apply_stdlib_hardening(kernel)
    if(NOT NSCAD_ENABLE_EXCEPTIONS)
        target_compile_options(kernel PRIVATE -fno-exceptions)
    endif()
    if(NOT NSCAD_ENABLE_RTTI)
        target_compile_options(kernel PRIVATE -fno-rtti)
    endif()
endif()

# Sanitizer instrumentation is target-scoped so it never
# leaks into downstream projects consuming this library via add_subdirectory
# or FetchContent (the previous directory-scope add_compile_options did).
if(NSCAD_ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(kernel PRIVATE --coverage -O0 -g)
    target_link_options(kernel PRIVATE --coverage)
endif()

if(NSCAD_ENABLE_SANITIZERS)
    if(MSVC)
        target_compile_options(kernel PRIVATE /fsanitize=address)
    else()
        target_compile_options(kernel PRIVATE
            -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
            -fno-omit-frame-pointer)
        # A consumer that CALLS into the instrumented static library
        # pulls instrumented objects into its own link and needs the
        # sanitizer runtime (a raw link fails with undefined __asan_*
        # symbols - reproduced locally with a 386-line undefined-reference
        # log). INTERFACE link options carry exactly that runtime to
        # consumers, without leaking the instrumentation compile flags.
        target_link_options(kernel INTERFACE
            -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all)
    endif()
endif()

# ==============================================================================
# Tests: kernel_tests
# ==============================================================================
if(NSCAD_BUILD_TESTS)
    enable_testing()

    set(TEST_SOURCES
        tests/test_main.cpp
        tests/geometry/geometry_primitives.cpp
        tests/test_simplify.cpp
        tests/geometry/polygon_basics.cpp
        tests/geometry/polygon_validate.cpp
        tests/geometry/polygon_offset.cpp
        tests/geometry/polygon_slice.cpp
        tests/test_database.cpp
        tests/geometry/dimension_entities.cpp
        tests/geometry/block_transform_parity.cpp
        tests/geometry/block_transform_shapes.cpp
        tests/geometry/block_resolve_semantics.cpp
        tests/test_block_api.cpp
        tests/geometry/attribute_explode_to_text.cpp
        tests/performance/insert_resolve_budget_guards.cpp
        tests/test_correctness.cpp
        tests/test_api.cpp
        tests/test_includes.cpp
        tests/test_standard_layers.cpp
        tests/geometry/transform2d_basics.cpp
        tests/geometry/spatial_index_queries.cpp
        tests/geometry/snap_engine.cpp
        tests/geometry/boolean_basics.cpp
        tests/geometry/same_ray_lock.cpp
        tests/geometry/region_basics.cpp
        tests/test_styles.cpp
        tests/geometry/bulge_polyline_shapes.cpp
        tests/geometry/arc_ccw_angle_order.cpp
        tests/geometry/grip_points_stretch.cpp
        tests/geometry/entity_bounds.cpp
        tests/geometry/hatch_pattern_fill.cpp
        tests/geometry/hatch_mirror_angle.cpp
        tests/geometry/selection_set_transforms.cpp
        tests/geometry/selection_insert_contract.cpp
        tests/edit/edit_trim.cpp
        tests/edit/edit_offset.cpp
        tests/edit/edit_fillet.cpp
        tests/geometry/trim_span.cpp
        tests/geometry/leader_layout.cpp
        tests/test_mtext.cpp
        tests/atomicity/transaction.cpp
        tests/atomicity/undo_stack.cpp
        tests/persistence/round_trip.cpp
        tests/persistence/robustness.cpp
        tests/persistence/load_contract.cpp
        tests/persistence/json_dom.cpp
        tests/geometry/constraint_solver.cpp
        tests/test_determinism_corpus.cpp
        tests/persistence/hostile_characterization.cpp
        tests/input_gate/geometry_non_finite.cpp
        tests/input_gate/edit_api_errors.cpp
        tests/input_gate/polygon_validation.cpp
        tests/test_r412_cleanup.cpp
        tests/input_gate/dimension_style_contract.cpp
        tests/input_gate/style_tables_measure_errors.cpp
        tests/atomicity/measure_chain_all_or_nothing.cpp
        tests/geometry/normalize_angle_range.cpp
        tests/input_gate/bounds_non_finite.cpp
        tests/atomicity/constraint_solve_all_or_nothing.cpp
        tests/geometry/block_insert_transform.cpp
        tests/geometry/bulge_tessellation_endpoints.cpp
        tests/performance/text_angle_fold_termination.cpp
        tests/persistence/load_block_records.cpp
        tests/refint/hatch_boundary_cycle.cpp
        tests/refint/block_cycle_bounds.cpp
        tests/performance/insert_bounds_budget.cpp
        tests/geometry/hatch_fill_rule.cpp
        tests/performance/hatch_scanline_cap.cpp
        tests/geometry/boolean_self_intersection.cpp
        tests/geometry/boolean_xor.cpp
        tests/geometry/boolean_holes.cpp
        tests/geometry/boolean_opposite_shared_edge.cpp
        tests/geometry/boolean_coincident_touching.cpp
        tests/tolerance/boolean_chain_distance.cpp
        tests/tolerance/polygon_degenerate_area.cpp
        tests/geometry/boolean_pinch.cpp
        tests/geometry/hatch_solid_rule_loops.cpp
        tests/geometry/mtext_wrap_break_space.cpp
        tests/performance/selection_membership.cpp
        tests/performance/spatial_index_remove.cpp
        tests/geometry/attribute_explode_metrics.cpp
        tests/geometry/snap_intersection.cpp
        tests/geometry/snap_pair_cap.cpp
        tests/atomicity/block_undo.cpp
        tests/tolerance/is_simple_distance.cpp
        tests/performance/resolve_budget_per_vertex.cpp
        tests/performance/hatch_output_cap.cpp
        tests/atomicity/undo_budget.cpp
        tests/performance/entity_count_limit.cpp
        tests/refint/hatch_boundary_through_insert.cpp
        tests/persistence/save_load_limits.cpp
        tests/input_gate/operation_result_errors.cpp
        tests/input_gate/transform_snap_errors.cpp
        tests/input_gate/dimension_calculate_errors.cpp
        tests/geometry/boolean_characterization.cpp
        tests/tolerance/chain_loops_characterization.cpp
        tests/test_error_contract.cpp
        tests/atomicity/transaction_characterization.cpp
        tests/test_api_characterization.cpp
        tests/test_stack_depth.cpp
        tests/test_r420_size_conversion.cpp
        tests/persistence/entity_id_precision.cpp
        tests/refint/entity_index_integrity.cpp
        tests/atomicity/edit_guards_stretch_grip.cpp
        tests/refint/attdef_ids.cpp
        tests/performance/allocation_failure_policy.cpp
        tests/atomicity/edit_all_or_nothing.cpp
        tests/input_gate/table_name_control_chars.cpp
        tests/atomicity/register_entity_ids.cpp
        tests/atomicity/journal_before_mutate.cpp
        tests/atomicity/nested_transaction.cpp
        tests/atomicity/operation_scope.cpp
        tests/atomicity/selection_edit_step.cpp
        tests/refint/copy_selection_hatch_ids.cpp
        tests/atomicity/undo_ring.cpp
        tests/atomicity/undo_apply.cpp
        tests/atomicity/rollback_and_clear.cpp
        tests/atomicity/redo_draw_order.cpp
        tests/input_gate/layer_name_rule.cpp
        tests/input_gate/style_name_rule.cpp
        tests/persistence/load_symbol_names.cpp
        tests/input_gate/layer_record_rule.cpp
        tests/persistence/load_layer_records.cpp
        tests/persistence/load_corrupt_style.cpp
        tests/input_gate/entity_common_fields.cpp
        tests/input_gate/semantic_field.cpp
        tests/input_gate/entity_type_fields.cpp
        tests/input_gate/attdef_rule.cpp
        tests/geometry/bulge_arc_math.cpp
        tests/input_gate/polyline_bulge_rule.cpp
        tests/input_gate/hatch_loop_simplicity.cpp
        tests/input_gate/mtext_leader_no_repair.cpp
        tests/persistence/load_table_field_types.cpp
        tests/persistence/load_entity_field_types.cpp
        tests/persistence/load_no_drop_tables.cpp
        tests/persistence/load_no_drop_entities.cpp
        tests/persistence/load_layer_transparency.cpp
        tests/persistence/load_duplicate_names.cpp
        tests/persistence/load_unknown_keys.cpp
        tests/atomicity/measure_refusal.cpp
        tests/atomicity/measure_style_conflict_refusal.cpp
        tests/input_gate/measure_input.cpp
        tests/input_gate/dimension_style_fields.cpp
        tests/input_gate/dimension_entity_fields.cpp
        tests/input_gate/coordinate_envelope.cpp
        tests/geometry/dimension_text_angle.cpp
        tests/geometry/dimension_negative_zero_text.cpp
        tests/geometry/dimension_stacked_partition.cpp
        tests/input_gate/hatch_stored_loops.cpp
        tests/input_gate/polyline_repeated_point.cpp
        tests/geometry/hatch.cpp
        tests/geometry/bulge.cpp
        tests/geometry/intersect_line_circle.cpp
        tests/geometry/ellipse_l2.cpp
        tests/geometry/ellipse_intersect.cpp
        tests/geometry/intersect_circle_circle.cpp
        tests/tolerance/line_weight_sentinels.cpp
        tests/tolerance/trim_cut_distance.cpp
        tests/tolerance/extend_reach.cpp
        tests/tolerance/fillet_chamfer_reach.cpp
        tests/tolerance/arc_trim_cut_distance.cpp
        tests/tolerance/mtext_wrap_width.cpp
        tests/refint/block.cpp
        tests/refint/edit.cpp
        tests/refint/format.cpp
        tests/refint/hatch.cpp
        tests/refint/redefine.cpp
        tests/refint/undo.cpp
        tests/refint/constraint.cpp
        tests/refint/selection.cpp
        tests/refint/remove_selection.cpp
        tests/atomicity/undo_constraint_table.cpp
        tests/atomicity/solve.cpp
        tests/persistence/constraint_table.cpp
        tests/atomicity/undo_empty_history.cpp
        tests/persistence/save_error.cpp
        tests/persistence/serialize_error.cpp
        tests/atomicity/clear_history.cpp
        tests/refint/layer_index_draw_order.cpp
        tests/input_gate/draw_order_locked_layer.cpp
        tests/refint/hatch_stretch_dissociates.cpp
        tests/hatch/pattern_table.cpp
        tests/input_gate/associative_hatch_loop_cap.cpp
        tests/atomicity/undo_budget_and_limit_contracts.cpp
        tests/geometry/concave_ortho_boolean_union.cpp
        tests/geometry/concave_ortho_boolean_intersection.cpp
        tests/geometry/concave_ortho_boolean_difference.cpp
        tests/geometry/concave_ortho_boolean_xor.cpp
        tests/geometry/concave_ortho_offset.cpp
        tests/geometry/concave_ortho_offset_notch.cpp
        tests/geometry/concave_ortho_offset_closure.cpp
        tests/geometry/offset_rings.cpp
        tests/tolerance/concave_ortho_near_tolerance.cpp
        tests/geometry/concave_ortho_regularized.cpp
        tests/geometry/concave_ortho_boolean_placement.cpp
        tests/geometry/concave_ortho_placement_locks.cpp
        tests/geometry/concave_ortho_real_scale_offset.cpp
        tests/geometry/concave_ortho_real_scale_boolean.cpp
        tests/geometry/boolean_regularized_contracts.cpp
        tests/boolean/near_collinear_contract.cpp
        tests/boolean/eps_boundary_contract.cpp
        tests/boolean/coincidence_predicate_contract.cpp
        tests/test_math_trig.cpp
        tests/test_math_inverse.cpp
        tests/test_math_arc.cpp
        tests/test_math_migration_geometry.cpp
        tests/test_math_migration_annotation.cpp
        tests/test_math_migration_edit.cpp
        tests/test_math_migration_boolean.cpp
        tests/test_determinism_audit.cpp
        tests/internal/exact_predicates.cpp
        tests/geometry/a43_hygiene_locks.cpp
        tests/geometry/a4e1_hatch_curve_locks.cpp
        tests/geometry/a4e2_arrangement_arc_locks.cpp
        tests/geometry/a4e3_curve_consumer_locks.cpp
        tests/geometry/a4d1_delaunay_locks.cpp
    )

    add_executable(kernel_tests
        ${TEST_SOURCES}
        tests/test_framework.h
        tests/test_helpers.h
    )

    target_include_directories(kernel_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
        # Internal headers (json_dom.hpp) are exercised by the DOM gate tests.
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(kernel_tests PRIVATE
        kernel
    )

    # Fail the nothrow operator new that std::stable_sort's temporary buffer
    # actually calls. This executable only. The kernel archive is unchanged.
    # The symbols are _ZnwmRKSt9nothrow_t and _ZnamRKSt9nothrow_t. --wrap is
    # used when the linker accepts it, so this binary does not define those
    # operators and does not collide with a sanitizer runtime that does.
    include(CheckLinkerFlag)
    if(NOT DEFINED NSCAD_LINKER_SUPPORTS_WRAP)
        check_linker_flag(CXX "-Wl,--wrap=nscad_linker_wrap_probe" NSCAD_LINKER_SUPPORTS_WRAP)
    endif()
    if(NSCAD_LINKER_SUPPORTS_WRAP)
        target_compile_definitions(kernel_tests PRIVATE NSCAD_NOTHROW_NEW_WRAP=1)
        target_link_options(kernel_tests PRIVATE
            -Wl,--wrap=_ZnwmRKSt9nothrow_t
            -Wl,--wrap=_ZnamRKSt9nothrow_t
        )
    endif()

    if(MSVC)
        target_compile_options(kernel_tests PRIVATE
            /W4
            /WX
            /permissive-
            /utf-8
            /DNOMINMAX
            /D_CRT_SECURE_NO_WARNINGS
            /fp:precise
        )
        # Keep the test target consistent with the
        # kernel target: no exceptions implies _HAS_EXCEPTIONS=0 (C4530).
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_tests PRIVATE /EHs-c-)
            target_compile_definitions(kernel_tests PRIVATE _HAS_EXCEPTIONS=0)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_tests PRIVATE /GR-)
        endif()
    else()
        target_compile_options(kernel_tests PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        # Permanent strict warning set (all of it under -Werror).
        nscad_apply_strict_warnings(kernel_tests)
        # Standard library hardening assertions (opt-in).
        nscad_apply_stdlib_hardening(kernel_tests)
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_tests PRIVATE -fno-exceptions)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_tests PRIVATE -fno-rtti)
        endif()
    endif()

    if(NSCAD_ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(kernel_tests PRIVATE --coverage -O0 -g)
        target_link_options(kernel_tests PRIVATE --coverage)
    endif()

    if(NSCAD_ENABLE_SANITIZERS)
        if(MSVC)
            target_compile_options(kernel_tests PRIVATE /fsanitize=address)
        else()
            target_compile_options(kernel_tests PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
                -fno-omit-frame-pointer)
            # The sanitizer runtime is linked into the test executable
            # (the kernel itself is a static library).
            target_link_options(kernel_tests PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all)
        endif()
    endif()

    if(EMSCRIPTEN)
        # The default 16 MB wasm heap cannot hold the
        # resolve-budget blowup test (it aborted with OOM around test #109,
        # leaving ~200 tests unrun). Grow memory on demand and raise the
        # stack for the test binary.
        target_link_options(kernel_tests PRIVATE
            -sALLOW_MEMORY_GROWTH=1
            -sSTACK_SIZE=1MB
        )
    endif()

    add_test(NAME kernel_tests COMMAND kernel_tests)
    # No tolerance literal in src/ outside precision.hpp.
    add_test(NAME tolerance_literal_gate
             COMMAND ${CMAKE_COMMAND} -DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}/src
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_tolerance_literals.cmake)
    add_test(NAME arrangement_single_owner_gate
             COMMAND ${CMAKE_COMMAND} -DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}/src
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_arrangement_single_owner.cmake)
    # The gate on its fixtures: each form must be reported, and the
    # clean file, which spells look-alikes, must pass.
    foreach(form upper_e dotted_mantissa positive_exponent large_exponent small_decimal hex_float clean)
        add_test(NAME tolerance_literal_gate_${form}
                 COMMAND ${CMAKE_COMMAND} -DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/tolerance_literals/${form}
                         -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_tolerance_literals.cmake)
        if(NOT form STREQUAL "clean")
            set_tests_properties(tolerance_literal_gate_${form} PROPERTIES
                                 PASS_REGULAR_EXPRESSION "src/x.cpp:1: tolerance literal")
        endif()
    endforeach()

    # ==========================================================================
    # Standalone header self-containment checks: compile one generated TU per
    # header in KERNEL_HEADERS, including ONLY that header, under the same
    # strict warning flags as kernel. Catches hidden include-order dependencies
    # that tests/test_includes.cpp cannot see because it includes kernel.h first.
    # ==========================================================================
    set(_nscad_header_check_sources)
    foreach(_hdr IN LISTS KERNEL_HEADERS)
        string(REGEX REPLACE "^include/" "" _inc_path "${_hdr}")
        string(MAKE_C_IDENTIFIER "${_inc_path}" _hdr_id)
        set(_stub "${CMAKE_CURRENT_BINARY_DIR}/header_checks/check_${_hdr_id}.cpp")
        file(GENERATE OUTPUT "${_stub}"
             CONTENT "// Auto-generated standalone header check.\n#include \"${_inc_path}\"\n")
        list(APPEND _nscad_header_check_sources "${_stub}")
    endforeach()
    add_library(kernel_header_checks OBJECT ${_nscad_header_check_sources})
    target_link_libraries(kernel_header_checks PRIVATE kernel)
    if(MSVC)
        target_compile_options(kernel_header_checks PRIVATE
            /W4 /WX /permissive- /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /fp:precise)
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_header_checks PRIVATE /EHs-c-)
            target_compile_definitions(kernel_header_checks PRIVATE _HAS_EXCEPTIONS=0)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_header_checks PRIVATE /GR-)
        endif()
    else()
        target_compile_options(kernel_header_checks PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        nscad_apply_strict_warnings(kernel_header_checks)
        nscad_apply_stdlib_hardening(kernel_header_checks)
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_header_checks PRIVATE -fno-exceptions)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_header_checks PRIVATE -fno-rtti)
        endif()
    endif()

    # ==========================================================================
    # Allocation-order probe for register_entity
    # (tests/atomicity/alloc_register_entity_order.cpp). The probe replaces the global
    # operator new/delete with malloc/free, so it gets its own binary: linked
    # into kernel_tests it would hide ASan new/delete mismatch reports for the
    # whole suite. Same compile, sanitizer and coverage options as kernel_tests.
    # ==========================================================================
    add_executable(kernel_alloc_probe_tests
        tests/test_main.cpp
        tests/atomicity/alloc_register_entity_order.cpp
        tests/atomicity/alloc_copy_selection.cpp
        tests/atomicity/alloc_commit_undo_journal.cpp
        tests/atomicity/alloc_undo_redo_apply.cpp
        tests/atomicity/alloc_rollback_clear.cpp
        tests/atomicity/alloc_redo_draw_order.cpp
        tests/test_framework.h
        tests/alloc_probe.h
    )
    target_include_directories(kernel_alloc_probe_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )
    target_link_libraries(kernel_alloc_probe_tests PRIVATE
        kernel
    )
    # Valgrind's preload interposes operator new/delete on a PIE executable
    # whose references go through the PLT. The probe then counts nothing and
    # frees malloc blocks with Valgrind's delete. --wrap binds this binary's
    # references to the probe. The flag is added only when the linker accepts
    # it (GNU ld, gold, and LLD do; Apple ld64 and MSVC link.exe do not).
    # The wrappers call malloc and free. LLD also rewrites a reference in the
    # defining file, so a wrapper that called ::operator new would recurse.
    include(CheckLinkerFlag)
    if(NOT DEFINED NSCAD_LINKER_SUPPORTS_WRAP)
        check_linker_flag(CXX "-Wl,--wrap=nscad_linker_wrap_probe" NSCAD_LINKER_SUPPORTS_WRAP)
    endif()
    if(NSCAD_LINKER_SUPPORTS_WRAP)
        target_link_options(kernel_alloc_probe_tests PRIVATE
            -Wl,--wrap=_Znwm
            -Wl,--wrap=_Znam
            -Wl,--wrap=_ZdlPv
            -Wl,--wrap=_ZdaPv
            -Wl,--wrap=_ZdlPvm
            -Wl,--wrap=_ZdaPvm
        )
    endif()
    if(MSVC)
        target_compile_options(kernel_alloc_probe_tests PRIVATE
            /W4 /WX /permissive- /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /fp:precise
        )
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_alloc_probe_tests PRIVATE /EHs-c-)
            target_compile_definitions(kernel_alloc_probe_tests PRIVATE _HAS_EXCEPTIONS=0)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_alloc_probe_tests PRIVATE /GR-)
        endif()
    else()
        target_compile_options(kernel_alloc_probe_tests PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        nscad_apply_strict_warnings(kernel_alloc_probe_tests)
        nscad_apply_stdlib_hardening(kernel_alloc_probe_tests)
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_alloc_probe_tests PRIVATE -fno-exceptions)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_alloc_probe_tests PRIVATE -fno-rtti)
        endif()
    endif()
    if(NSCAD_ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(kernel_alloc_probe_tests PRIVATE --coverage -O0 -g)
        target_link_options(kernel_alloc_probe_tests PRIVATE --coverage)
    endif()
    if(NSCAD_ENABLE_SANITIZERS)
        if(MSVC)
            target_compile_options(kernel_alloc_probe_tests PRIVATE /fsanitize=address)
        else()
            target_compile_options(kernel_alloc_probe_tests PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
                -fno-omit-frame-pointer)
            target_link_options(kernel_alloc_probe_tests PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all)
        endif()
    endif()
    if(EMSCRIPTEN)
        target_link_options(kernel_alloc_probe_tests PRIVATE -sALLOW_MEMORY_GROWTH=1)
    endif()
    add_test(NAME kernel_alloc_probe_tests COMMAND kernel_alloc_probe_tests)

    # ==========================================================================
    # Stack depth gate (Emscripten only). kernel_tests raises the
    # wasm stack to 1 MB, so a stack-hungry recursion cannot fail there. This
    # binary runs the worst-case recursion depth cases (tests/
    # test_stack_depth.cpp, also part of kernel_tests on every platform) with
    # the Emscripten default 64 KB stack, set explicitly so a changed
    # toolchain default cannot move the gate, and with stack overflow checks
    # on: a frame size regression aborts the binary and fails ctest.
    # ==========================================================================
    if(EMSCRIPTEN)
        add_executable(kernel_stack_tests
            tests/test_main.cpp
            tests/test_stack_depth.cpp
            tests/test_framework.h
        )
        target_include_directories(kernel_stack_tests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/tests
        )
        target_link_libraries(kernel_stack_tests PRIVATE
            kernel
        )
        target_compile_options(kernel_stack_tests PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        nscad_apply_strict_warnings(kernel_stack_tests)
        nscad_apply_stdlib_hardening(kernel_stack_tests)
        if(NOT NSCAD_ENABLE_EXCEPTIONS)
            target_compile_options(kernel_stack_tests PRIVATE -fno-exceptions)
        endif()
        if(NOT NSCAD_ENABLE_RTTI)
            target_compile_options(kernel_stack_tests PRIVATE -fno-rtti)
        endif()
        target_link_options(kernel_stack_tests PRIVATE
            -sALLOW_MEMORY_GROWTH=1
            -sSTACK_SIZE=64KB
            -sSTACK_OVERFLOW_CHECK=2
            -sASSERTIONS=1
        )
        add_test(NAME kernel_stack_tests COMMAND kernel_stack_tests)
    endif()

    # ==========================================================================
    # Opt-in UB characterization suite: cases that deliberately trigger
    # undefined behavior or memory errors (moved verbatim out of kernel_tests).
    # Default OFF: not built and not registered with ctest, so the default
    # ctest run never executes it.
    # ==========================================================================
    if(NSCAD_BUILD_UB_CHARACTERIZATION)
        add_executable(kernel_ub_characterization
            tests/test_main.cpp
            tests/test_ub_characterization.cpp
            tests/test_framework.h
        )
        target_include_directories(kernel_ub_characterization PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/tests
            ${CMAKE_CURRENT_SOURCE_DIR}/src
        )
        target_link_libraries(kernel_ub_characterization PRIVATE
            kernel
        )
        if(MSVC)
            target_compile_options(kernel_ub_characterization PRIVATE
                /W4 /permissive- /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /fp:precise
            )
            if(NOT NSCAD_ENABLE_EXCEPTIONS)
                target_compile_options(kernel_ub_characterization PRIVATE /EHs-c-)
                target_compile_definitions(kernel_ub_characterization PRIVATE _HAS_EXCEPTIONS=0)
            endif()
            if(NOT NSCAD_ENABLE_RTTI)
                target_compile_options(kernel_ub_characterization PRIVATE /GR-)
            endif()
        else()
            # Same single-source-of-truth warning policy as
            # the kernel, the tests and the fuzz targets. The cases in this
            # target are documented UB characterizations, but none of them
            # needs a warning to be suppressed: every previously UB-triggering
            # case was turned into a contract test, so the remaining code
            # compiles clean under the strict set.
            target_compile_options(kernel_ub_characterization PRIVATE
                ${NSCAD_BASE_STRICT_WARNING_FLAGS}
                -ffp-contract=off
            )
            # Permanent strict warning set (all of it under -Werror).
            nscad_apply_strict_warnings(kernel_ub_characterization)
            # Standard library hardening assertions (opt-in).
            nscad_apply_stdlib_hardening(kernel_ub_characterization)
            if(NOT NSCAD_ENABLE_EXCEPTIONS)
                target_compile_options(kernel_ub_characterization PRIVATE -fno-exceptions)
            endif()
            if(NOT NSCAD_ENABLE_RTTI)
                target_compile_options(kernel_ub_characterization PRIVATE -fno-rtti)
            endif()
        endif()
        add_test(NAME kernel_ub_characterization COMMAND kernel_ub_characterization)
    endif()
endif()

# ==============================================================================
# Downstream consumer probe: a minimal executable that links the
# kernel through the normal CMake target path and CALLS into it. With
# sanitizers enabled this verifies the INTERFACE link options carry the
# sanitizer runtime to consumer executables; without them it is a plain
# smoke link of the public API from a consumer-like translation unit.
# ==============================================================================
if(NSCAD_BUILD_CONSUMER_PROBE)
    add_executable(kernel_consumer_probe tools/consumer_probe.cpp)
    target_link_libraries(kernel_consumer_probe PRIVATE kernel)
    # The probe is a consumer translation unit and follows
    # the same strict warning policy as every other target, so a warning in
    # the public API surface cannot slip through the probe unnoticed.
    if(MSVC)
        target_compile_options(kernel_consumer_probe PRIVATE
            /fp:precise
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(kernel_consumer_probe PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        # Permanent strict warning set (all of it under -Werror).
        nscad_apply_strict_warnings(kernel_consumer_probe)
        # Standard library hardening assertions (opt-in).
        nscad_apply_stdlib_hardening(kernel_consumer_probe)
    endif()
    add_test(NAME kernel_consumer_probe COMMAND kernel_consumer_probe)
endif()

option(NSCAD_BUILD_BENCH "Build the opt-in kernel benchmark harness (not part of the default build or ctest)" OFF)
if(NSCAD_BUILD_BENCH)
    add_executable(kernel_bench
        tools/bench/bench_main.cpp
        tools/bench/bench_scenarios.cpp
        tools/bench/bench_report.cpp
        tools/bench/alloc_stub.cpp
    )
    add_executable(kernel_bench_alloc
        tools/bench/bench_main.cpp
        tools/bench/bench_scenarios.cpp
        tools/bench/bench_report.cpp
        tools/bench/alloc_counter.cpp
    )
    # Wall time of offset() and offset_rings() on fixed polygons (see the
    # file comment). Run by hand; not registered with ctest.
    add_executable(kernel_offset_rings_timing tools/bench/offset_rings_timing.cpp)
    foreach(bench_target IN ITEMS kernel_bench kernel_bench_alloc kernel_offset_rings_timing)
        target_link_libraries(${bench_target} PRIVATE kernel)
        target_include_directories(${bench_target} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/bench
        )
        if(MSVC)
            target_compile_options(${bench_target} PRIVATE
                /W4
                /WX
                /permissive-
                /utf-8
                /DNOMINMAX
                /D_CRT_SECURE_NO_WARNINGS
                /fp:precise
            )
            if(NOT NSCAD_ENABLE_EXCEPTIONS)
                target_compile_options(${bench_target} PRIVATE /EHs-c-)
                target_compile_definitions(${bench_target} PRIVATE _HAS_EXCEPTIONS=0)
            endif()
            if(NOT NSCAD_ENABLE_RTTI)
                target_compile_options(${bench_target} PRIVATE /GR-)
            endif()
        else()
            target_compile_options(${bench_target} PRIVATE
                ${NSCAD_BASE_STRICT_WARNING_FLAGS}
                -ffp-contract=off
            )
            nscad_apply_strict_warnings(${bench_target})
            nscad_apply_stdlib_hardening(${bench_target})
            if(NOT NSCAD_ENABLE_EXCEPTIONS)
                target_compile_options(${bench_target} PRIVATE -fno-exceptions)
            endif()
            if(NOT NSCAD_ENABLE_RTTI)
                target_compile_options(${bench_target} PRIVATE -fno-rtti)
            endif()
        endif()
    endforeach()
    add_test(NAME kernel_bench_smoke COMMAND kernel_bench --smoke)
    add_test(NAME kernel_bench_alloc_smoke COMMAND kernel_bench_alloc --smoke)
endif()

# ==============================================================================
# Fixed-seed fuzz targets (polygon invariant and JSON mutation)
# ==============================================================================
option(NSCAD_BUILD_FUZZ "Build fixed-seed fuzz tools (polygon invariant and JSON mutation)" OFF)
if(NSCAD_BUILD_FUZZ)
    # The tests option calls enable_testing() too. A fuzz-only configure
    # still has to register the range-split proof with CTest.
    enable_testing()

    add_executable(fuzz_polygon_invariant tools/fuzz_polygon_invariant.cpp)
    target_link_libraries(fuzz_polygon_invariant PRIVATE kernel)

    add_executable(fuzz_json_mutation tools/fuzz_json_mutation.cpp)
    target_link_libraries(fuzz_json_mutation PRIVATE kernel)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(fuzz_polygon_invariant PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        target_compile_options(fuzz_json_mutation PRIVATE
            ${NSCAD_BASE_STRICT_WARNING_FLAGS}
            -ffp-contract=off
        )
        # Permanent strict warning set (all of it under -Werror).
        nscad_apply_strict_warnings(fuzz_polygon_invariant)
        nscad_apply_strict_warnings(fuzz_json_mutation)
        # Standard library hardening assertions (opt-in).
        nscad_apply_stdlib_hardening(fuzz_polygon_invariant)
        nscad_apply_stdlib_hardening(fuzz_json_mutation)
    elseif(MSVC)
        target_compile_options(fuzz_polygon_invariant PRIVATE /W4 /WX /fp:precise)
        target_compile_options(fuzz_json_mutation PRIVATE /W4 /WX /fp:precise)
    endif()

    # Fuzz harnesses must carry the same sanitizer *compile* options as
    # kernel/kernel_tests. Linking the sanitizer runtime alone (via the
    # kernel INTERFACE) without instrumenting the harness caused a false
    # ASan container-overflow at PolygonBoolean loops_to_result.
    if(NSCAD_ENABLE_SANITIZERS)
        if(MSVC)
            target_compile_options(fuzz_polygon_invariant PRIVATE /fsanitize=address)
            target_compile_options(fuzz_json_mutation PRIVATE /fsanitize=address)
        else()
            target_compile_options(fuzz_polygon_invariant PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
                -fno-omit-frame-pointer)
            target_compile_options(fuzz_json_mutation PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
                -fno-omit-frame-pointer)
            target_link_options(fuzz_polygon_invariant PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all)
            target_link_options(fuzz_json_mutation PRIVATE
                -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all)
        endif()
    endif()

    add_test(NAME fuzz_polygon_invariant COMMAND fuzz_polygon_invariant 50000)
    add_test(NAME fuzz_json_mutation COMMAND fuzz_json_mutation 25000)
    # [0, COUNT) must be the XOR, wrapping sum, and counter partition of
    # [0, SPLIT) and [SPLIT, COUNT). Digests are not checked-in constants.
    add_test(NAME fuzz_polygon_range_split
             COMMAND ${CMAKE_COMMAND}
                     -DPROG=$<TARGET_FILE:fuzz_polygon_invariant>
                     -DCOUNT=2000
                     -DSPLIT=1000
                     -DWORK=${CMAKE_CURRENT_BINARY_DIR}/fuzz_polygon_range_split
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_polygon_fuzz_split.cmake)
    set_tests_properties(fuzz_polygon_range_split PROPERTIES TIMEOUT 120)
endif()

# Coverage-guided libFuzzer target for the JSON loader (clang only).
option(NSCAD_BUILD_LIBFUZZER "Build libFuzzer JSON target (clang only)" OFF)
if(NSCAD_BUILD_LIBFUZZER)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "NSCAD_BUILD_LIBFUZZER requires clang")
    endif()
    # The kernel itself must carry coverage and sanitizer instrumentation,
    # otherwise libFuzzer only sees the tiny harness and is not guided.
    target_compile_options(kernel PRIVATE -fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all)
    target_link_options(kernel INTERFACE -fsanitize=address,undefined)
    add_executable(fuzz_json tests/fuzz/fuzz_json.cpp)
    target_link_libraries(fuzz_json PRIVATE kernel)
    target_compile_options(fuzz_json PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -ffp-contract=off ${NSCAD_BASE_STRICT_WARNING_FLAGS})
    target_link_options(fuzz_json PRIVATE -fsanitize=fuzzer,address,undefined)
endif()

# ==============================================================================
# Installation
# ==============================================================================
include(GNUInstallDirs)

install(TARGETS kernel
    EXPORT nscadKernelTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/nscad
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
# The generated version header is not part of the source tree, so it
# needs an explicit install rule next to the copied nscad/ headers.
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/nscad/version.hpp
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/nscad
)
install(FILES include/kernel.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Downstream consumption: find_package(nscadKernel) + target nscad::kernel
install(EXPORT nscadKernelTargets
    FILE nscadKernelTargets.cmake
    NAMESPACE nscad::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nscadKernel
)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/nscadKernelConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    cmake/nscadKernelConfig.cmake
    "${CMAKE_CURRENT_BINARY_DIR}/nscadKernelConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nscadKernel
)
