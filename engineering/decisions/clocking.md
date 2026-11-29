# Clocking and PIO Capture Scheme

Status: **PROPOSED 2026-11-28: PIO-generated ADC clock for the dev board, external oscillator option on the PCB.** The dev-board measurement (step 6 of [PROGRESS.md](../../PROGRESS.md)) decides which option Rev A populates. Every number here is from the RP2350 datasheet or calculated; nothing is measured.

## What the design needs

- One ADC sample per sample-clock period, read by PIO with no CPU involvement, at 60 MSPS or more (see the [direction](direction.md)).
- Sample clock jitter at or below about 34 ps RMS, the point where jitter noise equals an ideal 8-bit ADC's quantisation noise at 15 MHz full scale (calculated in the [direction review](direction.md#review-of-the-numbers-2026-11-27)). The budget is 51 ps at 10 MHz and 20 ps at 25 MHz.
- The PIO must sample the bus inside the ADC's data-valid window, after the GPIO input synchroniser.
- A fixed phase between the ADC clock and the PIO sample instant, so every sample is taken at the same point in the data eye.

## Options considered

| Scheme | ADC clock from | Top rate (calculated) | Jitter | Notes |
|---|---|---|---|---|
| A. PIO side-set | The capture state machine, 2-cycle loop at clkdiv 1 | sysclk / 2: 100 MSPS at 200 MHz, 125 at 250 MHz, 150 at 300 MHz | Not in the datasheet; estimated 10 to 50 ps RMS | Simplest. Clock and sample come from the same state machine, so their phase is fixed by construction |
| B. clk_gpout | The clock generator, integer divider with 50% duty correction | sysclk / N | Same source as A | GPOUT pins are GPIO13/21, 15/23, 24 and 25. Phase against the PIO is unknown at boot and needs calibrating |
| C. External oscillator | A crystal oscillator and fanout buffer; a divided copy clocks the RP2350 through XIN | Set by the ADC | Vendor-typical below a few ps for the oscillator and buffer | Best jitter. Fixed sample rate unless the oscillator is programmable. Needs a boot-time phase calibration |
| D. External clock, RP2350 free-running | Oscillator, PIO waits on its edge | sysclk / 4 for a clean sample point: 75 MSPS at 300 MHz | Oscillator, but the sample instant moves by ±1 sysclk | Not recommended |

## Evidence

All from the [RP2350 datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf) (Raspberry Pi) unless marked; section and table numbers are from that document.

