# Project Plan: ESP32 WiFi Function Generator

- **Period:** 24 November 2026 to 18 January 2027 (8 weeks)
- **Effort:** about 4 hours per week in the school workshop plus software and documentation work at home
- **Strategy:** Hardware first. Schematic, PCB design and manufacturing in weeks 1 to 4, then firmware, web interface and measurements.

## Design Decisions (30.11.2026)

| Item | Decision |
|---|---|
| Frequency range | 100 Hz to 10 kHz |
| Sampling rate | f_s = 200 kS/s, fixed (I2S with DMA), frequency set by phase accumulator |
| RC low-pass | R = 1 kΩ, C = 6.8 nF, f_c ≈ 23.4 kHz (f_q = 2.5 · f_max = 25 kHz) |

Details: [technical-concept.md](technical-concept.md), [sampling-rate-measurement.md](sampling-rate-measurement.md).

## Schedule

### Week 1: Research, Concept and Filter Design
- **Workshop (4 h):**
  - Define requirements, frequency range and hardware limits (DAC of the ESP32-WROOM-32).
  - Calculate the analog RC low-pass (cut-off frequency, attenuation).
  - Define block diagram and first circuit.
- **Home:** Write `requirements.md` and `technical-concept.md`, optional first filter simulation in MATLAB.
- **Result:** Technical concept and component values.

### Week 2: Schematic and Breadboard Verification
- **Workshop (4 h):**
  - Build the RC low-pass on a breadboard and test it with the calculated components.
  - Select components (footprints, packages for the workshop).
  - Draw the schematic in KiCad (`function-generator.kicad_sch`) and run the electrical rules check (ERC).
- **Result:** Verified circuit and finished KiCad schematic.

### Week 3: PCB Layout in KiCad
- **Workshop (4 h):**
  - Layout check with the workshop teacher (trace widths, drill diameters, clearances).
  - Adjust the PCB design if necessary.
- **Home:** Route the PCB (`function-generator.kicad_pcb`), add ground planes, run the design rules check (DRC).
- **Result:** PCB layout ready for production.

### Week 4: PCB Manufacturing and Hardware Commissioning
- **Workshop (4 h):**
  - Manufacture the PCB (etching or milling, drilling).
  - Assemble and solder the components.
  - Check traces and solder joints for shorts and continuity with a multimeter.
  - Insert the ESP32 and test power supply and programming.
- **Result:** Fully assembled and tested board.

### Week 5: Digital Signal Generation (ESP32 Firmware)
- **Workshop (4 h):**
  - Check the first output (sine, square, triangle) at the real hardware output with the oscilloscope.
  - Observe the behavior of the RC low-pass at different frequencies.
- **Home:** Firmware in C++ (`software/esp32/`): DAC output, lookup tables, frequency control.
- **Result:** Working signal generator on the custom PCB.

### Week 6: WiFi Communication and Web Interface
- **Workshop (4 h):**
  - Complete test of the WiFi control on the hardware.
  - Optimize signal quality and response time on parameter changes.
- **Home:** Set up the ESP32 web server or access point. Develop the web interface (`index.html`, `style.css`, `script.js`) for waveform, frequency and amplitude.
- **Result:** Function generator controllable over WiFi.

### Week 7: Systematic Measurements and Evaluation
- **Workshop (4 h):**
  - Record all waveforms over the whole frequency range with the oscilloscope (`results/oscilloscope/`).
  - Measure the amplitude response of the RC low-pass.
- **Home:** Evaluate the data in Excel (optional MATLAB) and compare with the calculations from week 1.
- **Result:** Measurement report and comparison of calculated and measured values.

### Week 8: Finishing, Documentation and Project Completion
- **Workshop (4 h):**
  - Buffer for hardware corrections or repeated measurements.
  - Final acceptance and demonstration.
- **Home:** Finalize `docs/`, `logbook.md` and `README.md`, clean up the GitHub repository, prepare the presentation.
- **Result:** Completed project with full documentation on GitHub.
