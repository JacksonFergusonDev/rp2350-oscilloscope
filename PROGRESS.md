# Progress

The maintainer handoff: where things stand, what's open and what's next. Update it when those change or at a milestone, not for routine fixes. Git history records the rest.

[Engineering index](engineering/README.md) · [Direction](engineering/decisions/direction.md)

## Where we are

Next milestone: validate high-speed capture on a dev board (phase 1 of the [direction](engineering/decisions/direction.md#development-phases)). As of 2026-11-27 the repository is set up and the original plan is recorded as a proposal. No part is chosen and nothing is built.

| Area | Status |
|---|---|
| Repository and tooling | Done: hooks, CI, Renovate, licences, engineering records |
| Design direction | Proposed. The review found the planned ADCs too slow for the target sample rate |
| ADC | Not chosen. Current step |
| Clocking and PIO capture scheme | Not chosen |
| Analog front end | Not started |
| Firmware | Not started |
| Schematic and PCB | Not started |

Nothing has been built or measured. Every number in the docs is calculated or from a datasheet.

## Plan to dev-board validation

1. ~~**Set up the repository.**~~ Done 2026-11-27, following the [RP2350 digital pedal](https://github.com/JacksonFergusonDev/rp2350-digital-pedal).
2. **Choose the ADC** (current). Compare 8- and 10-bit parallel ADCs at 60 to 120 MSPS on speed, input range, supply, price and PCBWay or LCSC stock, and pick one that also has a breakout or evaluation board. Record it in `engineering/decisions/adc.md`.
3. **Choose the clocking scheme.** PIO drives the ADC clock, or both run from a shared oscillator. Work out the PIO loop and the top sample rate for each, and record it.
4. **Buy the dev-board parts** (your call, spends money): a Pico 2, the ADC board, and anything the signal source needs.
5. **Firmware skeleton.** `firmware/` on the Pico SDK with CMake and a CI build; PIO capture into a DMA ring buffer; dump a capture over USB.
6. **Measure.** Capture known sine and square waves from a signal generator, check for dropped samples and the real sample rate, and record the results with the setup used.

After that: analog front end simulation, schematic, layout and the PCBWay order (phases 2 to 4 of the direction).

## Unresolved

- **ADC candidates** (step 2). Recommended starting point: the TI ADS830 and ADI AD9283, checked against their datasheets and stock, since the AD9280 and TLC5510 in the original plan top out below 60 MSPS.
- **GitHub repository name.** The folder is now `rp2350-oscilloscope`, but the GitHub repository is still `oscilloscope-v2`. Recommended: rename it on GitHub to match, then update `origin`.
- **USB streaming to a host** as well as the built-in display. Recommended: yes, since it makes phase 1 testing easier and reuses the Systems Audio Lab analysis tooling.
