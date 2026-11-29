# Project Direction

Status: **PROPOSED 2026-09-17**, from the original project plan. Moved into this record on 2026-11-27 with a review of the numbers, and revised on 2026-11-28 for the clock jitter budget, the ADC bus width and the fab choice. Nothing here is settled until the ADC and clocking decisions below are made; each will get its own record.

## What the design needs

A compact digital storage oscilloscope (DSO) that matches or beats vintage entry-level bench scopes, such as the 1971 B&K Model 1465 with its roughly 10 MHz analog bandwidth.

- **Usable bandwidth:** about 10 to 15 MHz single-shot, and 25 MHz or more on repetitive waveforms through equivalent-time sampling.
- **No FPGA.** The RP2350's PIO, DMA and an overclocked core do the capture, which keeps the toolchain to one chip and the Pico SDK.
- **Turnkey PCBA** on a 4-layer board, fabricated and assembled by PCBWay, who sponsor the project. The original plan also allowed JLCPCB; the sponsorship settles it on PCBWay, so part availability means stock through PCBWay's assembly service.
- **Open hardware**, like the [RP2350 digital pedal](https://github.com/JacksonFergusonDev/rp2350-digital-pedal).

This is the second scope. The first, in [Systems Audio Lab](https://github.com/JacksonFergusonDev/systems-audio-lab), was an RP2040 USB scope using the on-chip ADC at 97.69 kSps. This one needs an external ADC about a thousand times faster.

## Proposed architecture

### Digital core

- **MCU:** Raspberry Pi RP2350, overclocked to about 240 MHz with a small core-voltage increase.
- **Capture:** a PIO state machine reads the ADC's parallel bus with no CPU involvement, and DMA moves the words into SRAM.
- **Buffer:** 256 KiB of the 520 KB SRAM held for captures.
- **Clocking:** one master clock for the ADC and MCU, so they never drift against each other. The [clocking record](clocking.md) proposes the scheme: PIO drives the ADC clock on the dev board, with an external oscillator option on the PCB. The ADC sample clock needs about 34 ps RMS jitter or less (see the review below). The original plan asked for under 1 ps, far tighter than 8 bits needs, and that would have ruled out a PIO-generated clock before it was evaluated.

### Data acquisition

- **ADC:** an 8- or 10-bit pipelined ADC with a parallel CMOS output, on 8 or 10 consecutive GPIOs. The buffer and DMA numbers below assume 8-bit samples. A 10-bit part needs 2 more pins and at least 16 bits per stored sample (or 3 samples packed per 32-bit word), which halves the capture window and doubles the DMA load at the same sample rate.
- **Target sample rate:** 60 to 120 MSPS or more. The [clocking record](clocking.md) sets 100 MSPS at a 200 MHz system clock as the target.

### Analog front end

- BNC input with AC and DC coupling.
- 1 MΩ in parallel with about 15 to 20 pF, to suit standard 10× passive probes.
- A wideband JFET-input buffer and scaling stage with Schottky clamps, mapping ±10 V inputs into the ADC's input window (0 to 2 V or 0 to 3.3 V).

### User interface and mechanical

- **Display:** 2.8" to 3.5" IPS LCD on SPI or parallel (ST7789 or ILI9341).
- **Inputs:** 2 rotary encoders with push switches: time per division, and volts per division plus trigger level.
- **Power:** one 18650 Li-ion cell with USB-C charging, and low-noise LDOs for the analog section.
- **Enclosure:** 3D-printed, with cutouts for the BNC, USB-C, display and knobs.

### PCB

- KiCad, 4 layers: signals on top, a solid ground plane on layer 2, power on layer 3, slow signals and UI on the bottom.
- SMD throughout: 0603 or 0402 passives, QFN and SSOP ICs.

### Firmware (Pico SDK, C++)

1. **PIO capture:** a tight loop that samples the 8-bit bus on each clock edge and auto-pushes 32-bit words into the FIFO.
2. **DMA ring buffer:** ping-pong buffers from the PIO FIFO into SRAM.
3. **Trigger:** pre- and post-trigger management in the ring buffer. Core 0 looks for threshold crossings and freezes the window.
4. **UI on core 1:** encoders, menus, waveform drawing and measurements (Vpp, Vrms, frequency, a simple FFT).

## Review of the numbers (2026-11-27)

All calculated; nothing has been built.

| Check | Result |
|---|---|
| Sample rate for 10 MHz single-shot | A common rule for real-time sampling with sin(x)/x reconstruction is 4 to 5 samples per period of the highest frequency, so 40 to 50 MSPS minimum. 100 MSPS or more gives margin for 15 MHz. The 60 to 120 MSPS target fits |
| Capture window | 256 KiB is 262,144 eight-bit samples: 4.4 ms at 60 MSPS, 2.2 ms at 120 MSPS. The plan's "1 to 2 ms" is a little pessimistic |
| PIO rate | Each PIO instruction takes one system clock. If the PIO also drives the ADC clock (a 2-instruction loop with a side-set clock pin), 240 MHz gives 120 MSPS. If the PIO instead waits on an external clock edge, the loop needs at least 3 instructions, so 80 MSPS at 240 MHz. To check against the RP2350 datasheet's PIO chapter |
| DMA bandwidth | 120 MSPS at 8 bits is 120 MB/s, or 30 million 32-bit transfers a second, well inside one DMA channel at 240 MHz. To confirm against the datasheet's bus fabric section |
| Sample clock jitter | Jitter noise equals an ideal 8-bit ADC's quantisation noise (SNR 6.02 × 8 + 1.76 = 49.9 dB) when t_j = 1 / (2π · f_in · 10^(49.9/20)). At f_in = 15 MHz that is 1 / (2π · 15 MHz · 313) ≈ 34 ps RMS. Aim below that for margin; a 10-bit ADC needs about 4 times less (≈ 8.5 ps) |

## Problems found

- **The named ADCs are too slow.** The [ADC record](adc.md) confirms it from the datasheets and replaces them. From memory, the AD9280 tops out at 32 MSPS and the TLC5510 at 20 MSPS, below the 60 MSPS floor. Candidates to check against their datasheets include the TI ADS830 (8-bit, 60 MSPS) and the ADI AD9283 (8-bit, up to 100 MSPS). Availability at PCBWay and LCSC matters as much as speed.
- **Who drives the ADC clock** decides the top PIO rate (see the table). Clocking the RP2350 from the master oscillator and letting PIO generate the ADC clock may beat sharing an external clock. That only works if the RP2350 PLL and a GPIO output keep the ADC clock inside the jitter budget (see the table), and if a GPIO can drive a clean 120 MHz clock into the ADC's input capacitance. Both need checking against the RP2350 datasheet's PLL and GPIO electrical sections.
- **Bus timing at the RP2350 input.** Each GPIO input passes a 2-cycle synchroniser by default. Capture has to sample inside the ADC's data-valid window after that delay, or bypass the synchroniser for the bus pins (the RP2350 datasheet's PIO input synchroniser bypass register). This sets how the PIO capture edge is placed relative to the ADC clock.
- **Front-end bandwidth.** A 15 MHz buffer that handles ±10 V and stays flat with a 10× probe is the hardest analog part of the project. It needs simulation before any part is chosen.

## Development phases

1. **Architecture validation on a dev board:** a Pico 2 wired to an ADC breakout or evaluation board, checking PIO capture and DMA throughput with a signal generator.
2. **Analog front end simulation** in LTspice: the high-impedance buffer, attenuator and clamps.
3. **KiCad schematic and 4-layer layout,** with separate analog and digital areas and an unbroken ground under the clock and bus.
4. **PCBA order** from PCBWay.
5. **Enclosure and finished firmware:** the 3D-printed case, LCD rendering and graticule.

## Open items

- ~~Choose the ADC (its own record).~~ Proposed in the [ADC record](adc.md): the AD9283BRSZ-100.
- ~~Choose the clocking scheme (its own record).~~ Proposed in the [clocking record](clocking.md); the dev-board jitter measurement settles it.
- ~~Settle 8-bit or 10-bit.~~ 8-bit, with the [ADC record](adc.md).
- Decide whether to stream captures over USB to a host, as the first scope did, alongside the built-in display.
