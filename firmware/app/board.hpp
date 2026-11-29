// SPDX-License-Identifier: GPL-3.0-or-later
//
// Phase 1 dev-board wiring and clock setup: a Pico 2 on the AD9283 carrier
// (hardware/adc-carrier). Provisional until Rev A settles the pin map.
#pragma once

#include <cstdint>

namespace board {

// ADC data bus D0 upward on consecutive GPIOs (PIO `in` reads a contiguous run).
inline constexpr unsigned kBusBasePin = 0;        // GP0..GP7 (GP0..GP9 for a 10-bit ADC)
inline constexpr unsigned kAdcClockPin = 10;      // PIO side-set output to the ADC clock input
inline constexpr unsigned kAdcPowerDownPin = 11;  // high tri-states the ADC outputs

// Test pattern output, read back by the capture program in place of the ADC
// bus. Leave these pins unconnected: the pattern drives them.
inline constexpr unsigned kPatternBasePin = 12;  // GP12..GP19 (GP12..GP21 for 10 bits)

// Bits per sample on the ADC bus: 8 or 10.
inline constexpr unsigned kAdcBits = 8;

// System clock. 200 MHz gives 100 MSPS with the 2-cycle capture loop. It is an
// overclock (the RP2350 is rated for 150 MHz, datasheet section 8.1) and runs
// the core at 1.15 V. Community reports run 300 MHz or more, but treat higher
// clocks as per-board validation. See engineering/decisions/clocking.md.
inline constexpr std::uint32_t kSysClockKhz = 200'000;

// PIO cycles per sample in capture.pio.
inline constexpr std::uint32_t kCyclesPerSample = 2;

// Capture buffer: 256 KiB, as the direction plans.
inline constexpr std::uint32_t kBufferBytes = 256 * 1024;

}  // namespace board
