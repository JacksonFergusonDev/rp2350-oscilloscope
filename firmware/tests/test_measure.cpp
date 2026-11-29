// SPDX-License-Identifier: GPL-3.0-or-later
#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

#include "scope/measure.hpp"

TEST_CASE("stats of a constant") {
  const std::vector<std::uint8_t> s(100, 42);
  const auto st = scope::compute_stats(std::span<const std::uint8_t>(s));
  REQUIRE(st);
  CHECK(st->min == 42);
  CHECK(st->max == 42);
  CHECK(st->peak_to_peak() == 0);
  CHECK(st->mean == doctest::Approx(42.0));
  CHECK(st->rms_ac == doctest::Approx(0.0));
}

TEST_CASE("stats of an empty capture") {
  CHECK_FALSE(scope::compute_stats(std::span<const std::uint8_t>()));
}

TEST_CASE("stats and frequency of a sine") {
  // 1 MHz sine at 100 MSPS, amplitude 100 codes around 128.
  constexpr double fs = 100e6;
  constexpr double f = 1e6;
  std::vector<std::uint8_t> s;
  for (int i = 0; i < 10000; ++i) {
    s.push_back(static_cast<std::uint8_t>(
        std::lround(128.0 + 100.0 * std::sin(2.0 * std::numbers::pi * f * i / fs))));
  }
  const std::span<const std::uint8_t> view(s);
  const auto st = scope::compute_stats(view);
  REQUIRE(st);
  CHECK(st->min == 28);
  CHECK(st->max == 228);
  CHECK(st->mean == doctest::Approx(128.0).epsilon(0.001));
  CHECK(st->rms_ac == doctest::Approx(100.0 / std::sqrt(2.0)).epsilon(0.005));

  const auto freq = scope::estimate_frequency(view, scope::TriggerConfig{128, 10}, fs);
  REQUIRE(freq);
  CHECK(*freq == doctest::Approx(f).epsilon(0.001));
}

TEST_CASE("frequency needs two crossings") {
  const std::vector<std::uint8_t> s{0, 255, 255};
  CHECK_FALSE(scope::estimate_frequency(std::span<const std::uint8_t>(s), {}, 1e6));
}

TEST_CASE("calibration") {
  const scope::Calibration cal{0.1, 128.0};
  CHECK(cal.to_volts(128.0) == doctest::Approx(0.0));
  CHECK(cal.to_volts(228.0) == doctest::Approx(10.0));
}
