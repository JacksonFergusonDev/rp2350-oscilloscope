# AD9283 carrier

A 4-layer board that puts the AD9283 ADC next to a socketed Pico 2 for phase 1 testing. Open `adc-carrier.kicad_pro` in KiCad 10. The design reasoning is in the [carrier record](../../engineering/decisions/adc-carrier.md).

This is a **draft**. It was generated from the engineering notes, it passes ERC and DRC with schematic parity, and nobody has reviewed it in the editor yet. Nothing has been built.

## Files

| File | What it is |
|---|---|
| `adc-carrier.kicad_sch` | Schematic, one sheet |
| `adc-carrier.kicad_pcb` | 66 × 58 mm, 4 layers: signal, ground, split 3.3 V, ground pour |
| `adc-carrier.kicad_dru` | Custom rule exempting the edge-mount SMA pads from edge clearance |
| `adc-carrier-bom.csv` | BOM exported from the schematic, with DNP options marked |

Every part in the BOM has an MPN. Also buy two 1 × 20 female 2.54 mm headers for the carrier (for example Sullins PPPC201LFBN-RC) and either a Pico 2 H, which comes with headers fitted, or two male headers for a plain Pico 2. The headers aren't in the BOM because the Pico footprint already carries their holes.

## Connections

| Signal | Pico 2 | Notes |
|---|---|---|
| ADC D0 to D7 | GP0 to GP7 | Through 33 Ω at the ADC |
| ADC clock (ENCODE) | GP10 | Through R11, 33 Ω. TP1 probes it at the ADC |
| PWRDWN | GP11 | 10 kΩ pull-down keeps the ADC on |
| External clock monitor | GP20 | Only with R14 fitted |
| Power | VSYS | LP5907 LDO makes +3V3A; a ferrite bead feeds +3V3D |

GP12 to GP19 are left free for the firmware's test pattern.

## Fitting options

- **High-impedance source:** remove R1 (the 50 Ω termination).
- **External clock:** fit J2, R12 and R13 (for a 50 Ω generator), and remove R11. Fit R14 as well if the firmware should see the clock on GP20.

## Checks

```bash
kicad-cli sch erc --severity-all hardware/adc-carrier/adc-carrier.kicad_sch
```

```bash
kicad-cli pcb drc --schematic-parity --severity-all hardware/adc-carrier/adc-carrier.kicad_pcb
```

Both report no violations. Still to do: the review in the editor.
