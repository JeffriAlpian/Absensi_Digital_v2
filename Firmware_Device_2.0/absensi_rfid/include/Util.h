#pragma once
#include <Arduino.h>
#include <string.h>

// Salin string dengan batas & selalu NUL-terminated.
inline void copyStr(char* dst, size_t cap, const char* src) {
  if (!cap) return;
  if (!src) { dst[0] = 0; return; }
  strncpy(dst, src, cap - 1);
  dst[cap - 1] = 0;
}

// Ubah teks (mis. UTF-8) menjadi ASCII aman untuk LCD (in-place).
inline void toLcdAscii(char* s) {
  char* w = s;
  for (char* r = s; *r; ++r) {
    uint8_t c = (uint8_t)*r;
    if (c >= 0x80) {
      if (c >= 0xC0) *w++ = '?';   // lead byte -> satu '?', continuation byte dilewati
      continue;
    }
    *w++ = (c >= 32 && c < 127) ? (char)c : ' ';
  }
  *w = 0;
}

// Perbandingan waktu aman terhadap overflow millis().
inline bool isDue(uint32_t now, uint32_t t)        { return (int32_t)(now - t) >= 0; }
inline bool isTimeBefore(uint32_t now, uint32_t t) { return (int32_t)(now - t) < 0; }
