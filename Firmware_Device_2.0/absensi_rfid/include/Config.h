#pragma once
/*
 * Config.h - semua konstanta, pinout, dan batas runtime.
 */
#include <Arduino.h>

#define FW_VERSION "2.1.0"

// ---------- Debug serial ----------
#ifndef DEBUG_SERIAL
#define DEBUG_SERIAL 1
#endif
#if DEBUG_SERIAL
  #define DBG(fmt, ...) Serial.printf_P(PSTR(fmt "\n"), ##__VA_ARGS__)
#else
  #define DBG(fmt, ...) do {} while (0)
#endif

// ---------- Pinout ----------
// Catatan: D3 (GPIO0) & D4 (GPIO2) adalah strapping pin; keduanya harus HIGH saat boot.
// Modul RC522 normalnya tidak menahan keduanya LOW, tetapi jangan pasang pull-down.
#define PIN_RFID_SS   D4   // GPIO2
#define PIN_RFID_RST  D3   // GPIO0
// SCK=D5, MOSI=D7, MISO=D6 (SPI hardware default, eksklusif untuk RC522)
#define PIN_I2C_SDA   D2   // GPIO4
#define PIN_I2C_SCL   D1   // GPIO5
#define PIN_BUZZER    D0   // GPIO16 (hanya digitalWrite -> gunakan buzzer AKTIF)

#define LCD_I2C_ADDR  0x27
#define RTC_I2C_ADDR  0x68

// ---------- Kartu reset ----------
// UID kartu fisik untuk menghapus /config.json (tap 2x dalam 5 detik).
// GANTI dengan UID kartu milik admin! Format: hex huruf besar tanpa pemisah.
#define UID_RESET "DEADBEEF"

// ---------- Path LittleFS ----------
#define PATH_CONFIG     "/config.json"
#define PATH_CONFIG_TMP "/config.tmp"
#define PATH_QUEUE      "/offline_queue.jsonl"
#define PATH_QUEUE_TMP  "/offline_queue.tmp"

// ---------- TLS (HTTPS) ----------
// 1 = setInsecure() (tanpa verifikasi sertifikat; mudah, tapi rentan MITM)
// 0 = pakai fingerprint SHA-1 sertifikat server (isi TLS_FINGERPRINT)
#define TLS_INSECURE 1
#ifndef TLS_FINGERPRINT
#define TLS_FINGERPRINT ""   // contoh: "AA BB CC ... (20 byte hex)"
#endif
// Buffer BearSSL. 4096/1024 hemat heap & umumnya cukup. Jika handshake gagal
// pada server tertentu, naikkan RX ke 16384 (butuh ~+12KB heap).
#define TLS_RX_BUF 4096
#define TLS_TX_BUF 1024
#define MIN_HEAP_TLS 20000

namespace Cfg {
constexpr uint32_t kWifiConnectTimeoutMs = 20000;
constexpr uint32_t kProvisionPollMs      = 10000;
constexpr uint32_t kDisabledPollMs       = 30000;
constexpr uint32_t kHeartbeatMs          = 300000UL;  // 5 menit
constexpr uint32_t kHeartbeatRetryMs     = 60000UL;   // jika heartbeat gagal
constexpr uint32_t kHttpTimeoutMs        = 6000;

// Antrean offline
constexpr uint16_t kQueueMaxRecords      = 500;
constexpr uint32_t kQueueMinFreeBytes    = 65536UL;   // sisa LittleFS minimal (juga untuk file temp)
constexpr uint8_t  kSyncBatch            = 5;         // record per putaran sync (1 rewrite file / batch)
constexpr uint32_t kSyncGapMs            = 400;       // jeda antar request sync
constexpr uint32_t kSyncRetryMs          = 60000UL;
constexpr uint32_t kSyncAuthRetryMs      = 300000UL;  // jika 401/403

// UI & RFID
constexpr uint32_t kResultHoldMs         = 2000;
constexpr uint32_t kRfidPollMs           = 50;
constexpr uint32_t kRfidHealthMs         = 30000UL;
constexpr uint32_t kServerBackoffMs      = 15000UL;   // setelah server gagal, tap langsung ke antrean
constexpr uint32_t kResetConfirmMs       = 5000;
constexpr uint32_t kPortalIdleRestartMs  = 180000UL;  // AP tanpa aktivitas -> coba konek ulang

// Waktu
constexpr uint32_t kWibOffsetSec         = 25200UL;   // UTC+7
constexpr uint32_t kMinValidUnix         = 1735689600UL; // 2025-01-01

constexpr uint8_t  kUidLen               = 21;        // 10 byte hex + NUL
constexpr const char* kApDefaultPass     = "12345678";
}  // namespace Cfg
