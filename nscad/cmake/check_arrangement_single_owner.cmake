# NSCAD 2D CAD Kernel - arrangement single-owner gate.
#
# Run as: cmake -DSRC_DIR=<repo>/src -P check_arrangement_single_owner.cmake
#
# Fails when a retired engine name remains, when a shared arrangement,
# classification, or tracing helper is defined outside Arrangement.cpp /
# arrangement.hpp, or when OffsetRings drop helpers skip charge_work().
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
    "boolean/Arrangement.cpp"
    "internal/arrangement.hpp"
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
            string(REGEX MATCH "arrangement::${name}[ \t]*\\(" owned "${code}")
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
    endforeach()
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
