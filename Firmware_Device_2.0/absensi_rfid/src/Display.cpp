#include "../include/Display.h"
#include "../include/Util.h"

Display::Display() : _lcd(LCD_I2C_ADDR, 16, 2) {
  memset(_cache, 0, sizeof(_cache));
}

void Display::begin() {
  _lcd.init();
  _lcd.backlight();
  _lcd.clear();
  memset(_cache, 0, sizeof(_cache));
}

void Display::writeLine(uint8_t row, const char* text) {
  char buf[17];
  size_t i = 0;
  for (; text && text[i] && i < 16; ++i) buf[i] = text[i];
  for (; i < 16; ++i) buf[i] = ' ';
  buf[16] = 0;
  if (strcmp(buf, _cache[row]) == 0) return;
  memcpy(_cache[row], buf, 17);
  _lcd.setCursor(0, row);
  _lcd.print(buf);
}

void Display::show(const char* l1, const char* l2) {
  writeLine(0, l1);
  writeLine(1, l2);
}

void Display::hold(const char* l1, const char* l2, uint32_t holdMs) {
  show(l1, l2);
  _holding = holdMs > 0;
  _holdUntil = millis() + holdMs;
}

void Display::idle(const char* l1, const char* l2) {
  if (_holding) return;
  show(l1, l2);
}

void Display::update() {
  if (_holding && isDue(millis(), _holdUntil)) _holding = false;
}
