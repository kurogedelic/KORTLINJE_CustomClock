# User manual

<img src="img/modes-light.png" width="260" alt="Modes page"> <img src="img/modes-dark.png" width="260" alt="Modes page, dark">

## 1. First setup

1. Flash the firmware (see [Installation](INSTALL.md)).
2. Connect the clock over USB and set Wi-Fi. Either run `tools/set_wifi.py` on macOS (needs `pyserial`; asks for the SSID and password, hides the password), or open a serial monitor at 115200 baud and send:
   - `wifi <SSID><TAB><password>`
   - `ota <password>` (12–64 characters; reboot afterwards; needed only for updates over Wi-Fi)
3. The clock sets its time over NTP (timezone JST) and serves the web UI at `http://kortlinje-c3.local/` or its IP address (`status` prints it).

## 2. The display

The 42×9 matrix shows one mode at a time. Five icons sit beside it: AM and PM on the left, an upper bell, zZ and a lower bell on the right. The clock lights them itself: upper bell while any alarm is on, zZ while an alarm is snoozed, lower bell blinking while one rings. Scripts can take them over ([API.md](API.md)).

### Clock fonts

| Font | |
|---|---|
| pixel | <img src="img/display/clock-pixel.svg" width="300" alt="pixel"> |
| thin | <img src="img/display/clock-thin.svg" width="300" alt="thin"> |
| segment | <img src="img/display/clock-segment.svg" width="300" alt="segment"> |
| tiny5 | <img src="img/display/clock-tiny5.svg" width="300" alt="tiny5"> |
| arcade | <img src="img/display/clock-arcade.svg" width="300" alt="arcade"> |

Between minutes the digits can change with a transition: off, wipe, roll or dissolve.

### Modes

| Mode | | What it shows |
|---|---|---|
| seconds | <img src="img/display/seconds.svg" width="220" alt="seconds"> | minutes and seconds |
| date | <img src="img/display/date.svg" width="220" alt="date"> | month and day |
| calendar | <img src="img/display/calendar.svg" width="220" alt="calendar"> | date, with the weekday every few seconds |
| countdown | <img src="img/display/countdown.svg" width="220" alt="countdown"> | timer, 10 s to 99 min 59 s |
| pomodoro | <img src="img/display/pomodoro.svg" width="220" alt="pomodoro"> | work and break periods |
| stopwatch | <img src="img/display/stopwatch.svg" width="220" alt="stopwatch"> | with laps |
| tempo | <img src="img/display/tempo.svg" width="220" alt="tempo"> | tap tempo and metronome |
| sky | <img src="img/display/sky.svg" width="220" alt="sky"> | weather condition and temperature |
| life | <img src="img/display/life.svg" width="220" alt="life"> | Game of Life |
| snow, rain, dither | <img src="img/display/snow.svg" width="220" alt="snow"> | animated patterns |
| snake, pong | <img src="img/display/pong.svg" width="220" alt="pong"> | games, played with the keys or the web UI |
| calibrate | <img src="img/display/calibrate.svg" width="220" alt="calibrate"> | names each key as it is pressed |
| app1–app4 | <img src="img/display/app1.svg" width="220" alt="app slot"> | whatever a script sent ([API.md](API.md)) |

## 3. Web UI

The page follows the system light/dark setting. The panel at the top mirrors the display and dims when the clock cannot be reached. **Modes** and **Settings** switch pages. On a wide screen the display and tabs sit on the left.

<img src="img/wide-light.png" width="540" alt="Wide layout">

### Modes

Every mode on one page. Controls for the selected app appear below it (start/pause, reset, lap, tap, direction keys). The countdown length is set in seconds with the number field and the play button next to it. Once a weather location is saved, the current temperature, the day's high and low, and humidity appear at the top. Room temperature and humidity from the clock's own sensor appear there too once it is wired (unverified; see [HARDWARE-EXPANSION.md](HARDWARE-EXPANSION.md)).

### Settings

Changing settings needs a paired browser (section 4). The lock beside the section tabs shows the state.

| | |
|---|---|
| <img src="img/settings-display-light.png" width="260" alt="Display settings"> | **Display**: font (each button shows a sample drawn by the firmware), transition, brightness 0–7, invert pixels, and a button that plays the selected transition. |
| <img src="img/settings-keys-light.png" width="260" alt="Key settings"> | **Keys**: the eight physical keys as the top and back rows. A key lights up while it is held. Tap one, then choose a mode for it; `default` keeps its built-in action. The row below shows the last key and its voltage. The crosshair button switches to calibrate mode. |
| <img src="img/settings-weather-light.png" width="260" alt="Weather settings"> | **Weather**: latitude and longitude. The clock fetches conditions from Open-Meteo over HTTPS every 15 minutes (2 minutes after a failure); no account is needed. The refresh button fetches now. |
| <img src="img/settings-alarm-light.png" width="260" alt="Alarm settings"> | **Alarm**: four alarms. Each has a time, an on/off bell, a test button, days (tap S M T W T F S; no days means once), a display effect, a sound, the snooze length (`Zz`) and how long it rings before it stops by itself. A test ring lasts 10 seconds. |
| <img src="img/settings-api-light.png" width="260" alt="API settings"> | **API**: the key for scripts (the refresh button makes a new one), the MQTT broker (URI, user, password, topic prefix) with its state, and the webhook URL with a test button and the last response. See [API.md](API.md). |

