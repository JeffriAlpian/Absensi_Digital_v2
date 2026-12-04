#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// =============================
// 🔹 PIN KONFIGURASI
// =============================
#define SS_RFID D4       // GPIO2 (Boot strap: CS RFID)
#define RST_RFID D3      // GPIO0 (Boot strap: jika RC522 bikin gagal boot/WiFi, hubungkan RST RC522 ke 3.3V lalu ubah ke 255)
#define SS_SD D8         // GPIO15 (Boot strap: CS SD Card)
#define SDA_PIN D2       // GPIO4 (I2C SDA: LCD & RTC)
#define SCL_PIN D1       // GPIO5 (I2C SCL: LCD & RTC)
#define BUZZER_PIN D0    // GPIO16 (Buzzer)

// MFRC522       NodeMCU / Wemos D1 Mini
// ---------     ------------------------
// SDA (SS) → D4 (GPIO2)
// SCK      → D5 (GPIO14)
// MOSI     → D7 (GPIO13)
// MISO     → D6 (GPIO12)
// RST      → D3 (GPIO0) atau sambungkan langsung ke 3.3V
// GND      → GND
// 3.3V     → 3.3V  ⚠️ Jangan pakai 5V!

// =============================
// 🔹 KONFIGURASI DAYA & WIFI
// =============================
#define WIFI_TX_POWER 17.5f  // dBm (Turunkan dari 20.5dBm untuk mencegah brownout/drop tegangan saat WiFi aktif)
#define WIFI_TIMEOUT_SEC 20  // Waktu tunggu koneksi WiFi sebelum fallback ke mode AP

// =============================
// 🔹 KONFIGURASI ACCESS POINT
// =============================
extern const char *apSSID;
extern const char *apPASS;

// =============================
// 🔹 KARTU RESET
// =============================
extern const String UID_RESET;

// =========================
// 📦 EEPROM Layout
// =========================
#define EEPROM_SIZE 512
#define ADDR_SSID 0
#define ADDR_PASS 100
#define ADDR_URL 200
#define ADDR_API 400
#define ADDR_DEVICE 300

// =============================
// 🔹 KONFIGURASI TELEGRAM BOT
// =============================
extern const String TELEGRAM_BOT_TOKEN;
extern const String TELEGRAM_CHAT_ID;

// =============================
// 🔹 KONFIGURASI NTP
// =============================
#define NTP_SERVER "id.pool.ntp.org"
#define NTP_OFFSET 25200
#define NTP_UPDATE_INTERVAL 60000
#define SYNC_INTERVAL 3600000UL

#endif  // CONFIG_H
