// SPDX-License-Identifier: GPL-3.0-or-later
//
// The USB link protocol between the scope and a host. Portable: no Pico SDK
// calls. See firmware/README.md for the wire format.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace scope {

enum class Source : std::uint8_t { Adc, Pattern };

struct Command {
  enum class Kind : std::uint8_t { Ping, Info, Rate, Source, Phase, Capture };
  Kind kind;
  std::uint64_t value = 0;             // Rate: requested Hz. Phase: 0 or 1. Capture: sample count
  scope::Source source = Source::Adc;  // Source only
};

// Parses one command line, without its line ending. Whitespace between
// words may be any run of spaces or tabs. Returns nothing for an unknown
// command or a bad argument.
std::optional<Command> parse_command(std::string_view line);

// Describes a capture frame: the header line, then `bytes` raw bytes of
// little-endian samples, then the line "end".
struct FrameHeader {
  std::uint32_t samples;
  std::uint32_t sample_rate_hz;
  std::uint8_t bits;
  std::uint32_t bytes;
  std::uint32_t crc32;  // of the raw sample bytes
};

// Longest possible header line, with every field at its maximum.
inline constexpr std::size_t kMaxHeaderLength = 96;

// Writes the header line, ending in '\n', into `out`. Returns the length, or
// 0 if `out` is too small (kMaxHeaderLength is always enough).
std::size_t format_header(const FrameHeader& h, std::span<char> out);

// Parses a header line (without its '\n'). The host tooling does the same in
// Python; this keeps the firmware and the tests honest about the format.
std::optional<FrameHeader> parse_header(std::string_view line);

}  // namespace scope
