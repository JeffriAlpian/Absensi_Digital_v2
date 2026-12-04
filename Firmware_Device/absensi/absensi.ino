// ===============================================
// PROGRAM ABSENSI RFID ONLINE & OFFLINE (WEMOS D1 MINI)
// Revisi 7: Perbaikan Logika Mode AP & WiFi
// Struktur modular: absensi.ino + include/*.h + src/*.cpp
// ===============================================

#include "include/Config.h"
#include "include/Globals.h"
#include "include/Hardware.h"
#include "include/Storage.h"
#include "include/Display.h"
#include "include/RtcTime.h"
#include "include/Telegram.h"
#include "include/WifiManager.h"
#include "include/WebPortal.h"
#include "include/ServerComm.h"
#include "include/OfflineData.h"

// =============================
// ⚙️ SETUP - LOGIKA DIPERBAIKI & OPTIMALISASI
// =============================
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n\n=== SISTEM ABSENSI RFID WEMOS D1 MINI ===");

  EEPROM.begin(EEPROM_SIZE);

  // Inisialisasi pin aman (Pasifkan CS SPI dan buzzer terlebih dahulu)
  initHardwarePins();

  // Inisialisasi I2C DULU sebelum LCD & RTC
  Wire.begin(SDA_PIN, SCL_PIN);

  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  displayDebug("System Init...", "Please wait", 1500);
  delay(1000);

  // Inisialisasi RTC
  if (rtc.begin()) {
    rtcAvailable = true;
    Serial.println("✅ RTC Found");

    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  } else {
    Serial.println("❌ RTC Not Found!");
    rtcAvailable = false;
  }

  // Load konfigurasi dari EEPROM
  ssid = readFromEEPROM(ADDR_SSID);
  password = readFromEEPROM(ADDR_PASS);
  serverUrl_DomainOnly = readFromEEPROM(ADDR_URL);
  apiKey = readFromEEPROM(ADDR_API);
  deviceName = readFromEEPROM(ADDR_DEVICE);

  // Optimasi WiFi Stack ESP8266
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setOutputPower(WIFI_TX_POWER); // Menurunkan arus puncak agar tidak brownout saat peripheral menyala

  // Bersihkan dan validasi konfigurasi
  ssid.trim();
  password.trim();
  serverUrl_DomainOnly.trim();
  apiKey.trim();
  deviceName.trim();

  if (deviceName == "") deviceName = "RFID_Absensi";
  if (serverUrl_DomainOnly != "") {
    serverUrl_Full = "http://" + serverUrl_DomainOnly + "/api/rfid/catat";
  }

  Serial.println("SSID: " + ssid);
  Serial.println("Device: " + deviceName);
  Serial.println("URL Server: " + serverUrl_Full);

  // ============================================
  // 🔧 1. HUBUNGKAN WIFI DULU SEBELUM SPI / RFID DIAKTIFKAN
  // Menghindari lonjakan arus bersamaan & interferensi RF ke WiFi
  // ============================================
  if (ssid == "") {
    Serial.println("SSID kosong, masuk mode AP");
    startAPConfig();
  } else {
    connectWiFi();

    if (!wifiConnected) {
      Serial.println("❌ WiFi gagal, masuk mode AP");
      displayDebug("WiFi Failed", "Entering AP Mode", 2000);
      delay(2000);
      startAPConfig();
    } else {
      checkInternetConnection();
      if (internetAvailable) {
        syncRTCwithNTP();
      }
    }
  }

  // ============================================
  // 🔧 2. INISIALISASI SPI, RFID & SD CARD SETELAH WIFI SELESAI
  // ============================================
  Serial.println("🔌 Menginisialisasi Bus SPI & Modul Reader...");
  SPI.begin();
  deselectAll();

  // RFID Init
  selectRFID();
  rfid.PCD_Init();
  delay(50);
  byte v = rfid.PCD_ReadRegister(rfid.VersionReg);
  if (v == 0x00 || v == 0xFF) {
    Serial.println("⚠️ Peringatan: RFID RC522 tidak merespons (periksa koneksi pin & solderan)!");
  } else {
    Serial.print("✅ RFID RC522 Siap. Versi Firmware: 0x");
    Serial.println(v, HEX);
  }
  deselectAll();

  // SD Card Init
  selectSD();
  if (!SD.begin(SS_SD)) {
    Serial.println("❌ SD Card Error / Tidak Terpasang!");
    displayDebug("SD Card Error", "Check Card", 1500);
  } else {
    Serial.println("💾 SD Card Ready");
  }
  deselectAll();

  // JIKA TIDAK DI MODE AP, tampilkan Ready to Scan
  if (!apModeActive) {
    displayReady();
    Serial.println("✅ System ready, waiting for RFID card...");
  }
}

// =============================
// 🔁 LOOP
// =============================
void loop() {
  // Handle web server jika di AP mode
  if (apModeActive) {
    server.handleClient();
    dnsServer.processNextRequest();
    return;
  }

  // Tambahkan ini agar NTP selalu update waktunya dari internet
  if (wifiConnected && internetAvailable) {
    timeClient.update();
  }

  // Cek jika perlu kembali ke Ready to Scan
  if (returningToReady && millis() > readyReturnTime) {
    displayReady();
  }

  // Cek koneksi WiFi berkala setiap 30 detik
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 30000) {
    checkWiFiAndInternet();
    lastCheck = millis();
  }

  // Auto-sync RTC setiap 1 jam jika internet tersedia
  if (internetAvailable && millis() - lastSyncTime > SYNC_INTERVAL) {
    syncRTCwithNTP();
  }

  // Update status display setiap 3 detik
  static unsigned long statusUpdate = 0;
  if (millis() - statusUpdate > 3000) {
    updateStatusDisplay();
    statusUpdate = millis();
  }

  // Baca kartu RFID
  selectRFID();
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    deselectAll();
    delay(50);
    return;
  }

  // Baca UID kartu
  uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  deselectAll();

  // Logika kartu reset
  if (uid == UID_RESET) {
    resetSystemEEPROM();
    return;
  }

  Serial.println("🎫 UID Kartu: " + uid);
  displayDebug("Card Detected", "Processing...", 1500);

  // Buat JSON untuk dikirim
  String jsonData = "{\"api_key\":\"" + apiKey + "\",\"uid\":\"" + uid + "\"}";

  // LOGIKA: Selalu simpan data offline dulu
  saveOfflineData(jsonData);

  // Coba kirim ke server jika WiFi tersedia DAN internet tersedia
  if (WiFi.status() == WL_CONNECTED && internetAvailable) {
    if (sendData(jsonData)) {
      // Jika berhasil, hapus dari data offline
      removeFromOfflineData(uid);
    } else {
      // Jika gagal kirim, cek ulang koneksi internet
      internetAvailable = false;
      displayDebug("Send Failed", "Saved Offline", 2000);
      beep();
    }
  } else {
    displayDebug("Offline Mode", "Data Saved", 2000);
    beep();
  }
}
