#pragma once
/*
 * ApiClient - kontrak API backend Laravel (HTTP & HTTPS).
 *   POST /api/device/provision
 *   POST /api/device/heartbeat
 *   POST /api/rfid/catat
 */
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "Config.h"

// Terapkan mode TLS (insecure / fingerprint) + ukuran buffer pada client HTTPS.
void tlsConfigure(WiFiClientSecure& c);

enum class ProvisionStatus : uint8_t { Error, Pending, Active, Disabled };

struct ProvisionResult {
  ProvisionStatus status;
  char pairingCode[16];
  char apiKey[65];
  char deviceName[33];
};

struct HeartbeatInfo {
  int rssi;
  uint32_t freeHeap;
  uint32_t uptime;
  bool rfidOk;
  bool rtcOk;
  uint16_t offlinePending;
};

struct HeartbeatResult {
  int httpCode;
  bool ok;
  uint32_t unixTime;
  char command[20];
  bool otaAvailable;
  char otaVersion[20];
  char otaUrl[200];
};

struct CatatResult {
  int httpCode;        // <=0 : gagal koneksi/timeout
  char status[24];
  char message[64];
  char nama[40];
};

class ApiClient {
 public:
  void configure(const char* serverUrl, const char* apiKey);
  void setApiKey(const char* apiKey);

  ProvisionResult provision();
  bool heartbeat(const HeartbeatInfo& info, HeartbeatResult& out);
  // tanggal/jam boleh nullptr (tap online). Return kode HTTP (atau <=0 jika gagal).
  int catat(const char* uid, const char* tanggal, const char* jam, CatatResult& out);

 private:
  int post(const char* path, bool withKey, const char* body, JsonDocument& resp);
  char _base[97] = {0};
  char _key[65] = {0};
};
