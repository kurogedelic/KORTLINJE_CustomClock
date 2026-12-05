#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <time.h>
#include <esp_crt_bundle.h>
#include <mqtt_client.h>
#include <esp_ota_ops.h>
#include <math.h>
#include <stdlib.h>
#include "MqttPrivate.h"
#include "BasicDisplay.h"
#include "ClockFaces.h"
#include "Games.h"
#include "Apps.h"
#include "MqttText.h"
#include "Patterns.h"
#include "PressStart2PClock.h"
#include "WebUi.h"
#include "Weather.h"
#include "Alarm.h"
#include "Buzzer.h"
#include "Climate.h"
#include "Webhook.h"

uint32_t beepUntil = 0;  // serial `beep` test sound
enum class PhysicalKey : uint8_t { None, Snooze, Brightness, Mode, Bell, Up, Down, Set, Alarm };
enum class DisplayMode : uint8_t { Clock, Date, Seconds, Calendar, Life, Snow, Rain, Dither, Snake, Pong, Tempo, Pomodoro, Stopwatch, Countdown, Sky, Calibrate, App1, App2, App3, App4 };
struct MqttCommand { char name[16]; uint16_t length; char text[400]; };

// Arduino core 2.0.17 otherwise marks an OTA image valid before setup().
// Leave it pending until Wi-Fi, OTA, HTTP and MQTT have survived a trial boot.
extern "C" bool verifyRollbackLater(void) { return true; }

// Pin assignment: Board.h
// Wi-Fi and OTA passwords are provisioned over USB serial and stored in NVS.
uint8_t brightness = 7;
constexpr uint32_t ANIMATION_MS = 92;
constexpr uint32_t LIFE_MS = 220;
constexpr uint32_t SNOW_MS = 125;
constexpr uint32_t RAIN_MS = 95;
constexpr uint32_t DITHER_MS = 130;
constexpr uint32_t SNAKE_MS = 170;
constexpr uint32_t PONG_MS = 95;
constexpr uint32_t APP_FRAME_MS = 130;
constexpr uint32_t BUTTON_SAMPLE_MS = 15;
constexpr uint32_t BUTTON_LONG_MS = 900;
constexpr uint32_t CLOCK_EFFECT_MS = 600;
constexpr uint32_t CLOCK_EFFECT_FRAME_MS = 50;
constexpr uint32_t BUTTON_PRESSED_MV = 2700;
constexpr uint32_t BUTTON_RELEASED_MV = 2800;
// MQTT settings live in NVS (web UI, serial); MqttPrivate.h gives build-time
// defaults. Topics hang off the prefix: see docs/API.md.
String mqttUri, mqttUser, mqttPass, mqttPrefix;
String mqttTopicStatus, mqttTopicEvent, mqttTopicMode, mqttTopicCmd;

Preferences settings;
String wifiSsid, wifiPassword, otaPassword, serialLine;
String weatherLat, weatherLon;
bool otaStarted = false;
bool webStarted = false;
bool otaTrial = false;
uint32_t otaTrialStarted = 0;
bool wasConnected = false;
DisplayMode mode = DisplayMode::Clock;
uint32_t lastConnectAttempt = 0;
IkeaMatrix::Frame frame;
// Script API (docs/API.md): four app slots filled by external scripts, an API
// key, icon override and a short log of button presses.
IkeaMatrix::Frame appFrames[4];
String apiKey;
int8_t iconOverride = -1;  // -1 = automatic, else mask 0-31
// Events (key, mode, alarm) go to /api/v1/events, MQTT <prefix>/event and the webhook.
struct Event { uint32_t seq; char type[8]; char value[12]; };
Event events[16];
uint32_t eventSeq = 0;
enum class Stage : uint8_t { Idle, MqttText };
Stage stage = Stage::Idle;
int scrollLeft = 0;
uint8_t backPressSamples = 0, backReleaseSamples = 0;
uint8_t topPressSamples = 0, topReleaseSamples = 0;
bool backHeld = false, topHeld = false;
bool topLongDone = false;
uint32_t topPressedAt = 0;
uint32_t lastBackMv = 0, lastTopMv = 0, backPressedMv = 0, topPressedMv = 0;
uint32_t backPressCount = 0, topPressCount = 0;
PhysicalKey activeBackKey = PhysicalKey::None, activeTopKey = PhysicalKey::None;
char calibrationLabel[6] = "PRESS";
uint32_t calibrationMv = 0;
String buttonModes[9];
uint32_t nextWeatherFetch = 0;
long alarmLastMinute = -1;
String pairKeys;              // comma-separated 32-hex keys of paired browsers (max 4)
String pairNonce;             // nonce of the browser waiting for approval
uint32_t pairPromptUntil = 0, pairApprovedUntil = 0, pairOkUntil = 0;
bool pairShown = false;
String savedModeName;
bool pairPromptActive() { return pairPromptUntil && int32_t(pairPromptUntil - millis()) > 0; }
uint32_t lastAlarmFrame = 0;
const uint32_t WEATHER_INTERVAL_MS = 15UL * 60UL * 1000UL;
const uint32_t WEATHER_RETRY_MS = 2UL * 60UL * 1000UL;
uint32_t webUnlockedUntil = 0;
String webToken;
uint32_t lastAnimation = 0, lastLife = 0, lastButtonSample = 0;
uint32_t lastSnow = 0;
uint32_t lastRain = 0, lastDither = 0, lastGame = 0;
uint32_t lastAppFrame = 0;
uint32_t lifeGeneration = 0;
int lastClockMinute = -1;
int lastDateDay = -1;
int lastAuxSecond = -1;
ClockFaces::Font clockFont = ClockFaces::Font::Pixel;
ClockFaces::Effect clockEffect = ClockFaces::Effect::Off;
bool clockTransitionActive = false;
bool clockPreviewActive = false;
DisplayMode previewReturnMode = DisplayMode::Clock;
ClockFaces::Font transitionFont = ClockFaces::Font::Pixel;
ClockFaces::Effect transitionEffect = ClockFaces::Effect::Off;
uint32_t clockTransitionStarted = 0, lastClockEffectFrame = 0;
char shownClock[6] = "--:--", transitionFrom[6] = "--:--", transitionTo[6] = "--:--";
bool ntpRequested = false;
volatile bool mqttConnected = false;
volatile uint32_t mqttErrors = 0;
volatile uint32_t lastStatusPublish = 0;
esp_mqtt_client_handle_t mqttClient = nullptr;
WebServer web(80);
QueueHandle_t mqttCommands = nullptr;
void emitEvent(const char *type, const char *value);
void setMode(DisplayMode next);

bool timeValid() { return time(nullptr) > 1700000000; }

void formatClock(char text[6]) {
  memcpy(text, "--:--", 6);
  if (timeValid()) {
    time_t now = time(nullptr);
    struct tm local;
    localtime_r(&now, &local);
    snprintf(text, 6, "%02d:%02d", local.tm_hour, local.tm_min);
  }
}

void drawClock() {
  char text[6];
  formatClock(text);
  clockTransitionActive = false;
  memcpy(shownClock, text, sizeof shownClock);
  ClockFaces::draw(frame, text, clockFont);
  BasicDisplay::show(frame, brightness);
}

void startClockTransition(const char target[6]) {
  if (mode != DisplayMode::Clock || stage != Stage::Idle ||
      clockEffect == ClockFaces::Effect::Off || !strcmp(shownClock, target)) return;
  memcpy(transitionFrom, shownClock, sizeof transitionFrom);
  memcpy(transitionTo, target, sizeof transitionTo);
  transitionFont = clockFont;
  transitionEffect = clockEffect;
  clockPreviewActive = false;
  clockTransitionActive = true;
  clockTransitionStarted = millis();
  lastClockEffectFrame = 0;
}

void tickClockTransition() {
  if (!clockTransitionActive || mode != DisplayMode::Clock || stage != Stage::Idle) return;
  uint32_t now = millis();
  uint32_t elapsed = now - clockTransitionStarted;
  if (elapsed >= CLOCK_EFFECT_MS) {
    if (clockPreviewActive) {
      DisplayMode previous = previewReturnMode;
      clockPreviewActive = false;
      if (previous == DisplayMode::Clock) drawClock();
      else setMode(previous);
    } else drawClock();
    return;
  }
  if (lastClockEffectFrame && now - lastClockEffectFrame < CLOCK_EFFECT_FRAME_MS) return;
  lastClockEffectFrame = now;
  uint8_t phase = uint8_t((elapsed * 9) / CLOCK_EFFECT_MS);
  ClockFaces::transition(frame, transitionFrom, transitionTo,
                         transitionFont, transitionEffect, phase);
  BasicDisplay::show(frame, brightness);
}

bool previewClockTransition(ClockFaces::Font font, ClockFaces::Effect effect) {
  if (stage != Stage::Idle || !timeValid()) return false;
  DisplayMode previous = mode;
  if (mode != DisplayMode::Clock) setMode(DisplayMode::Clock);
  char target[6];
  memcpy(target, shownClock, sizeof target);
  if (target[4] >= '0' && target[4] <= '9') {
    target[4] = char('0' + (target[4] - '0' + 1) % 10);
    memcpy(transitionFrom, shownClock, sizeof transitionFrom);
    memcpy(transitionTo, target, sizeof transitionTo);
    transitionFont = font;
    transitionEffect = effect;
    previewReturnMode = previous;
    clockPreviewActive = true;
    clockTransitionActive = true;
    clockTransitionStarted = millis();
    lastClockEffectFrame = 0;
    return true;
  }
  return false;
}

void previewClockTransition() {
  previewClockTransition(clockFont, clockEffect);
}

void formatDate(char text[6]) {
  memcpy(text, "--/--", 6);
  if (timeValid()) {
    time_t now = time(nullptr);
    struct tm local;
    localtime_r(&now, &local);
    snprintf(text, 6, "%02d/%02d", local.tm_mon + 1, local.tm_mday);
  }
}

void formatSeconds(char text[6]) {
  memcpy(text, "--:--", 6);
  if (!timeValid()) return;
  time_t now = time(nullptr);
  struct tm local;
  localtime_r(&now, &local);
  snprintf(text, 6, "%02d:%02d", local.tm_min, local.tm_sec);
}

const char *modeName() {
  switch (mode) {
    case DisplayMode::Date: return "date";
    case DisplayMode::Seconds: return "seconds";
    case DisplayMode::Calendar: return "calendar";
    case DisplayMode::Life: return "life";
    case DisplayMode::Snow: return "snow";
    case DisplayMode::Rain: return "rain";
    case DisplayMode::Dither: return "dither";
    case DisplayMode::Snake: return "snake";
    case DisplayMode::Pong: return "pong";
    case DisplayMode::Tempo: return "tempo";
    case DisplayMode::Pomodoro: return "pomodoro";
    case DisplayMode::Stopwatch: return "stopwatch";
    case DisplayMode::Countdown: return "countdown";
    case DisplayMode::Sky: return "sky";
    case DisplayMode::Calibrate: return "calibrate";
    case DisplayMode::App1: return "app1";
    case DisplayMode::App2: return "app2";
    case DisplayMode::App3: return "app3";
    case DisplayMode::App4: return "app4";
    default: return "clock";
  }
}

void drawCurrent();

void newApiKey() {
  char key[33];
  snprintf(key, sizeof key, "%08lx%08lx%08lx%08lx", (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random());
  apiKey = key;
  settings.putString("api_key", apiKey);
}

// Upper bell: an alarm is on. zZ: snoozed. Lower bell: blinks while ringing.
uint8_t autoIcons() {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < Alarm::COUNT; ++i)
    if (Alarm::store.entries[i].enabled) mask |= 1U << IkeaMatrix::BELL_TOP;
  if (Alarm::snoozed >= 0) mask |= 1U << IkeaMatrix::SNOOZE;
  if (Alarm::ringing >= 0 && (millis() / 400) % 2 == 0) mask |= 1U << IkeaMatrix::BELL_BOTTOM;
  return mask;
}

