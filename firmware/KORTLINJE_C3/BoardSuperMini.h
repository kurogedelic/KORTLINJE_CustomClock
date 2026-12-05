#pragma once
// ESP32-C3 SuperMini. GPIO numbers.
constexpr uint8_t DISPLAY_CLK[3] = {5, 7, 20};   // U1, U2, U4
constexpr uint8_t DISPLAY_DATA[3] = {6, 10, 21};
constexpr uint8_t BACK_BUTTON_PIN = 0;           // rear POWER ladder (ADC)
constexpr uint8_t TOP_BUTTON_PIN = 1;            // TOP-KEY ladder (ADC)
// Buzzer through R31, and the U6 environment chip (see
// docs/HARDWARE-EXPANSION.md). Unwired pins are harmless: the buzzer pin only
// blinks the on-board LED and climate readings stay missing.
#define KORTLINJE_BUZZER_PIN 8
#define KORTLINJE_CLIMATE_EN_PIN 3
#define KORTLINJE_CLIMATE_DATA_PIN 4  // through a 10k/20k divider: U6 runs at 5 V
