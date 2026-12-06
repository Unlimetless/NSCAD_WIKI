# Minimal package config: exposes the exported nscad::kernel target.
if(NOT TARGET nscad::kernel)
    include("${CMAKE_CURRENT_LIST_DIR}/nscadKernelTargets.cmake")
endif()