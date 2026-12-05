#include "../include/ApiClient.h"
#include "../include/Util.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <memory>

void tlsConfigure(WiFiClientSecure& c) {
#if TLS_INSECURE
  c.setInsecure();
#else
  c.setFingerprint(TLS_FINGERPRINT);
#endif
  c.setBufferSizes(TLS_RX_BUF, TLS_TX_BUF);
}

void ApiClient::configure(const char* serverUrl, const char* apiKey) {
  copyStr(_base, sizeof(_base), serverUrl);
  size_t n = strlen(_base);
  while (n > 0 && _base[n - 1] == '/') _base[--n] = 0;   // buang '/' di akhir
  setApiKey(apiKey);
}

void ApiClient::setApiKey(const char* apiKey) { copyStr(_key, sizeof(_key), apiKey); }

// POST JSON. Return kode HTTP, atau nilai negatif jika gagal sebelum/saat koneksi.
int ApiClient::post(const char* path, bool withKey, const char* body, JsonDocument& resp) {
  if (WiFi.status() != WL_CONNECTED) return -100;
  if (!_base[0]) return -103;

  char url[170];
  snprintf(url, sizeof(url), "%s%s", _base, path);
  const bool https = strncmp(url, "https://", 8) == 0;

  HTTPClient http;
  http.setTimeout((uint16_t)Cfg::kHttpTimeoutMs);
  http.useHTTP10(true);     // hindari chunked encoding -> body mudah dibaca
  http.setReuse(false);

  WiFiClient plain;
  std::unique_ptr<WiFiClientSecure> secure;
  bool began;
  if (https) {
    if (ESP.getFreeHeap() < MIN_HEAP_TLS) { DBG("[API] heap rendah utk TLS"); return -101; }
    secure.reset(new WiFiClientSecure());
    tlsConfigure(*secure);
    began = http.begin(*secure, url);
  } else {
    began = http.begin(plain, url);
  }
  if (!began) return -102;

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Accept", "application/json");
  if (withKey) http.addHeader("X-API-Key", _key);

  int code = http.POST((uint8_t*)body, strlen(body));
  DBG("[API] POST %s -> %d", path, code);

  if (code > 0) {
    int sz = http.getSize();
    if (sz < 0 || sz <= 2048) {
      String payload = http.getString();     // satu String pendek, langsung dibebaskan
      if (payload.length() > 0 && payload.length() <= 2048) deserializeJson(resp, payload);
    }
  }
  http.end();
  return code;
}

// ---------------------------------------------------------------- provision
ProvisionResult ApiClient::provision() {
  ProvisionResult r;
  memset(&r, 0, sizeof(r));
  r.status = ProvisionStatus::Error;

  uint8_t mac[6];
  WiFi.macAddress(mac);
  char macStr[18];
  snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  char body[112];
  snprintf(body, sizeof(body), "{\"mac_address\":\"%s\",\"fw_version\":\"%s\"}", macStr, FW_VERSION);

  JsonDocument doc;
  int code = post("/api/device/provision", false, body, doc);

  if (code == 403) { r.status = ProvisionStatus::Disabled; return r; }
  if (code < 200 || code >= 300) return r;

  const char* st = doc["status"] | "";
  if (strcmp(st, "active") == 0) {
    copyStr(r.apiKey, sizeof(r.apiKey), doc["api_key"] | "");
    copyStr(r.deviceName, sizeof(r.deviceName), doc["device_name"] | "");
    if (r.apiKey[0]) r.status = ProvisionStatus::Active;
  } else if (strcmp(st, "pending") == 0) {
    r.status = ProvisionStatus::Pending;
    if (doc["pairing_code"].is<const char*>())
      copyStr(r.pairingCode, sizeof(r.pairingCode), doc["pairing_code"].as<const char*>());
    else if (!doc["pairing_code"].isNull())
      snprintf(r.pairingCode, sizeof(r.pairingCode), "%ld", doc["pairing_code"].as<long>());
    copyStr(r.deviceName, sizeof(r.deviceName), doc["device_name"] | "");
  } else if (strcmp(st, "disabled") == 0) {
    r.status = ProvisionStatus::Disabled;
  }
  return r;
}

// ---------------------------------------------------------------- heartbeat
bool ApiClient::heartbeat(const HeartbeatInfo& info, HeartbeatResult& out) {
  memset(&out, 0, sizeof(out));

  JsonDocument req;
  req["api_key"] = _key;
  req["rssi"] = info.rssi;
  req["free_heap"] = info.freeHeap;
  req["uptime"] = info.uptime;
  req["rfid_ok"] = info.rfidOk;
  req["rtc_ok"] = info.rtcOk;
  req["offline_pending_count"] = info.offlinePending;
  req["fw_version"] = FW_VERSION;
  char body[256];
  serializeJson(req, body, sizeof(body));

  JsonDocument doc;
  out.httpCode = post("/api/device/heartbeat", true, body, doc);
  if (out.httpCode != 200) return false;

  out.ok = true;
  out.unixTime = doc["unix_time"] | 0UL;
  copyStr(out.command, sizeof(out.command), doc["command"] | "");   // null -> ""
  out.otaAvailable = doc["ota"]["available"] | false;
  copyStr(out.otaVersion, sizeof(out.otaVersion), doc["ota"]["version"] | "");
  copyStr(out.otaUrl, sizeof(out.otaUrl), doc["ota"]["url"] | "");
  return true;
}

// ---------------------------------------------------------------- catat
int ApiClient::catat(const char* uid, const char* tanggal, const char* jam, CatatResult& out) {
  memset(&out, 0, sizeof(out));

  JsonDocument req;
  req["api_key"] = _key;
  req["uid"] = uid;
  if (tanggal && jam) {            // pengiriman ulang dari antrean offline
    req["tanggal"] = tanggal;
    req["jam"] = jam;
  }
  char body[200];
  serializeJson(req, body, sizeof(body));

  JsonDocument doc;
  out.httpCode = post("/api/rfid/catat", true, body, doc);
  if (out.httpCode > 0) {
    copyStr(out.status, sizeof(out.status), doc["status"] | "");
    copyStr(out.message, sizeof(out.message), doc["message"] | "");
    copyStr(out.nama, sizeof(out.nama), doc["nama"] | "");
    toLcdAscii(out.message);
    toLcdAscii(out.nama);
  }
  return out.httpCode;
}
