#pragma once
/*
 * OfflineQueue - antrean absensi offline (JSON Lines) di LittleFS.
 *
 * 1 baris = 1 record: {"uid":"...","tanggal":"YYYY-MM-DD","jam":"HH:MM:SS"}
 *
 * Sync dilakukan per-batch kecil:
 *   loadBatch()   -> baca N record pertama ke RAM
 *   (kirim satu per satu, tandai yang sukses HTTP 200)
 *   commitBatch() -> tulis sisa ke file temp, lalu rename (tahan mati listrik).
 * Jika listrik mati sebelum rename, file asli utuh -> paling buruk record
 * terkirim ulang (server menjawab "sudah_masuk", aman).
 */
#include <Arduino.h>
#include "Config.h"

struct QueueRecord {
  char uid[Cfg::kUidLen];
  char tanggal[11];
  char jam[9];
};

class OfflineQueue {
 public:
  void begin();                       // bersihkan temp + hitung ulang baris
  void recount();
  uint16_t count() const { return _count; }

  // false jika antrean penuh / sisa flash menipis / gagal tulis.
  bool push(const QueueRecord& r);

  // Baca sampai maxN record valid dari awal file.
  // linesConsumed = jumlah baris fisik yang dibaca (termasuk baris rusak).
  uint8_t loadBatch(QueueRecord* out, uint8_t maxN, uint16_t& linesConsumed);

  // Hapus record yang sent[i]==true (dan baris rusak) dari awal file.
  bool commitBatch(const QueueRecord* recs, const bool* sent, uint8_t n, uint16_t linesConsumed);

 private:
  uint16_t _count = 0;
};
