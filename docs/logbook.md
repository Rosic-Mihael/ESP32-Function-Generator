# Project Logbook

## 24.11.2026
### Work completed
- Searched for an idea and landed on the ESP32 Function Generator.
- Created GitHub repository structure.
- Selected ESP32-WROOM-32.
- Defined initial project architecture.
- Created the KiCad files.
- Optmizied the .gitignore file.
- Circuit RC with Frequency formulas created.

### Problems
- DAC output frequency still needs testing.

### Next steps
- Research DAC documentation.
- Test basic sine wave generation.

### Time spent
4 hours

---

## 30.11.2026
### Work completed
- Checked the ESP32 datasheet: it gives no maximum DAC sampling rate, so it was determined by measurement.
- Wrote a DAC test program (`software/esp32/test/dac_sampling_rate_test.cpp`) with a hardware timer interrupt that updates the DAC and counts the updates.
- Measured the sampling rate (details in [sampling-rate-measurement.md](sampling-rate-measurement.md))

| No. | Method | Setting | Target f_s | Measured f_s | Deviation |
|---|---|---|---|---|---|
| 1 | Timer interrupt | 15625 µs (wrong unit) | 0.064 kS/s | 0.064 kS/s | 0 to 1.2 % |
| 2 | Timer interrupt | 16 µs, with `dacWrite()` | 62.5 kS/s | ESP32 stalled | – |
| 3 | Timer interrupt | 16 µs, register access | 62.5 kS/s | 62.5 kS/s | – |
| 4 | Timer interrupt | 5 µs, register access | 200.0 kS/s | 199.0 to 199.4 kS/s | 0.3 to 0.5 % |
| 5 | I2S / DMA | 200 000 S/s, sine 1 kHz | 200.0 kS/s | 200.0 to 200.1 kS/s | ≤ 0.05 % |

- Result: the ESP32 delivers a sampling rate of 200 kS/s stably (checked over 20 s).
- Wrote the generator firmware (`software/esp32/src/main.cpp`):
  - Output on DAC1 (GPIO25) via I2S0 with DMA, so WiFi does not disturb the sampling clock.
  - Fixed sampling rate f_s = 200 kS/s, frequency set with a phase accumulator (direct digital synthesis).
  - Sine (1024-entry lookup table), square and triangle.
  - Frequency (1 Hz to 20 kHz) and waveform selectable over the serial monitor.
  - The test program is built with `pio run -e sampling_test`, the generator with `pio run`.
- Defined the frequency range: 100 Hz to 10 kHz.
- Dimensioned the RC low-pass:

| Quantity | Formula | Value |
|---|---|---|
| Sampling rate f_s | measured | 200 kS/s |
| Sampling interval T_s | 1 / f_s | 5 µs |
| Nyquist frequency f_N | f_s / 2 | 100 kHz |
| Maximum signal frequency f_max | project target | 10 kHz |
| Samples per period at f_max | N = f_s / f_max | 20 |
| Design factor k | chosen | 2.5 |
| Cut-off frequency f_q | k · f_max | 25 kHz |
| Resistor R | chosen | 1 kΩ |
| Capacitor C (calculated) | 1 / (2π · f_q · R) | 6.37 nF |
| Capacitor C (selected) | E12 series | 6.8 nF |
| Actual cut-off frequency f_c | 1 / (2π · R · C) | 23.4 kHz |
| Attenuation at 10 kHz | | −0.73 dB |

- Selected 3.3 nF (f_c ≈ 48.2 kHz) as comparison value for 20 kHz on the breadboard.
- Updated the documentation: `requirements.md` (FR04, TR06, TR07), `technical-concept.md` (signal generation, filter design, response table) and new `sampling-rate-measurement.md`.

### Problems
- First test used the wrong unit for the timer interval (15625 µs instead of 15.625 µs) and measured 0.064 kS/s.
- The first 16 µs timer-interrupt version stalled the ESP32 (`dacWrite()` and `digitalWrite()` in the interrupt). Fix: direct register access.
- The measured rates are counted by the ESP32. The analog output signal has not been measured yet.
- Not yet clear which ratio between f_N and f_q

### Next steps
- Build the RC low-pass on a breadboard (1 kΩ with 6.8 nF, compare 3.3 nF) and measure it with the oscilloscope in the workshop.
- Check output amplitude and waveform shape at 1 kHz and 10 kHz
- Check the sampling rate and the signal while the WiFi server is running.
- Draw the KiCad schematic with R and C on pin headers.

### Time spent
4 hours