# SPDX-License-Identifier: GPL-3.0-or-later
#
# RP2350 oscilloscope firmware for the Pico 2. Build from the repository root:
#   cmake -S firmware -B build/firmware && cmake --build build/firmware
# Needs PICO_SDK_PATH (or PICO_SDK_FETCH_FROM_GIT=ON) and arm-none-eabi-gcc.
cmake_minimum_required(VERSION 3.13...3.31)

set(PICO_BOARD pico2 CACHE STRING "Board type")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Platform")

include(pico_sdk_import.cmake)

project(rp2350_scope C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

pico_sdk_init()

add_subdirectory(core)

add_executable(scope
    app/capture.cpp
    app/main.cpp
)
pico_generate_pio_header(scope ${CMAKE_CURRENT_LIST_DIR}/app/capture.pio)
target_compile_options(scope PRIVATE -Wall -Wextra)
target_link_libraries(scope PRIVATE
    scope_core
    pico_stdlib
    hardware_clocks
    hardware_dma
    hardware_pio
    hardware_vreg
)
pico_enable_stdio_usb(scope 1)
pico_enable_stdio_uart(scope 0)
pico_add_extra_outputs(scope)
