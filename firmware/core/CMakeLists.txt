# SPDX-License-Identifier: GPL-3.0-or-later
#
# Portable scope logic: trigger, measurements, ring buffer, link protocol.
# No Pico SDK calls, so the firmware and the host tests build the same code.
add_library(scope_core STATIC
    src/capture_math.cpp
    src/protocol.cpp
)
target_include_directories(scope_core PUBLIC include)
target_compile_features(scope_core PUBLIC cxx_std_20)
