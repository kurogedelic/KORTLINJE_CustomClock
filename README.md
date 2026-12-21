# KORTLINJE CustomClock

An ESP32-C3 controller replacement for the IKEA KORTLINJE LED clock. Keep the original enclosure, 42 × 9 LED matrix and buttons, and turn the clock into a Wi-Fi-connected, programmable desk display.

<img src="docs/img/kortlinje-clock.jpg" width="600" alt="IKEA KORTLINJE clock running KORTLINJE CustomClock">

<img src="docs/img/display/clock-pixel.svg" width="420" alt="Clock face preview">

<img src="docs/img/modes-light.png" width="220" alt="Web UI, light theme"> <img src="docs/img/modes-dark.png" width="220" alt="Web UI, dark theme">

The physical modification is based on [kobebeefg's IKEA Clock Lab hardware guide](https://github.com/kobebeefg/ikea-clock-lab/blob/main/tutorial/README.md). This project provides a separate ESP32-C3 firmware implementation, display driver and web UI. The guide uses an ESP32-C6; **use this project's pin assignments for the C3.**

## What it can do

- NTP-synchronized clock with five fonts, transitions, date and calendar.
- Countdown, Pomodoro, stopwatch, tap tempo, four alarms with snooze and display effects.
- Local web control, brightness and key shortcuts.
- Weather from [Open-Meteo](https://open-meteo.com/) (no API key).
- Animated patterns, Game of Life, Snake and Pong.
- Four programmable display slots, HTTP API, MQTT and event webhooks.
- USB serial setup and rollback-aware Wi-Fi firmware updates.

| Arcade clock | Calendar | Pomodoro |
|---|---|---|
| <img src="docs/img/display/clock-arcade.svg" width="240" alt="Arcade clock preview"> | <img src="docs/img/display/calendar.svg" width="240" alt="Calendar preview"> | <img src="docs/img/display/pomodoro.svg" width="240" alt="Pomodoro preview"> |
| **Weather** | **Game of Life** | **Script slot** |
| <img src="docs/img/display/sky.svg" width="240" alt="Weather preview"> | <img src="docs/img/display/life.svg" width="240" alt="Game of Life preview"> | <img src="docs/img/display/app1.svg" width="240" alt="Script slot preview"> |

These are display previews; the web UI screenshots show the actual interface.

## Getting started

This is a soldering modification, not a firmware update for the original IKEA MCU. It requires opening the clock, isolating the stock controller's display signals by removing small SMD resistors, and wiring in an ESP32-C3 board.

1. Choose an ESP32-C3 SuperMini or Seeed Studio XIAO ESP32-C3.
2. Follow the [hardware and wiring guide](docs/HARDWARE.md).
3. [Build and flash the firmware](docs/INSTALL.md) for your board.
4. Configure Wi-Fi and use the clock through its [local web UI](docs/MANUAL.md).

The firmware defaults to SuperMini. An alternative XIAO ESP32-C3 pin map is included; full hardware verification of that configuration is not documented yet.

The current scope is the display, buttons and Wi-Fi firmware. The original buzzer, indoor temperature/humidity sensor and light sensing are experimental or unverified. Battery conversion is not covered.

## Documentation

| Guide | Contents |
|---|---|
| [Hardware](docs/HARDWARE.md) | Board pin maps, wiring reference, LED routing |
| [Installation](docs/INSTALL.md) | Build, USB flash and Wi-Fi setup |
| [User manual](docs/MANUAL.md) | Clock modes, web UI, keys and settings |
| [API](docs/API.md) | HTTP scripts, MQTT and webhook integration |
| [Hardware experiments](docs/HARDWARE-EXPANSION.md) | Unverified buzzer and sensor research |

## Development

- `firmware/KORTLINJE_C3/`: Arduino firmware and board definitions.
- `web/index.html`: source of the embedded web UI. Open directly to preview.
- `tools/`: build, Wi-Fi provisioning, web UI embedding and API example scripts.
- `docs/`: user and hardware documentation.

After changing the web UI, run `python3 tools/embed_web_ui.py` to regenerate `firmware/KORTLINJE_C3/WebUi.h`.

## Credits and license

- [kobebeefg/ikea-clock-lab](https://github.com/kobebeefg/ikea-clock-lab): physical modification, VK1640 wiring, LED routing and D44 reference. See the [original modification guide](https://github.com/kobebeefg/ikea-clock-lab/blob/main/tutorial/README.md).
- Fonts: [Press Start 2P](https://github.com/google/fonts/tree/main/ofl/pressstart2p), [Tiny5 Mono](https://github.com/Gissio/font_Tiny5Mono), [Matrix Sans](https://github.com/FriedOrange/MatrixSans). The fonts retain their own SIL OFL 1.1 licenses in the firmware folder.

The project is licensed under the [MIT License](LICENSE). It is an independent hobby project, not affiliated with IKEA.