void updateIcons() {
  uint8_t next = iconOverride >= 0 ? uint8_t(iconOverride) : autoIcons();
  if (next == IkeaMatrix::indicatorMask) return;
  IkeaMatrix::indicatorMask = next;
  BasicDisplay::show(frame, brightness);
}

void drawCurrent() {
  if (mode >= DisplayMode::App1) {
    frame = appFrames[uint8_t(mode) - uint8_t(DisplayMode::App1)];
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Calibrate) {
    PixelText::draw(frame, calibrationLabel);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Life) {
    Patterns::drawLife(frame);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Snow) {
    Patterns::Snow::draw(frame);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Rain) {
    Patterns::Rain::draw(frame);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Dither) {
    Patterns::Dither::draw(frame);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Snake) {
    Games::Snake::draw(frame);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Pong) {
    Games::Pong::draw(frame);
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Tempo) {
    Apps::Tempo::draw(frame, millis());
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Pomodoro) {
    Apps::Pomodoro::draw(frame, millis());
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Stopwatch) {
    Apps::Stopwatch::draw(frame, clockFont, millis());
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Countdown) {
    Apps::Countdown::draw(frame, clockFont, millis());
    BasicDisplay::show(frame, brightness);
  } else if (mode == DisplayMode::Sky) {
    Apps::Sky::draw(frame);
    BasicDisplay::show(frame, brightness);
  } else {
    char text[6];
    if (mode == DisplayMode::Date) {
      formatDate(text);
      ClockFaces::draw(frame, text, clockFont);
      BasicDisplay::show(frame, brightness);
    } else if (mode == DisplayMode::Seconds) {
      formatSeconds(text);
      ClockFaces::draw(frame, text, clockFont);
      BasicDisplay::show(frame, brightness);
    } else if (mode == DisplayMode::Calendar) {
      time_t now = time(nullptr);
      struct tm local;
      localtime_r(&now, &local);
      if (timeValid() && local.tm_sec % 8 < 3) {
        static const char *days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
        PixelText::draw(frame, days[local.tm_wday]);
      } else {
        formatDate(text);
        ClockFaces::draw(frame, text, clockFont);
      }
      BasicDisplay::show(frame, brightness);
    } else drawClock();
  }
}

bool restorableMode(DisplayMode m) {
  return m == DisplayMode::Clock || m == DisplayMode::Date || m == DisplayMode::Seconds ||
         m == DisplayMode::Calendar || m == DisplayMode::Life || m == DisplayMode::Snow ||
         m == DisplayMode::Rain || m == DisplayMode::Dither || m == DisplayMode::Sky;
}

// The clock remembers the last display mode however it was chosen; apps and
// games come back as the clock after a restart.
void rememberMode() {
  if (!restorableMode(mode)) return;
  String name = modeName();
  if (name == savedModeName) return;
  savedModeName = name;
  settings.putString("mode", name);
}

void setMode(DisplayMode next) {
  const bool changed = next != mode;
  stage = Stage::Idle;
  clockTransitionActive = false;
  clockPreviewActive = false;
  mode = next;
  if (next == DisplayMode::Calibrate) {
    memcpy(calibrationLabel, "PRESS", sizeof calibrationLabel);
    calibrationMv = 0;
  } else if (next == DisplayMode::Life) {
    Patterns::seedLife();
    lifeGeneration = 0;
    lastLife = millis();
  } else if (next == DisplayMode::Snow) {
    Patterns::Snow::reset();
    lastSnow = millis();
  } else if (next == DisplayMode::Rain) {
    Patterns::Rain::reset();
    lastRain = millis();
  } else if (next == DisplayMode::Dither) {
    Patterns::Dither::reset();
    lastDither = millis();
  } else if (next == DisplayMode::Snake) {
    Games::Snake::reset();
    lastGame = millis();
  } else if (next == DisplayMode::Pong) {
    Games::Pong::reset();
    lastGame = millis();
  } else if (next == DisplayMode::Tempo) {
    Apps::Tempo::reset();
    lastAppFrame = millis();
  } else if (next == DisplayMode::Pomodoro) {
    Apps::Pomodoro::reset();
    lastAppFrame = millis();
  } else if (next == DisplayMode::Stopwatch) {
    Apps::Stopwatch::reset();
    lastAppFrame = millis();
  } else if (next == DisplayMode::Countdown) {
    Apps::Countdown::reset();
    lastAppFrame = millis();
  } else if (next == DisplayMode::Sky) {
    Weather::Data current = Weather::snapshot();
    if (!current.valid || !Apps::Sky::parse(Weather::condition(current.code)))
      Apps::Sky::set(Apps::Sky::Condition::Sun);
    lastAppFrame = millis();
  } else if (next == DisplayMode::Clock) {
    lastClockMinute = -1;
  } else if (next == DisplayMode::Seconds || next == DisplayMode::Calendar) {
    lastAuxSecond = -1;
  } else {
    lastDateDay = -1;
  }
  drawCurrent();
  rememberMode();
  if (changed) {
    emitEvent("mode", modeName());
    if (mqttConnected && mqttClient)
      esp_mqtt_client_publish(mqttClient, mqttTopicMode.c_str(), modeName(), 0, 1, 1);
  }
}

bool parseMode(const char *name, DisplayMode &result) {
  if (strcmp(name, "clock") == 0) result = DisplayMode::Clock;
  else if (strcmp(name, "date") == 0) result = DisplayMode::Date;
  else if (strcmp(name, "seconds") == 0) result = DisplayMode::Seconds;
  else if (strcmp(name, "calendar") == 0) result = DisplayMode::Calendar;
  else if (strcmp(name, "life") == 0) result = DisplayMode::Life;
  else if (strcmp(name, "snow") == 0) result = DisplayMode::Snow;
  else if (strcmp(name, "rain") == 0) result = DisplayMode::Rain;
  else if (strcmp(name, "dither") == 0) result = DisplayMode::Dither;
  else if (strcmp(name, "snake") == 0) result = DisplayMode::Snake;
  else if (strcmp(name, "pong") == 0) result = DisplayMode::Pong;
  else if (strcmp(name, "tempo") == 0) result = DisplayMode::Tempo;
  else if (strcmp(name, "pomodoro") == 0) result = DisplayMode::Pomodoro;
  else if (strcmp(name, "stopwatch") == 0) result = DisplayMode::Stopwatch;
  else if (strcmp(name, "countdown") == 0) result = DisplayMode::Countdown;
  else if (strcmp(name, "sky") == 0) result = DisplayMode::Sky;
  else if (strcmp(name, "calibrate") == 0) result = DisplayMode::Calibrate;
  else if (strcmp(name, "app1") == 0) result = DisplayMode::App1;
  else if (strcmp(name, "app2") == 0) result = DisplayMode::App2;
  else if (strcmp(name, "app3") == 0) result = DisplayMode::App3;
  else if (strcmp(name, "app4") == 0) result = DisplayMode::App4;
  else return false;
  return true;
}

bool selectMode(const char *name) {
  DisplayMode selected;
  if (!parseMode(name, selected)) return false;
  setMode(selected);
  return true;
}

bool selectFont(const char *name) {
  ClockFaces::Font next;
  if (!ClockFaces::parseFont(name, next)) return false;
  clockFont = next;
  settings.putUChar("font", uint8_t(clockFont));
  clockTransitionActive = false;
  if (stage == Stage::Idle) drawCurrent();
  return true;
}

bool selectEffect(const char *name) {
  ClockFaces::Effect next;
  if (!ClockFaces::parseEffect(name, next)) return false;
  clockEffect = next;
  settings.putUChar("effect", uint8_t(clockEffect));
  clockTransitionActive = false;
  if (stage == Stage::Idle && mode == DisplayMode::Clock) drawClock();
  return true;
}

void cycleFont(int direction = 1) {
  clockFont = ClockFaces::Font((uint8_t(clockFont) + (direction > 0 ? 1 : ClockFaces::FONT_COUNT - 1)) % ClockFaces::FONT_COUNT);
  settings.putUChar("font", uint8_t(clockFont));
  setMode(DisplayMode::Clock);
}

void cycleEffect() {
  clockEffect = ClockFaces::Effect((uint8_t(clockEffect) + 1) % 4);
  settings.putUChar("effect", uint8_t(clockEffect));
  setMode(DisplayMode::Clock);
  previewClockTransition();
}

bool webUnlocked() {
  return webUnlockedUntil && int32_t(webUnlockedUntil - millis()) > 0;
}

bool nearMv(uint32_t value, uint32_t center) {
  return value >= center - 130 && value <= center + 130;
}

PhysicalKey decodeButton(bool top, uint32_t mv) {
  if (mv <= 150) return top ? PhysicalKey::Snooze : PhysicalKey::Set;
  if (nearMv(mv, 1648)) return top ? PhysicalKey::Bell : PhysicalKey::Alarm;
  if (nearMv(mv, top ? 2190 : 2172)) return top ? PhysicalKey::Brightness : PhysicalKey::Up;
  if (nearMv(mv, top ? 2470 : 2437)) return top ? PhysicalKey::Mode : PhysicalKey::Down;
  return PhysicalKey::None;
}

const char *keyName(PhysicalKey key) {
  switch (key) {
    case PhysicalKey::Snooze: return "snooze";
    case PhysicalKey::Brightness: return "brightness";
    case PhysicalKey::Mode: return "mode";
    case PhysicalKey::Bell: return "bell";
    case PhysicalKey::Up: return "up";
    case PhysicalKey::Down: return "down";
    case PhysicalKey::Set: return "set";
    case PhysicalKey::Alarm: return "alarm";
    default: return "none";
  }
}

const char *calibrationName(PhysicalKey key) {
  switch (key) {
    case PhysicalKey::Snooze: return "SNOOZ";
    case PhysicalKey::Brightness: return "BRITE";
    case PhysicalKey::Mode: return "MODE";
    case PhysicalKey::Bell: return "BELL";
    case PhysicalKey::Up: return "UP";
    case PhysicalKey::Down: return "DOWN";
    case PhysicalKey::Set: return "SET";
    case PhysicalKey::Alarm: return "ALARM";
    default: return "PRESS";
  }
}

PhysicalKey keyFromName(const String &name) {
  for (uint8_t value = 1; value <= 8; ++value) {
    PhysicalKey key = PhysicalKey(value);
    if (name == keyName(key)) return key;
  }
  return PhysicalKey::None;
}

void nextDisplayMode() {
  DisplayMode next = mode == DisplayMode::Clock ? DisplayMode::Date :
                     mode == DisplayMode::Date ? DisplayMode::Life :
                     mode == DisplayMode::Life ? DisplayMode::Snow :
                     mode == DisplayMode::Snow ? DisplayMode::Rain :
                     mode == DisplayMode::Rain ? DisplayMode::Dither : DisplayMode::Clock;
  setMode(next);
}

void nextBrightness() {
  brightness = brightness == 7 ? 5 : brightness == 5 ? 3 : brightness == 3 ? 1 : 7;
  settings.putUChar("brightness", brightness);
  BasicDisplay::show(frame, brightness);
}

