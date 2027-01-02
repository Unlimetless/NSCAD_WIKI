# NSCAD 2D CAD Kernel - arrangement single-owner gate.
#
# Run as: cmake -DSRC_DIR=<repo>/src -P check_arrangement_single_owner.cmake
#
# Fails when a retired engine name remains, when a shared arrangement,
# classification, or tracing helper is defined outside the arrangement
# owner files / arrangement.hpp, when a non-owner file contains an inline
# face walker (twin_at, classify_offset_faces, or outgoing + halves +
# atan2), or when OffsetRings drop helpers skip charge_work().
if(NOT DEFINED SRC_DIR)
    message(FATAL_ERROR "check_arrangement_single_owner: SRC_DIR is not set")
endif()

file(GLOB_RECURSE files RELATIVE "${SRC_DIR}"
     "${SRC_DIR}/*.cpp" "${SRC_DIR}/*.hpp" "${SRC_DIR}/*.h")
list(SORT files)
if(NOT files)
    message(FATAL_ERROR "check_arrangement_single_owner: no sources under ${SRC_DIR}")
endif()

set(OWNERS
    "boolean/ArrangementGraph.cpp"
    "boolean/ArrangementArc.cpp"
    "boolean/ArrangementWinding.cpp"
    "boolean/ArrangementTrace.cpp"
    "internal/arrangement.hpp"
    "internal/arrangement_impl.hpp"
    "geometry/SegmentSweep.cpp"
    "internal/segment_sweep.hpp"
)
set(SYMBOLS
    "cluster_points"
    "build_vertex_nodes"
    "add_crossings"
    "build_arrangement"
    "proper_crossing"
    "boxes_apart"
    "cut_thin_parts"
    "split_repeated_nodes"
    "nest_loops"
    "ring_dir_on_segment"
    "ring_sides"
    "trace_selected_loops"
    "ray_crosses"
    "winding_on_ray"
    "heading"
    "sweep_overlap_pairs"
    "sweep_cross_pairs"
    "sweep_point_hits"
    "classify_faces"
    "build_halves"
)
set(RETIRED
    "build_vertex_nodes_boolean"
    "build_vertex_nodes_n"
    "build_boolean_arrangement"
    "build_n_arrangement"
    "offset_build"
)

set(failed 0)
foreach(f IN LISTS files)
    file(READ "${SRC_DIR}/${f}" text)
    string(REPLACE ";" "<semicolon>" text "${text}")
    string(REPLACE "\n" ";" lines "${text}")
    set(is_owner 0)
    foreach(owner IN LISTS OWNERS)
        if(f STREQUAL owner)
            set(is_owner 1)
        endif()
    endforeach()
    foreach(line IN LISTS lines)
        string(REGEX REPLACE "//.*$" "" code "${line}")
        foreach(name IN LISTS RETIRED)
            string(FIND "${code}" "${name}" hit)
            if(NOT hit EQUAL -1)
                message("src/${f}: retired name ${name}")
                set(failed 1)
            endif()
        endforeach()
        if(is_owner)
            continue()
        endif()
        foreach(name IN LISTS SYMBOLS)
            string(REGEX MATCH "(^|[^A-Za-z0-9_])${name}[ \t]*\\(" hit "${code}")
            if(NOT hit)
                continue()
            endif()
            string(REGEX MATCH "(arrangement|detail)::${name}[ \t]*\\(" owned "${code}")
            if(NOT owned)
                message("src/${f}: second owner of ${name}")
                set(failed 1)
            endif()
        endforeach()
        string(FIND "${code}" "(void)outgoing" void_out)
        if(NOT void_out EQUAL -1)
            message("src/${f}: (void)outgoing remains")
            set(failed 1)
        endif()
        string(FIND "${code}" "twin_at" twin_at)
        if(NOT twin_at EQUAL -1)
            message("src/${f}: inline face walker twin_at")
            set(failed 1)
        endif()
        string(FIND "${code}" "classify_offset_faces" class_off)
        if(NOT class_off EQUAL -1)
            message("src/${f}: inline offset face walker")
            set(failed 1)
        endif()
    endforeach()
    set(is_owner 0)
    foreach(owner IN LISTS OWNERS)
        if(f STREQUAL owner)
            set(is_owner 1)
        endif()
    endforeach()
    if(NOT is_owner)
        string(FIND "${text}" "outgoing" has_out)
        string(FIND "${text}" "halves[" has_halves)
        string(FIND "${text}" "atan2" has_atan)
        if(NOT has_out EQUAL -1 AND NOT has_halves EQUAL -1 AND NOT has_atan EQUAL -1)
            message("src/${f}: inline half-edge face walker")
            set(failed 1)
        endif()
    endif()
endforeach()

file(READ "${SRC_DIR}/polygon/OffsetRings.cpp" offset_text)
foreach(drop drop_needle_tips drop_pass_through)
    string(FIND "${offset_text}" "void ${drop}(" start)
    if(start EQUAL -1)
        message("src/polygon/OffsetRings.cpp: missing ${drop}")
        set(failed 1)
        continue()
    endif()
    string(SUBSTRING "${offset_text}" ${start} 1200 body)
    string(FIND "${body}" "charge_work(" charged)
    if(charged EQUAL -1)
        message("src/polygon/OffsetRings.cpp: ${drop} does not charge_work")
        set(failed 1)
    endif()
endforeach()

if(failed)
    message(FATAL_ERROR "check_arrangement_single_owner: second owner or retired engine")
endif()
