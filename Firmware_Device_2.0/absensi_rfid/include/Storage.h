#pragma once
/*
 * Storage - konfigurasi perangkat di LittleFS (/config.json).
 * Semua field memakai char[] statis (tanpa String) agar heap stabil.
 */
#include <Arduino.h>
#include "Config.h"

struct DeviceConfig {
  char ssid[33];
  char password[65];
  char serverUrl[97];
  char apiKey[65];
  char deviceName[33];
  char apPassword[33];
  void clear() { memset(this, 0, sizeof(*this)); }
};

class Storage {
 public:
  bool begin();                              // mount LittleFS (format jika gagal)
  bool loadConfig(DeviceConfig& out);        // false jika belum ada / korup
  bool saveConfig(const DeviceConfig& in);   // atomik: tulis .tmp lalu rename
  bool deleteConfig();
};

// Ganti file tujuan dengan file temp secara aman (dipakai config & antrean).
bool fsReplace(const char* tmp, const char* dst);
