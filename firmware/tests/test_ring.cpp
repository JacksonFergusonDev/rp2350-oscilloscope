// SPDX-License-Identifier: GPL-3.0-or-later
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "scope/ring.hpp"

using Bytes = std::vector<std::uint8_t>;

TEST_CASE("linearize a wrapped ring") {
  // DMA wrote 0..9 then 10, 11, 12 over the start; next write goes to index 3.
  const Bytes ring{10, 11, 12, 3, 4, 5, 6, 7, 8, 9};
  Bytes out(10);
  CHECK(scope::linearize_ring(std::span<const std::uint8_t>(ring), 3, std::span(out)) == 10);
  CHECK(out == Bytes{3, 4, 5, 6, 7, 8, 9, 10, 11, 12});
}

TEST_CASE("linearize keeps the newest samples when the output is shorter") {
  const Bytes ring{10, 11, 12, 3, 4, 5, 6, 7, 8, 9};
  Bytes out(4);
  CHECK(scope::linearize_ring(std::span<const std::uint8_t>(ring), 3, std::span(out)) == 4);
  CHECK(out == Bytes{9, 10, 11, 12});
}

TEST_CASE("linearize with the head at zero and an empty ring") {
  const Bytes ring{1, 2, 3};
  Bytes out(3);
  scope::linearize_ring(std::span<const std::uint8_t>(ring), 0, std::span(out));
  CHECK(out == Bytes{1, 2, 3});
  CHECK(scope::linearize_ring(std::span<const std::uint8_t>(), 0, std::span(out)) == 0);
}
