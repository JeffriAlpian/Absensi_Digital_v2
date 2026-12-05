#include "../include/OfflineQueue.h"
#include "../include/Storage.h"
#include "../include/Util.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

static constexpr size_t kLineMax = 128;

// Baca 1 baris ke buf. Return: -1 = EOF, 0 = baris kosong/terlalu panjang, >0 = panjang.
static int readLine(File& f, char* buf, size_t cap) {
  if (!f.available()) return -1;
  size_t len = 0;
  bool overflow = false;
  while (f.available()) {
    int c = f.read();
    if (c < 0 || c == '\n') break;
    if (c == '\r') continue;
    if (len < cap - 1) buf[len++] = (char)c; else overflow = true;
  }
  buf[len] = 0;
  if (overflow) { buf[0] = 0; return 0; }
  return (int)len;
}

static int formatRecord(char* out, size_t cap, const QueueRecord& r) {
  return snprintf(out, cap, "{\"uid\":\"%s\",\"tanggal\":\"%s\",\"jam\":\"%s\"}\n",
                  r.uid, r.tanggal, r.jam);
}

static bool parseRecord(const char* line, QueueRecord& r) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return false;
  const char* uid = doc["uid"];
  const char* tgl = doc["tanggal"];
  const char* jam = doc["jam"];
  if (!uid || !tgl || !jam) return false;
  if (!uid[0] || strlen(tgl) != 10 || strlen(jam) != 8) return false;
  copyStr(r.uid, sizeof(r.uid), uid);
  copyStr(r.tanggal, sizeof(r.tanggal), tgl);
  copyStr(r.jam, sizeof(r.jam), jam);
  return true;
}

void OfflineQueue::begin() {
  LittleFS.remove(PATH_QUEUE_TMP);  // sisa commit yang terputus
  recount();
}

void OfflineQueue::recount() {
  _count = 0;
  File f = LittleFS.open(PATH_QUEUE, "r");
  if (!f) return;
  char line[kLineMax];
  int n;
  while ((n = readLine(f, line, sizeof(line))) >= 0) {
    if (n > 0) _count++;
  }
  f.close();
}

bool OfflineQueue::push(const QueueRecord& r) {
  if (_count >= Cfg::kQueueMaxRecords) {
    DBG("[Q] penuh (%u)", _count);
    return false;
  }
  FSInfo fs;
  if (LittleFS.info(fs) && (fs.totalBytes - fs.usedBytes) < Cfg::kQueueMinFreeBytes) {
    DBG("[Q] sisa flash menipis");
    return false;
  }
  File f = LittleFS.open(PATH_QUEUE, "a");
  if (!f) return false;
  char line[kLineMax];
  int len = formatRecord(line, sizeof(line), r);
  size_t w = f.write((const uint8_t*)line, (size_t)len);
  f.close();
  if (len <= 0 || w != (size_t)len) return false;
  _count++;
  return true;
}

uint8_t OfflineQueue::loadBatch(QueueRecord* out, uint8_t maxN, uint16_t& consumed) {
  consumed = 0;
  File f = LittleFS.open(PATH_QUEUE, "r");
  if (!f) return 0;
  uint8_t n = 0;
  char line[kLineMax];
  while (n < maxN) {
    int len = readLine(f, line, sizeof(line));
    if (len < 0) break;
    consumed++;
    if (len > 0 && parseRecord(line, out[n])) n++;   // baris rusak ikut "consumed" -> dibuang saat commit
  }
  f.close();
  return n;
}

bool OfflineQueue::commitBatch(const QueueRecord* recs, const bool* sent, uint8_t n, uint16_t consumed) {
  uint8_t sentCount = 0;
  for (uint8_t i = 0; i < n; i++) if (sent[i]) sentCount++;
  const uint16_t dropped = consumed - n;           // baris rusak
  if (sentCount == 0 && dropped == 0) return true; // tidak ada perubahan, hemat tulis flash

  File src = LittleFS.open(PATH_QUEUE, "r");
  if (!src) { recount(); return false; }
  File dst = LittleFS.open(PATH_QUEUE_TMP, "w");
  if (!dst) { src.close(); return false; }

  char line[kLineMax];
  // Lewati baris yang sudah dibaca pada loadBatch (baris baru hasil push() ada setelahnya).
  for (uint16_t i = 0; i < consumed; i++) {
    if (readLine(src, line, sizeof(line)) < 0) break;
  }

  uint16_t total = 0;
  bool ok = true;
  // 1) record batch yang BELUM terkirim (urutan dipertahankan)
  for (uint8_t i = 0; i < n; i++) {
    if (sent[i]) continue;
    char out[kLineMax];
    int len = formatRecord(out, sizeof(out), recs[i]);
    ok = ok && (dst.write((const uint8_t*)out, (size_t)len) == (size_t)len);
    total++;
  }
  // 2) sisa file
  int len;
  while ((len = readLine(src, line, sizeof(line))) >= 0) {
    if (len == 0) continue;
    ok = ok && (dst.write((const uint8_t*)line, (size_t)len) == (size_t)len);
    ok = ok && (dst.write((uint8_t)'\n') == 1);
    total++;
  }
  src.close();
  dst.close();

  if (!ok) {
    LittleFS.remove(PATH_QUEUE_TMP);   // file asli tidak disentuh
    return false;
  }
  if (total == 0) {
    LittleFS.remove(PATH_QUEUE_TMP);
    LittleFS.remove(PATH_QUEUE);
    _count = 0;
    return true;
  }
  if (!fsReplace(PATH_QUEUE_TMP, PATH_QUEUE)) {
    recount();
    return false;
  }
  _count = total;
  return true;
}
