# Absensi Digital RFID — Firmware v2.1.0 (Wemos D1 Mini / ESP8266)

## Struktur folder
```
absensi_rfid/                  <- nama folder HARUS sama dengan nama .ino (syarat Arduino IDE)
├── absensi_rfid.ino           <- setup()/loop() tipis
├── platformio.ini
├── include/
│   ├── Config.h               pinout, FW_VERSION, UID_RESET, batas & timing
│   ├── Util.h                 helper string/waktu (tanpa String)
│   ├── Storage.h              /config.json (LittleFS, tulis atomik)
│   ├── OfflineQueue.h         /offline_queue.jsonl (batch + temp + rename)
│   ├── Display.h              LCD 16x2 (update per-baris, tanpa clear)
│   ├── Clock.h                DS3231 + sinkron unix_time / NTP cadangan
│   ├── Buzzer.h               buzzer non-blocking (GPIO16)
│   ├── RfidReader.h           MFRC522 + health check VersionReg
│   ├── ApiClient.h            provision / heartbeat / catat (HTTP & HTTPS)
│   ├── OtaManager.h           OTA HTTP/HTTPS
│   ├── Portal.h               captive portal (SSID, password, server URL)
│   └── App.h                  state machine utama
└── src/                       implementasi (*.cpp) tiap modul di atas
```

## Library (Arduino IDE: Library Manager)
- MFRC522 (miguelbalboa)
- LiquidCrystal I2C (marcoschwartz atau Frank de Brabander)
- RTClib (Adafruit) + Adafruit BusIO
- ArduinoJson **v7.x**
- Board package: **esp8266 core 3.x** (LittleFS, BearSSL)

PlatformIO menginstal semuanya otomatis dari `lib_deps`.

## Upload pertama kali

### Arduino IDE
1. Board: **LOLIN(WEMOS) D1 R2 & mini**
2. Tools → **Flash Size: "4MB (FS:2MB OTA:~1019KB)"**
3. Tools → CPU Frequency: 160 MHz (opsional, mempercepat TLS)
4. Upload sketch. **Tidak perlu upload data LittleFS**: filesystem diformat otomatis saat boot pertama.
5. Buka Serial Monitor 115200 untuk log.

### PlatformIO
```
pio run -t upload
pio device monitor
```
`platformio.ini` sudah memakai `eagle.flash.4m2m.ld` (LittleFS 2MB) dan `board_build.filesystem = littlefs`.
Untuk perangkat bekas yang flash-nya berisi data lama, jalankan `pio run -t erase` sebelum upload.

### Alur setelah flash
1. Config belum ada → AP `Absensi-XXXXXX` (WPA2, password awal `12345678`, tampil di LCD).
2. Buka `192.168.4.1` → pilih SSID, isi password WiFi dan Server URL → Simpan → restart.
3. Perangkat memanggil `/api/device/provision`, LCD menampilkan **Pair Code**, lalu tunggu persetujuan admin.
4. Setelah `active`, `api_key` & `device_name` disimpan otomatis → **Ready to Scan**.

## Build .bin untuk OTA
1. **Naikkan `FW_VERSION`** di `include/Config.h` (mis. `"2.1.1"`). Jika tidak dinaikkan dan server mengirim
   `ota.version` yang berbeda dari versi yang terpasang, perangkat akan mengunduh ulang tiap heartbeat.
2. Arduino IDE: **Sketch → Export Compiled Binary** → pakai file `absensi_rfid.ino.bin` (bukan `.with_bootloader`).
   PlatformIO: `pio run` → `.pio/build/d1_mini/firmware.bin`.
3. Taruh `.bin` di server (HTTP/HTTPS) dan isi `ota.url` + `ota.version` pada respons heartbeat.
4. Ukuran `.bin` harus muat di area OTA (~1MB pada skema 4m2m).

## Catatan penting
- **Kartu reset**: ubah `UID_RESET` di `Config.h` ke UID kartu admin. Tap 2x dalam 5 detik → `/config.json` dihapus → AP Mode. Antrean offline tidak dihapus.
- **Buzzer** harus tipe *aktif* (GPIO16 tidak mendukung `tone()`/PWM).
- **D3/D4** adalah strapping pin boot; jangan beri pull-down eksternal.
- **RC522** bekerja di 3.3V. LCD I2C umumnya 5V; pastikan level I2C aman atau gunakan modul 3.3V.
- **TLS**: default `TLS_INSECURE 1` (tanpa verifikasi sertifikat). Untuk produksi, set 0 dan isi `TLS_FINGERPRINT`.
- **Antrean offline**: maks 500 record dan sisa flash minimal 64KB. Jika waktu RTC belum valid, tap offline ditolak (tampil `RTC Error`) agar tidak ada timestamp keliru.
- Saat AP Mode, tap kartu tetap dicatat ke antrean (bila `api_key` sudah ada). AP tanpa aktivitas 3 menit dengan config valid akan restart untuk mencoba konek ulang.
