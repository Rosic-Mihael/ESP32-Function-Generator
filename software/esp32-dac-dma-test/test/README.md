# Sampling Rate Test

A hardware timer triggers an interrupt every `timer_interval_us`. The interrupt writes DAC1 (GPIO25) and toggles GPIO27. The firmware counts the updates and prints the sampling rate every 5 s.

## Procedure

1. Remove any jumper between GPIO25 and GPIO27 (both are outputs).
2. Set `timer_interval_us` in `dac_sampling_rate_test.cpp` (timer resolution 1 µs, f_s = 1 / interval).
3. Upload and read the output:
   ```
   pio run -e sampling_test -t upload
   pio device monitor
   ```
4. Compare `f_s (seriell gemessen)` with the target. A deviation below 5 % counts as stable.

## Notes

- The test counts timer interrupts and does not measure the analog signal at the pin.
- With an oscilloscope on GPIO27 the sampling rate follows from f_s = 2 / T_GPIO, because the pin toggles on every update.
- Results: [sampling-rate-measurement.md](../../../docs/sampling-rate-measurement.md).
