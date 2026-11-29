// SPDX-License-Identifier: GPL-3.0-or-later
//
// Reading a DMA ring buffer in time order. Portable: no Pico SDK calls.
//
// DMA writes the ring continuously. Once it stops, the oldest sample sits at
// the write position (the head) and the newest just before it.
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

namespace scope {

// Copies the ring into `out` oldest first. `head` is the index the DMA would
// write next. Copies min(ring.size(), out.size()) of the newest samples.
// Returns the number copied.
template <typename Sample>
std::size_t linearize_ring(std::span<const Sample> ring, std::size_t head, std::span<Sample> out) {
  const std::size_t n = ring.size();
  if (n == 0) {
    return 0;
  }
  head %= n;
  const std::size_t count = std::min(n, out.size());
  // The newest `count` samples start `count` before the head.
  const std::size_t start = (head + n - count) % n;
  const std::size_t first_part = std::min(count, n - start);
  std::copy_n(ring.begin() + static_cast<std::ptrdiff_t>(start), first_part, out.begin());
  std::copy_n(ring.begin(), count - first_part,
              out.begin() + static_cast<std::ptrdiff_t>(first_part));
  return count;
}

}  // namespace scope
