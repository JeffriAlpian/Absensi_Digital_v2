#include "../include/Buzzer.h"
#include "../include/Util.h"

static const uint16_t P_OK[]      = {120};
static const uint16_t P_DOUBLE[]  = {80, 80, 80};
static const uint16_t P_ERROR[]   = {300, 120, 300};
static const uint16_t P_SUCCESS[] = {100, 80, 100, 80, 250};
static const uint16_t P_ALERT[]   = {60, 60, 60, 60, 60, 60, 60};

void Buzzer::begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  set(false);
}

void Buzzer::set(bool on) { digitalWrite(PIN_BUZZER, on ? HIGH : LOW); }

void Buzzer::play(Beep p) {
  switch (p) {
    case Beep::Ok:      _seq = P_OK;      _len = sizeof(P_OK)      / sizeof(uint16_t); break;
    case Beep::Double:  _seq = P_DOUBLE;  _len = sizeof(P_DOUBLE)  / sizeof(uint16_t); break;
    case Beep::Error:   _seq = P_ERROR;   _len = sizeof(P_ERROR)   / sizeof(uint16_t); break;
    case Beep::Success: _seq = P_SUCCESS; _len = sizeof(P_SUCCESS) / sizeof(uint16_t); break;
    case Beep::Alert:   _seq = P_ALERT;   _len = sizeof(P_ALERT)   / sizeof(uint16_t); break;
  }
  _idx = 0;
  set(true);
  _next = millis() + _seq[0];
}

void Buzzer::update() {
  if (!_seq) return;
  uint32_t now = millis();
  if (!isDue(now, _next)) return;
  _idx++;
  if (_idx >= _len) { set(false); _seq = nullptr; return; }
  set((_idx & 1) == 0);
  _next = now + _seq[_idx];
}
