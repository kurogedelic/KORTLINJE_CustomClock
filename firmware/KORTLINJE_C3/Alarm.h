#pragma once
#include <Arduino.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

// Alarm entries and their text form, shared by the web API, MQTT and serial.
// Scheduling and display live in the sketch; this file has no hardware access.
namespace Alarm {
constexpr uint8_t COUNT = 4;
constexpr uint8_t VERSION = 1;

enum class Effect : uint8_t { Flash, Invert, Pulse, Steady };
enum class Sound : uint8_t { Off, Beep, Chime, Melody };

struct Entry {
  uint8_t enabled = 0;
  uint8_t hour = 7, minute = 0;
  uint8_t days = 0;        // bit 0 = Sunday ... bit 6 = Saturday; 0 = once
  uint8_t effect = 0;      // Effect
  uint8_t sound = 1;       // Sound
  uint8_t snoozeMin = 5;   // 1-30
  uint8_t ringMin = 5;     // 1-60, then it stops by itself
};

struct Store {
  uint8_t version = VERSION;
  Entry entries[COUNT];
};

inline Store store;
inline int8_t ringing = -1;   // index of the entry that is sounding
inline bool testing = false;  // a test ring stops after 10 s
inline int8_t snoozed = -1;   // index waiting to ring again
inline time_t snoozeUntil = 0;
inline uint32_t ringStartedMs = 0;

inline const char *effectName(uint8_t e) {
  switch (Effect(e)) {
    case Effect::Invert: return "invert";
    case Effect::Pulse: return "pulse";
    case Effect::Steady: return "steady";
    default: return "flash";
  }
}
inline bool parseEffect(const char *s, uint8_t &out) {
  for (uint8_t i = 0; i < 4; ++i)
    if (!strcmp(s, effectName(i))) { out = i; return true; }
  return false;
}
inline const char *soundName(uint8_t s) {
  switch (Sound(s)) {
    case Sound::Off: return "off";
    case Sound::Chime: return "chime";
    case Sound::Melody: return "melody";
    default: return "beep";
  }
}
inline bool parseSound(const char *s, uint8_t &out) {
  for (uint8_t i = 0; i < 4; ++i)
    if (!strcmp(s, soundName(i))) { out = i; return true; }
  return false;
}

// Days as seven characters from Sunday, '-' for off: "-MTWTF-".
inline void formatDays(uint8_t days, char out[8]) {
  static const char letters[] = "SMTWTFS";
  for (int i = 0; i < 7; ++i) out[i] = (days >> i) & 1 ? letters[i] : '-';
  out[7] = '\0';
}
inline bool parseDays(const char *s, uint8_t &out) {
  if (!strcmp(s, "once")) { out = 0; return true; }
  if (!strcmp(s, "daily")) { out = 0x7f; return true; }
  if (!strcmp(s, "weekdays")) { out = 0x3e; return true; }
  if (!strcmp(s, "weekends")) { out = 0x41; return true; }
  if (strlen(s) == 7) {
    uint8_t days = 0;
    for (int i = 0; i < 7; ++i) if (s[i] != '-' && s[i] != '0') days |= 1 << i;
    out = days;
    return true;
  }
  char *end = nullptr;
  long value = strtol(s, &end, 10);
  if (end != s && *end == '\0' && value >= 0 && value <= 127) { out = uint8_t(value); return true; }
  return false;
}
inline bool parseTime(const char *s, uint8_t &hour, uint8_t &minute) {
  if (strlen(s) != 5 || s[2] != ':') return false;
  for (int i : {0, 1, 3, 4}) if (s[i] < '0' || s[i] > '9') return false;
  int h = (s[0] - '0') * 10 + (s[1] - '0'), m = (s[3] - '0') * 10 + (s[4] - '0');
  if (h > 23 || m > 59) return false;
  hour = uint8_t(h);
  minute = uint8_t(m);
  return true;
}

inline bool due(const Entry &e, const struct tm &local) {
  return e.enabled && e.hour == local.tm_hour && e.minute == local.tm_min &&
         (e.days == 0 || ((e.days >> local.tm_wday) & 1));
}

// One alarm as text: "07:30 -MTWTF- flash beep 5 5 on".
inline String describe(uint8_t index) {
  const Entry &e = store.entries[index];
  char days[8], line[48];
  formatDays(e.days, days);
  snprintf(line, sizeof line, "%u %02u:%02u %s %s %s %u %u %s", index, e.hour, e.minute,
           e.days ? days : "once", effectName(e.effect), soundName(e.sound), e.snoozeMin,
           e.ringMin, e.enabled ? "on" : "off");
  return String(line);
}

inline String json(uint8_t index) {
  const Entry &e = store.entries[index];
  char line[160];
  snprintf(line, sizeof line,
           "{\"enabled\":%s,\"time\":\"%02u:%02u\",\"days\":%u,\"effect\":\"%s\",\"sound\":\"%s\","
           "\"snooze\":%u,\"ring\":%u}",
           e.enabled ? "true" : "false", e.hour, e.minute, e.days, effectName(e.effect),
           soundName(e.sound), e.snoozeMin, e.ringMin);
  return String(line);
}
}  // namespace Alarm
