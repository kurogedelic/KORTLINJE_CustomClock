# Experimental hardware expansion (SuperMini)

**Research notes only.** These are not part of the basic clock modification and the additional connections have not been hardware-verified. See [Hardware](HARDWARE.md) for the base build.

Current connections are the three display pairs on GPIO 5/6, 7/10 and 20/21, plus the rear and top button ladders on ADC GPIO 0 and 1. The clock and SuperMini share ground. Keep only one USB power source connected.

## What is on the board

From the [VIPnytt/Kortlinje](https://github.com/VIPnytt/Kortlinje) RP2350 mod (MIT; [wiki](https://github.com/VIPnytt/Kortlinje/wiki)) and the [RevSpace thread](https://forum.revspace.nl/t/ikea-kortlinje-klok-hacken/1129). Not yet measured on this clock.

- **U3 is the stock MCU.** It drives the displays, buzzer, buttons and light input. Some replacement-controller modifications remove it; the basic display modification instead isolates the display signal lines.
- **U6 is the environment chip.** It reads the humidity element and thermistor in the leg and sends finished values on one line. Nothing analog has to be read. If U6 is removed, temperature and humidity are gone.
- **Leg sensor wiring**: humidity and temperature share the blue wire; humidity also has yellow, temperature black. The buzzer is on red and white. It is probably a small speaker, not a piezo.
- **Buzzer**: driven through R31 on the main board. The GPIO and driver circuit need to be verified before connection.
- **Light**: Q3/R33, a light-presence signal (`light_sense`).
- U6 and the light circuit run from about 5 V, so their outputs need a divider before an ESP32-C3 pin, which is not 5 V tolerant.

## U6 protocol

Decoded from VIPnytt's `climate.pio` and `ClimateExtension.cpp`:

- `climate_en` (output): set high to start a reading; low again when the frame is done.
- `climate_pdm` (input, pull-down): after EN goes high, the line goes high, then low for at least ~2.2 ms, then high.
- Then 40 bits. Each bit starts with a falling edge; sample the line ~1.1 ms after it, then wait for the line to go high. The sampled level is inverted (low = 1).
- Bits, MSB first: byte 0 = `0xA5`, byte 1 = temperature low byte, byte 2 = temperature high byte (signed, 0.1 °C), byte 3 = humidity %, byte 4 = checksum = sum of bytes 0–3 mod 256.
- VIPnytt reads about every 15 s and restarts a hung read.

## Pins

ESP32-C3 free pins: GPIO 2, 3, 4, 8, 9. GPIO 2, 8 and 9 are strapping pins; GPIO 9 must stay high at reset (BOOT button), GPIO 2 should be high.

| Signal | Board point | GPIO | Notes |
|---|---|---|---|
| `climate_en` | U6, pad to the former U3 | 3 | 3.3 V output is enough (VIPnytt drives it at 3.3 V) |
| `climate_pdm` | U6, pad to the former U3 | 4 | Through a divider: 10 kΩ series, 20 kΩ to GND |
| Buzzer | R31, U3 side | 8 | On-board LED flickers with it |
| Light (optional) | Q3/R33 | 2 | Divider as above; check it does not hold GPIO 2 low at reset |

Check each point's voltage with the board powered before connecting.

## Firmware (v1.28, unverified)

**Unverified.** The buzzer and U6 are not wired yet. This code has not run against real hardware.

`Climate.h` reads U6 every 15 s with a GPIO interrupt timing the low pulses. `BoardSuperMini.h` enables the buzzer on GPIO 8 and U6 on GPIO 3/4; unwired, nothing breaks. Serial `climate` prints the reading and the last raw pulse widths in µs, `beep [1-3]` plays a sound. `/api/settings` has `room`; the Modes page shows it.

## Firmware plan (remaining)

1. Wire the buzzer and U6, check the voltages, and confirm `beep` and `climate` work.
2. Tune the 1.1 ms bit threshold against real pulse widths from `climate`.
3. A `room` LED mode and MQTT publishing of the room reading.
4. Mute and volume for the buzzer.
