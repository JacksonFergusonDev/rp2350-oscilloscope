# Progress

The maintainer handoff: where things stand, what's open and what's next. Update it when those change or at a milestone, not for routine fixes. Git history records the rest.

[Engineering index](engineering/README.md) · [Direction](engineering/decisions/direction.md)

## Where we are

Next milestone: validate high-speed capture on a dev board (phase 1 of the [direction](engineering/decisions/direction.md#development-phases)). As of 2026-11-28 the ADC (AD9283, your choice) and clocking scheme are proposed, the capture firmware and host tool build in CI, and the dev-board carrier PCB is drafted. Nothing has run on hardware. The current step is reviewing the carrier and buying the dev-board parts, which is your call.

| Area | Status |
|---|---|
| Repository and tooling | Done: hooks, CI (now with firmware, host-test and Python jobs), Renovate, licences, engineering records |
| Design direction | Proposed. Target now 100 MSPS at 8 bits |
| ADC | Proposed: [AD9283BRSZ-100](engineering/decisions/adc.md), ADC08100 as the stocked fallback |
| Clocking and PIO capture scheme | Proposed: [PIO drives the ADC clock](engineering/decisions/clocking.md) at sysclk / 2 (200 MHz for 100 MSPS), external oscillator option on the PCB |
| Firmware | Skeleton written: PIO and DMA capture, test pattern, USB link, host-tested portable core. Not run on hardware |
| Host tooling | `scripts/` `scope-capture`: captures, pattern check, frequency and sample-rate estimates |
| Analog front end | Not started |
| Schematic and PCB | Dev-board [AD9283 carrier](hardware/adc-carrier/README.md) drafted: passes ERC and DRC, not reviewed in the editor. Rev A not started |

Nothing has been built or measured. Every number in the docs is calculated or from a datasheet.

## Plan to dev-board validation

1. ~~**Set up the repository.**~~ Done 2026-11-27, following the [RP2350 digital pedal](https://github.com/JacksonFergusonDev/rp2350-digital-pedal).
2. ~~**Choose the ADC.**~~ Proposed 2026-11-28: the [AD9283BRSZ-100](engineering/decisions/adc.md). It becomes final once PCBWay confirms they can source it for Rev A.
3. ~~**Choose the clocking scheme.**~~ Proposed 2026-11-28 in the [clocking record](engineering/decisions/clocking.md). The step 6 jitter measurement decides whether Rev A uses the PIO clock or an external oscillator.
4. **Buy the dev-board parts** (current, your call, spends money): a Pico 2, 2 AD9283BRSZ-100 (about C$33 each at DigiKey; you chose the AD9283 on 2026-11-28), and a signal generator if you don't have one. The [AD9283 carrier](hardware/adc-carrier/README.md) the Pico 2 plugs into is drafted (2026-11-28) and needs your review in KiCad, MPNs for the passives and connectors, then a PCBWay order.
5. ~~**Firmware skeleton.**~~ Written 2026-11-28 ([firmware/README.md](firmware/README.md)): PIO capture with a PIO-driven ADC clock, DMA into a 256 KiB buffer, a built-in test pattern, and captures over USB to [`scope-capture`](scripts/README.md). Untested on hardware.
6. **Measure.** First run `scope-capture --source pattern --check-pattern` on a bare Pico 2 to prove capture and DMA at 100 MSPS with no dropped samples. Then with the ADC: capture known sine and square waves, pick the clean `--phase`, check the real sample rate, measure the ADC clock jitter and ENOB, and record the results with the setup used.

After that: analog front end simulation, schematic, layout and the PCBWay order (phases 2 to 4 of the direction).

## Unresolved

- **AD9283 sourcing for Rev A.** LCSC has none and DigiKey asks about US$23. Recommended: ask PCBWay to quote it before the Rev A schematic, and switch to the ADC08100 (US$5.73, 551 at LCSC) if they can't. Contacting PCBWay is yours to do.
- **Ordering the carrier.** Recommended: review it in KiCad, then order 5 boards with PCBWay turnkey assembly but leave U1 for hand-soldering, since PCBWay may not stock the AD9283. Placing the order is yours to do.
- **USB streaming to a host** as well as the built-in display. Recommended: yes. The phase 1 firmware already does it, and it reuses the Systems Audio Lab analysis tooling.
- **Capture buffer placement.** Recommended: move it into SRAM4 to SRAM7 with a linker section once capture works on hardware, so DMA doesn't contend with code and stacks (see the [clocking record](engineering/decisions/clocking.md#open-items)).
