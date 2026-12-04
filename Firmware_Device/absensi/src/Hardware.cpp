#include <Arduino.h>
#include "../include/Hardware.h"
#include "../include/Config.h"

void initHardwarePins() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Set Chip Select SPI ke HIGH agar modul tidak mengganggu bus sebelum diinisialisasi
  pinMode(SS_RFID, OUTPUT);
  digitalWrite(SS_RFID, HIGH);

  pinMode(SS_SD, OUTPUT);
  digitalWrite(SS_SD, HIGH);

  #if (RST_RFID != 255)
  pinMode(RST_RFID, OUTPUT);
  digitalWrite(RST_RFID, HIGH); // Aktifkan RST ke HIGH (bukan power-down)
  #endif
}

void selectRFID() {
  digitalWrite(SS_SD, HIGH);
  digitalWrite(SS_RFID, LOW);
}

void selectSD() {
  digitalWrite(SS_RFID, HIGH);
  digitalWrite(SS_SD, LOW);
}

void deselectAll() {
  digitalWrite(SS_RFID, HIGH);
  digitalWrite(SS_SD, HIGH);
}

void beep() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(150);
  digitalWrite(BUZZER_PIN, LOW);
}
