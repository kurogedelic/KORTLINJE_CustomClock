# KORTLINJE CustomClock

Custom firmware and web UI for the IKEA KORTLINJE clock (42×9 LED matrix, three VK1640 drivers) with an ESP32-C3 replacing the original controller.

<img src="docs/img/kortlinje-clock.jpg" width="600" alt="IKEA KORTLINJE clock running KORTLINJE CustomClock">

<img src="docs/img/display/clock-pixel.svg" width="420" alt="Clock face">

<img src="docs/img/modes-light.png" width="200" alt="Modes"> <img src="docs/img/settings-display-light.png" width="200" alt="Display settings"> <img src="docs/img/modes-dark.png" width="200" alt="Modes, dark"> <img src="docs/img/settings-api-light.png" width="200" alt="API settings">

| | | |
|---|---|---|
| <img src="docs/img/display/clock-arcade.svg" width="240" alt="arcade font"> | <img src="docs/img/display/calendar.svg" width="240" alt="calendar"> | <img src="docs/img/display/pomodoro.svg" width="240" alt="pomodoro"> |
| <img src="docs/img/display/sky.svg" width="240" alt="sky"> | <img src="docs/img/display/life.svg" width="240" alt="life"> | <img src="docs/img/display/app1.svg" width="240" alt="script slot"> |

More in the [user manual](docs/MANUAL.md).

The VK1640 wiring and LED routing were checked against [kobebeefg/ikea-clock-lab](https://github.com/kobebeefg/ikea-clock-lab). The display driver in this repository is a separate implementation.

## Features

Time, date, seconds, calendar, patterns, games, Pomodoro, stopwatch, countdown, tempo, four alarms with snooze and display effects (web UI, MQTT and serial), button calibration and configurable mode shortcuts, live weather from Open-Meteo (no API key; shown in SKY mode and the web UI), local web control (light/dark), a script API with four app slots and the alarm/AM/PM icons ([docs/API.md](docs/API.md)), MQTT and webhook (set in the web UI), rollback-aware OTA.

## Supported boards

Select the board in `firmware/KORTLINJE_C3/Board.h` (or build with `-DKORTLINJE_BOARD_XIAO_C3`).

| Signal | SuperMini (GPIO) | XIAO ESP32-C3 (GPIO / label) |
|---|---:|---:|
| U1 CLK / DATA | 5 / 6 | 5 / 6 (D3 / D4) |
| U2 CLK / DATA | 7 / 10 | 7 / 10 (D5 / D10) |
| U4 CLK / DATA | 20 / 21 | 20 / 21 (D7 / D6) |
| Rear POWER ladder (ADC) | 0 | 3 (D1) |
| TOP-KEY ladder (ADC) | 1 | 4 (D2) |

The XIAO assignment is not yet verified on hardware.

See [docs/MANUAL.md](docs/MANUAL.md) for usage and [docs/HARDWARE-EXPANSION.md](docs/HARDWARE-EXPANSION.md) for the buzzer and sensor plan.

## Install a release binary

Download from Releases and verify with `SHA256SUMS.txt`.

- `*-merged.bin`: full image, first flash: `esptool.py --chip esp32c3 write_flash 0x0 KORTLINJE_C3-<board>-merged.bin`
- `*-app.bin`: application only, for OTA or flashing at `0x10000`

Provision Wi-Fi and OTA credentials over USB serial (stored in NVS). MQTT and the webhook are set in the web UI.

## Build

Requires Arduino-ESP32 2.0.17, ESP32-C3 4 MB board, USB CDC on boot, and the Adafruit GFX Library (with Adafruit BusIO).

1. Copy `MqttPrivate.h.example` to `MqttPrivate.h` (git-ignored). Its values are only defaults; the web UI overrides them.
2. Open `firmware/KORTLINJE_C3/KORTLINJE_C3.ino`, or run `tools/build.sh supermini|xiao` (outputs to `dist/`).

## Web UI

`web/index.html` is the source. Open it directly to preview. It follows the system light/dark setting. After editing, run `python3 tools/embed_web_ui.py` to regenerate `firmware/KORTLINJE_C3/WebUi.h`.

## Credits

- [kobebeefg/ikea-clock-lab](https://github.com/kobebeefg/ikea-clock-lab): reference for the physical VK1640 wiring, LED routing and D44 modification ([tutorial](https://github.com/kobebeefg/ikea-clock-lab/blob/main/tutorial/README.md)). See [hardware notes](docs/HARDWARE.md).
- Fonts: [Press Start 2P](https://github.com/google/fonts/tree/main/ofl/pressstart2p), [Tiny5 Mono](https://github.com/Gissio/font_Tiny5Mono), [Matrix Sans](https://github.com/FriedOrange/MatrixSans) (SIL OFL 1.1; license files in the sketch folder)

## License

MIT, see `LICENSE`. Bundled fonts remain under their own OFL licenses.
