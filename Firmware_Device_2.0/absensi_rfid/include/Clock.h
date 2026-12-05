#pragma once
/*
 * Clock - RTC DS3231 menyimpan waktu LOKAL (WIB, UTC+7).
 * Sumber sinkronisasi: unix_time dari heartbeat (utama) atau NTP (cadangan).
 */
#include <Arduino.h>
#include <RTClib.h>
#include "Config.h"

class Clock {
 public:
  bool begin();
  bool checkHealth();                    // probe I2C + validasi waktu (untuk rtc_ok)
  bool isValid() const { return _valid; }
  // Isi tanggal "YYYY-MM-DD" (>=11 byte) dan jam "HH:MM:SS" (>=9 byte). false jika waktu tidak valid.
  bool read(char* date11, char* time9);
  void setFromUnixUtc(uint32_t unixUtc);  // tambah offset WIB otomatis
  void tick(bool wifiUp);                 // NTP cadangan bila RTC belum valid

 private:
  bool probe();
  void refreshValidity();

  RTC_DS3231 _rtc;
  bool _present = false;
  bool _valid = false;
  bool _ntpRunning = false;
  bool _ntpEverStarted = false;
  uint32_t _ntpStartedAt = 0;
};
