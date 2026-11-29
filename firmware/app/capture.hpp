// SPDX-License-Identifier: GPL-3.0-or-later
//
// PIO and DMA capture engine: the only capture code that touches the Pico SDK.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "scope/protocol.hpp"

namespace capture {

struct Result {
  std::span<const std::uint8_t> bytes;  // raw little-endian samples
  std::uint32_t samples;
  bool rx_stalled;  // the PIO RX FIFO filled up, so the capture lost timing
};

// Claims the PIO state machines and DMA channel and loads the programs.
void init(std::uint32_t sys_clock_hz);

// Sets the sample rate to the fastest integer-divider rate at or below the
// request. Returns the rate the capture will run at.
double set_rate(double requested_hz);
double rate();

void set_source(scope::Source source);
scope::Source source();

// Which half of the ADC clock period the PIO samples the bus in: 0 samples
// while the ADC clock is low, 1 while it is high. Pick whichever lands in the
// ADC's data-valid window; the test pattern can't tell, only a real ADC can.
void set_phase(unsigned phase);
unsigned phase();

// Most samples one capture can hold.
std::uint32_t max_samples();

// Captures `samples` samples (rounded up to fill whole 32-bit words, and
// clamped to max_samples()) into the static buffer and blocks until done.
Result run(std::uint32_t samples);

}  // namespace capture
