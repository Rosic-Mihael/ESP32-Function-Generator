# Project Requirements

## Functional Requirements

- FR01: The device must generate a sine wave.
- FR02: The device must generate a square wave.
- FR03: The device must generate a triangle wave.
- FR04: The frequency must be adjustable from 100 Hz to 10 kHz.
- FR05: The device must be controllable via WiFi.
- FR06: The RC filter must reduce unwanted high-frequency components.

## Technical Requirements

- TR01: ESP32-WROOM-32 as microcontroller.
- TR02: Integrated 8-bit DAC for analog signal generation.
- TR03: RC low-pass filter.
- TR04: Custom PCB designed in KiCad.
- TR05: Measurements using an oscilloscope.
- TR06: Sampling rate f_s = 200 kS/s, output via I2S with DMA on DAC1 (GPIO25).
- TR07: RC low-pass with R = 1 kΩ and C = 6.8 nF (f_c ≈ 23.4 kHz), design values to be verified on a breadboard.