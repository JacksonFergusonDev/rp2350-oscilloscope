// SPDX-License-Identifier: GPL-3.0-or-later
#include "scope/capture_math.hpp"

#include <array>
#include <cmath>

namespace scope {

RatePlan plan_sample_rate(std::uint32_t sys_clock_hz, double requested_hz,
                          std::uint32_t cycles_per_sample) {
  constexpr std::uint32_t kMaxDivider = 65535;
  const double top = static_cast<double>(sys_clock_hz) / static_cast<double>(cycles_per_sample);
  std::uint32_t div = kMaxDivider;
  if (requested_hz > 0.0) {
    const double ideal = std::ceil(top / requested_hz - 1e-9);
    if (ideal < 1.0) {
      div = 1;
    } else if (ideal < static_cast<double>(kMaxDivider)) {
      div = static_cast<std::uint32_t>(ideal);
    }
  }
  return RatePlan{div, top / static_cast<double>(div)};
}

namespace {

template <typename Sample>
SequenceCheck check_counter_impl(std::span<const Sample> samples, int step, unsigned bits) {
  SequenceCheck result;
  const std::uint32_t mask = (bits >= 32) ? 0xFFFFFFFFu : ((1u << bits) - 1u);
  for (std::size_t i = 1; i < samples.size(); ++i) {
    const std::uint32_t expected =
        (static_cast<std::uint32_t>(samples[i - 1]) + static_cast<std::uint32_t>(step)) & mask;
    if ((static_cast<std::uint32_t>(samples[i]) & mask) != expected) {
      if (result.errors == 0) {
        result.first_error = i;
      }
      ++result.errors;
    }
  }
  return result;
}

constexpr std::array<std::uint32_t, 256> make_crc_table() {
  std::array<std::uint32_t, 256> table{};
  for (std::uint32_t i = 0; i < 256; ++i) {
    std::uint32_t c = i;
    for (int k = 0; k < 8; ++k) {
      c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
    }
    table[i] = c;
  }
  return table;
}

constexpr auto kCrcTable = make_crc_table();

}  // namespace

SequenceCheck check_counter(std::span<const std::uint8_t> samples, int step, unsigned bits) {
  return check_counter_impl(samples, step, bits);
}

SequenceCheck check_counter(std::span<const std::uint16_t> samples, int step, unsigned bits) {
  return check_counter_impl(samples, step, bits);
}

std::uint32_t crc32(std::span<const std::uint8_t> data, std::uint32_t crc) {
  crc = ~crc;
  for (const std::uint8_t b : data) {
    crc = kCrcTable[(crc ^ b) & 0xFFu] ^ (crc >> 8);
  }
  return ~crc;
}

}  // namespace scope
