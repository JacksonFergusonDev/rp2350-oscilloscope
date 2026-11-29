# AD9283 Carrier for the Dev Board

Status: **DRAFTED 2026-11-28.** Schematic and 4-layer layout in [`hardware/adc-carrier/`](../../hardware/adc-carrier/README.md). It passes ERC and DRC with schematic parity, but nobody has reviewed it in the KiCad editor and nothing is built.

## What the design needs

- Get the [AD9283](adc.md) onto a Pico 2 for phase 1 (PROGRESS steps 4 to 6), since no cheap AD9283 breakout exists.
- Keep the 100 MHz clock and the 8 data lines short and over a solid ground. Jumper wires on a breadboard at 100 MSPS would ring and pick up crosstalk badly enough to spoil the very timing and ENOB measurements phase 1 is for.
- Match the firmware's pin map (`firmware/app/board.hpp`): D0 to D7 on GP0 to GP7, ADC clock on GP10, GP12 to GP19 free for the test pattern.
- Let the bench compare the PIO-generated clock against a clean external clock, which is what decides the Rev A clock scheme ([clocking record](clocking.md)).
- Cheap and quick for PCBWay to make and assemble, and still hand-reworkable.

## Options considered

| Option | For | Against |
|---|---|---|
| ADC on an SSOP adapter, wired to a Pico 2 on a breadboard | Cheapest, no PCB design | 10 cm or more of jumper wire per signal at 100 MHz; no ground plane; results would measure the wiring |
| Small ADC breakout with a header, cabled to the Pico | Reusable with other boards | The cable still adds several cm of unshielded bus |
| **Carrier board the Pico 2 plugs into** | Bus and clock under 25 mm over a solid ground plane; one assembly; the Pico stays removable | Fixed to the Pico 2 pinout |

## Decision

A 66 × 58 mm, 4-layer carrier. The Pico 2 plugs into two 1 × 20 female headers, and the AD9283 sits beside its GP0 to GP10 edge.

- **Stack-up:** signals on top, solid ground on layer 2, split power on layer 3 (+3V3A for the ADC core and clamp, a +3V3D island for the ADC output drivers, ground elsewhere), a ground pour with three slow signals on the bottom. This mirrors the Rev A plan in the [direction](direction.md).
- **Power:** VSYS from the Pico 2 (USB 5 V less a diode) feeds an LP5907 low-noise LDO (TI datasheet SNVS798: 250 mA, 6.5 µV rms). The Pico's own 3.3 V comes from a switching regulator, so the ADC doesn't use it. A 600 Ω ferrite bead splits +3V3D from +3V3A, as the AD9283's separate output supply allows (AD9283 Rev. C, pin 15 and "Digital Outputs").
- **Reference:** the internal 1.25 V reference, VREF OUT strapped to VREF IN with 100 nF to ground (AD9283 Rev. C, "Voltage Reference").
- **Analog input:** edge-mount SMA, 49.9 Ω termination, 100 nF AC coupling into the self-biased AIN+, and 100 nF plus 24.9 Ω from AIN− to ground. That gives AIN− the same 25 Ω source impedance as AIN+, as the datasheet recommends for single-ended use (pin 6 description, "Analog Input"). The input high-pass corner is about 160 Hz, from 100 nF into the input's roughly 10 kΩ bias divider (calculated from Figure 2). A BAT54S clamps AIN+ to the rails. Full scale is 1.024 Vp-p at the SMA.
- **Clock:** GP10 drives ENCODE through 33 Ω at the Pico end (R11). The DNP option fits a second SMA (J2) with 49.9 Ω termination and a 0 Ω link (R12) for a bench clock; remove R11 then. R14 (DNP, 100 Ω) copies ENCODE to GP20, so a future firmware mode can capture on an external clock edge. TP1 probes ENCODE at the ADC.
- **Data:** 33 Ω series resistors at the ADC outputs damp edges and output current transients, which the datasheet warns degrade performance ("Digital Outputs"). The traces fan out at 45° to GP0 to GP7, all under 25 mm.
- **Power-down:** a 10 kΩ pull-down holds PWRDWN low (ADC on). GP11 can raise it to tri-state the outputs.
- **Design rules:** 0.15 mm clearance and minimum track, 0.6/0.3 mm vias, inside PCBWay's standard 4-layer process. The edge SMA pads are exempt from edge clearance in `adc-carrier.kicad_dru`.

## Open items

- Review the schematic and layout in the KiCad editor, especially the SMA footprint against the chosen connector, the Pico 2 footprint orientation (USB toward the top edge), and the silkscreen.
- Confirm the BOM MPNs with PCBWay when quoting. Every fitted part has one (Murata and Samsung capacitors, Yageo 1% resistors, Nexperia BAT54S, Amphenol 132289 SMA for 1.6 mm boards), and these are common parts PCBWay can swap for equivalents. The 100 nF AC-coupling capacitor (C9) is X7R rather than C0G, since 100 nF C0G in 0603 is scarce and the 1 Vp-p input barely biases it.
- Order the board from PCBWay. That's the maintainer's call.
- Firmware: add a wait-on-clock capture mode if the external clock option is used. (GP11 is already driven low at boot.)
