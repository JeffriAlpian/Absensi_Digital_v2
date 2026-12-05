#pragma once
/*
 * Buzzer non-blocking pada GPIO16 (D0). GPIO16 tidak punya PWM/tone(),
 * jadi gunakan buzzer AKTIF (berbunyi saat pin HIGH).
 */
#include <Arduino.h>
#include "Config.h"

enum class Beep : uint8_t { Ok, Double, Error, Success, Alert };

class Buzzer {
 public:
  void begin();
  void play(Beep p);
  void update();

 private:
  void set(bool on);
  const uint16_t* _seq = nullptr;   // durasi bergantian: ON, OFF, ON, ...
  uint8_t _len = 0;
  uint8_t _idx = 0;
  uint32_t _next = 0;
};
