// SPDX-License-Identifier: GPL-3.0-or-later
//
// Edge trigger search over a stored capture. Portable: no Pico SDK calls.
//
// Phase 1 captures a whole record and then searches it for the trigger
// ("acquire, then trigger"), so the search runs on the CPU after DMA stops.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace scope {

enum class Edge : std::uint8_t { Rising, Falling };

struct TriggerConfig {
  std::uint16_t level = 128;     // ADC code the signal must cross
  std::uint16_t hysteresis = 4;  // codes the signal must go past the level on the far side to arm
  Edge edge = Edge::Rising;
};

// Returns the index of the first sample at or after `from` that completes a
// crossing of `cfg.level` in the configured direction. The signal must first
// sit at least `cfg.hysteresis` codes on the opposite side of the level, so
// noise riding on the level doesn't fire the trigger repeatedly.
template <typename Sample>
std::optional<std::size_t> find_trigger(std::span<const Sample> samples, const TriggerConfig& cfg,
                                        std::size_t from = 0) {
  const int level = cfg.level;
  const int hyst = cfg.hysteresis;
  bool armed = false;
  for (std::size_t i = from; i < samples.size(); ++i) {
    const int s = samples[i];
    if (cfg.edge == Edge::Rising) {
      if (s <= level - hyst) {
        armed = true;
      } else if (armed && s >= level) {
        return i;
      }
    } else {
      if (s >= level + hyst) {
        armed = true;
      } else if (armed && s <= level) {
        return i;
      }
    }
  }
  return std::nullopt;
}

// Where a display window of `length` samples sits in a record of
// `record_size` samples, with `pre_trigger` samples before the trigger point.
struct Window {
  std::size_t start;    // first sample of the window in the record
  std::size_t trigger;  // trigger sample in the record
};

// Finds the first trigger that leaves room for the whole window inside the
// record. Returns nothing if there is no such trigger, or if the window
// doesn't fit the record at all.
template <typename Sample>
std::optional<Window> find_trigger_window(std::span<const Sample> record, const TriggerConfig& cfg,
                                          std::size_t length, std::size_t pre_trigger) {
  if (length == 0 || length > record.size() || pre_trigger >= length) {
    return std::nullopt;
  }
  const std::size_t post = length - pre_trigger;
  // A trigger at index t needs t >= pre_trigger and t + post <= size.
  const std::size_t last = record.size() - post;
  // Arming may happen before pre_trigger, so search the full prefix but only
  // accept a crossing at or after pre_trigger.
  std::size_t from = 0;
  while (from <= last) {
    auto t = find_trigger(record.first(last + 1), cfg, from);
    if (!t) {
      return std::nullopt;
    }
    if (*t >= pre_trigger) {
      return Window{*t - pre_trigger, *t};
    }
    from = *t + 1;
  }
  return std::nullopt;
}

}  // namespace scope