// Calibration: show the key as soon as it is pressed; an unrecognised ladder
// voltage is shown in millivolts so the thresholds can be adjusted.
void showCalibration(PhysicalKey key, uint32_t mv) {
  calibrationMv = mv;
  if (key == PhysicalKey::None)
    snprintf(calibrationLabel, sizeof calibrationLabel, "%lu", static_cast<unsigned long>(mv > 9999 ? 9999 : mv));
  else
    snprintf(calibrationLabel, sizeof calibrationLabel, "%s", calibrationName(key));
  drawCurrent();
}

// ---- Alarms ---------------------------------------------------------------

void saveAlarms() {
  settings.putBytes("alarms", &Alarm::store, sizeof Alarm::store);
}

void loadAlarms() {
  Alarm::Store loaded;
  if (settings.getBytesLength("alarms") == sizeof loaded &&
      settings.getBytes("alarms", &loaded, sizeof loaded) == sizeof loaded &&
      loaded.version == Alarm::VERSION)
    Alarm::store = loaded;
}

void startRinging(int8_t index, bool test) {
  Alarm::ringing = index;
  Alarm::testing = test;
  Alarm::snoozed = -1;
  Alarm::ringStartedMs = millis();
  lastAlarmFrame = 0;
  stage = Stage::Idle;
  Buzzer::start(Alarm::store.entries[index].sound);
  emitEvent("alarm", test ? "test" : "ring");
  Serial.printf("alarm ring %d%s\n", index, test ? " (test)" : "");
}

void stopRinging(const char *event) {
  if (Alarm::ringing < 0) return;
  Alarm::ringing = -1;
  Alarm::testing = false;
  Buzzer::stop();
  emitEvent("alarm", event);
  lastClockMinute = -1;
  drawCurrent();
}

void stopAlarm() {
  Alarm::snoozed = -1;
  stopRinging("stop");
}

void snoozeAlarm() {
  int8_t index = Alarm::ringing;
  if (index < 0 || Alarm::testing) { stopAlarm(); return; }
  Alarm::snoozed = index;
  Alarm::snoozeUntil = time(nullptr) + 60L * Alarm::store.entries[index].snoozeMin;
  stopRinging("snooze");
}

// Draws the ringing alarm: the current time with the entry's effect.
void drawAlarm() {
  const Alarm::Entry &entry = Alarm::store.entries[Alarm::ringing];
  uint32_t phase = millis() - Alarm::ringStartedMs;
  char text[6];
  formatClock(text);
  ClockFaces::draw(frame, text, clockFont);
  uint8_t level = brightness;
  switch (Alarm::Effect(entry.effect)) {
    case Alarm::Effect::Flash:
      if ((phase / 400) % 2) frame.clear();
      break;
    case Alarm::Effect::Invert:
      if ((phase / 400) % 2)
        for (int y = 0; y < IkeaMatrix::HEIGHT; ++y)
          for (int x = 0; x < IkeaMatrix::WIDTH; ++x)
            frame.drawPixel(x, y, !ClockFaces::get(frame, x, y));
      break;
    case Alarm::Effect::Pulse: {
      uint32_t step = (phase / 90) % 14;
      level = uint8_t(step < 7 ? step + 1 : 14 - step);
      break;
    }
    default:
      break;
  }
  BasicDisplay::show(frame, level);
}

// "SET" blinks while a browser waits for approval, then "OK". Returns true
// while it owns the display.
bool tickPairPrompt() {
  bool ok = pairOkUntil && int32_t(pairOkUntil - millis()) > 0;
  bool prompt = pairPromptActive();
  if (!ok && !prompt) {
    pairOkUntil = 0;
    if (pairShown) { pairShown = false; lastClockMinute = -1; drawCurrent(); }
    return false;
  }
  pairShown = true;
  if (ok) PixelText::draw(frame, "OK");
  else if ((millis() / 500) % 2 == 0) PixelText::draw(frame, "SET");
  else frame.clear();
  BasicDisplay::show(frame, brightness);
  return true;
}

// Called from loop(). Returns true while an alarm owns the display.
bool tickAlarm() {
  if (timeValid()) {
    time_t now = time(nullptr);
    long minute = long(now / 60);
    if (minute != alarmLastMinute) {
      alarmLastMinute = minute;
      struct tm local;
      localtime_r(&now, &local);
      for (uint8_t i = 0; i < Alarm::COUNT && Alarm::ringing < 0; ++i) {
        Alarm::Entry &entry = Alarm::store.entries[i];
        if (!Alarm::due(entry, local)) continue;
        if (entry.days == 0) { entry.enabled = 0; saveAlarms(); }
        startRinging(int8_t(i), false);
      }
    }
    if (Alarm::ringing < 0 && Alarm::snoozed >= 0 && now >= Alarm::snoozeUntil)
      startRinging(Alarm::snoozed, false);
  }
  if (Alarm::ringing < 0) return false;
  const Alarm::Entry &entry = Alarm::store.entries[Alarm::ringing];
  uint32_t limit = Alarm::testing ? 10000UL : 60000UL * entry.ringMin;
  if (millis() - Alarm::ringStartedMs >= limit) {
    Alarm::snoozed = -1;
    stopRinging("timeout");
    return false;
  }
  Buzzer::tick();
  if (millis() - lastAlarmFrame >= 50) {
    lastAlarmFrame = millis();
    drawAlarm();
  }
  return true;
}

// Text commands from MQTT and serial:
//   stop | snooze | test N | on N | off N | list
//   set N HH:MM [days] [effect] [sound] [snooze-min] [ring-min]
// days: once, daily, weekdays, weekends or seven characters from Sunday, e.g. -MTWTF-.
String alarmCommand(const String &line) {
  char buffer[96];
  line.substring(0, sizeof buffer - 1).toCharArray(buffer, sizeof buffer);
  char *words[9];
  int count = 0;
  for (char *word = strtok(buffer, " \t"); word && count < 9; word = strtok(nullptr, " \t"))
    words[count++] = word;
  if (!count) return "error";
  String verb = words[0];
  if (verb == "stop") { stopAlarm(); return "ok"; }
  if (verb == "snooze") { snoozeAlarm(); return "ok"; }
  if (verb == "list") {
    String out;
    for (uint8_t i = 0; i < Alarm::COUNT; ++i) { if (i) out += "\n"; out += Alarm::describe(i); }
    return out;
  }
  if (count < 2) return "error";
  char *end = nullptr;
  long index = strtol(words[1], &end, 10);
  if (end == words[1] || *end || index < 0 || index >= Alarm::COUNT) return "error: index";
  Alarm::Entry &entry = Alarm::store.entries[index];
  if (verb == "test") { startRinging(int8_t(index), true); return "ok"; }
  if (verb == "on" || verb == "off") {
    entry.enabled = verb == "on";
    saveAlarms();
    return Alarm::describe(uint8_t(index));
  }
  if (verb != "set" || count < 3) return "error";
  Alarm::Entry next = entry;
  if (!Alarm::parseTime(words[2], next.hour, next.minute)) return "error: time";
  if (count > 3 && !Alarm::parseDays(words[3], next.days)) return "error: days";
  if (count > 4 && !Alarm::parseEffect(words[4], next.effect)) return "error: effect";
  if (count > 5 && !Alarm::parseSound(words[5], next.sound)) return "error: sound";
  if (count > 6) {
    long v = strtol(words[6], &end, 10);
    if (*end || v < 1 || v > 30) return "error: snooze";
    next.snoozeMin = uint8_t(v);
  }
  if (count > 7) {
    long v = strtol(words[7], &end, 10);
    if (*end || v < 1 || v > 60) return "error: ring";
    next.ringMin = uint8_t(v);
  }
  next.enabled = 1;
  entry = next;
  saveAlarms();
  return Alarm::describe(uint8_t(index));
}

String alarmStateJson() {
  String result = "{\"ringing\":" + String(Alarm::ringing);
  result += ",\"testing\":";
  result += Alarm::testing ? "true" : "false";
  result += ",\"snoozed\":" + String(Alarm::snoozed);
  long left = Alarm::snoozed >= 0 ? long(Alarm::snoozeUntil - time(nullptr)) : 0;
  result += ",\"snooze_s\":" + String(left > 0 ? left : 0);
  result += ",\"buzzer\":";
  result += Buzzer::AVAILABLE ? "true" : "false";
  result += "}";
  return result;
}

void buttonAction(PhysicalKey key) {
  if (key == PhysicalKey::None) return;
  emitEvent("key", keyName(key));
  if (Alarm::ringing >= 0) {
    if (key == PhysicalKey::Snooze) snoozeAlarm();
    else stopAlarm();
    return;
  }
  if (key == PhysicalKey::Set && pairPromptActive()) {
    pairPromptUntil = 0;
    pairApprovedUntil = millis() + 30000;
    pairOkUntil = millis() + 1500;
    webUnlockedUntil = millis() + 60000;
    return;
  }
  if (mode == DisplayMode::Calibrate) {
    snprintf(calibrationLabel, sizeof calibrationLabel, "%s", calibrationName(key));
    drawCurrent();
    if (key == PhysicalKey::Set) webUnlockedUntil = millis() + 60000;
    return;
  }
  if (key == PhysicalKey::Set) {
    webUnlockedUntil = millis() + 60000;
  }
  const String &assigned = buttonModes[uint8_t(key)];
  if (assigned.length() && selectMode(assigned.c_str())) {
    return;
  }
  if (key == PhysicalKey::Set) return;
  if (key == PhysicalKey::Up) { cycleFont(1); return; }
  if (key == PhysicalKey::Down) { cycleFont(-1); return; }
  if (mode == DisplayMode::Snake) {
    if (key == PhysicalKey::Snooze) Games::Snake::control("up");
    else if (key == PhysicalKey::Brightness) Games::Snake::control("left");
    else if (key == PhysicalKey::Mode) Games::Snake::control("down");
    else if (key == PhysicalKey::Bell) Games::Snake::control("right");
    else if (key == PhysicalKey::Alarm) Games::Snake::reset();
    drawCurrent(); return;
  }
  if (mode == DisplayMode::Pong) {
    if (key == PhysicalKey::Snooze) Games::Pong::control("up");
    else if (key == PhysicalKey::Brightness) Games::Pong::control("down");
    else if (key == PhysicalKey::Mode) Games::Pong::toggle();
    else if (key == PhysicalKey::Bell) Games::Pong::reset();
    drawCurrent(); return;
  }
  if (mode == DisplayMode::Tempo) {
    if (key == PhysicalKey::Snooze) Apps::Tempo::tap(millis());
    else if (key == PhysicalKey::Brightness) Apps::Tempo::nextMeter();
    else if (key == PhysicalKey::Bell) Apps::Tempo::reset();
    else if (key == PhysicalKey::Mode) { setMode(DisplayMode::Clock); return; }
    drawCurrent(); return;
  }
  if (mode == DisplayMode::Pomodoro) {
    if (key == PhysicalKey::Snooze) Apps::Pomodoro::toggle();
    else if (key == PhysicalKey::Brightness) Apps::Pomodoro::reset();
    else if (key == PhysicalKey::Bell) Apps::Pomodoro::skip();
    else if (key == PhysicalKey::Mode) { setMode(DisplayMode::Clock); return; }
    drawCurrent(); return;
  }
  if (mode == DisplayMode::Stopwatch) {
    if (key == PhysicalKey::Snooze) Apps::Stopwatch::toggle();
    else if (key == PhysicalKey::Brightness) Apps::Stopwatch::reset();
    else if (key == PhysicalKey::Bell) Apps::Stopwatch::lap();
    else if (key == PhysicalKey::Mode) { setMode(DisplayMode::Clock); return; }
    drawCurrent(); return;
  }
  if (mode == DisplayMode::Countdown) {
    if (key == PhysicalKey::Snooze) Apps::Countdown::toggle();
    else if (key == PhysicalKey::Brightness) Apps::Countdown::reset();
    else if (key == PhysicalKey::Bell) Apps::Countdown::configure(60);
    else if (key == PhysicalKey::Mode) { setMode(DisplayMode::Clock); return; }
    drawCurrent(); return;
  }
  if (mode == DisplayMode::Sky) {
    if (key == PhysicalKey::Snooze) Apps::Sky::set(Apps::Sky::Condition::Sun);
    else if (key == PhysicalKey::Brightness) Apps::Sky::set(Apps::Sky::Condition::Cloud);
    else if (key == PhysicalKey::Mode) Apps::Sky::set(Apps::Sky::Condition::Rain);
    else if (key == PhysicalKey::Bell) Apps::Sky::set(Apps::Sky::Condition::Snow);
    drawCurrent(); return;
  }
  switch (key) {
    case PhysicalKey::Snooze: setMode(DisplayMode::Clock); break;
    case PhysicalKey::Brightness: nextBrightness(); break;
    case PhysicalKey::Mode: nextDisplayMode(); break;
    case PhysicalKey::Bell: cycleEffect(); break;
    case PhysicalKey::Up: cycleFont(1); break;
    case PhysicalKey::Down: cycleFont(-1); break;
    case PhysicalKey::Set: break;
    case PhysicalKey::Alarm: setMode(DisplayMode::Calibrate); break;
    default: break;
  }
}

