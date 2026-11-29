// SPDX-License-Identifier: GPL-3.0-or-later
//
// Sample-rate planning and capture self-checks. Portable: no Pico SDK calls.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace scope {

// PIO clock divider choice for a requested sample rate. The capture program
// takes `cycles_per_sample` PIO clocks per sample. Only integer dividers are
// used: a fractional divider spreads the PIO clock edges unevenly, which shows
// up as sample clock jitter.
struct RatePlan {
  std::uint32_t divider;  // PIO clock divider, 1 to 65535
  double sample_rate_hz;  // what the capture will actually run at
};

// Picks the smallest integer divider whose rate doesn't exceed the request,
// clamped to the PIO's 1 to 65535 range.
RatePlan plan_sample_rate(std::uint32_t sys_clock_hz, double requested_hz,
                          std::uint32_t cycles_per_sample);

// Result of checking a capture of the PIO test pattern, a counter that steps
// by `step` (mod 2^bits) each sample. Any break in the sequence is a dropped,
// repeated or corrupted sample.
struct SequenceCheck {
  std::size_t errors = 0;
  std::size_t first_error = 0;  // index of the first sample that broke the sequence
};

SequenceCheck check_counter(std::span<const std::uint8_t> samples, int step, unsigned bits = 8);
SequenceCheck check_counter(std::span<const std::uint16_t> samples, int step, unsigned bits);

// CRC-32 (IEEE 802.3, the same as zlib.crc32 and Python's binascii.crc32).
std::uint32_t crc32(std::span<const std::uint8_t> data, std::uint32_t crc = 0);

}  // namespace scope
