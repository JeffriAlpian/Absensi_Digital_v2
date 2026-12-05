#include "../include/RfidReader.h"

RfidReader::RfidReader() : _mfrc(PIN_RFID_SS, PIN_RFID_RST) {}

bool RfidReader::begin() {
  SPI.begin();            // SCK=D5, MISO=D6, MOSI=D7
  _mfrc.PCD_Init();
  delay(4);
  _ok = false;
  checkHealth();
  DBG("[RFID] ok=%d", _ok);
  return _ok;
}

bool RfidReader::checkHealth() {
  byte v = _mfrc.PCD_ReadRegister(MFRC522::VersionReg);
  bool good = (v != 0x00 && v != 0xFF);      // 0x00/0xFF = tidak ada respons di bus SPI
  if (good && !_ok) {                         // modul baru pulih -> init ulang
    _mfrc.PCD_Init();
    delay(4);
  }
  _ok = good;
  return _ok;
}

bool RfidReader::poll(char* uidOut, size_t cap) {
  if (!_ok) return false;
  if (!_mfrc.PICC_IsNewCardPresent()) return false;
  if (!_mfrc.PICC_ReadCardSerial()) return false;

  size_t n = _mfrc.uid.size;
  if (n * 2 + 1 > cap) n = (cap - 1) / 2;
  for (size_t i = 0; i < n; i++) snprintf(uidOut + i * 2, 3, "%02X", _mfrc.uid.uidByte[i]);
  uidOut[n * 2] = 0;

  _mfrc.PICC_HaltA();
  _mfrc.PCD_StopCrypto1();
  return true;
}
