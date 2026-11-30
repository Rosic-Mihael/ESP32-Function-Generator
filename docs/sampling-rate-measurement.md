# Sampling Rate Measurement

## Objective

Verify that the ESP32 DAC can output samples at the sampling rate required for a maximum signal frequency of 10 kHz. The datasheet specifies no maximum DAC sampling rate, so it is determined with the firmware itself.

Required: f_s ≥ N · f_max with N = 20 samples per period at f_max = 10 kHz, i.e. f_s = 200 kS/s (T_s = 5 µs).

## Setup

| Item | Value |
|---|---|
| Board | ESP32-WROOM-32 development board |
| Toolchain | PlatformIO, espressif32 6.12.0, Arduino framework |
| DAC output | DAC1, GPIO25 |
| Serial output | 115200 baud |
| Test firmware | `software/esp32/test/dac_sampling_rate_test.cpp` (`pio run -e sampling_test -t upload`) |
| Generator firmware | `software/esp32/src/main.cpp` (`pio run -t upload`) |

## Method

The firmware counts the DAC updates and prints the rate every 5 s:

f_s = number of updates / elapsed time

- **Timer interrupt test:** A hardware timer (1 µs resolution) triggers an interrupt every T_s. The interrupt writes the DAC register and toggles GPIO27.
- **I2S/DMA test:** The I2S0 peripheral outputs the samples to the DAC via DMA. The firmware counts the samples taken by the DMA.

The oscilloscope method (f_s = 2 / T_GPIO at GPIO27) was not used. These values are counted by the ESP32 itself and do not measure the analog signal at the pin.

## Results

| No. | Method | Setting | Target f_s | Measured f_s | Deviation | Remark |
|---|---|---|---|---|---|---|
| 1 | Timer interrupt | 15625 µs | 0.064 kS/s | 0.064 kS/s (320 to 324 updates per 5 s) | 0 to 1.2 % | Configuration error: unit confusion (15625 µs instead of 15.625 µs). The display rounded the value to 0.1 kS/s. |
| 2 | Timer interrupt | 16 µs, `dacWrite()` and `digitalWrite()` in the interrupt | 62.5 kS/s | none | – | Firmware stalled after start-up. Cause assumed (calls too slow for the interrupt), not verified. |
| 3 | Timer interrupt | 16 µs, direct register access | 62.5 kS/s | 62.5 kS/s | – | Displayed value confirmed, raw log not archived. |
| 4 | Timer interrupt | 5 µs, direct register access | 200.0 kS/s | 199.4 / 199.0 / 199.0 / 199.0 kS/s | 0.3 / 0.5 / 0.5 / 0.5 % | Stable for 20 s, about 997 000 updates per 5 s. Deviation probably caused by the counting method (counter keeps running while the result is printed). |
| 5 | I2S / DMA | `FS_HZ` = 200 000, sine 1 kHz | 200.0 kS/s | 200.1 / 200.0 / 200.0 / 200.0 kS/s | ≤ 0.05 % | Stable for 20 s. |

Not measured: the analog signal, its amplitude and frequency at the pin, the filter, and operation with WiFi active.

## Evaluation

- The ESP32 delivers 200 kS/s stably. The I2S/DMA output reaches the target within 0.05 %.
- The sampling rate is not a fixed property of the chip. It is set by the I2S clock in the firmware. The ESP-IDF documentation gives a range from 19.6 kHz to several MHz for the DAC in DMA mode and advises against more than 2 MHz because of distortion. How clean the 8-bit DAC works at higher rates must be measured.
- Timer interrupts are only suitable as a quick check. In the final firmware WiFi interrupts would cause jitter, therefore the output uses I2S with DMA.

## Derived values

| Quantity | Formula | Value |
|---|---|---|
| f_s | measured | 200 kS/s |
| T_s | 1 / f_s | 5 µs |
| f_N | f_s / 2 | 100 kHz |
| f_max | project target | 10 kHz |
| N at f_max | f_s / f_max | 20 |
| f_N / f_max | | 10 |

These values are the basis for the RC filter design in [technical-concept.md](technical-concept.md).

## Next verification

- Measure frequency, shape and amplitude at the DAC output with an oscilloscope (project plan, week 2).
- If needed, use the timer test with GPIO27 and the relation f_s = 2 / T_GPIO as an independent check.
- Check the sampling rate and signal while the WiFi server is running.
