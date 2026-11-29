# SPDX-License-Identifier: GPL-3.0-or-later
#
# Host unit tests for the portable core. Build and run from the repository root:
#   cmake -S firmware/tests -B build/host-tests && cmake --build build/host-tests && ctest --test-dir build/host-tests
cmake_minimum_required(VERSION 3.20)
project(scope_host_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.3
    GIT_SHALLOW TRUE
)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(doctest)

add_subdirectory(../core core)
target_compile_options(scope_core PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion)

add_executable(scope_tests
    main.cpp
    test_capture_math.cpp
    test_measure.cpp
    test_protocol.cpp
    test_ring.cpp
    test_trigger.cpp
)
target_link_libraries(scope_tests PRIVATE scope_core doctest::doctest)
target_compile_options(scope_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_test(NAME scope_tests COMMAND scope_tests)
