# ADC Selection

> **Currency:** this project uses **CAD**. Prices marked **US$** came from USD sources; CAD figures assume about C$1.40 per US$1.

Status: **PROPOSED 2026-11-28: ADI AD9283BRSZ-100**, with the TI ADC08100 as the stocked fallback. The maintainer chose it for the dev board on 2026-11-28. It becomes the Rev A decision once PCBWay confirms they can source it and the dev board captures with it (steps 4 to 6 of [PROGRESS.md](../../PROGRESS.md)).

## What the design needs

- 8 or 10 bits with a parallel CMOS output the RP2350 can read directly, at 60 MSPS or more, ideally 100 MSPS to match the [clocking record](clocking.md).
- Output levels the RP2350 accepts. Its GPIO0 to GPIO29 are fault-tolerant inputs, safe up to 3.63 V with IOVDD unpowered and 5.5 V with IOVDD at 3.3 V (RP2350 datasheet, tables 1673 and 1680). At IOVDD = 3.3 V, V_IH is 2.0 V minimum (table 1683). So any ADC output rail of 3.3 V or less works.
- Aperture jitter well inside the 34 ps budget from the [direction review](direction.md#review-of-the-numbers-2026-11-27).
- A simple analog interface: single supply, internal reference, single-ended input.
- A package PCBWay can place and you can hand-solder for the dev-board breakout (SSOP or TSSOP over QFN).
- Active production and stock that PCBWay's turnkey assembly can buy.

## Candidates

| | **ADI AD9283BRSZ-100** | **TI ADC08100** | ADI AD9288BSTZ-100 | TI ADS830E | TI ADC3908S125 | ADI AD9215BRUZ-105 |
|---|---|---|---|---|---|---|
| Datasheet | AD9283 Rev. C | SNAS060 | AD9288 Rev. B | SBAS086A | SBASAU9 | AD9215 Rev. A |
| Bits, rate | 8, 100 MSPS | 8, 100 MSPS min (125 typ) | 8 dual, 100 MSPS | 8, 60 MSPS | 8, 125 MSPS | 10, 105 MSPS |
| Supply | 2.7 to 3.6 V, output rail 2.5 to 3.6 V | 2.7 to 3.6 V, output rail 2.4 V to VA | 2.7 to 3.6 V | 5 V | 1.8 V analog, 1.8 or 3.3 V I/O | 2.7 to 3.3 V, output 2.25 to 3.6 V |
| Input | 1.024 Vp-p, self-biased, 10 kΩ, single-ended or differential | 1.6 Vp-p between external VRT and VRB, DC-coupled | Same as AD9283 | 2 Vp-p around 2.5 V | 0.95 Vp-p single-ended, buffered | 1 or 2 Vp-p differential |
| Analog bandwidth | 475 MHz | 200 MHz | 475 MHz | 300 MHz | 150 MHz | 300 MHz |
| ENOB at about 10 MHz | 7.5 typ, 7.3 min | 7.5 typ, 7.0 min | 7.5 | SNR 49.5 dB | SNR 49.8 dBFS at 5 MHz | about 9.3 |
| Aperture jitter | 5 ps rms | 2 ps rms | 5 ps rms | 1.2 ps rms | 0.25 ps rms | 0.5 ps rms |
| Clock | TTL/CMOS, samples on the rising edge | CMOS/TTL, samples on the falling edge | TTL/CMOS | CMOS/TTL | 1.8 V maximum | CMOS |
| Latency | 4 cycles | 2.5 cycles | 4 cycles | 4 cycles | 1 cycle | 5 cycles |
| Output delay, hold | 4.5 to 7.0 ns, hold 2.0 to 3.0 ns | 5.9 typ, 8.5 max; hold 4.4 typ | 4.5 to 6.0 ns, hold 2 to 3 ns | 5.9 typ, 12 max | Source-synchronous clock out | 2.5 to 6.5 ns |
| Package | SSOP-20 | TSSOP-24 | LQFP-48 | SSOP-20 | VQFN-32 | TSSOP-28 |
| Power | 90 mW | 126 to 147 mW | about 180 mW | 170 to 185 mW | not checked | not checked |
| Lifecycle | Production | Possibly NRND (unverified) | Production | Last time buy (unverified) | Active, released 2024 | Production |
| LCSC (2026-11-28) | C653446: 0 in stock, US$5.66 | C701581: 551 in stock, US$5.73 | C31151: 13 in stock, US$12.81 | C2670318: 0 in stock | Not listed | C386303: 55 in stock, US$16.57 |
| DigiKey | About 410 in stock, US$23.41 (about C$33), from an undated listing | Not checked | Not checked | 18-week lead | 154 in stock, US$16.88 | Not checked |

Sources: [AD9283 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ad9283.pdf), [ADC08100 product page](https://www.ti.com/product/ADC08100), [ADS830 datasheet](https://www.ti.com/lit/gpn/ads830), [ADC3908S125 datasheet](https://www.ti.com/lit/pdf/SBASAU9), [LCSC AD9288](https://www.lcsc.com/product-detail/C31151.html), [LCSC ADC08100](https://www.lcsc.com/product-detail/C701581.html), [DigiKey AD9283](https://www.digikey.com/en/products/detail/analog-devices-inc/AD9283BRSZ-100/621670), [DigiKey ADC3908S125](https://www.digikey.com/en/products/detail/texas-instruments/ADC3908S125IRSMT/25619061), [ADC10080 on a Pico W](https://hackaday.io/project/191569), [AD9226 on a Pico (Wicap)](https://iosoft.blog/wicap).

## Ruled out

- **AD9280, AD9203, TLC5510** (the original plan's parts and their relatives): 32, 40 and 20 MSPS, below the 60 MSPS floor.
- **ADS830**: 60 MSPS at best, a 5 V supply, no LCSC stock and a last-time-buy notice.
- **AD9215, AD9226**: 10 and 12 bits cost 2 to 4 more pins and double the memory per sample, at 3 to 10 times the price, for resolution the front end can't use at 15 MHz. The AD9226 is also only 65 MSPS with a 5 V analog supply.
- **AD9288**: the AD9283 core twice, in LQFP-48 with 16 data pins. Keep it in mind if a second channel is ever wanted.
- **ADC3908S125**: the best part on paper (125 MSPS, 0.25 ps jitter, and a data clock output that makes capture timing easy), but it needs a 1.8 V analog rail and a 1.8 V clock, comes only in a 4 × 4 mm QFN with no breakout, and isn't at LCSC. A Rev B candidate.
- **Chinese clones** (MXT2088, MS9280 and others): none had a datasheet or an LCSC listing that could be checked.

## Decision

**AD9283BRSZ-100**, with **ADC08100** as the fallback:

1. It has the simplest analog interface of the 100 MSPS parts: one 3 V supply, an internal reference, and a self-biased 1 Vp-p input that the front end can AC- or DC-couple into. The ADC08100 needs an external reference network and a DC-biased input.
2. 100 MSPS guaranteed, 8 data pins, and a TTL/CMOS clock input with a 1.5 V threshold that a 3.3 V GPIO drives directly (scheme A in the [clocking record](clocking.md)).
3. 5 ps rms aperture jitter is about 7 times inside the 34 ps budget, so the sample clock, not the ADC, sets the jitter.
4. The output delay of 4.5 to 7.0 ns and hold of 2.0 to 3.0 ns give a data-valid window of about 5 ns per 10 ns period at 100 MSPS (calculated: from 7.0 ns after a clock edge to 12.0 ns, the next edge plus the minimum hold). The firmware's `phase 0|1` setting chooses the half-period that lands in it.
5. SSOP-20 is easy to hand-solder onto a breakout and for PCBWay to place.

The weak points are price and stock. LCSC has none and DigiKey asks about US$23, against US$5.73 for the ADC08100 with 551 at LCSC. If PCBWay can't source the AD9283 at a sensible price, switch to the ADC08100. It is the same bus width and close in performance; the changes are a resistor reference network, a DC-biased input stage, and sampling on the falling clock edge (`phase 1` or the inverse clock polarity).

8 bits settles the bus width: GP0 to GP7, 4 samples per 32-bit word, 262,112 samples (2.6 ms at 100 MSPS) per capture.

## Dev board

No cheap AD9283 or ADC08100 breakout exists. TI's ADC08100EVM needs a TSW1400 capture board, and the Numato AD9283 module is discontinued. So the dev board is a Pico 2 plus a small breakout PCB: the ADC in SSOP-20, decoupling, AC-coupled SMA or BNC input, and a header to the Pico. PCBWay can make it with the sponsorship. Rough parts cost, calculated from the listings above: 2 AD9283 at about C$33 each, or 2 ADC08100 at about C$8 each, plus a Pico 2.

## Open items

- Ask PCBWay whether they can source the AD9283BRSZ-100 for Rev A, and at what price. That's the maintainer's call, since it speaks for the project.
- Confirm the ADC08100 lifecycle (NRND or active) on TI's product page.
- Design the dev-board breakout PCB (a small KiCad project in `hardware/`).
- Measure ENOB and the data-valid phase on the dev board (PROGRESS step 6).
