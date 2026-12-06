# Minimal install-package consumer: verifies that the installed kernel
# package is really consumable via find_package(nscadKernel) + nscad::kernel.
# This project is deliberately NOT add_subdirectory'd into the main build; it
# is configured by CI (and a local gate) against a real installation
# prefix produced by `cmake --install`.
cmake_minimum_required(VERSION 3.20)
project(nscad_install_consumer LANGUAGES CXX)

find_package(nscadKernel 1.0 REQUIRED)

add_executable(install_consumer main.cpp)
target_link_libraries(install_consumer PRIVATE nscad::kernel)

if(MSVC)
    target_compile_options(install_consumer PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(install_consumer PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME install_consumer_runs COMMAND install_consumer)
