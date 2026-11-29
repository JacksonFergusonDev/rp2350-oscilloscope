# Firmware

The phase 1 capture firmware for a Pico 2: PIO reads the ADC bus into a 256 KiB buffer, and you pull raw captures over USB with the [host tool](../scripts/README.md). Nothing here has run on hardware yet.

## Layout

| Path | What it is |
|---|---|
| `core/` | Portable C++20 with no Pico SDK calls: trigger search, measurements, ring-buffer reads, sample-rate planning, the counter check and the USB link protocol. Unit-tested on your computer |
| `app/` | The Pico SDK layer: `capture.pio`, the PIO and DMA engine in `capture.cpp`, the pin map in `board.hpp`, and the command loop in `main.cpp` |
| `tests/` | Host tests for `core/`, using [doctest](https://github.com/doctest/doctest) |

## Build

You need CMake, the Arm GNU toolchain (`arm-none-eabi-gcc`) and the [Pico SDK](https://github.com/raspberrypi/pico-sdk) 2.2.0. From the repository root:

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S firmware -B build/firmware
cmake --build build/firmware
```

Hold BOOTSEL while plugging in the Pico 2, then copy `build/firmware/scope.uf2` to the drive that appears. CI builds the same UF2 and keeps it as the `scope-firmware` artifact of each run.

Run the host tests with:

```bash
cmake -S firmware/tests -B build/host-tests && cmake --build build/host-tests && ctest --test-dir build/host-tests
```

The pre-push hook runs them whenever `core/` or `tests/` changes.

## Dev-board wiring

The provisional pin map is in `app/board.hpp` and matches the [AD9283 carrier](../hardware/adc-carrier/README.md); the [clocking record](../engineering/decisions/clocking.md) explains the clock scheme.

| Signal | Pico 2 GPIO |
|---|---|
| ADC D0 to D7 (D8, D9 for a 10-bit ADC) | GP0 to GP7 (GP8, GP9) |
| ADC clock out | GP10 |
| ADC power-down (driven low) | GP11 |
| Test pattern (leave unconnected) | GP12 to GP19 |

The system clock runs at 200 MHz with the core at 1.15 V, an overclock that gives 100 MSPS.

## How capture works

The capture state machine runs all the time and drives the ADC clock by side-set, two PIO cycles per sample, so the ADC never sees its clock stop. Between captures a DMA channel drains the PIO FIFO into a scratch word. A capture swaps in a second DMA channel that writes the buffer, drops the first 8 words (the swap can briefly fill the FIFO), and reports whether the PIO stalled on a full FIFO afterwards, which would mean a gap in the samples.

Phase 1 uses "acquire, then trigger": the firmware captures a whole record and the trigger search (`core/include/scope/trigger.hpp`) runs on the stored data. The CPU can't check every sample at 100 MSPS as it arrives.

The **test pattern** checks capture without an ADC. A second state machine drives a decrementing counter onto GP12 to GP19 on the same PIO clock, and `source pattern` points the capture at those pins. A clean capture is an unbroken count, so any break is a dropped or corrupted sample.

## USB link protocol

The Pico 2 shows up as a USB serial port. Send one command per line, ending in `\n`; each gets one reply.

| Command | Reply |
|---|---|
| `ping` | `pong` |
| `info` | `info fw=0.1.0 sys_hz=200000000 bits=8 max_samples=262112 source=adc rate=100000000 phase=0 rxstall=0` |
| `rate <hz>` | `ok rate=<actual hz>`, the fastest integer-divider rate at or below the request |
| `source adc` or `source pattern` | `ok` |
| `phase 0` or `phase 1` | `ok`. 0 samples the bus while the ADC clock is low, 1 while it is high |
| `capture <n>` | A capture frame, below |

A bad command gets `error <message>`. `rxstall=1` in `info` means the last capture lost samples.

A capture frame is a header line, then the raw samples, then `end\n`:

```text
capture n=262112 rate=100000000 bits=8 bytes=262112 crc32=1a2b3c4d
<bytes raw bytes>
end
```

Samples are little-endian: one byte each for 8 bits, two bytes each (value in the low bits) for 10 bits. `crc32` is the zlib CRC-32 of the raw bytes in 8 hex digits. The firmware parser and formatter are in `core/src/protocol.cpp`, and the host side mirrors them in `scripts/scope_host/protocol.py`.
