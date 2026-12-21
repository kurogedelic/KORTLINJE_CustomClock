# Build and install

First complete the [hardware modification](HARDWARE.md). This firmware targets an ESP32-C3, not the factory microcontroller.

## Build from source

Requirements:

- Arduino CLI or Arduino IDE with Espressif Arduino-ESP32 **2.0.17**.
- ESP32-C3 with 4 MB flash and USB CDC enabled on boot.
- Adafruit GFX Library and Adafruit BusIO.
- Python 3 for optional provisioning and web UI development tools.

With Arduino CLI and the ESP32 board package installed:

```sh
arduino-cli lib install "Adafruit GFX Library" "Adafruit BusIO"
bash tools/build.sh supermini
# Or, for a Seeed XIAO ESP32-C3:
bash tools/build.sh xiao
```

The script produces `dist/KORTLINJE_C3-<board>-merged.bin` and `dist/KORTLINJE_C3-<board>-app.bin`.

Alternatively, copy `firmware/KORTLINJE_C3/MqttPrivate.h.example` to `MqttPrivate.h` in the same directory, open `KORTLINJE_C3.ino` in Arduino IDE and select the board and corresponding configuration in `Board.h`. The private header is ignored by Git; leave the MQTT defaults empty to configure them from the web UI later.

## Flash over USB

Use the binary matching the ESP32-C3 board and wiring. For first installation with esptool, use the merged image:

```sh
esptool.py --chip esp32c3 --port <serial-port> write_flash 0x0 dist/KORTLINJE_C3-supermini-merged.bin
```

For XIAO, replace `supermini` with `xiao`. Disconnect the clock's other power source before plugging in a programming USB cable. The application-only binary is intended for OTA or direct flashing to application offset `0x10000` with a compatible partition layout.

When prebuilt binaries become available, they will be listed under [GitHub Releases](https://github.com/kurogedelic/KORTLINJE_CustomClock/releases). Use source builds in the meantime.

## Connect to Wi-Fi

Open a USB serial monitor at 115200 baud. Send these commands, replacing the example values and using a literal tab between the SSID and Wi-Fi password:

```text
wifi YOUR_SSID<TAB>YOUR_WIFI_PASSWORD
status
```

On macOS, `tools/set_wifi.py` (requires `pyserial`) also provides interactive Wi-Fi setup and selects the first USB modem port.

Open `http://kortlinje-c3.local/` in a browser on the same network, or use the IP printed by `status`. The firmware synchronizes the clock via NTP and currently uses JST.

To enable Wi-Fi firmware updates, set an OTA password of 12–64 characters over serial with `ota YOUR_OTA_PASSWORD`, then reboot. Wi-Fi and OTA credentials are stored in NVS. Configure MQTT and webhooks through the web UI.

See the [user manual](MANUAL.md) for pairing, alarms, modes and controls. Keep the clock on a trusted local network.
