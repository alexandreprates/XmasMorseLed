#pragma once
#include <cstdint>
constexpr int LOW = 0;
constexpr int HIGH = 1;
constexpr int OUTPUT = 3;
// Model the S3 RGB alias, deliberately distinct from raw GPIO48.
constexpr uint8_t LED_BUILTIN = 97;
constexpr uint8_t RGB_BRIGHTNESS = 64;
void rgbLedWrite(uint8_t pin, uint8_t red, uint8_t green, uint8_t blue);
void digitalWrite(uint8_t pin, uint8_t value);
void pinMode(uint8_t pin, uint8_t mode);
unsigned long millis();

void delay(unsigned long duration);
