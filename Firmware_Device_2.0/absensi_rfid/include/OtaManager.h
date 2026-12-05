#pragma once
/*
 * OtaManager - OTA via HTTP/HTTPS memakai ESP8266httpUpdate.
 * Jika sukses, perangkat reboot otomatis (fungsi tidak kembali).
 */
#include <Arduino.h>
#include "Display.h"

class OtaManager {
 public:
  // Return false jika gagal (operasi normal dilanjutkan).
  bool run(Display& lcd, const char* url, const char* version);
};
