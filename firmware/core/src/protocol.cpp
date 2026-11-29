// SPDX-License-Identifier: GPL-3.0-or-later
#include "scope/protocol.hpp"

#include <inttypes.h>

#include <array>
#include <charconv>
#include <cstdio>

namespace scope {

namespace {

bool is_space(char c) { return c == ' ' || c == '\t'; }

// Splits off the next whitespace-separated word.
std::string_view next_word(std::string_view& rest) {
  std::size_t i = 0;
  while (i < rest.size() && is_space(rest[i])) {
    ++i;
  }
  std::size_t j = i;
  while (j < rest.size() && !is_space(rest[j])) {
    ++j;
  }
  const std::string_view word = rest.substr(i, j - i);
  rest.remove_prefix(j);
  return word;
}

template <typename T>
std::optional<T> parse_uint(std::string_view s, int base = 10) {
  T v{};
  const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), v, base);
  if (ec != std::errc{} || ptr != s.data() + s.size() || s.empty()) {
    return std::nullopt;
  }
  return v;
}

// Reads "key=value" and checks the key.
std::optional<std::string_view> field(std::string_view word, std::string_view key) {
  if (word.size() <= key.size() || word.substr(0, key.size()) != key || word[key.size()] != '=') {
    return std::nullopt;
  }
  return word.substr(key.size() + 1);
}

template <typename T>
std::optional<T> uint_field(std::string_view word, std::string_view key, int base = 10) {
  const auto value = field(word, key);
  return value ? parse_uint<T>(*value, base) : std::nullopt;
}

}  // namespace

std::optional<Command> parse_command(std::string_view line) {
  std::string_view rest = line;
  const std::string_view verb = next_word(rest);
  const std::string_view arg = next_word(rest);
  if (!next_word(rest).empty()) {
    return std::nullopt;  // too many words
  }
  if (verb == "ping" && arg.empty()) {
    return Command{Command::Kind::Ping};
  }
  if (verb == "info" && arg.empty()) {
    return Command{Command::Kind::Info};
  }
  if (verb == "rate") {
    if (auto hz = parse_uint<std::uint64_t>(arg); hz && *hz > 0) {
      return Command{Command::Kind::Rate, *hz};
    }
    return std::nullopt;
  }
  if (verb == "source") {
    if (arg == "adc") {
      return Command{Command::Kind::Source, 0, Source::Adc};
    }
    if (arg == "pattern") {
      return Command{Command::Kind::Source, 0, Source::Pattern};
    }
    return std::nullopt;
  }
  if (verb == "phase") {
    if (arg == "0" || arg == "1") {
      return Command{Command::Kind::Phase, arg == "1" ? 1u : 0u};
    }
    return std::nullopt;
  }
  if (verb == "capture") {
    if (auto n = parse_uint<std::uint64_t>(arg); n && *n > 0) {
      return Command{Command::Kind::Capture, *n};
    }
    return std::nullopt;
  }
  return std::nullopt;
}

std::size_t format_header(const FrameHeader& h, std::span<char> out) {
  const int n = std::snprintf(
      out.data(), out.size(),
      "capture n=%" PRIu32 " rate=%" PRIu32 " bits=%u bytes=%" PRIu32 " crc32=%08" PRIx32 "\n",
      h.samples, h.sample_rate_hz, static_cast<unsigned>(h.bits), h.bytes, h.crc32);
  if (n < 0 || static_cast<std::size_t>(n) >= out.size()) {
    return 0;
  }
  return static_cast<std::size_t>(n);
}

std::optional<FrameHeader> parse_header(std::string_view line) {
  std::string_view rest = line;
  if (next_word(rest) != "capture") {
    return std::nullopt;
  }
  FrameHeader h{};
  std::array<std::string_view, 5> words;
  for (auto& w : words) {
    w = next_word(rest);
  }
  if (!next_word(rest).empty()) {
    return std::nullopt;
  }
  auto n = uint_field<std::uint32_t>(words[0], "n");
  auto rate = uint_field<std::uint32_t>(words[1], "rate");
  auto bits = uint_field<std::uint8_t>(words[2], "bits");
  auto bytes = uint_field<std::uint32_t>(words[3], "bytes");
  auto crc = uint_field<std::uint32_t>(words[4], "crc32", 16);
  if (!n || !rate || !bits || !bytes || !crc) {
    return std::nullopt;
  }
  h.samples = *n;
  h.sample_rate_hz = *rate;
  h.bits = *bits;
  h.bytes = *bytes;
  h.crc32 = *crc;
  return h;
}

}  // namespace scope
