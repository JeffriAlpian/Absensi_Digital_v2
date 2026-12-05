#pragma once
/*
 * Display - wrapper LCD 16x2 I2C. Hanya menulis ulang baris yang berubah
 * (tanpa clear()) sehingga tidak berkedip & hemat trafik I2C.
 *   show()  : tampil paksa
 *   hold()  : tampil paksa dan tahan N ms (idle() diabaikan selama ditahan)
 *   idle()  : tampil hanya jika tidak sedang ditahan
 */
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "Config.h"

class Display {
 public:
  Display();
  void begin();
  void show(const char* l1, const char* l2 = "");
  void hold(const char* l1, const char* l2, uint32_t holdMs);
  void idle(const char* l1, const char* l2 = "");
  void update();
  bool busy() const { return _holding; }

 private:
  void writeLine(uint8_t row, const char* text);
  LiquidCrystal_I2C _lcd;
  char _cache[2][17];
  bool _holding = false;
  uint32_t _holdUntil = 0;
};
