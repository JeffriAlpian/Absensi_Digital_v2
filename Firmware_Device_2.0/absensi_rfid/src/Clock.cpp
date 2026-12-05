#include "../include/Clock.h"
#include "../include/Util.h"
#include <Wire.h>
#include <time.h>

bool Clock::probe() {
  Wire.beginTransmission(RTC_I2C_ADDR);
  return Wire.endTransmission() == 0;
}

void Clock::refreshValidity() {
  if (!_present) { _valid = false; return; }
  if (_rtc.lostPower()) { _valid = false; return; }   // baterai habis / belum pernah diset
  DateTime n = _rtc.now();
  _valid = (n.year() >= 2025 && n.year() < 2100);
}

bool Clock::begin() {
  _rtc.begin();               // hasil diabaikan; keberadaan dicek lewat probe()
  _present = probe();
  refreshValidity();
  DBG("[RTC] present=%d valid=%d", _present, _valid);
  return _present;
}

bool Clock::checkHealth() {
  _present = probe();
  refreshValidity();
  return _present && _valid;
}

bool Clock::read(char* date11, char* time9) {
  if (!_valid) return false;
  DateTime n = _rtc.now();
  if (n.year() < 2025 || n.year() >= 2100) {   // RTC tiba-tiba lepas / korup
    _valid = false;
    return false;
  }
  snprintf(date11, 11, "%04u-%02u-%02u", n.year(), n.month(), n.day());
  snprintf(time9, 9, "%02u:%02u:%02u", n.hour(), n.minute(), n.second());
  return true;
}

void Clock::setFromUnixUtc(uint32_t unixUtc) {
  if (!_present) _present = probe();
  if (!_present) return;
  _rtc.adjust(DateTime((uint32_t)(unixUtc + Cfg::kWibOffsetSec)));
  refreshValidity();
  DBG("[RTC] disinkronkan, valid=%d", _valid);
}

void Clock::tick(bool wifiUp) {
  if (_valid || !wifiUp || !_present) { _ntpRunning = false; return; }
  uint32_t now = millis();
  if (!_ntpRunning) {
    // mulai NTP pertama kali, lalu ulangi tiap 5 menit selama RTC belum valid
    if (!_ntpEverStarted || (now - _ntpStartedAt) > 300000UL) {
      configTime(0, 0, "pool.ntp.org", "time.google.com");   // simpan UTC; offset ditambah di setFromUnixUtc
      _ntpRunning = true;
      _ntpEverStarted = true;
      _ntpStartedAt = now;
    }
    return;
  }
  time_t t = time(nullptr);
  if ((uint32_t)t > Cfg::kMinValidUnix) {
    setFromUnixUtc((uint32_t)t);
    _ntpRunning = false;
  } else if ((now - _ntpStartedAt) > 60000UL) {
    _ntpRunning = false;   // timeout 60 dtk
  }
}
