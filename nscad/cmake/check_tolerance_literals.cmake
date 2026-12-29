# NSCAD 2D CAD Kernel - tolerance literal gate.
#
# Run as: cmake -DSRC_DIR=<repo>/src -P check_tolerance_literals.cmake
#
# Fails when code in src/ (line comments removed) spells a floating literal
# with an exponent (1e-6, 1E-6, 1.0e-6, 2e30, 1e+40), a hexadecimal one
# (0x1p-20) or a decimal with a zero right after the point (0.000001, the
# spelling of 1e-2 and below). A tolerance lives in include/nscad/precision.hpp
# (or limits.hpp / domain header outside src/) or in a helper built on it; a sentinel is
# std::numeric_limits. A named algorithm constant with its derivation is
# allowed by file and name in ALLOWED below.
# It matched only a lower case e with a negative exponent and
# 1e20 to 1e39. tests/fixtures/tolerance_literals holds one file per form.
if(NOT DEFINED SRC_DIR)
    message(FATAL_ERROR "check_tolerance_literals: SRC_DIR is not set")
endif()

set(ALLOWED
    "Geometry.cpp:kSegmentSeriesMaxAngle"
)
set(START "(^|[^A-Za-z0-9_.])")
set(LITERAL "${START}([0-9]+[.]?[0-9]*|[.][0-9]+)[eE][-+]?[0-9]|0[xX][0-9A-Fa-f.]*[pP]|${START}0*[.]0+[1-9]")

file(GLOB_RECURSE files RELATIVE "${SRC_DIR}"
     "${SRC_DIR}/*.cpp" "${SRC_DIR}/*.hpp" "${SRC_DIR}/*.h")
list(SORT files)
if(NOT files)
    message(FATAL_ERROR "check_tolerance_literals: no sources under ${SRC_DIR}")
endif()

set(found 0)
foreach(f IN LISTS files)
    file(READ "${SRC_DIR}/${f}" text)
    # One list item per line: protect the list separator and brackets first.
    string(REPLACE ";" "<semicolon>" text "${text}")
    string(REPLACE "[" "<lb>" text "${text}")
    string(REPLACE "]" "<rb>" text "${text}")
    string(REPLACE "\n" ";" lines "${text}")
    get_filename_component(base "${f}" NAME)
    set(n 0)
    foreach(line IN LISTS lines)
        math(EXPR n "${n} + 1")
        string(REGEX REPLACE "//.*$" "" code "${line}")
        if(NOT code MATCHES "${LITERAL}")
            continue()
        endif()
        set(ok FALSE)
        foreach(entry IN LISTS ALLOWED)
            string(REPLACE ":" ";" parts "${entry}")
            list(GET parts 0 afile)
            list(GET parts 1 aname)
            if(base STREQUAL afile AND code MATCHES "constexpr" AND code MATCHES "${aname} = ")
                set(ok TRUE)
            endif()
        endforeach()
        if(NOT ok)
            string(REPLACE "<semicolon>" ";" code "${code}")
            string(REPLACE "<lb>" "[" code "${code}")
            string(REPLACE "<rb>" "]" code "${code}")
            message(SEND_ERROR "src/${f}:${n}: tolerance literal: ${code}")
            math(EXPR found "${found} + 1")
        endif()
    endforeach()
endforeach()

if(found GREATER 0)
    message(FATAL_ERROR "check_tolerance_literals: ${found} literal(s); use precision.hpp / limits.hpp")
endif()
list(LENGTH files count)
message(STATUS "check_tolerance_literals: ${count} files clean")
