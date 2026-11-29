// SPDX-License-Identifier: GPL-3.0-or-later
#include <doctest/doctest.h>

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "scope/capture_math.hpp"

TEST_CASE("sample rate plan uses integer dividers") {
  SUBCASE("top rate") {
    const auto p = scope::plan_sample_rate(240'000'000, 120e6, 2);
    CHECK(p.divider == 1);
    CHECK(p.sample_rate_hz == doctest::Approx(120e6));
  }
  SUBCASE("request above the top rate is clamped") {
    CHECK(scope::plan_sample_rate(240'000'000, 500e6, 2).divider == 1);
  }
  SUBCASE("rounds down to the next achievable rate") {
    const auto p = scope::plan_sample_rate(240'000'000, 50e6, 2);
    CHECK(p.divider == 3);
    CHECK(p.sample_rate_hz == doctest::Approx(40e6));
  }
  SUBCASE("exact division") { CHECK(scope::plan_sample_rate(240'000'000, 60e6, 2).divider == 2); }
  SUBCASE("slowest rate") {
    CHECK(scope::plan_sample_rate(240'000'000, 1.0, 2).divider == 65535);
    CHECK(scope::plan_sample_rate(240'000'000, 0.0, 2).divider == 65535);
  }
}

TEST_CASE("counter check finds breaks in the test pattern") {
  SUBCASE("clean decrementing counter wraps at 8 bits") {
    std::vector<std::uint8_t> s;
    for (int i = 0; i < 600; ++i) {
      s.push_back(static_cast<std::uint8_t>(255 - (i % 256)));
    }
    const auto r = scope::check_counter(std::span<const std::uint8_t>(s), -1);
    CHECK(r.errors == 0);
  }
  SUBCASE("a dropped sample is one error") {
    const std::vector<std::uint8_t> s{5, 4, 3, 1, 0, 255};
    const auto r = scope::check_counter(std::span<const std::uint8_t>(s), -1);
    CHECK(r.errors == 1);
    CHECK(r.first_error == 3);
  }
  SUBCASE("10-bit counter in 16-bit samples") {
    const std::vector<std::uint16_t> s{1, 0, 1023, 1022};
    CHECK(scope::check_counter(std::span<const std::uint16_t>(s), -1, 10).errors == 0);
  }
}

TEST_CASE("crc32 matches zlib") {
  constexpr std::string_view text = "123456789";
  const std::span<const std::uint8_t> bytes(reinterpret_cast<const std::uint8_t*>(text.data()),
                                            text.size());
  CHECK(scope::crc32(bytes) == 0xCBF43926u);
  // Incremental use gives the same answer.
  CHECK(scope::crc32(bytes.subspan(4), scope::crc32(bytes.first(4))) == 0xCBF43926u);
  CHECK(scope::crc32({}) == 0u);
}
