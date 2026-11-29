# RP2350 oscilloscope engineering

This directory holds contributor references and the evidence behind design decisions. See [PROGRESS.md](../PROGRESS.md) for where the project stands and what's next.

## Decisions

- [Project direction](decisions/direction.md) (proposed): goals, the RP2350 plus parallel-ADC architecture, the development phases, and the problems a review of the numbers turned up.
- [Clocking and PIO capture](decisions/clocking.md) (proposed): the PIO drives the ADC clock at sysclk / 2, 100 MSPS at 200 MHz, with an external oscillator option for the PCB.
- [ADC selection](decisions/adc.md) (proposed): the ADI AD9283BRSZ-100, 8-bit 100 MSPS, with the TI ADC08100 as the stocked fallback.
- [AD9283 carrier](decisions/adc-carrier.md) (drafted): the 4-layer dev board the Pico 2 plugs into, with the ADC, LDO and SMA input.
