// SPDX-License-Identifier: GPL-3.0-or-later
//
// Waveform measurements on raw ADC codes. Portable: no Pico SDK calls.
// Convert to volts with a Calibration once the analog front end exists.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "scope/trigger.hpp"

namespace scope {

struct Stats {
  int min = 0;
  int max = 0;
  double mean = 0.0;
  double rms_ac = 0.0;  // RMS with the mean removed
  int peak_to_peak() const { return max - min; }
};

template <typename Sample>
std::optional<Stats> compute_stats(std::span<const Sample> samples) {
  if (samples.empty()) {
    return std::nullopt;
  }
  Stats st;
  st.min = samples[0];
  st.max = samples[0];
  // Sums of up to 2^18 samples of 16-bit codes fit easily in 64 bits.
  std::uint64_t sum = 0;
  std::uint64_t sum_sq = 0;
  for (const Sample s : samples) {
    const int v = s;
    st.min = v < st.min ? v : st.min;
    st.max = v > st.max ? v : st.max;
    sum += static_cast<std::uint64_t>(v);
    sum_sq += static_cast<std::uint64_t>(v) * static_cast<std::uint64_t>(v);
  }
  const double n = static_cast<double>(samples.size());
  st.mean = static_cast<double>(sum) / n;
  const double var = static_cast<double>(sum_sq) / n - st.mean * st.mean;
  st.rms_ac = var > 0.0 ? std::sqrt(var) : 0.0;
  return st;
}

// Estimates the signal frequency from the spacing of trigger crossings,
// averaged from the first crossing to the last. Needs at least two
// crossings. `sample_rate_hz` is the capture's sample rate.
template <typename Sample>
std::optional<double> estimate_frequency(std::span<const Sample> samples, const TriggerConfig& cfg,
                                         double sample_rate_hz) {
  auto first = find_trigger(samples, cfg, 0);
  if (!first) {
    return std::nullopt;
  }
  std::size_t last = *first;
  std::size_t cycles = 0;
  std::size_t from = *first + 1;
  while (auto next = find_trigger(samples, cfg, from)) {
    last = *next;
    ++cycles;
    from = *next + 1;
  }
  if (cycles == 0) {
    return std::nullopt;
  }
  const double period_samples = static_cast<double>(last - *first) / static_cast<double>(cycles);
  return sample_rate_hz / period_samples;
}

// Linear map from ADC code to volts at the probe tip.
struct Calibration {
  double volts_per_code = 1.0;
  double zero_code = 0.0;  // code that reads 0 V
  double to_volts(double code) const { return (code - zero_code) * volts_per_code; }
};

}  // namespace scope