bool topicIs(esp_mqtt_event_handle_t event, const char *topic) {
  size_t length = strlen(topic);
  return event->topic && event->topic_len == int(length) &&
         memcmp(event->topic, topic, length) == 0;
}

esp_err_t mqttEvent(esp_mqtt_event_handle_t event) {
  switch (event->event_id) {
    case MQTT_EVENT_CONNECTED:
      mqttConnected = true;
      esp_mqtt_client_subscribe(event->client, (mqttTopicCmd + "#").c_str(), 1);
      if (esp_mqtt_client_publish(event->client, mqttTopicStatus.c_str(), "online", 0, 1, 1) >= 0)
        lastStatusPublish = millis();
      else
        ++mqttErrors;
      break;
    case MQTT_EVENT_DISCONNECTED:
      mqttConnected = false;
      break;
    case MQTT_EVENT_ERROR:
      ++mqttErrors;
      break;
    case MQTT_EVENT_DATA: {
      // <prefix>/cmd/<name>; handled in loop() so the display is touched on one task.
      if (!mqttCommands || event->current_data_offset != 0 ||
          event->data_len != event->total_data_len) break;
      const int prefixLength = mqttTopicCmd.length();
      const int nameLength = event->topic_len - prefixLength;
      MqttCommand command{};
      if (!event->topic || nameLength <= 0 || nameLength >= int(sizeof command.name) ||
          memcmp(event->topic, mqttTopicCmd.c_str(), prefixLength) != 0 ||
          event->data_len >= int(sizeof command.text)) break;
      memcpy(command.name, event->topic + prefixLength, nameLength);
      memcpy(command.text, event->data, event->data_len);
      command.length = event->data_len;
      xQueueSend(mqttCommands, &command, 0);
      break;
    }
    default:
      break;
  }
  return ESP_OK;
}

void stopMqtt() {
  if (!mqttClient) return;
  esp_mqtt_client_stop(mqttClient);
  esp_mqtt_client_destroy(mqttClient);
  mqttClient = nullptr;
  mqttConnected = false;
}

void loadMqttConfig() {
  mqttUri = settings.getString("mqtt_uri", MQTT_URI);
  mqttUser = settings.getString("mqtt_user", MQTT_USERNAME);
  mqttPass = settings.getString("mqtt_pass", MQTT_PASSWORD);
  mqttPrefix = settings.getString("mqtt_prefix", MQTT_TOPIC_PREFIX);
  if (mqttPrefix.isEmpty()) mqttPrefix = "kortlinje";
  mqttTopicStatus = mqttPrefix + "/status";
  mqttTopicEvent = mqttPrefix + "/event";
  mqttTopicMode = mqttPrefix + "/mode";
  mqttTopicCmd = mqttPrefix + "/cmd/";
}

void startMqtt() {
  if (mqttUri.isEmpty() || mqttClient || WiFi.status() != WL_CONNECTED || !timeValid()) return;
  esp_mqtt_client_config_t config{};
  config.uri = mqttUri.c_str();
  config.username = mqttUser.c_str();
  config.password = mqttPass.c_str();
  config.client_id = MQTT_CLIENT_ID;
  config.crt_bundle_attach = esp_crt_bundle_attach;
  config.lwt_topic = mqttTopicStatus.c_str();
  config.lwt_msg = "offline";
  config.lwt_qos = 1;
  config.lwt_retain = 1;
  config.keepalive = 30;
  config.buffer_size = 1024;
  config.event_handle = mqttEvent;
  mqttClient = esp_mqtt_client_init(&config);
  if (mqttClient && esp_mqtt_client_start(mqttClient) == ESP_OK) {
    Serial.println("MQTT started");
  } else {
    if (mqttClient) esp_mqtt_client_destroy(mqttClient);
    mqttClient = nullptr;
    ++mqttErrors;
  }
}

void emitEvent(const char *type, const char *value) {
  Event &e = events[eventSeq % 16];
  e.seq = ++eventSeq;
  strlcpy(e.type, type, sizeof e.type);
  strlcpy(e.value, value, sizeof e.value);
  char json[96];
  snprintf(json, sizeof json, "{\"seq\":%lu,\"type\":\"%s\",\"value\":\"%s\"}",
           (unsigned long)e.seq, e.type, e.value);
  if (mqttConnected && mqttClient)
    esp_mqtt_client_publish(mqttClient, mqttTopicEvent.c_str(), json, 0, 1, 0);
  Webhook::post(json);
}

String webSettingsJson() {
  char clockText[6];
  char dateText[6];
  formatClock(clockText);
  formatDate(dateText);
  String result = "{\"version\":\"1.28\",\"clock\":\"";
  result += clockText;
  result += "\",\"date\":\"";
  result += dateText;
  result += "\",\"mode\":\"";
  result += modeName();
  result += "\",\"font\":\"";
  result += ClockFaces::name(clockFont);
  result += "\",\"effect\":\"";
  result += ClockFaces::name(clockEffect);
  result += "\",\"brightness\":" + String(brightness);
  result += ",\"invert\":";
  result += IkeaMatrix::invertPixels ? "true" : "false";
  result += ",\"unlocked\":";
  result += webUnlocked() ? "true" : "false";
  result += ",\"pairing\":\"";
  result += pairPromptActive() ? "prompt" : (pairApprovedUntil && int32_t(pairApprovedUntil - millis()) > 0) ? "approved" : "idle";
  result += "\"";
  result += ",\"remaining_s\":" + String(webUnlocked() ? (webUnlockedUntil - millis() + 999) / 1000 : 0);
  result += ",\"button_map\":{";
  for (uint8_t value = 1; value <= 8; ++value) {
    if (value > 1) result += ",";
    PhysicalKey key = PhysicalKey(value);
    result += "\"";
    result += keyName(key);
    result += "\":\"";
    result += (buttonModes[value].isEmpty() ? String("default") : buttonModes[value]);
    result += "\"";
  }
  result += "},\"weather_lat\":\"" + weatherLat +
            "\",\"weather_lon\":\"" + weatherLon +
            "\",\"token\":\"" + webToken + "\"}";
  return result;
}

String jsonEscape(const String &value) {
  String out;
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (c == '"' || c == '\\') out += '\\';
    if (uint8_t(c) >= 0x20) out += c;
  }
  return out;
}

// MQTT and webhook settings, for a paired browser only. The password is never sent back.
String integrationsJson() {
  String result = "{\"mqtt\":{\"uri\":\"" + jsonEscape(mqttUri) + "\",\"user\":\"" + jsonEscape(mqttUser) +
                  "\",\"prefix\":\"" + jsonEscape(mqttPrefix) + "\",\"pass_set\":" +
                  (mqttPass.isEmpty() ? "false" : "true") + ",\"connected\":" +
                  (mqttConnected ? "true" : "false") + ",\"errors\":" + String(mqttErrors) +
                  "},\"webhook\":{\"url\":\"" + jsonEscape(Webhook::url) + "\",\"sent\":" +
                  String(Webhook::sent) + ",\"failed\":" + String(Webhook::failed) +
                  ",\"last_status\":" + String(Webhook::lastStatus) + "}}";
  return result;
}

bool validUrl(const String &url, const char *a, const char *b) {
  return url.isEmpty() || ((url.startsWith(a) || url.startsWith(b)) && url.length() <= 160 && url.indexOf(' ') < 0);
}

String weatherJson() {
  Weather::Data w = Weather::snapshot();
  String result = "{\"configured\":";
  result += (!weatherLat.isEmpty() && !weatherLon.isEmpty()) ? "true" : "false";
  result += ",\"busy\":";
  result += Weather::busy ? "true" : "false";
  result += ",\"valid\":";
  result += w.valid ? "true" : "false";
  if (w.valid) {
    result += ",\"temp\":" + String(w.temp, 1);
    result += ",\"max\":" + String(w.tmax, 1);
    result += ",\"min\":" + String(w.tmin, 1);
    result += ",\"humidity\":" + String(w.humidity);
    result += ",\"code\":" + String(w.code);
    result += ",\"condition\":\"";
    result += Weather::condition(w.code);
    result += "\",\"age_s\":" + String((millis() - w.fetchedAt) / 1000);
  }
  result += ",\"error\":\"";
  result += w.error;
  result += "\"}";
  return result;
}

void requestWeather() {
  nextWeatherFetch = millis();
}

// Called from loop(): start scheduled fetches and apply finished ones.
void pollWeather(bool connected) {
  if (Weather::finished) {
    Weather::finished = false;
    Weather::Data w = Weather::snapshot();
    nextWeatherFetch = millis() + (w.error[0] ? WEATHER_RETRY_MS : WEATHER_INTERVAL_MS);
    if (w.valid) {
      snprintf(Apps::Sky::reading, sizeof Apps::Sky::reading, "%dC", int(lroundf(w.temp)));
      if (mode == DisplayMode::Sky) Apps::Sky::parse(Weather::condition(w.code));
    }
    Serial.printf("weather status=%d error=%s temp=%.1f code=%d\n", w.httpStatus,
                  w.error[0] ? w.error : "-", w.temp, w.code);
  }
  if (!connected || Weather::busy || weatherLat.isEmpty() || weatherLon.isEmpty()) return;
  if (int32_t(millis() - nextWeatherFetch) < 0) return;
  if (Weather::start(weatherLat, weatherLon))
    nextWeatherFetch = millis() + WEATHER_INTERVAL_MS;
  else
    nextWeatherFetch = millis() + WEATHER_RETRY_MS;
}

bool parseCoordinate(const String &text, float limit, String &normalised) {
  if (text.isEmpty() || text.length() > 16) return false;
  char *end = nullptr;
  float value = strtof(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' || !isfinite(value) ||
      value < -limit || value > limit) return false;
  normalised = String(value, 5);
  return true;
}

// Empty lat and lon clear the location. Used by the web UI and serial.
bool setWeatherLocation(const String &lat, const String &lon) {
  String nextLat, nextLon;
  if (!(lat.isEmpty() && lon.isEmpty()) &&
      (!parseCoordinate(lat, 90.0f, nextLat) || !parseCoordinate(lon, 180.0f, nextLon)))
    return false;
  weatherLat = nextLat;
  weatherLon = nextLon;
  settings.putString("weather_lat", weatherLat);
  settings.putString("weather_lon", weatherLon);
  if (weatherLat.isEmpty()) {
    Weather::clear();
    Apps::Sky::reading[0] = '\0';
  } else {
    requestWeather();
  }
  return true;
}

