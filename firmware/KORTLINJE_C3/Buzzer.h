#pragma once
#include <Arduino.h>
#include "Board.h"

// Non-blocking tone patterns for a passive buzzer on KORTLINJE_BUZZER_PIN.
// Nothing is driven unless the board defines that pin (see Board.h and
// docs/HARDWARE-EXPANSION.md); until then every call is a no-op.
namespace Buzzer {
struct Note { uint16_t hz; uint16_t ms; };

static constexpr Note BEEP[] = {{2000, 90}, {0, 90}, {2000, 90}, {0, 90}, {2000, 90}, {0, 90}, {2000, 90}, {0, 650}};
static constexpr Note CHIME[] = {{1319, 220}, {0, 40}, {1047, 420}, {0, 900}};
static constexpr Note MELODY[] = {{1047, 140}, {1319, 140}, {1568, 140}, {2093, 260}, {0, 120},
                                  {1568, 140}, {2093, 360}, {0, 1000}};

inline const Note *pattern = nullptr;
inline uint8_t length = 0, step = 0;
inline uint32_t stepStarted = 0;

#ifdef KORTLINJE_BUZZER_PIN
constexpr uint8_t CHANNEL = 0;
inline bool ready = false;
inline void tone(uint16_t hz) {
  if (!ready) {
    ledcSetup(CHANNEL, 2000, 10);
    ledcAttachPin(KORTLINJE_BUZZER_PIN, CHANNEL);
    ready = true;
  }
  ledcWriteTone(CHANNEL, hz);
}
constexpr bool AVAILABLE = true;
#else
inline void tone(uint16_t) {}
constexpr bool AVAILABLE = false;
#endif

// sound: 0 off, 1 beep, 2 chime, 3 melody (Alarm::Sound order).
inline void start(uint8_t sound) {
  switch (sound) {
    case 1: pattern = BEEP; length = sizeof BEEP / sizeof BEEP[0]; break;
    case 2: pattern = CHIME; length = sizeof CHIME / sizeof CHIME[0]; break;
    case 3: pattern = MELODY; length = sizeof MELODY / sizeof MELODY[0]; break;
    default: pattern = nullptr; length = 0; tone(0); return;
  }
  step = 0;
  stepStarted = millis();
  tone(pattern[0].hz);
}

inline void stop() {
  pattern = nullptr;
  tone(0);
}

// Call from loop(); patterns repeat until stop().
inline void tick() {
  if (!pattern) return;
  uint32_t now = millis();
  if (now - stepStarted < pattern[step].ms) return;
  stepStarted = now;
  step = uint8_t((step + 1) % length);
  tone(pattern[step].hz);
}
}  // namespace Buzzer
