// SPDX-License-Identifier: GPL-3.0-or-later
#include <doctest/doctest.h>

#include <array>
#include <string_view>

#include "scope/protocol.hpp"

using scope::Command;

TEST_CASE("parse commands") {
  CHECK(scope::parse_command("ping")->kind == Command::Kind::Ping);
  CHECK(scope::parse_command("  info\t")->kind == Command::Kind::Info);

  const auto rate = scope::parse_command("rate 60000000");
  REQUIRE(rate);
  CHECK(rate->kind == Command::Kind::Rate);
  CHECK(rate->value == 60000000u);

  const auto cap = scope::parse_command("capture   4096");
  REQUIRE(cap);
  CHECK(cap->kind == Command::Kind::Capture);
  CHECK(cap->value == 4096u);

  CHECK(scope::parse_command("source pattern")->source == scope::Source::Pattern);
  CHECK(scope::parse_command("source adc")->source == scope::Source::Adc);

  const auto phase = scope::parse_command("phase 1");
  REQUIRE(phase);
  CHECK(phase->kind == Command::Kind::Phase);
  CHECK(phase->value == 1u);
  CHECK(scope::parse_command("phase 0")->value == 0u);
}

TEST_CASE("reject bad commands") {
  for (const std::string_view bad :
       {"", "pong", "ping 1", "rate", "rate 0", "rate -5", "rate 12x", "capture 0", "capture 10 20",
        "source dac", "phase 2", "phase", "CAPTURE 10"}) {
    CAPTURE(bad);
    CHECK_FALSE(scope::parse_command(bad));
  }
}

TEST_CASE("frame header round trip") {
  const scope::FrameHeader h{262144, 120000000, 8, 262144, 0x0badf00d};
  std::array<char, scope::kMaxHeaderLength> buf{};
  const auto len = scope::format_header(h, buf);
  const std::string_view line(buf.data(), len);
  CHECK(line == "capture n=262144 rate=120000000 bits=8 bytes=262144 crc32=0badf00d\n");

  const auto parsed = scope::parse_header(line.substr(0, line.size() - 1));
  REQUIRE(parsed);
  CHECK(parsed->samples == h.samples);
  CHECK(parsed->sample_rate_hz == h.sample_rate_hz);
  CHECK(parsed->bits == h.bits);
  CHECK(parsed->bytes == h.bytes);
  CHECK(parsed->crc32 == h.crc32);
}

TEST_CASE("largest header fits kMaxHeaderLength") {
  std::array<char, scope::kMaxHeaderLength> buf{};
  CHECK(scope::format_header({0xFFFFFFFF, 0xFFFFFFFF, 255, 0xFFFFFFFF, 0xFFFFFFFF}, buf) > 0);
}

TEST_CASE("header that doesn't fit") {
  std::array<char, 16> small{};
  CHECK(scope::format_header({1, 1, 8, 1, 0}, small) == 0);
}

TEST_CASE("reject bad headers") {
  CHECK_FALSE(scope::parse_header("capture n=1 rate=1 bits=8 bytes=1"));
  CHECK_FALSE(scope::parse_header("capture n=1 rate=1 bits=8 bytes=1 crc32=zz"));
  CHECK_FALSE(scope::parse_header("capture rate=1 n=1 bits=8 bytes=1 crc32=00"));
  CHECK_FALSE(scope::parse_header("frame n=1 rate=1 bits=8 bytes=1 crc32=00"));
}
