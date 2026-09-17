```markdown
# Project Plan: DIY High-Speed Digital Oscilloscope (RP2350 + High-Speed ADC)

## 1. Project Overview & Goal
* **Objective:** Design and manufacture a compact, modern digital storage oscilloscope (DSO) capable of matching or surpassing vintage entry-level bench equipment (e.g., the 1971 B&K Model 1465's ~10 MHz analog bandwidth).
* **Core Philosophy:** Avoid the tooling and multi-chip toolchain complexity of an FPGA build by maximizing the capabilities of a modern microcontroller (RP2350) equipped with Programmable I/O (PIO), DMA streaming, and an overclocked core.
* **Target Usable Bandwidth:** ~10–15 MHz real-time single-shot, up to ~25+ MHz for repetitive periodic waveforms.

---

## 2. Hardware Architecture & Key Components

### Digital Core & Processing
* **Microcontroller:** Raspberry Pi **RP2350** (Cortex-M33 / Hazard3 RISC-V).
  * Overclocked to **~240 MHz** (conservative, stable on software VREG bump).
  * Ingests high-speed parallel data via **PIO** state machines without CPU intervention.
  * Internal 520 KB SRAM allows dedicated capture buffers of 256 KB (~1–2 ms capture window at full speed).
* **Clocking:** Dedicated **Active 4-pin External Crystal Oscillator** (e.g., 40–60 MHz or matching master ingestion rate).
  * Low-jitter (<1 ps phase jitter) master heartbeat shared between the ADC and MCU to eliminate clock drift and phase smearing.

### Data Acquisition (DAQ)
* **ADC:** Dedicated 8-bit or 10-bit high-speed pipelined parallel ADC (e.g., **AD9280**, TLC5510, or similar).
  * Target sampling rate: **60 to 120+ MSPS**.
  * Outputs raw bytes directly to 8 consecutive RP2350 GPIO pins.

### Analog Front-End (AFE)
* Standard **BNC connector** input with AC/DC coupling selection.
* $1\text{ M}\Omega \parallel \sim 15\text{--}20\text{ pF}$ input impedance matching to properly terminate standard $10\times$ passive scope probes.
* Fast rail-to-rail, wideband JFET-input op-amp buffer / scaling stage with Schottky diode overvoltage clamping to map bipolar inputs ($\pm 10\text{ V}$) into the ADC's unipolar input window ($0\text{ to }2\text{ V}$ or $0\text{ to }3.3\text{ V}$).

### User Interface & Mechanical
* **Display:** 2.8"–3.5" SPI or parallel IPS LCD (ST7789 or ILI9341 driver).
* **Inputs:** 2× rotary encoders with push switches (one for Time/Div, one for Volts/Div + trigger level).
* **Power:** Single-cell Li-ion (18650) with onboard USB-C charging (TP4056 or modern equivalent) and low-noise LDO regulators for the analog section.
* **Enclosure:** Custom 3D-printed enclosure with cutouts for BNC, USB-C, display, and rotary knobs.

---

## 3. PCB & Manufacturing Strategy

* **EDA Tool:** KiCad (schematic capture and PCB layout).
* **Layer Stackup:** **4-Layer PCB is mandatory.**
  * *Layer 1 (Top):* High-speed digital traces, RF/analog signal paths.
  * *Layer 2 (Inner 1):* Unbroken ground plane ($0\text{ V}$) for low-inductance return paths.
  * *Layer 3 (Inner 2):* Power distribution ($3.3\text{ V}$, $1.1\text{ V}$ core, filtered analog rails).
  * *Layer 4 (Bottom):* Low-speed routing, UI connections, non-critical passives.
* **Component Packages:** Surface-mount design (SMD).
  * Passives: `0603` or `0402`.
  * ICs: QFN / SSOP packages.
* **Fabrication & Assembly:** Turnkey automated PCBA (JLCPCB or PCBWay).
  * Export Gerbers, BOM, and CPL/Centroid files via KiCad PCBA production plugins to have passives and main chips pick-and-placed and reflowed automatically.

---

## 4. Firmware Architecture (Pico C/C++ SDK)

1. **PIO State Machine:**
   * Runs an ultra-tight assembly loop sampling the 8-bit GPIO bus synchronously on external clock edges, auto-pushing 32-bit words into the FIFO.
2. **DMA Ring Buffer:**
   * Configured in ping-pong/double-buffer mode to pull words from the PIO FIFO directly into an SRAM array.
3. **Trigger Logic (Software / Hybrid):**
   * Pre-trigger and post-trigger ring-buffer management. Core 0 checks for edge threshold crossings in the memory buffer to freeze the capture window.
4. **Display & UI Thread (Core 1):**
   * Decodes rotary encoders, handles UI menus, draws waveform traces, and calculates basic statistics ($V_{pp}$, $V_{RMS}$, frequency, simple FFT).

---

## 5. Development Phases When Revisiting

* [ ] **Phase 1: Architecture Validation on Breadboard/Protoboard**
  * Wire an RP2350 or RP2040 dev board to an external AD9280 breakout module.
  * Validate PIO bus reading and DMA RAM throughput using simple signal generator inputs.
* [ ] **Phase 2: Analog Front-End Simulation**
  * Simulate the high-Z buffer, attenuator, and clamping diodes in LTspice.
* [ ] **Phase 3: KiCad Schematic & 4-Layer Layout**
  * Separate analog and digital floorplans; place decoupling caps right at IC pins; ensure solid continuous ground underneath clock/bus traces.
* [ ] **Phase 4: Turnkey PCBA Order**
  * Order manufactured board with SMD components pre-assembled.
* [ ] **Phase 5: Enclosure & Final Firmware**
  * Design 3D printed case; polish LCD rendering and graticule display code.

```