bool keyPaired(const String &key) {
  if (key.length() != 32) return false;
  int from = 0;
  while (from < int(pairKeys.length())) {
    int comma = pairKeys.indexOf(',', from);
    if (comma < 0) comma = pairKeys.length();
    if (pairKeys.substring(from, comma) == key) return true;
    from = comma + 1;
  }
  return false;
}

String addPairKey() {
  char key[33];
  snprintf(key, sizeof key, "%08lx%08lx%08lx%08lx", (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random());
  // Keep the three most recent keys plus the new one.
  String kept;
  int count = 0;
  for (int end = pairKeys.length(); end > 0 && count < 3;) {
    int start = pairKeys.lastIndexOf(',', end - 1) + 1;
    String one = pairKeys.substring(start, end);
    if (one.length() == 32) { kept = kept.length() ? one + "," + kept : one; ++count; }
    end = start - 1;
  }
  pairKeys = kept.length() ? kept + "," + key : String(key);
  settings.putString("pair_keys", pairKeys);
  return String(key);
}

bool permitWebChange() {
  if (keyPaired(web.arg("key"))) return true;
  if (!webUnlocked() || web.arg("token") != webToken) {
    web.send(423, "application/json", "{\"error\":\"press SET on the clock\"}");
    return false;
  }
  return true;
}

// Scripts authenticate with the API key (header X-Api-Key or arg apikey);
// a paired browser may use its pairing key instead.
bool permitApi() {
  String given = web.header("X-Api-Key");
  if (given.isEmpty()) given = web.arg("apikey");
  if ((given.length() == 32 && given == apiKey) || keyPaired(web.arg("key"))) return true;
  web.send(401, "application/json", "{\"error\":\"api key\"}");
  return false;
}

bool permitWebPreview() {
  if (webToken.isEmpty() || web.arg("token") != webToken) {
    web.send(403, "application/json", "{\"error\":\"reload the page\"}");
    return false;
  }
  return true;
}

void startWebStatus() {
  if (webStarted || WiFi.status() != WL_CONNECTED) return;
  web.on("/status", HTTP_GET, []() {
    char clockText[6];
    char dateText[6];
    formatClock(clockText);
    formatDate(dateText);
    String result = "{\"version\":\"1.28\",\"clock\":\"";
    result += clockText;
    result += "\",\"date\":\"";
    result += dateText;
    result += "\",\"mode\":\"";
    result += modeName();
    result += "\",\"calibration_label\":\"";
    result += calibrationLabel;
    result += "\",\"font\":\"";
    result += ClockFaces::name(clockFont);
    result += "\",\"effect\":\"";
    result += ClockFaces::name(clockEffect);
    result += "\",\"brightness\":" + String(brightness);
    result += ",\"invert\":";
    result += IkeaMatrix::invertPixels ? "true" : "false";
    result += ",\"web_unlocked\":";
    result += webUnlocked() ? "true" : "false";
    result += ",\"wifi\":";
    result += WiFi.status() == WL_CONNECTED ? "true" : "false";
    result += ",\"time\":";
    result += timeValid() ? "true" : "false";
    result += ",\"mqtt\":";
    result += mqttConnected ? "true" : "false";
    result += ",\"mqtt_errors\":" + String(mqttErrors);
    result += ",\"rssi\":" + String(WiFi.RSSI());
    result += ",\"show\":" + String(unsigned(stage));
    result += ",\"life_generation\":" + String(lifeGeneration);
    result += ",\"snake_score\":" + String(Games::Snake::length - 4);
    result += ",\"snake_over\":";
    result += Games::Snake::over ? "true" : "false";
    result += ",\"pong_player\":" + String(Games::Pong::playerScore);
    result += ",\"pong_cpu\":" + String(Games::Pong::cpuScore);
    result += ",\"pong_paddle\":" + String(Games::Pong::player);
    result += ",\"pong_paused\":";
    result += Games::Pong::paused ? "true" : "false";
    result += ",\"tempo_bpm\":" + String(Apps::Tempo::bpm);
    result += ",\"tempo_taps\":" + String(Apps::Tempo::count + (Apps::Tempo::lastTap ? 1 : 0));
    result += ",\"tempo_meter\":" + String(Apps::Tempo::meter);
    result += ",\"pomodoro_remaining_s\":" + String((Apps::Pomodoro::remainingMs + 999) / 1000);
    result += ",\"pomodoro_work\":";
    result += Apps::Pomodoro::work ? "true" : "false";
    result += ",\"pomodoro_running\":";
    result += Apps::Pomodoro::running ? "true" : "false";
    result += ",\"pomodoro_cycles\":" + String(Apps::Pomodoro::cycles);
    result += ",\"stopwatch_ms\":" + String(Apps::Stopwatch::elapsedMs);
    result += ",\"stopwatch_running\":";
    result += Apps::Stopwatch::running ? "true" : "false";
    result += ",\"countdown_remaining_s\":" + String((Apps::Countdown::remainingMs + 999) / 1000);
    result += ",\"countdown_preset_s\":" + String(Apps::Countdown::presetSeconds);
    result += ",\"countdown_running\":";
    result += Apps::Countdown::running ? "true" : "false";
    result += ",\"countdown_finished\":";
    result += Apps::Countdown::finished ? "true" : "false";
    result += ",\"sky_condition\":\"";
    result += Apps::Sky::name();
    result += "\",\"calibration_mv\":" + String(calibrationMv);
    result += ",\"weather\":" + weatherJson();
    result += ",\"alarm\":" + alarmStateJson();
    result += ",\"room\":" + Climate::json();
    result += "}";
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", result);
  });
  web.on("/buttons", HTTP_GET, []() {
    String result = "{\"back_mv\":" + String(lastBackMv);
    result += ",\"top_mv\":" + String(lastTopMv);
    result += ",\"back_last_press_mv\":" + String(backPressedMv);
    result += ",\"top_last_press_mv\":" + String(topPressedMv);
    result += ",\"back_count\":" + String(backPressCount);
    result += ",\"top_count\":" + String(topPressCount);
    result += ",\"back_held\":";
    result += backHeld ? "true" : "false";
    result += ",\"top_held\":";
    result += topHeld ? "true" : "false";
    result += ",\"back_key\":\"";
    result += keyName(activeBackKey);
    result += "\",\"top_key\":\"";
    result += keyName(activeTopKey);
    result += "\"";
    result += "}";
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", result);
  });
  web.on("/", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("X-Frame-Options", "DENY");
    web.send_P(200, "text/html; charset=utf-8", KORTLINJE_WEB_UI);
  });
  web.on("/api/settings", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", webSettingsJson());
  });
  web.on("/api/button-map", HTTP_POST, []() {
    if (!permitWebChange()) return;
    PhysicalKey key = keyFromName(web.arg("key"));
    String target = web.arg("mode");
    DisplayMode parsed;
    if (key == PhysicalKey::None ||
        (target != "default" && !parseMode(target.c_str(), parsed))) {
      web.send(400, "application/json", "{\"error\":\"Invalid button assignment\"}");
      return;
    }
    const uint8_t index = uint8_t(key);
    buttonModes[index] = target == "default" ? "" : target;
    String settingKey = "btn" + String(index);
    settings.putString(settingKey.c_str(), buttonModes[index]);
    web.send(200, "application/json", webSettingsJson());
  });
  web.on("/api/weather-config", HTTP_POST, []() {
    if (!permitWebChange()) return;
    if (!setWeatherLocation(web.arg("lat"), web.arg("lon"))) {
      web.send(400, "application/json", "{\"error\":\"Invalid coordinates\"}");
      return;
    }
    web.send(200, "application/json", webSettingsJson());
  });
  web.on("/api/pair-request", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    String nonce = web.arg("nonce");
    if (nonce.length() < 8 || nonce.length() > 40) {
      web.send(400, "application/json", "{\"error\":\"nonce\"}");
      return;
    }
    pairNonce = nonce;
    pairApprovedUntil = 0;
    pairPromptUntil = millis() + 60000;
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/pair", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    bool approved = pairApprovedUntil && int32_t(pairApprovedUntil - millis()) > 0;
    if (!approved || pairNonce.isEmpty() || web.arg("nonce") != pairNonce) {
      web.send(409, "application/json", pairPromptActive() ? "{\"pending\":true}" : "{\"pending\":false}");
      return;
    }
    pairApprovedUntil = 0;
    pairNonce = "";
    web.send(200, "application/json", "{\"key\":\"" + addPairKey() + "\"}");
  });
  web.on("/api/paired", HTTP_POST, []() {
    web.send(200, "application/json", keyPaired(web.arg("key")) ? "{\"paired\":true}" : "{\"paired\":false}");
  });
  web.on("/api/style", HTTP_POST, []() {
    if (!permitWebChange()) return;
    ClockFaces::Font font = clockFont;
    ClockFaces::Effect effect = clockEffect;
    String b = web.arg("brightness"), inv = web.arg("invert");
    if ((web.hasArg("font") && !ClockFaces::parseFont(web.arg("font").c_str(), font)) ||
        (web.hasArg("effect") && !ClockFaces::parseEffect(web.arg("effect").c_str(), effect)) ||
        (web.hasArg("brightness") && (b.length() != 1 || b[0] < '0' || b[0] > '7')) ||
        (web.hasArg("invert") && inv != "0" && inv != "1")) {
      web.send(400, "application/json", "{\"error\":\"style\"}");
      return;
    }
    if (font != clockFont) { clockFont = font; settings.putUChar("font", uint8_t(clockFont)); }
    if (effect != clockEffect) { clockEffect = effect; settings.putUChar("effect", uint8_t(clockEffect)); }
    if (web.hasArg("brightness") && uint8_t(b[0] - '0') != brightness) {
      brightness = uint8_t(b[0] - '0');
      settings.putUChar("brightness", brightness);
    }
    if (web.hasArg("invert") && (inv == "1") != IkeaMatrix::invertPixels) {
      IkeaMatrix::invertPixels = inv == "1";
      settings.putBool("invert", IkeaMatrix::invertPixels);
    }
    clockTransitionActive = false;
    if (stage == Stage::Idle) drawCurrent();
    web.send(200, "application/json", webSettingsJson());
  });
  web.on("/api/alarms", HTTP_GET, []() {
    String result = "{\"alarms\":[";
    for (uint8_t i = 0; i < Alarm::COUNT; ++i) {
      if (i) result += ",";
      result += Alarm::json(i);
    }
    result += "],\"state\":" + alarmStateJson() + "}";
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", result);
  });
  web.on("/api/alarm", HTTP_POST, []() {
    if (!permitWebChange()) return;
    String index = web.arg("index");
    String reply = alarmCommand("set " + index + " " + web.arg("time") + " " + web.arg("days") +
                                " " + web.arg("effect") + " " + web.arg("sound") + " " +
                                web.arg("snooze") + " " + web.arg("ring"));
    if (!reply.startsWith("error"))
      reply = alarmCommand((web.arg("enabled") == "1" ? "on " : "off ") + index);
    if (reply.startsWith("error")) {
      web.send(400, "application/json", "{\"error\":\"" + reply + "\"}");
      return;
    }
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/alarm-action", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    String action = web.arg("action");
    String reply = action == "test" ? alarmCommand("test " + web.arg("index"))
                 : action == "stop" || action == "snooze" ? alarmCommand(action)
                 : String("error");
    if (reply.startsWith("error")) {
      web.send(400, "application/json", "{\"error\":\"" + reply + "\"}");
      return;
    }
    web.send(200, "application/json", alarmStateJson());
  });
  web.on("/api/weather-refresh", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    requestWeather();
    web.send(200, "application/json", "{\"ok\":true}");
  });
  // Sample "12:34" in every clock font, drawn by the firmware itself, so the
  // web UI's font buttons always match what the LEDs show.
  web.on("/api/fonts", HTTP_GET, []() {
    static const char sample[6] = "12:34";
    String result;
    result.reserve(ClockFaces::FONT_COUNT * 400 + 40);
    result = "{\"text\":\"12:34\",\"fonts\":{";
    for (uint8_t index = 0; index < ClockFaces::FONT_COUNT; ++index) {
      ClockFaces::Font font = ClockFaces::Font(index);
      IkeaMatrix::Frame sampleFrame;
      ClockFaces::draw(sampleFrame, sample, font);
      if (index) result += ",";
      result += "\"";
      result += ClockFaces::name(font);
      result += "\":\"";
      for (int y = 0; y < IkeaMatrix::HEIGHT; ++y)
        for (int x = 0; x < IkeaMatrix::WIDTH; ++x)
          result += ClockFaces::get(sampleFrame, x, y) ? '1' : '0';
      result += "\"";
    }
    result += "}}";
    web.sendHeader("Cache-Control", "max-age=60");
    web.send(200, "application/json", result);
  });
  web.on("/api/frame", HTTP_GET, []() {
    String result;
    result.reserve(410);
    result = "{\"mode\":\"";
    result += modeName();
    result += "\",\"bits\":\"";
    for (int y = 0; y < IkeaMatrix::HEIGHT; ++y)
      for (int x = 0; x < IkeaMatrix::WIDTH; ++x)
        result += char('0' + (ClockFaces::get(frame, x, y) != IkeaMatrix::invertPixels));
    result += "\"}";
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", result);
  });
  web.on("/api/integrations", HTTP_GET, []() {
    if (!keyPaired(web.arg("key"))) { web.send(423, "application/json", "{\"error\":\"pair first\"}"); return; }
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", integrationsJson());
  });
  web.on("/api/integrations", HTTP_POST, []() {
    if (!keyPaired(web.arg("key"))) { web.send(423, "application/json", "{\"error\":\"pair first\"}"); return; }
    if (web.hasArg("webhook")) {
      const String url = web.arg("webhook");
      if (!validUrl(url, "http://", "https://")) { web.send(400, "application/json", "{\"error\":\"webhook url\"}"); return; }
      strlcpy(Webhook::url, url.c_str(), sizeof Webhook::url);
      settings.putString("webhook", url);
    }
    if (web.hasArg("mqtt_uri")) {
      const String uri = web.arg("mqtt_uri");
      if (!validUrl(uri, "mqtt", "ws")) { web.send(400, "application/json", "{\"error\":\"mqtt uri\"}"); return; }
      settings.putString("mqtt_uri", uri);
      settings.putString("mqtt_user", web.arg("mqtt_user"));
      if (web.arg("mqtt_pass").length()) settings.putString("mqtt_pass", web.arg("mqtt_pass"));
      if (web.arg("mqtt_clear_pass") == "1") settings.putString("mqtt_pass", "");
      String prefix = web.arg("mqtt_prefix");
      prefix.trim();
      while (prefix.endsWith("/")) prefix.remove(prefix.length() - 1);
      settings.putString("mqtt_prefix", prefix);
      stopMqtt();
      loadMqttConfig();
    }
    web.send(200, "application/json", integrationsJson());
  });
  web.on("/api/v1/test-event", HTTP_POST, []() {
    if (!permitApi()) return;
    emitEvent("test", "ping");
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/key", HTTP_GET, []() {
    if (!keyPaired(web.arg("key"))) { web.send(423, "application/json", "{\"error\":\"pair first\"}"); return; }
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", "{\"api_key\":\"" + apiKey + "\"}");
  });
  web.on("/api/key", HTTP_POST, []() {
    if (!keyPaired(web.arg("key"))) { web.send(423, "application/json", "{\"error\":\"pair first\"}"); return; }
    newApiKey();
    web.send(200, "application/json", "{\"api_key\":\"" + apiKey + "\"}");
  });
  web.on("/api/v1/slot", HTTP_POST, []() {
    if (!permitApi()) return;
    const String content = web.hasArg("bits") ? web.arg("bits") : web.arg("text");
    if (!setSlot(web.arg("slot").toInt(), content, web.arg("show") == "1")) {
      web.send(400, "application/json", "{\"error\":\"slot 1-4 with bits or text\"}");
      return;
    }
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/v1/text", HTTP_POST, []() {
    if (!permitApi()) return;
    const String text = web.arg("text");
    if (text.isEmpty() || text.length() > MqttText::MAX_BYTES) {
      web.send(400, "application/json", "{\"error\":\"text\"}");
      return;
    }
    startMqttText(text.c_str(), text.length());
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/v1/icons", HTTP_POST, []() {
    if (!permitApi()) return;
    String spec = web.arg("auto") == "1" ? String("auto") : web.hasArg("mask") ? web.arg("mask") : web.arg("on");
    if (spec.isEmpty() && web.hasArg("on")) spec = "none";
    if (!setIcons(spec)) {
      web.send(400, "application/json", "{\"error\":\"auto, mask or on\"}");
      return;
    }
    web.send(200, "application/json", "{\"icons\":" + String(IkeaMatrix::indicatorMask) + "}");
  });
  web.on("/api/v1/mode", HTTP_POST, []() {
    if (!permitApi()) return;
    if (!selectMode(web.arg("mode").c_str())) { web.send(400, "application/json", "{\"error\":\"mode\"}"); return; }
    web.send(200, "application/json", "{\"mode\":\"" + String(modeName()) + "\"}");
  });
  web.on("/api/v1/events", HTTP_GET, []() {
    if (!permitApi()) return;
    const uint32_t since = uint32_t(web.arg("since").toInt());
    String result = "{\"seq\":" + String(eventSeq) + ",\"mode\":\"" + modeName() + "\",\"events\":[";
    bool first = true;
    const uint32_t start = eventSeq > 16 ? eventSeq - 16 : 0;
    for (uint32_t n = start; n < eventSeq; ++n) {
      const Event &e = events[n % 16];
      if (e.seq <= since) continue;
      if (!first) result += ',';
      first = false;
      result += "{\"seq\":" + String(e.seq) + ",\"type\":\"" + e.type + "\",\"value\":\"" + e.value + "\"}";
    }
    result += "]}";
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", result);
  });
  web.on("/api/mode", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    if (!selectMode(web.arg("mode").c_str())) {
      web.send(400, "application/json", "{\"error\":\"mode\"}");
      return;
    }
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/game", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    String action = web.arg("action");
    if (action != "up" && action != "down" && action != "left" &&
        action != "right" && action != "restart" && action != "paddle") {
      web.send(400, "application/json", "{\"error\":\"action\"}");
      return;
    }
    if (mode == DisplayMode::Snake && action != "paddle") Games::Snake::control(action);
    else if (mode == DisplayMode::Pong) {
      if (action == "paddle") {
        String value = web.arg("value");
        if (value.length() != 1 || value[0] < '0' || value[0] > '6') {
          web.send(400, "application/json", "{\"error\":\"paddle 0-6\"}");
          return;
        }
        Games::Pong::setPaddle(uint8_t(value[0] - '0'));
      } else Games::Pong::control(action);
    }
    else {
      web.send(409, "application/json", "{\"error\":\"select a game\"}");
      return;
    }
    drawCurrent();
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/app", HTTP_POST, []() {
    if (!permitWebPreview()) return;
    String action = web.arg("action");
    bool ok = true;
    if (mode == DisplayMode::Tempo) {
      if (action == "tap") Apps::Tempo::tap(millis());
      else if (action == "reset") Apps::Tempo::reset();
      else if (action == "meter") Apps::Tempo::nextMeter();
      else ok = false;
    } else if (mode == DisplayMode::Pomodoro) {
      if (action == "toggle") Apps::Pomodoro::toggle();
      else if (action == "reset") Apps::Pomodoro::reset();
      else if (action == "skip") Apps::Pomodoro::skip();
      else if (action == "demo") Apps::Pomodoro::demo();
      else if (action == "configure") {
        String workText = web.arg("work"), breakText = web.arg("break");
        int workValue = workText.toInt(), breakValue = breakText.toInt();
        if (workValue < 1 || workValue > 90 || breakValue < 1 || breakValue > 90)
          ok = false;
        else Apps::Pomodoro::configure(uint8_t(workValue), uint8_t(breakValue));
      } else ok = false;
    } else if (mode == DisplayMode::Stopwatch) {
      if (action == "toggle") Apps::Stopwatch::toggle();
      else if (action == "reset") Apps::Stopwatch::reset();
      else if (action == "lap") Apps::Stopwatch::lap();
      else ok = false;
    } else if (mode == DisplayMode::Countdown) {
      if (action == "toggle") Apps::Countdown::toggle();
      else if (action == "reset") Apps::Countdown::reset();
      else if (action == "configure") {
        String secondsText = web.arg("seconds");
        if (secondsText.isEmpty() || secondsText.length() > 4) ok = false;
        else {
          for (size_t i = 0; i < secondsText.length(); ++i)
            if (secondsText[i] < '0' || secondsText[i] > '9') ok = false;
          if (ok) ok = Apps::Countdown::configure(uint16_t(secondsText.toInt()));
        }
      } else ok = false;
    } else if (mode == DisplayMode::Sky) {
      if (action == "set") ok = Apps::Sky::parse(web.arg("condition"));
      else ok = false;
    } else {
      web.send(409, "application/json", "{\"error\":\"select an app\"}");
      return;
    }
    if (!ok) {
      web.send(400, "application/json", "{\"error\":\"action\"}");
      return;
    }
    drawCurrent();
    web.send(200, "application/json", "{\"ok\":true}");
  });
  web.on("/api/preview", HTTP_POST, []() {
    if (web.arg("token") != webToken || webToken.isEmpty()) {
      web.send(403, "application/json", "{\"error\":\"reload the page\"}");
      return;
    }
    ClockFaces::Font font;
    ClockFaces::Effect effect;
    if (!ClockFaces::parseFont(web.arg("font").c_str(), font) ||
        !ClockFaces::parseEffect(web.arg("effect").c_str(), effect)) {
      web.send(400, "application/json", "{\"error\":\"font or effect\"}");
      return;
    }
    if (!previewClockTransition(font, effect)) {
      web.send(409, "application/json", "{\"error\":\"busy\"}");
      return;
    }
    web.send(200, "application/json", "{\"ok\":true}");
  });
  const char *apiHeaders[] = {"X-Api-Key"};
  web.collectHeaders(apiHeaders, 1);
  web.begin();
  webStarted = true;
}