<img src="img/settings-display-dark.png" width="260" alt="Display settings, dark">

## 4. Pairing

A browser must be paired before it can change settings. Choosing a mode and the app controls work without it.

1. Open **Settings** and tap the lock. It blinks while it waits.
2. The clock shows a blinking `SET`. Press `set` on the back within 60 seconds. The clock shows `OK` and the lock turns on.

The browser keeps its key, so this is needed once per browser. Up to four browsers stay paired; a fifth replaces the oldest. The serial command `unpair` forgets all of them. Pressing `set` without a pairing request unlocks every browser for 60 seconds.

Changes are saved the moment they are made. The clock remembers the last display mode and returns to it after a restart; apps and games come back as the clock. While locked, tapping a setting shakes the lock instead.

## 5. Alarms

While an alarm rings, the display shows the time with the alarm's effect until it stops:

- `flash`: on and off every 0.4 s
- `invert`: normal and inverted every 0.4 s
- `pulse`: brightness rises and falls
- `steady`: no effect

A bar with **Snooze** and **Stop** appears at the top of the Modes page while an alarm rings or is snoozed. On the clock, `snooze` snoozes and any other key stops. Sounds (`beep`, `chime`, `melody`, `off`) are stored, but the buzzer is not wired yet and sound is unverified.

Alarms can also be set with text commands, over USB serial as `alarm <command>` or on MQTT `cmd/alarm`:

| Command | Effect |
|---|---|
| `set N HH:MM [days] [effect] [sound] [snooze] [ring]` | Set alarm N (0–3) and switch it on. Days: `once`, `daily`, `weekdays`, `weekends`, or seven characters from Sunday such as `-MTWTF-`. Snooze 1–30 min, ring 1–60 min. |
| `on N` / `off N` | Switch alarm N on or off |
| `test N` | Ring alarm N for 10 s |
| `snooze` / `stop` | Snooze or stop the ringing alarm |
| `list` | Print all alarms (serial only) |

Example: `set 0 06:45 weekdays invert chime 9 10`. Ringing, snoozing and stopping are sent as `alarm` events ([API.md](API.md)).

## 6. Physical keys

Two button ladders: back (`set`, `alarm`, `up`, `down`) and top (`snooze`, `bell`, `brightness`, `mode`).

- `set`: unlock the web UI, or approve pairing
- `up` / `down`: next / previous font
- `snooze`, `brightness`, `mode`, `bell`, `alarm`: act on the current app (direction keys in snake, tap in tempo, start/pause in Pomodoro). On the clock they change mode and brightness; `alarm` enters calibrate.
- Hold `mode` to return to the clock from anywhere.
- A key given a mode in Settings → Keys becomes a shortcut to that mode, ahead of the app's own action.

## 7. Scripts, MQTT and webhook

Scripts on another computer can fill the `app` slots, set the icons, switch modes and follow events over HTTP. The same things work over MQTT, and every event can be posted to a webhook. Set them up in Settings → API. Details: [API.md](API.md).

## 8. Updating

Over USB, or over Wi-Fi with the `ota` password. After an update over Wi-Fi the new image is kept only if Wi-Fi, OTA, the web server and MQTT (if set) work on the first boot; otherwise the clock rolls back.

## 9. Serial commands

115200 baud, one command per line.

| Command | |
|---|---|
| `status` | version, Wi-Fi, IP, mode |
| `wifi SSID<TAB>PASSWORD` | set Wi-Fi |
| `wifi-scan` | whether the saved network is visible, with channel and signal |
| `ota PASSWORD` | set the update password |
| `reboot` | restart |
| `clock`, `date`, `life`, `snow`, `rain`, `dither`, `snake`, `pong`, `calibrate` | switch mode |
| `font NAME`, `effect NAME`, `brightness 0-7`, `preview` | display settings |
| `buttons` | ladder voltages |
| `press KEY` | act as if a key was pressed |
| `unpair` | forget all paired browsers |
| `alarm COMMAND` | see section 5 |
| `weather` | print the last reading and refresh |
| `weather-loc LAT LON` | save the weather location (no arguments clears it) |
| `icons 0-31` / `icons auto` | light the icons |
| `apikey` | print the API key |
| `mqtt [URI<TAB>USER<TAB>PASSWORD<TAB>PREFIX]` | set or show MQTT |
| `webhook [URL]` | set, clear or show the webhook |
| `climate` | room reading from U6 (unverified) |
| `beep [1-3]` | beep, chime or melody for 3 s (unverified) |

Icons are from [Phosphor Icons](https://phosphoricons.com) (MIT).
