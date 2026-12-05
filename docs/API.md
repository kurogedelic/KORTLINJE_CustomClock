# API

Three ways in, one model: HTTP for scripts, MQTT for home automation, and a webhook that pushes events out.

- **App slots** `app1`–`app4`: modes that show whatever a script last sent (a 42×9 bitmap or short text). They are on the Modes page and can be assigned to keys. Content is kept until the clock restarts.
- **Icons**: upper bell, zZ, lower bell (right), AM, PM (left). Automatic by default: upper bell while any alarm is on, zZ while snoozed, lower bell blinking while ringing.
- **Events**: key presses, mode changes and alarm activity. The same JSON goes to `GET /api/v1/events`, MQTT `<prefix>/event` and the webhook.

Settings → **API** (paired browser) shows the key and holds the MQTT and webhook settings.

## Formats

- `bits`: 378 characters of `0`/`1`, row by row, 42 columns × 9 rows, top left first. `GET /api/frame` returns the same.
- Slot text: up to 12 characters in the pixel font. Scrolling text: up to 180 bytes.
- Icons: `auto`, a mask 0–31 (bit 0 lower bell, 1 zZ, 2 upper bell, 3 PM, 4 AM), or names `bell_top,snooze,bell_bottom,am,pm` (`none` = all off).
- Event: `{"seq":12,"type":"key","value":"snooze"}`

| type | value |
|---|---|
| `key` | `snooze`, `bell`, `brightness`, `mode`, `up`, `down`, `set`, `alarm` |
| `mode` | the new mode, e.g. `clock`, `app2` |
| `alarm` | `ring`, `test`, `snooze`, `stop`, `timeout` |
| `test` | `ping` |

## HTTP

Send the key as the header `X-Api-Key` (or form field `apikey`). `POST` bodies are form fields. A wrong key returns `401`.

| Method | Path | Fields |
|---|---|---|
| POST | `/api/v1/slot` | `slot` 1–4, `bits` or `text`, `show=1` to switch to it |
| POST | `/api/v1/text` | `text`: scrolls once, then the previous mode returns |
| POST | `/api/v1/icons` | `on=...`, `mask=...` or `auto=1` |
| POST | `/api/v1/mode` | `mode` |
| GET | `/api/v1/events?since=N` | last 16 events after `seq` N |
| POST | `/api/v1/test-event` | sends a `test` event |
| GET | `/api/frame` | current bitmap; no key |

```bash
KEY=...; CLOCK=http://kortlinje-c3.local
curl -H "X-Api-Key: $KEY" -d slot=1 -d text=HELLO -d show=1 $CLOCK/api/v1/slot
curl -H "X-Api-Key: $KEY" -d on=am $CLOCK/api/v1/icons
```

[`tools/example_app.py`](../tools/example_app.py) animates slot 1 and prints events.

## MQTT

Set the broker in Settings → API, or over USB serial: `mqtt URI<TAB>USER<TAB>PASSWORD<TAB>PREFIX` (`mqtt` alone prints the state). URIs: `mqtt://`, `mqtts://`, `ws://`, `wss://`. Empty URI turns MQTT off. Build-time defaults come from `MqttPrivate.h`.

Commands, `<prefix>/cmd/...` (payload as text):

| Topic | Payload |
|---|---|
| `cmd/mode` | mode name |
| `cmd/slot/1`–`4` | bits or text |
| `cmd/text` | scrolling text |
| `cmd/icons` | icon spec |
| `cmd/font`, `cmd/effect` | name |
| `cmd/brightness` | 0–7 |
| `cmd/alarm` | `stop`, `snooze`, `test N`, `on N`, `off N`, `list` |

Published:

| Topic | Payload |
|---|---|
| `<prefix>/status` | `online` / `offline` (retained, last will) |
| `<prefix>/mode` | current mode (retained) |
| `<prefix>/event` | event JSON |

## Webhook

Set a URL in Settings → API, or `webhook URL` over serial (`webhook` alone turns it off). Every event is sent as `POST` with the event JSON as the body (`Content-Type: application/json`). HTTPS uses the built-in certificate bundle. Delivery runs in the background with a 4-second timeout; if the server is down, events are dropped, not retried. The ▶ button sends a test event.