void checkTrialBoot() {
  if (!otaTrial) return;
  const uint32_t elapsed = millis() - otaTrialStarted;
  if (elapsed >= 10000 && WiFi.status() == WL_CONNECTED && otaStarted &&
      webStarted && (mqttUri.isEmpty() || mqttConnected)) {
    esp_err_t result = esp_ota_mark_app_valid_cancel_rollback();
    if (result == ESP_OK) {
      otaTrial = false;
      Serial.println("OTA trial passed; image confirmed");
    } else {
      Serial.printf("OTA confirm failed: %d\n", int(result));
    }
  } else if (elapsed >= 90000) {
    Serial.println("OTA trial failed; rolling back");
    Serial.flush();
    esp_ota_mark_app_invalid_rollback_and_reboot();
    ESP.restart();
  }
}

void startMqttText(const char *text, size_t length) {
  if (!MqttText::prepare(text, length)) {
    return;
  }
  clockTransitionActive = false;
  stage = Stage::MqttText;
  scrollLeft = 41;
  lastAnimation = millis();
  MqttText::draw(frame, scrollLeft);
  BasicDisplay::show(frame, brightness);
}

void pollButtons() {
  uint32_t now = millis();
  if (now < 1800 || now - lastButtonSample < BUTTON_SAMPLE_MS) return;
  lastButtonSample = now;
  uint32_t back = analogReadMilliVolts(BACK_BUTTON_PIN);
  uint32_t top = analogReadMilliVolts(TOP_BUTTON_PIN);
  lastBackMv = back;
  lastTopMv = top;
  if (back < BUTTON_PRESSED_MV) {
    backReleaseSamples = 0;
    if (backPressSamples < 3) ++backPressSamples;
    if (!backHeld && backPressSamples == 3) {
      backHeld = true;
      backPressedMv = back;
      activeBackKey = decodeButton(false, back);
      ++backPressCount;
      if (mode == DisplayMode::Calibrate) showCalibration(activeBackKey, back);
    }
  } else if (back > BUTTON_RELEASED_MV) {
    backPressSamples = 0;
    if (backReleaseSamples < 3) ++backReleaseSamples;
    if (backHeld && backReleaseSamples == 3) {
      backHeld = false;
      buttonAction(activeBackKey);
    }
  }
  if (top < BUTTON_PRESSED_MV) {
    topReleaseSamples = 0;
    if (topPressSamples < 3) ++topPressSamples;
    if (!topHeld && topPressSamples == 3) {
      topHeld = true;
      topLongDone = false;
      topPressedAt = now;
      topPressedMv = top;
      activeTopKey = decodeButton(true, top);
      ++topPressCount;
      if (mode == DisplayMode::Calibrate) showCalibration(activeTopKey, top);
    }
  } else if (top > BUTTON_RELEASED_MV) {
    topPressSamples = 0;
    if (topReleaseSamples < 3) ++topReleaseSamples;
    if (topHeld && topReleaseSamples == 3) {
      topHeld = false;
      if (!topLongDone) buttonAction(activeTopKey);
    }
  }
  if (topHeld && !topLongDone && Alarm::ringing < 0 && now - topPressedAt >= BUTTON_LONG_MS) {
    if (activeTopKey == PhysicalKey::Mode) {
      topLongDone = true;
      setMode(DisplayMode::Clock);
    } else if (activeTopKey == PhysicalKey::Bell && mode == DisplayMode::Clock) {
      topLongDone = true;
      selectEffect("off");
      setMode(DisplayMode::Clock);
    }
  }
}