- **PIO timing.** Each PIO instruction takes one clock, and side-set changes a pin on the same cycle as the instruction (section 11.5.1). `.wrap` costs no cycles (11.5.2). So `in pins, 8 side 0` followed by `nop side 1` samples once per ADC clock period at sysclk / 2. Waiting on an external edge needs `wait 1`, `in` and `wait 0`, at least 3 cycles, and the sample instant then wanders by a cycle because the edge is asynchronous (calculated).
- **Clock divider.** The PIO clock divider has a 16-bit integer and 8-bit fractional part (11.5.5). A fractional divider stretches some periods by a whole sysclk, 5 ns at 200 MHz, about 150 times the jitter budget. The clock generator dividers behave the same way (8.1.3.3). So only integer dividers are used anywhere in the sample clock path; the firmware's `plan_sample_rate` enforces this.
- **Input synchroniser.** Each GPIO input passes a 2-flop synchroniser, bypassed per pin with the PIO `INPUT_SYNC_BYPASS` register (11.5.6.3). In a loop locked to sysclk the synchroniser delays the sample instant by exactly 2 sysclk cycles, one whole ADC period at sysclk / 2, so it adds latency but no timing uncertainty. The datasheet gives no pad setup or hold time, so bypass is only safe once a phase scan on hardware shows a clean data eye. The firmware leaves the synchroniser on.
- **Sample phase.** With 2 cycles per sample there are only two sample points, half a period apart (5 ns at 100 MSPS). The firmware selects between them by inverting the ADC clock pin (`phase 0` or `phase 1` on the USB link). Which one lands inside the data-valid window depends on the ADC's output delay, so it's chosen on hardware.
- **System clock.** The rated maximum is 150 MHz, and the on-chip regulator stops at 1.30 V unless its voltage limit is disabled (8.1.3.1 and table 573 for the clock; DVDD is 1.05 to 1.16 V in table 1688, section 14.9.5). Community reports run 300 MHz at 1.25 V and above, chip to chip (not verified here). The firmware runs 200 MHz at 1.15 V for 100 MSPS; 250 MHz (125 MSPS) is per-board validation.
- **PLL.** VCO 750 to 1600 MHz, reference at least 5 MHz (8.6). The datasheet gives no jitter figure, only that jitter falls as the VCO frequency rises (8.6.3.1). No published jitter measurement of RP2040 or RP2350 GPIO or GPOUT clocks turned up.
- **GPIO drive.** 2, 4, 8 or 12 mA with a fast-slew option; the datasheet gives no maximum toggle rate and no pad capacitance. A 100 MHz clock into a few pF of ADC clock input is plausible by calculation but unproven. The firmware sets the clock pin to 12 mA and fast slew; the PCB adds a series resistor footprint (about 33 Ω) to damp ringing.
- **External clock input.** XIN takes a crystal or a CMOS clock from 1 to 50 MHz, and the GPIN clock inputs also stop at 50 MHz (8.2.2, table 1686, and 8.1.2.4). A 100 MHz oscillator therefore can't clock the RP2350 directly, but a divided-by-2 copy can: 50 MHz into XIN, VCO at 1200 MHz, post-divided to 200 MHz, an exact integer ratio to the ADC clock.
- **DMA and memory.** 100 MSPS of 8-bit samples is 25 million 32-bit words a second. One DMA channel moves a word per clock, and the joined 8-entry RX FIFO holds 320 ns of samples at 100 MSPS, so the bus has ample margin (2.1 for the bus fabric, 12.6 for DMA). The datasheet's own example captures all 32 GPIOs every cycle at 125 MHz, four times this load (11.6.10). SRAM4 to SRAM7 form one 256 KB striped region, a natural home for the capture buffer. Erratum RP2350-E27 (appendix D) swaps some bus priority controls, so DMA priority needs checking on the real chip.
- **Bus pins.** Erratum RP2350-E9 (A2 silicon) makes the internal pull-downs latch; the firmware disables pulls on the bus pins.

## Decision

1. **Dev board: scheme A.** The capture state machine drives the ADC clock by side-set and samples the bus once per period, at clkdiv 1 with sysclk = 2 × the sample rate: 200 MHz for 100 MSPS. Slower rates use integer clock dividers only. This is implemented in `firmware/app/capture.pio`.
2. **Measure on the dev board** (PROGRESS step 6): the ADC clock edge and jitter at the ADC pin, and the effective bits on a clean 10 MHz sine, compared against the same ADC clocked from a bench generator or oscillator.
3. **Rev A PCB: lay out both.** A crystal oscillator and fanout buffer to the ADC clock (scheme C, with a divided copy into XIN), and the RP2350 clock pin routed to the same ADC input through a 0 Ω option. Populate scheme C unless step 2 shows scheme A meets the jitter budget.
4. **Top rate is the ADC's.** 100 MSPS at 200 MHz is the target. The direction's 120 MSPS needs a 240 MHz overclock for little gain at a 15 MHz bandwidth, so the target is now 100 MSPS.

## Open items

- Measure the PIO-generated clock's jitter and edge shape (step 6). This decides scheme A or C for Rev A.
- Pick the oscillator, buffer and divider parts for scheme C with the schematic, and decide whether a programmable clock (such as a low-jitter Si5351-class part) is worth it for more sample rates.
- Check how the Pico SDK sets the flash clock on RP2350 at a 200 MHz sysclk (the Pico 2 board header sets `PICO_FLASH_SPI_CLKDIV` to 2, which gives 100 MHz). If flash access misbehaves, run the capture path from SRAM or raise the divider.
- Repeatability of the PIO start phase across boots for scheme C.
- Place the capture buffer in the SRAM4 to SRAM7 region with a linker section, so DMA writes don't contend with code and stacks in SRAM0 to SRAM3. The skeleton leaves placement to the default linker script.
