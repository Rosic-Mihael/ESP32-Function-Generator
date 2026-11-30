# ESP32 Firmware

PlatformIO project (espressif32 6.12.0, Arduino framework) for the ESP32-WROOM-32.

## Function

- Output on DAC1 (GPIO25) via I2S0 with DMA at a fixed sampling rate f_s = 200 kS/s.
- Frequency set by a phase accumulator (direct digital synthesis), 1 Hz to 20 kHz. Project target: 100 Hz to 10 kHz.
- Waveforms: sine (1024-entry lookup table), square, triangle.
- The DMA generates the sampling clock, WiFi does not disturb it.

## Build and Upload

```
pio run -t upload
pio device monitor
```

The serial monitor runs at 115200 baud. Every 5 s it prints the sampling rate counted from the DMA (target 200 kS/s).

## Serial Commands

| Command | Function |
|---|---|
| `f <Hz>` | Set frequency, for example `f 5000` |
| `w sine` / `w square` / `w tri` | Select waveform |
| `?` | Show help |

## Environments

| Environment | Source | Purpose |
|---|---|---|
| `esp32dev` (default) | `src/main.cpp` | Function generator firmware |
| `sampling_test` | `test/dac_sampling_rate_test.cpp` | Sampling rate test, see [test/README.md](test/README.md) |
