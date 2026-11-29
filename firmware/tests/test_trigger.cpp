// SPDX-License-Identifier: GPL-3.0-or-later
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "scope/trigger.hpp"

using scope::Edge;
using scope::TriggerConfig;
using Samples = std::vector<std::uint8_t>;

TEST_CASE("rising edge fires on the first sample at or above the level after arming") {
  const Samples s{200, 200, 100, 110, 127, 128, 200};
  const auto t = scope::find_trigger(std::span<const std::uint8_t>(s), TriggerConfig{128, 4});
  REQUIRE(t);
  CHECK(*t == 5);
}

TEST_CASE("a signal that starts above the level must dip below it before firing") {
  const Samples s{130, 140, 150};
  CHECK_FALSE(scope::find_trigger(std::span<const std::uint8_t>(s), TriggerConfig{128, 4}));
}

TEST_CASE("noise inside the hysteresis band doesn't arm the trigger") {
  // Wanders between 126 and 130 around a level of 128 with 4 codes of hysteresis.
  const Samples s{126, 130, 126, 130, 125, 129, 124, 128};
  const auto t = scope::find_trigger(std::span<const std::uint8_t>(s), TriggerConfig{128, 4});
  REQUIRE(t);
  CHECK(*t == 7);  // armed only at 124
}

TEST_CASE("falling edge") {
  const Samples s{50, 140, 132, 128, 20};
  const auto t =
      scope::find_trigger(std::span<const std::uint8_t>(s), TriggerConfig{128, 4, Edge::Falling});
  REQUIRE(t);
  CHECK(*t == 3);
}

TEST_CASE("search starts at the given index and works on 16-bit samples") {
  const std::vector<std::uint16_t> s{0, 1023, 0, 1023};
  const auto t = scope::find_trigger(std::span<const std::uint16_t>(s), TriggerConfig{512, 8}, 2);
  REQUIRE(t);
  CHECK(*t == 3);
}

TEST_CASE("trigger window leaves room for pre- and post-trigger samples") {
  // Square wave with a period of 10: low for 5, high for 5.
  Samples s;
  for (int i = 0; i < 100; ++i) {
    s.push_back((i % 10) < 5 ? 0 : 255);
  }
  const std::span<const std::uint8_t> rec(s);

  SUBCASE("first crossing too early for the pre-trigger is skipped") {
    const auto w = scope::find_trigger_window(rec, TriggerConfig{128, 4}, 20, 12);
    REQUIRE(w);
    CHECK(w->trigger == 15);
    CHECK(w->start == 3);
  }
  SUBCASE("no crossing leaves room for the post-trigger") {
    CHECK_FALSE(scope::find_trigger_window(rec, TriggerConfig{128, 4}, 100, 10));
  }
  SUBCASE("bad window sizes") {
    CHECK_FALSE(scope::find_trigger_window(rec, TriggerConfig{}, 0, 0));
    CHECK_FALSE(scope::find_trigger_window(rec, TriggerConfig{}, 10, 10));
    CHECK_FALSE(scope::find_trigger_window(rec, TriggerConfig{}, 101, 0));
  }
  SUBCASE("last possible trigger is accepted") {
    // Window of 91 with pre-trigger 5: trigger must be in [5, 9]. Crossing at 5.
    const auto w = scope::find_trigger_window(rec, TriggerConfig{128, 4}, 91, 5);
    REQUIRE(w);
    CHECK(w->trigger == 5);
    CHECK(w->start == 0);
  }
}