void tickShow() {
  if (stage == Stage::Idle) return;
  uint32_t now = millis();
  if (now - lastAnimation < ANIMATION_MS) return;
  lastAnimation = now;
  switch (stage) {
    case Stage::MqttText:
      if (--scrollLeft < -MqttText::length) {
        stage = Stage::Idle;
        drawCurrent();
        return;
      }
      MqttText::draw(frame, scrollLeft);
      break;
    case Stage::Idle:
      return;
  }
  BasicDisplay::show(frame, brightness);
}

void connectWifi() {
  if (wifiSsid.isEmpty()) return;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setHostname("kortlinje-c3");
  WiFi.setAutoReconnect(true);
  WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
  lastConnectAttempt = millis();
  Serial.println("Wi-Fi connection started");
}

void startOta() {
  if (otaStarted || WiFi.status() != WL_CONNECTED || otaPassword.length() < 12) return;
  ArduinoOTA.setHostname("kortlinje-c3");
  ArduinoOTA.setPassword(otaPassword.c_str());
  ArduinoOTA.setTimeout(10000);
  ArduinoOTA.onStart([]() { Serial.println("OTA started"); });
  ArduinoOTA.onEnd([]() { Serial.println("OTA completed"); });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA error=%u\n", unsigned(error));
  });
  ArduinoOTA.begin();
  MDNS.addServiceTxt("arduino", "tcp", "version", "1.28");
  otaStarted = true;
  Serial.print("OTA ready at ");
  Serial.println(WiFi.localIP());
}

void printStatus() {
  Serial.printf("status version=1.28 wifi=%u ota=%u trial=%u ip=%s rssi=%ld mode=%s font=%s effect=%s brightness=%u show=%u time=%u mqtt=%u errors=%lu\n",
                WiFi.status() == WL_CONNECTED, otaStarted,
                otaTrial,
                WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "-",
                static_cast<long>(WiFi.RSSI()), modeName(),
                ClockFaces::name(clockFont), ClockFaces::name(clockEffect), brightness, unsigned(stage),
                timeValid(), mqttConnected,
                static_cast<unsigned long>(mqttErrors));
}

void printButtons() {
  Serial.printf("buttons back_gpio0=%lu mV top_gpio1=%lu mV back_key=%s top_key=%s\n",
                static_cast<unsigned long>(analogReadMilliVolts(BACK_BUTTON_PIN)),
                static_cast<unsigned long>(analogReadMilliVolts(TOP_BUTTON_PIN)),
                keyName(activeBackKey), keyName(activeTopKey));
}

void scanConfiguredWifi() {
  if (wifiSsid.isEmpty()) {
    Serial.println("wifi-scan no SSID configured");
    return;
  }
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);
  delay(300);
  const int count = WiFi.scanNetworks(false, true);
  if (count < 0) {
    Serial.printf("wifi-scan failed=%d\n", count);
    connectWifi();
    return;
  }
  int matches = 0;
  for (int i = 0; i < count; ++i) {
    if (WiFi.SSID(i) != wifiSsid) continue;
    ++matches;
    Serial.printf("wifi-scan match channel=%d rssi=%ld auth=%d\n",
                  WiFi.channel(i), static_cast<long>(WiFi.RSSI(i)),
                  int(WiFi.encryptionType(i)));
  }
  Serial.printf("wifi-scan networks=%d matches=%d status=%d\n",
                count, matches, int(WiFi.status()));
  WiFi.scanDelete();
  connectWifi();
}

void command(const String &line) {
  if (line.startsWith("wifi ")) {
    int divider = line.indexOf('\t', 5);
    if (divider < 0) { Serial.println("wifi format: wifi SSID<TAB>PASSWORD"); return; }
    String ssid = line.substring(5, divider);
    String password = line.substring(divider + 1);
    if (ssid.isEmpty() || ssid.length() > 32 || password.length() > 63) {
      Serial.println("wifi invalid length"); return;
    }
    wifiSsid = ssid;
    wifiPassword = password;
    settings.putString("wifi_ssid", wifiSsid);
    settings.putString("wifi_pass", wifiPassword);
    Serial.println("Wi-Fi settings saved");
    WiFi.disconnect(false, false);
    connectWifi();
    return;
  }
  if (line.startsWith("ota ")) {
    String password = line.substring(4);
    if (password.length() < 12 || password.length() > 64) {
      Serial.println("OTA password must be 12-64 characters"); return;
    }
    otaPassword = password;
    settings.putString("ota_key", otaPassword);
    Serial.println("OTA password saved; reboot to activate it");
    return;
  }
  if (line == "status") { printStatus(); return; }
  if (line.startsWith("webhook")) {  // webhook [URL]; no URL turns it off
    String url = line.substring(7);
    url.trim();
    if (!validUrl(url, "http://", "https://")) { Serial.println("webhook: http(s) URL"); return; }
    strlcpy(Webhook::url, url.c_str(), sizeof Webhook::url);
    settings.putString("webhook", url);
    Serial.println(integrationsJson());
    return;
  }
  if (line.startsWith("mqtt")) {  // mqtt URI<TAB>USER<TAB>PASS<TAB>PREFIX; "mqtt" alone prints
    if (line.length() > 5) {
      String parts[4];
      int from = 5;
      for (int i = 0; i < 4; ++i) {
        int tab = line.indexOf('\t', from);
        parts[i] = tab < 0 ? line.substring(from) : line.substring(from, tab);
        from = tab < 0 ? line.length() : tab + 1;
      }
      if (!validUrl(parts[0], "mqtt", "ws")) { Serial.println("mqtt: mqtt(s):// or ws(s):// URI"); return; }
      settings.putString("mqtt_uri", parts[0]);
      settings.putString("mqtt_user", parts[1]);
      settings.putString("mqtt_pass", parts[2]);
      settings.putString("mqtt_prefix", parts[3]);
      stopMqtt();
      loadMqttConfig();
    }
    Serial.println(integrationsJson());
    return;
  }
  if (line == "apikey") { Serial.println("apikey " + apiKey); return; }
  if (line.startsWith("icons ")) {  // icons 0-31 | auto (bit 0 lower bell, 1 zZ, 2 upper bell, 3 PM, 4 AM)
    String arg = line.substring(6);
    iconOverride = arg == "auto" ? -1 : int8_t(arg.toInt() & 31);
    updateIcons();
    Serial.printf("icons=%s\n", arg == "auto" ? "auto" : String(iconOverride).c_str());
    return;
  }
  if (line == "wifi-scan") { scanConfiguredWifi(); return; }
  if (line == "buttons") { printButtons(); return; }
  if (line == "climate") {
    Serial.println(Climate::json());
    Serial.println(Climate::lastRaw.isEmpty() ? "no frame yet" : Climate::lastRaw);
    Climate::readNow();
    return;
  }
  if (line == "beep" || line.startsWith("beep ")) {
    int sound = line.length() > 5 ? line.substring(5).toInt() : 1;
    if (!Buzzer::AVAILABLE) { Serial.println("no buzzer pin"); return; }
    Buzzer::start(uint8_t(constrain(sound, 1, 3)));
    beepUntil = millis() + 3000;
    Serial.println("beep 3 s");
    return;
  }
  if (line == "weather") { Serial.println(weatherJson()); requestWeather(); return; }
  if (line.startsWith("press ")) {
    PhysicalKey key = keyFromName(line.substring(6));
    if (key == PhysicalKey::None) { Serial.println("press: snooze|brightness|mode|bell|up|down|set|alarm"); return; }
    buttonAction(key);
    Serial.printf("pressed %s\n", keyName(key));
    return;
  }
  if (line == "unpair") { pairKeys = ""; settings.remove("pair_keys"); Serial.println("all browsers unpaired"); return; }
  if (line.startsWith("alarm ")) { Serial.println(alarmCommand(line.substring(6))); return; }
  if (line == "weather-loc" || line.startsWith("weather-loc ")) {
    String args = line.length() > 12 ? line.substring(12) : String();
    args.trim();
    int space = args.indexOf(' ');
    String lat = space < 0 ? args : args.substring(0, space);
    String lon = space < 0 ? String() : args.substring(space + 1);
    lon.trim();
    Serial.println(setWeatherLocation(lat, lon) ? (weatherLat.isEmpty() ? "weather location cleared" : "weather location saved")
                                                : "weather-loc format: weather-loc LAT LON (no arguments clears)");
    return;
  }
  if (line == "reboot") { ESP.restart(); return; }
  if (line.startsWith("font ") && selectFont(line.c_str() + 5)) return;
  if (line.startsWith("effect ") && selectEffect(line.c_str() + 7)) return;
  if (line.startsWith("brightness ") && line.length() == 12 &&
      line[11] >= '0' && line[11] <= '7') {
    brightness = uint8_t(line[11] - '0');
    settings.putUChar("brightness", brightness);
    BasicDisplay::show(frame, brightness);
    return;
  }
  if (line == "preview") { previewClockTransition(); return; }
  if (selectMode(line.c_str())) {
    Serial.printf("display mode=%s\n", modeName());
    return;
  }
  Serial.println("commands: wifi, ota, status, buttons, reboot, clock, date, life, snow, rain, dither, snake, pong, calibrate, font, effect, brightness, preview");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("KORTLINJE_C3_OTA v1.28");
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    Serial.printf("Wi-Fi disconnected reason=%u\n",
                  unsigned(info.wifi_sta_disconnected.reason));
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  const esp_partition_t *running = esp_ota_get_running_partition();
  esp_ota_img_states_t otaState;
  otaTrial = running && esp_ota_get_state_partition(running, &otaState) == ESP_OK &&
             otaState == ESP_OTA_IMG_PENDING_VERIFY;
  otaTrialStarted = millis();
  if (otaTrial) Serial.println("OTA trial boot; waiting for network self-test");
  settings.begin("kortlinje", false);
  wifiSsid = settings.getString("wifi_ssid", "");
  wifiPassword = settings.getString("wifi_pass", "");
  otaPassword = settings.getString("ota_key", "");
  loadMqttConfig();
  strlcpy(Webhook::url, settings.getString("webhook", "").c_str(), sizeof Webhook::url);
  Webhook::begin();
  apiKey = settings.getString("api_key", "");
  if (apiKey.length() != 32) newApiKey();
  for (uint8_t i = 0; i < 4; ++i) {
    char label[6];
    snprintf(label, sizeof label, "APP%u", i + 1);
    PixelText::draw(appFrames[i], label);
  }
  weatherLat = settings.getString("weather_lat", "");
  weatherLon = settings.getString("weather_lon", "");
  loadAlarms();
  pairKeys = settings.getString("pair_keys", "");
  for (uint8_t index = 1; index <= 8; ++index) {
    String settingKey = "btn" + String(index);
    buttonModes[index] = settings.getString(settingKey.c_str(), "");
    DisplayMode parsed;
    if (!buttonModes[index].isEmpty() &&
        !parseMode(buttonModes[index].c_str(), parsed))
      buttonModes[index] = "";
  }
  uint8_t storedFont = settings.getUChar("font", 0);
  uint8_t storedEffect = settings.getUChar("effect", 0);
  uint8_t storedBrightness = settings.getUChar("brightness", 7);
  String savedMode = settings.getString("mode", "clock");
  clockFont = ClockFaces::Font(storedFont < ClockFaces::FONT_COUNT ? storedFont : 0);
  clockEffect = ClockFaces::Effect(storedEffect < 4 ? storedEffect : 0);
  brightness = storedBrightness <= 7 ? storedBrightness : 7;
  IkeaMatrix::invertPixels = settings.getBool("invert", false);
  webToken = String(esp_random(), HEX) + String(esp_random(), HEX);
  analogReadResolution(12);
  pinMode(BACK_BUTTON_PIN, INPUT);
  pinMode(TOP_BUTTON_PIN, INPUT);
  analogSetPinAttenuation(BACK_BUTTON_PIN, ADC_11db);
  analogSetPinAttenuation(TOP_BUTTON_PIN, ADC_11db);
  randomSeed(esp_random());
  IkeaMatrix::rotate180 = true;
  mqttCommands = xQueueCreate(4, sizeof(MqttCommand));
  BasicDisplay::begin();
  Climate::begin();
  savedModeName = savedMode;
  DisplayMode restored;
  if (parseMode(savedMode.c_str(), restored) && restorableMode(restored)) setMode(restored);
  else drawCurrent();
  Serial.println("display ready; commands: wifi, ota, status, buttons, reboot, clock, date, life, snow, rain, dither, snake, pong, calibrate, font, effect, brightness, preview");
  connectWifi();
}

