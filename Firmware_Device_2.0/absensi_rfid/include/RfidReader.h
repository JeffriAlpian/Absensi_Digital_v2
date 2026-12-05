#pragma once
/*
 * RfidReader - MFRC522 via SPI hardware (SCK=D5, MISO=D6, MOSI=D7).
 * Bus SPI eksklusif untuk RC522 (tanpa SD card).
 */
#include <Arduino.h>
#include <MFRC522.h>
#include "Config.h"

class RfidReader {
 public:
  RfidReader();
  bool begin();                                // init SPI + RC522
  bool checkHealth();                          // baca VersionReg; re-init jika modul pulih
  bool ok() const { return _ok; }
  // Non-blocking. true jika ada kartu baru; uid = hex huruf besar tanpa pemisah.
  bool poll(char* uidOut, size_t cap);

 private:
  MFRC522 _mfrc;
  bool _ok = false;
};
