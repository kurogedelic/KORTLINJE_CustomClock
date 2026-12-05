# User manual

## 1. First setup

1. Flash a release binary (see the README).
2. Connect over USB serial (115200 baud) and send, one line each:
   - `wifi <SSID><TAB><password>`
   - `ota <password>` (12–64 characters; reboot afterwards)
3. The clock syncs time over NTP (timezone JST) and serves the web UI at `http://kortlinje-c3.local/` or its IP address (shown by `status`).

Other serial commands: `status`, `wifi-scan`, `buttons`, `press <key>` (act as if a physical key was pressed), `unpair`, `weather` (print the last reading and refresh), `weather-loc LAT LON` (save the weather location; no arguments clears it), `climate` (print the room reading and the last raw frame from U6; unverified), `beep [1-3]` (play beep, chime or melody for 3 s; unverified), `reboot`, `font <name>`, `effect <name>`, `brightness <0-7>`, `preview`, and mode names (`clock`, `date`, `life`, `snow`, `rain`, `dither`, `snake`, `pong`, `calibrate`). `wifi-scan` reports whether the configured SSID is visible, with channel and signal strength, without printing the SSID or password. A disconnect reason is printed while Wi-Fi is failing.

## 2. Web UI

The UI follows the system light/dark setting. The black panel at the top mirrors the 42×9 display and dims when the clock cannot be reached. Two tabs, Modes and Settings, switch pages. On a wide screen the panel and tabs sit on the left and the page on the right. Icons are from [Phosphor Icons](https://phosphoricons.com) (MIT).

### Modes tab

All sixteen modes on one page: clock, seconds, date, calendar, countdown, Pomodoro, stopwatch, tempo, sky, life, snow, rain, dither, snake, pong and button calibration. Room temperature and humidity from the clock's own sensor appear at the top once U6 is wired (unverified; see `docs/HARDWARE-EXPANSION.md`). Once a weather location is saved, the current temperature, the day's high and low, and humidity appear above them. Controls for the selected app appear below (start/pause, reset, lap, tap, direction keys). Countdown length is set in seconds (10–5999) with the number field and the play button next to it.

### Settings tab

![Settings tab](img/settings-light.png) ![Settings tab, dark](img/settings-dark.png)

- **Font**: pixel, thin, segment, tiny5, arcade (Xevious-style 7×7 digits). Each button shows a sample drawn by the firmware.
- **Effect**: transition between minutes: off, wipe, roll, dissolve.
- **Brightness**: 0–7.
- Buttons: invert pixels and play the selected transition.
- **Keys**: the eight physical buttons are drawn as the top and back rows. A key lights up while it is held. Tap a key, then choose a display or app mode for it; `Default` keeps its built-in action. An assigned mode takes priority over that key's in-app controls. The bottom row shows the last decoded key and its ladder voltage. The crosshair button makes the clock show each key as it is pressed, and an unrecognised voltage appears in mV. Tap it again or hold the physical MODE button to leave.
- **Weather**: save latitude and longitude (needs a paired browser). The clock fetches current conditions from Open-Meteo over HTTPS every 15 minutes, retrying after 2 minutes on failure. No API key is needed. The refresh button fetches immediately. Temperature, the day's high and low, and humidity appear on the Modes page once a reading is available. SKY mode follows the live condition and shows the temperature.
- **Alarm**: four alarms. Each has a time, an on/off bell, a test button, days (tap S M T W T F S; no days means it rings once and then switches itself off), a display effect, a sound, the snooze length (`Zz`) and how long it rings before stopping by itself. Editing needs a paired browser; testing does not. A test ring lasts 10 seconds.

## 3. Pairing and saving

A browser must be paired before it can change settings, key assignments, the weather location or alarms. Choosing a mode and the app controls work without pairing.

1. Open **Settings** and tap the lock next to the section tabs. It blinks while it waits.
2. The clock shows a blinking `SET`. Press `set` on the back of the clock within 60 seconds. The clock shows `OK` and the lock turns on.

The browser keeps its key, so this is needed only once per browser. Up to four browsers stay paired; pairing a fifth forgets the oldest. The serial command `unpair` forgets all of them. Pressing `set` without a pairing request still unlocks every browser for 60 seconds.

Changes are saved the moment they are made. There is no save button. The clock also remembers the last display mode, however it was chosen, and returns to it after a restart. Apps and games come back as the clock. While locked, tapping a setting shakes the lock instead of changing it.

## 4. Alarms

While an alarm rings, the display shows the current time with the alarm's effect, which replaces the current mode until it stops:

- `flash`: on and off every 0.4 s
- `invert`: normal and inverted every 0.4 s
- `pulse`: brightness rises and falls
- `steady`: no effect

A bar with **Snooze** and **Stop** appears at the top of the Modes page while an alarm rings or is snoozed. On the clock, `snooze` snoozes and any other key stops. Sounds (`beep`, `chime`, `melody`, `off`) are stored, but the buzzer is not wired yet and sound is unverified.

## 5. Physical buttons

The two button ladders report different keys by voltage: rear (`set`, `alarm`, `up`, `down`) and top (`snooze`, `bell`, `brightness`, `mode`).

- `set`: unlock the web UI
- `up` / `down`: previous / next font
- `snooze`, `brightness`, `mode`, `bell`, `alarm`: act on the current app (for example direction keys in snake, tap in tempo, start/pause in Pomodoro). On the clock they change mode and brightness; `alarm` enters calibration.
- A saved key assignment changes that key to a global mode shortcut. It takes priority over the app's default action. `set` still unlocks the web UI before its assigned shortcut runs. Holding MODE still returns to the clock.

## 6. Updating

OTA uses the `ota` password. After an OTA update the new image is confirmed only after Wi-Fi, OTA, HTTP and MQTT (if enabled) work on the trial boot; otherwise it rolls back.

## 7. MQTT (optional)

Set `MQTT_URI`, credentials, and `MQTT_TOPIC_PREFIX` in `MqttPrivate.h` and build from source. Topics under the prefix: `text`, `mode`, `font`, `effect`, `preview`, `alarm` (subscribed), `status`, `event` (published).

`alarm` takes text commands. The same commands work over USB serial as `alarm <command>`:

| Command | Effect |
|---|---|
| `set N HH:MM [days] [effect] [sound] [snooze] [ring]` | Set alarm N (0–3) and switch it on. Days: `once`, `daily`, `weekdays`, `weekends`, or seven characters from Sunday such as `-MTWTF-`. Snooze 1–30 min, ring 1–60 min. |
| `on N` / `off N` | Switch alarm N on or off |
| `test N` | Ring alarm N for 10 s |
| `snooze` / `stop` | Snooze or stop the ringing alarm |
| `list` | Print all alarms (serial only) |

Example: `set 0 06:45 weekdays invert chime 9 10`. Events published on `event`: `alarm_ring`, `alarm_test`, `alarm_snooze`, `alarm_stop`, `alarm_timeout`, `alarm` (settings changed) and `alarm_error`.
