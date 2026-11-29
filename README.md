<!-- rumdl-disable MD033 MD041 -->
<div align="center">

# RP2350 Oscilloscope

**An open-hardware digital storage oscilloscope built around the Raspberry Pi RP2350 and a high-speed parallel ADC.**

![Status](https://img.shields.io/badge/status-planning-f97316?style=flat-square&labelColor=0f172a) [![CI](https://img.shields.io/github/actions/workflow/status/JacksonFergusonDev/rp2350-oscilloscope/ci.yml?branch=main&style=flat-square&labelColor=0f172a)](https://github.com/JacksonFergusonDev/rp2350-oscilloscope/actions/workflows/ci.yml) ![MCU](https://img.shields.io/badge/MCU-RP2350-f97316?style=flat-square&labelColor=0f172a&logo=raspberrypi&logoColor=white) ![Firmware](https://img.shields.io/badge/firmware-C%2B%2B-f97316?style=flat-square&labelColor=0f172a&logo=cplusplus&logoColor=white) [![License](https://img.shields.io/badge/license-GPLv3%20%2F%20CERN--OHL--S-f97316?style=flat-square&labelColor=0f172a)](#license)

| [Overview](#overview) | [Hardware](#hardware) | [Engineering notes](engineering/README.md) | [Development](#development) |

</div>
<!-- rumdl-enable MD033 MD041 -->

## Overview

A pocket digital scope that aims to match a classic 10 MHz bench scope, without an FPGA. The RP2350's PIO and DMA stream samples from an external ADC straight into memory, and the second core draws the trace.

It's the second scope in the series. The first, in [Systems Audio Lab](https://github.com/JacksonFergusonDev/systems-audio-lab), used the RP2040's built-in ADC at about 100 kSps. This one targets 100 MSPS.

The project is in planning. See [PROGRESS.md](PROGRESS.md) for where things stand.

## Hardware

These are the proposed targets from the [project direction](engineering/decisions/direction.md); none are measured.

- **MCU:** Raspberry Pi RP2350, overclocked to 200 MHz.
- **Capture:** an 8-bit parallel ADC (proposed: the [AD9283](engineering/decisions/adc.md)) at 100 MSPS, read by PIO into a 256 KiB DMA buffer.
- **Bandwidth:** about 10 to 15 MHz single-shot.
- **Input:** BNC, AC or DC coupled, 1 MΩ for standard 10× probes, ±10 V.
- **Controls:** 2.8" to 3.5" IPS LCD and two rotary encoders.
- **Power:** one 18650 cell with USB-C charging.

## Development

Install [prek](https://github.com/j178/prek) and [just](https://github.com/casey/just), then install the Git hooks:

```bash
prek install
```

`just` lists the available commands. See [firmware/README.md](firmware/README.md) to build and flash the firmware, and [scripts/README.md](scripts/README.md) for the `scope-capture` host tool.

## License

This is open source hardware and software, and it stays open: anyone may use, study, modify, build and sell it, and anyone who distributes a modified version must share their changes under the same terms.

| Part | License |
|---|---|
| Firmware, scripts and other code | [GPL-3.0-or-later](LICENSES/GPL-3.0-or-later.txt) |
| Hardware design files (schematics, PCB layout, enclosure drawings) | [CERN-OHL-S-2.0](LICENSES/CERN-OHL-S-2.0.txt) |
| Documentation, engineering notes and photos | [CC-BY-SA-4.0](LICENSES/CC-BY-SA-4.0.txt) |

Source location for the hardware design, as CERN-OHL-S-2.0 asks: <https://github.com/JacksonFergusonDev/rp2350-oscilloscope>

## Acknowledgements

PCB fabrication and assembly are sponsored by [PCBWay](https://www.pcbway.com).
