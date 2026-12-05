#pragma once
#include <Arduino.h>
#include <soc/gpio_reg.h>
#include "Board.h"

// Room temperature and humidity from the clock's own U6 chip, which reads the
// sensors in the leg and sends finished values on one line (protocol from
// VIPnytt/Kortlinje, MIT; see docs/HARDWARE-EXPANSION.md).
//
// EN high starts a reading. DATA then gives one start pulse and 40 bits; each
// bit is a low pulse, longer than ~1.1 ms for 1. Bytes, MSB first: 0xA5,
// temperature low, temperature high (signed, 0.1 C), humidity %, checksum.
namespace Climate {
struct Data {
  bool valid = false;
  float tempC = 0;
  uint8_t humidity = 0;
  uint32_t readAtMs = 0;
  uint32_t errors = 0;
};

inline Data data;
inline String lastRaw;  // last frame for the serial `climate` command

#if defined(KORTLINJE_CLIMATE_EN_PIN) && defined(KORTLINJE_CLIMATE_DATA_PIN)
constexpr bool AVAILABLE = true;
constexpr uint8_t MAX_PULSES = 48;
constexpr uint32_t ONE_US = 1100;      // a low pulse longer than this is a 1
constexpr uint32_t PERIOD_MS = 15000;
constexpr uint32_t TIMEOUT_MS = 3000;

inline volatile uint16_t lows[MAX_PULSES];
inline volatile uint8_t count = 0;
inline volatile uint32_t fellAt = 0;
inline volatile bool listening = false;
inline bool reading = false;
inline uint32_t startedMs = 0, nextMs = 3000;

inline void IRAM_ATTR onEdge() {
  if (!listening) return;
  uint32_t now = micros();
  bool high = (REG_READ(GPIO_IN_REG) >> KORTLINJE_CLIMATE_DATA_PIN) & 1;
  if (!high) {
    fellAt = now;
  } else if (fellAt) {
    uint32_t width = now - fellAt;
    if (count < MAX_PULSES) lows[count++] = uint16_t(width > 65535 ? 65535 : width);
    fellAt = 0;
  }
}

inline void begin() {
  pinMode(KORTLINJE_CLIMATE_EN_PIN, OUTPUT);
  digitalWrite(KORTLINJE_CLIMATE_EN_PIN, LOW);
  pinMode(KORTLINJE_CLIMATE_DATA_PIN, INPUT);  // external divider to GND
  attachInterrupt(digitalPinToInterrupt(KORTLINJE_CLIMATE_DATA_PIN), onEdge, CHANGE);
}

inline void finish() {
  listening = false;
  digitalWrite(KORTLINJE_CLIMATE_EN_PIN, LOW);
  reading = false;
  uint8_t n = count;
  lastRaw = String(n) + " pulses:";
  for (uint8_t i = 0; i < n; ++i) lastRaw += " " + String(lows[i]);
  // The first low pulse is the start; the 40 after it are the bits.
  if (n < 41) { ++data.errors; lastRaw += " (short)"; return; }
  uint8_t bytes[5] = {0};
  for (uint8_t i = 0; i < 40; ++i)
    if (lows[n - 40 + i] > ONE_US) bytes[i / 8] |= 0x80 >> (i % 8);
  char hex[24];
  snprintf(hex, sizeof hex, " = %02X %02X %02X %02X %02X", bytes[0], bytes[1], bytes[2], bytes[3], bytes[4]);
  lastRaw += hex;
  uint8_t sum = uint8_t(bytes[0] + bytes[1] + bytes[2] + bytes[3]);
  if (bytes[0] != 0xA5 || sum != bytes[4]) { ++data.errors; lastRaw += " (bad)"; return; }
  data.tempC = int16_t((bytes[2] << 8) | bytes[1]) * 0.1f;
  data.humidity = bytes[3];
  data.valid = true;
  data.readAtMs = millis();
}

// Call from loop(). A reading starts every 15 s and lasts well under 3 s.
inline void tick() {
  uint32_t now = millis();
  if (reading) {
    // 41 low pulses (start + 40 bits) have all ended, or the chip went quiet.
    if (count >= 41 || now - startedMs > TIMEOUT_MS) finish();
    return;
  }
  if (int32_t(now - nextMs) < 0) return;
  nextMs = now + PERIOD_MS;
  count = 0;
  fellAt = 0;
  listening = true;
  reading = true;
  startedMs = now;
  digitalWrite(KORTLINJE_CLIMATE_EN_PIN, HIGH);
}

inline void readNow() { nextMs = millis(); }
#else
constexpr bool AVAILABLE = false;
inline void begin() {}
inline void tick() {}
inline void readNow() {}
#endif

// A reading older than a minute counts as missing.
inline bool fresh() { return data.valid && millis() - data.readAtMs < 60000; }

inline String json() {
  if (!fresh()) return String("{\"valid\":false,\"available\":") + (AVAILABLE ? "true" : "false") +
                       ",\"errors\":" + String(data.errors) + "}";
  char line[96];
  snprintf(line, sizeof line, "{\"valid\":true,\"available\":true,\"temp\":%.1f,\"humidity\":%u,\"errors\":%lu}",
           data.tempC, data.humidity, (unsigned long)data.errors);
  return String(line);
}
}  // namespace Climate
