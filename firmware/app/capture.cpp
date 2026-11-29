// SPDX-License-Identifier: GPL-3.0-or-later
#include "capture.hpp"

#include <algorithm>

#include "board.hpp"
#include "capture.pio.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "scope/capture_math.hpp"

namespace capture {

namespace {

// The capture state machine runs all the time, so the ADC clock never stops:
// pipelined ADCs need a steady clock, and their first few outputs after a
// clock restart are invalid. Between captures an "idle" DMA channel drains the
// RX FIFO into one scratch word. A capture swaps in the capture channel.
constexpr std::uint32_t kBufferWords = board::kBufferBytes / 4;

// Words dropped from the start of every capture. The RX FIFO (8 words when
// joined) can briefly fill while the DMA channels swap, which pauses the ADC
// clock; whatever that disturbs is within the first 8 words.
constexpr std::uint32_t kSkipWords = 8;

constexpr std::uint32_t kSamplesPerWord = board::kAdcBits <= 8 ? 4 : 2;
constexpr std::uint32_t kBytesPerSample = board::kAdcBits <= 8 ? 1 : 2;

alignas(4) std::uint32_t buffer[kBufferWords];
std::uint32_t idle_sink;

PIO pio = pio0;
uint capture_sm;
uint pattern_sm;
uint capture_offset;
uint pattern_offset;
int idle_dma;
int capture_dma;

std::uint32_t sys_hz;
std::uint32_t divider = 1;
scope::Source current_source = scope::Source::Adc;
unsigned current_phase = 0;

const pio_program_t& capture_program() {
  return board::kAdcBits <= 8 ? adc_capture_8_program : adc_capture_10_program;
}

pio_sm_config capture_config() {
  pio_sm_config c = board::kAdcBits <= 8
                        ? adc_capture_8_program_get_default_config(capture_offset)
                        : adc_capture_10_program_get_default_config(capture_offset);
  const unsigned in_base =
      current_source == scope::Source::Pattern ? board::kPatternBasePin : board::kBusBasePin;
  sm_config_set_in_pins(&c, in_base);
  sm_config_set_sideset_pins(&c, board::kAdcClockPin);
  sm_config_set_in_shift(&c, true, true, 32);  // shift right, autopush every 32 bits
  sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
  sm_config_set_clkdiv_int_frac8(&c, divider, 0);
  return c;
}

void start_idle_drain() {
  dma_channel_config c = dma_channel_get_default_config(static_cast<uint>(idle_dma));
  channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
  channel_config_set_read_increment(&c, false);
  channel_config_set_write_increment(&c, false);
  channel_config_set_dreq(&c, pio_get_dreq(pio, capture_sm, false));
  dma_channel_configure(static_cast<uint>(idle_dma), &c, &idle_sink, &pio->rxf[capture_sm],
                        dma_encode_endless_transfer_count(), true);
}

// Stops both state machines, reloads their configuration and starts them
// again with the idle drain running.
void restart() {
  pio_sm_set_enabled(pio, capture_sm, false);
  pio_sm_set_enabled(pio, pattern_sm, false);
  dma_channel_abort(static_cast<uint>(idle_dma));
  dma_channel_abort(static_cast<uint>(capture_dma));

  // Test pattern, on the same PIO clock as the capture.
  pio_sm_config pc = test_pattern_program_get_default_config(pattern_offset);
  sm_config_set_out_pins(&pc, board::kPatternBasePin, board::kAdcBits);
  sm_config_set_clkdiv_int_frac8(&pc, divider, 0);
  pio_sm_init(pio, pattern_sm, pattern_offset, &pc);

  const pio_sm_config cc = capture_config();
  pio_sm_init(pio, capture_sm, capture_offset, &cc);
  pio_sm_clear_fifos(pio, capture_sm);

  start_idle_drain();
  if (current_source == scope::Source::Pattern) {
    pio_sm_set_enabled(pio, pattern_sm, true);
  }
  pio_sm_set_enabled(pio, capture_sm, true);
}

}  // namespace

void init(std::uint32_t sys_clock_hz) {
  sys_hz = sys_clock_hz;

  capture_sm = static_cast<uint>(pio_claim_unused_sm(pio, true));
  pattern_sm = static_cast<uint>(pio_claim_unused_sm(pio, true));
  capture_offset = pio_add_program(pio, &capture_program());
  pattern_offset = pio_add_program(pio, &test_pattern_program);
  idle_dma = dma_claim_unused_channel(true);
  capture_dma = dma_claim_unused_channel(true);

  // Keep the ADC powered up (the carrier also pulls PWRDWN low).
  gpio_init(board::kAdcPowerDownPin);
  gpio_put(board::kAdcPowerDownPin, false);
  gpio_set_dir(board::kAdcPowerDownPin, GPIO_OUT);

  // ADC bus: PIO inputs with no pulls, so the ADC drives them unloaded.
  for (unsigned i = 0; i < board::kAdcBits; ++i) {
    pio_gpio_init(pio, board::kBusBasePin + i);
    gpio_disable_pulls(board::kBusBasePin + i);
  }
  // ADC clock: PIO side-set output, fast slew and full drive for a clean edge.
  pio_gpio_init(pio, board::kAdcClockPin);
  gpio_set_slew_rate(board::kAdcClockPin, GPIO_SLEW_RATE_FAST);
  gpio_set_drive_strength(board::kAdcClockPin, GPIO_DRIVE_STRENGTH_12MA);
  pio_sm_set_consecutive_pindirs(pio, capture_sm, board::kAdcClockPin, 1, true);
  // Test pattern: PIO outputs, read back through their own input buffers.
  for (unsigned i = 0; i < board::kAdcBits; ++i) {
    pio_gpio_init(pio, board::kPatternBasePin + i);
  }
  pio_sm_set_consecutive_pindirs(pio, pattern_sm, board::kPatternBasePin, board::kAdcBits, true);

  set_rate(static_cast<double>(sys_hz) / board::kCyclesPerSample);
}

double set_rate(double requested_hz) {
  divider = scope::plan_sample_rate(sys_hz, requested_hz, board::kCyclesPerSample).divider;
  restart();
  return rate();
}

double rate() {
  return static_cast<double>(sys_hz) / (static_cast<double>(divider) * board::kCyclesPerSample);
}

void set_source(scope::Source source) {
  current_source = source;
  restart();
}

scope::Source source() { return current_source; }

void set_phase(unsigned p) {
  current_phase = p ? 1 : 0;
  // Inverting the clock pin swaps which half-period the `in` lands in.
  gpio_set_outover(board::kAdcClockPin,
                   current_phase ? GPIO_OVERRIDE_INVERT : GPIO_OVERRIDE_NORMAL);
}

unsigned phase() { return current_phase; }

std::uint32_t max_samples() { return (kBufferWords - kSkipWords) * kSamplesPerWord; }

Result run(std::uint32_t samples) {
  samples = std::clamp<std::uint32_t>(samples, 1, max_samples());
  const std::uint32_t words = (samples + kSamplesPerWord - 1) / kSamplesPerWord;
  const std::uint32_t total = words + kSkipWords;

  dma_channel_config c = dma_channel_get_default_config(static_cast<uint>(capture_dma));
  channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
  channel_config_set_read_increment(&c, false);
  channel_config_set_write_increment(&c, true);
  channel_config_set_dreq(&c, pio_get_dreq(pio, capture_sm, false));
  dma_channel_configure(static_cast<uint>(capture_dma), &c, buffer, &pio->rxf[capture_sm], total,
                        false);

  // Swap the idle drain for the capture channel.
  dma_channel_abort(static_cast<uint>(idle_dma));
  dma_channel_start(static_cast<uint>(capture_dma));

  // Once the skipped words are through, any further RX stall is a real gap
  // in the kept samples.
  while (total - dma_channel_hw_addr(static_cast<uint>(capture_dma))->transfer_count < kSkipWords) {
  }
  const std::uint32_t stall_bit = 1u << (PIO_FDEBUG_RXSTALL_LSB + capture_sm);
  pio->fdebug = stall_bit;  // write 1 to clear

  dma_channel_wait_for_finish_blocking(static_cast<uint>(capture_dma));
  const bool stalled = (pio->fdebug & stall_bit) != 0;
  start_idle_drain();

  const auto* bytes = reinterpret_cast<const std::uint8_t*>(buffer + kSkipWords);
  return Result{{bytes, static_cast<std::size_t>(samples) * kBytesPerSample}, samples, stalled};
}

}  // namespace capture