// Shared by HTTP and MQTT. Content is 378 chars of 0/1 (42x9, row by row) or
// up to 12 characters of text.
bool setSlot(int slot, const String &content, bool show) {
  if (slot < 1 || slot > 4 || content.isEmpty()) return false;
  const int count = IkeaMatrix::WIDTH * IkeaMatrix::HEIGHT;
  bool bits = int(content.length()) == count;
  for (int i = 0; bits && i < count; ++i) bits = content[i] == '0' || content[i] == '1';
  IkeaMatrix::Frame next;
  if (bits) {
    for (int i = 0; i < count; ++i)
      if (content[i] == '1') next.drawPixel(i % IkeaMatrix::WIDTH, i / IkeaMatrix::WIDTH);
  } else {
    PixelText::draw(next, content.substring(0, 12).c_str());
  }
  appFrames[slot - 1] = next;
  const DisplayMode target = DisplayMode(uint8_t(DisplayMode::App1) + slot - 1);
  if (show && mode != target) setMode(target);
  else if (mode == target && stage == Stage::Idle && Alarm::ringing < 0) drawCurrent();
  return true;
}

// "auto", a mask 0-31, or names: bell_top,snooze,bell_bottom,am,pm ("none" = all off).
bool setIcons(const String &spec) {
  if (spec == "auto") iconOverride = -1;
  else if (spec.length() && isDigit(spec[0])) iconOverride = int8_t(spec.toInt() & 31);
  else {
    static const char *names[5] = {"bell_bottom", "snooze", "bell_top", "pm", "am"};
    const String list = "," + spec + ",";
    uint8_t mask = 0;
    for (uint8_t i = 0; i < 5; ++i)
      if (list.indexOf("," + String(names[i]) + ",") >= 0) mask |= 1U << i;
    if (!mask && spec != "none") return false;
    iconOverride = int8_t(mask);
  }
  updateIcons();
  return true;
}

void runMqttCommand(const MqttCommand &command) {
  const String name = command.name;
  const String value = String(command.text).substring(0, command.length);
  bool ok = true;
  if (name == "mode") ok = selectMode(value.c_str());
  else if (name == "text") startMqttText(command.text, command.length);
  else if (name.startsWith("slot/")) ok = setSlot(name.substring(5).toInt(), value, false);
  else if (name == "icons") ok = setIcons(value);
  else if (name == "font") ok = selectFont(value.c_str());
  else if (name == "effect") ok = selectEffect(value.c_str());
  else if (name == "brightness" && value.length() == 1 && value[0] >= '0' && value[0] <= '7') {
    brightness = uint8_t(value[0] - '0');
    settings.putUChar("brightness", brightness);
    BasicDisplay::show(frame, brightness);
  } else if (name == "alarm") ok = !alarmCommand(value).startsWith("error");
  else ok = false;
  if (!ok) Serial.printf("mqtt: rejected %s\n", command.name);
}

void loop() {
  updateIcons();
  while (Serial.available()) {
    char ch = char(Serial.read());
    if (ch == '\r') continue;
    if (ch == '\n') {
      command(serialLine);
      serialLine = "";
    } else if (serialLine.length() < 160) {
      serialLine += ch;
    } else {
      serialLine = "";
      Serial.println("command too long");
    }
  }
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    wasConnected = true;
    Serial.print("Wi-Fi connected, IP=");
    Serial.println(WiFi.localIP());
    if (!ntpRequested) {
      configTzTime("JST-9", "time.google.com", "pool.ntp.org");
      ntpRequested = true;
    }
    startOta();
    startWebStatus();
  } else if (!connected && wasConnected) {
    wasConnected = false;
    Serial.println("Wi-Fi disconnected");
  }
  if (!connected && !wifiSsid.isEmpty() && millis() - lastConnectAttempt > 30000)
    connectWifi();
  if (connected && !otaStarted) startOta();
  if (connected && !webStarted) startWebStatus();
  if (connected && otaStarted) ArduinoOTA.handle();
  if (connected) web.handleClient();
  if (connected && !mqttClient) startMqtt();
  if (connected && mqttConnected && mqttClient &&
      millis() - lastStatusPublish >= 30000) {
    if (esp_mqtt_client_publish(mqttClient, mqttTopicStatus.c_str(), "online", 0, 1, 1) >= 0)
      lastStatusPublish = millis();
    else
      ++mqttErrors;
  }
  checkTrialBoot();
  pollWeather(connected && timeValid());
  MqttCommand mqttCommand{};
  if (mqttCommands && xQueueReceive(mqttCommands, &mqttCommand, 0) == pdTRUE)
    runMqttCommand(mqttCommand);
  Climate::tick();
  if (beepUntil) {
    Buzzer::tick();
    if (int32_t(millis() - beepUntil) >= 0) { beepUntil = 0; if (Alarm::ringing < 0) Buzzer::stop(); }
  }
  pollButtons();
  if (tickAlarm()) { delay(2); return; }
  if (tickPairPrompt()) { delay(20); return; }
  tickShow();
  if (stage == Stage::Idle && mode == DisplayMode::Clock) {
    int minute = int(time(nullptr) / 60);
    if (minute != lastClockMinute) {
      char target[6];
      formatClock(target);
      if (lastClockMinute >= 0 && clockEffect != ClockFaces::Effect::Off &&
          timeValid() && strcmp(shownClock, target) != 0)
        startClockTransition(target);
      else drawClock();
      lastClockMinute = minute;
    }
    tickClockTransition();
  }
  if (stage == Stage::Idle && mode == DisplayMode::Date) {
    time_t now = time(nullptr);
    struct tm local;
    localtime_r(&now, &local);
    int day = local.tm_year * 366 + local.tm_yday;
    if (day != lastDateDay) {
      lastDateDay = day;
      drawCurrent();
    }
  }
  if (stage == Stage::Idle && (mode == DisplayMode::Seconds || mode == DisplayMode::Calendar)) {
    int second = int(time(nullptr));
    if (second != lastAuxSecond) { lastAuxSecond = second; drawCurrent(); }
  }
  if (stage == Stage::Idle && mode == DisplayMode::Life &&
      millis() - lastLife >= LIFE_MS) {
    lastLife = millis();
    bool changed = Patterns::stepLife();
    if (!changed || ++lifeGeneration % 30 == 0) Patterns::sparkLife();
    drawCurrent();
  }
  if (stage == Stage::Idle && mode == DisplayMode::Snow &&
      millis() - lastSnow >= SNOW_MS) {
    lastSnow = millis();
    Patterns::Snow::step();
    drawCurrent();
  }
  if (stage == Stage::Idle && mode == DisplayMode::Rain &&
      millis() - lastRain >= RAIN_MS) {
    lastRain = millis();
    Patterns::Rain::step();
    drawCurrent();
  }
  if (stage == Stage::Idle && mode == DisplayMode::Dither &&
      millis() - lastDither >= DITHER_MS) {
    lastDither = millis();
    Patterns::Dither::step();
    drawCurrent();
  }
  if (stage == Stage::Idle && mode == DisplayMode::Snake &&
      millis() - lastGame >= SNAKE_MS) {
    lastGame = millis();
    Games::Snake::step();
    drawCurrent();
  }
  if (stage == Stage::Idle && mode == DisplayMode::Pong &&
      millis() - lastGame >= PONG_MS) {
    lastGame = millis();
    Games::Pong::step();
    drawCurrent();
  }
  if (mode == DisplayMode::Pomodoro) Apps::Pomodoro::tick(millis());
  if (mode == DisplayMode::Stopwatch) Apps::Stopwatch::tick(millis());
  if (mode == DisplayMode::Countdown) Apps::Countdown::tick(millis());
  if (stage == Stage::Idle &&
      (mode == DisplayMode::Tempo || mode == DisplayMode::Pomodoro ||
       mode == DisplayMode::Stopwatch || mode == DisplayMode::Countdown ||
       mode == DisplayMode::Sky) &&
      millis() - lastAppFrame >= APP_FRAME_MS) {
    lastAppFrame = millis();
    if (mode == DisplayMode::Sky) Apps::Sky::step();
    drawCurrent();
  }
  delay(2);
}
