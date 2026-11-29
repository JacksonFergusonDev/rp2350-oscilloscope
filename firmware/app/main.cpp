// SPDX-License-Identifier: GPL-3.0-or-later
//
// Phase 1 capture firmware: takes commands over USB serial and returns raw
// captures. The wire format is in firmware/README.md.
#include <array>
#include <cinttypes>
#include <cstdio>
#include <string_view>

#include "board.hpp"
#include "capture.hpp"
#include "hardware/clocks.h"
#include "hardware/vreg.h"
#include "pico/stdlib.h"
#include "scope/capture_math.hpp"
#include "scope/protocol.hpp"

namespace {

constexpr const char* kVersion = "0.1.0";
bool last_rx_stalled = false;

void reply(const char* line) {
  std::fputs(line, stdout);
  std::fputc('\n', stdout);
  std::fflush(stdout);
}

void send_info() {
  std::printf("info fw=%s sys_hz=%" PRIu32 " bits=%u max_samples=%" PRIu32
              " source=%s rate=%" PRIu32 " phase=%u rxstall=%d\n",
              kVersion, clock_get_hz(clk_sys), board::kAdcBits, capture::max_samples(),
              capture::source() == scope::Source::Pattern ? "pattern" : "adc",
              static_cast<std::uint32_t>(capture::rate()), capture::phase(),
              last_rx_stalled ? 1 : 0);
  std::fflush(stdout);
}

void send_capture(std::uint32_t samples) {
  const capture::Result r = capture::run(samples);
  last_rx_stalled = r.rx_stalled;
  const scope::FrameHeader h{r.samples, static_cast<std::uint32_t>(capture::rate()),
                             static_cast<std::uint8_t>(board::kAdcBits),
                             static_cast<std::uint32_t>(r.bytes.size()), scope::crc32(r.bytes)};
  std::array<char, scope::kMaxHeaderLength> header{};
  const std::size_t len = scope::format_header(h, header);
  std::fwrite(header.data(), 1, len, stdout);
  std::fwrite(r.bytes.data(), 1, r.bytes.size(), stdout);
  std::fputs("end\n", stdout);
  std::fflush(stdout);
}

void handle(std::string_view line) {
  const auto cmd = scope::parse_command(line);
  if (!cmd) {
    reply("error unknown command");
    return;
  }
  switch (cmd->kind) {
    case scope::Command::Kind::Ping:
      reply("pong");
      break;
    case scope::Command::Kind::Info:
      send_info();
      break;
    case scope::Command::Kind::Rate:
      std::printf("ok rate=%" PRIu32 "\n",
                  static_cast<std::uint32_t>(capture::set_rate(static_cast<double>(cmd->value))));
      std::fflush(stdout);
      break;
    case scope::Command::Kind::Source:
      capture::set_source(cmd->source);
      reply("ok");
      break;
    case scope::Command::Kind::Phase:
      capture::set_phase(static_cast<unsigned>(cmd->value));
      reply("ok");
      break;
    case scope::Command::Kind::Capture:
      send_capture(cmd->value > capture::max_samples() ? capture::max_samples()
                                                       : static_cast<std::uint32_t>(cmd->value));
      break;
  }
}

}  // namespace

int main() {
  // Raise the core voltage before raising the clock.
  vreg_set_voltage(VREG_VOLTAGE_1_15);
  sleep_ms(10);
  set_sys_clock_khz(board::kSysClockKhz, true);

  stdio_init_all();
  // Captures are binary, so turn off "\n" to "\r\n" translation.
  stdio_set_translate_crlf(&stdio_usb, false);

  capture::init(clock_get_hz(clk_sys));

  std::array<char, 64> line{};
  std::size_t len = 0;
  while (true) {
    const int c = getchar_timeout_us(100'000);
    if (c == PICO_ERROR_TIMEOUT) {
      continue;
    }
    if (c == '\n' || c == '\r') {
      if (len > 0) {
        handle(std::string_view(line.data(), len));
      }
      len = 0;
    } else if (len < line.size()) {
      line[len++] = static_cast<char>(c);
    } else {
      len = line.size() + 1;  // too long: swallow until the line ends
    }
  }
}
