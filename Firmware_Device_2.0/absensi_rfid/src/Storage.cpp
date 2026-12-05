#include "../include/Storage.h"
#include "../include/Util.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

bool fsReplace(const char* tmp, const char* dst) {
  // littlefs: rename() menimpa tujuan secara atomik.
  if (LittleFS.rename(tmp, dst)) return true;
  // Fallback bila implementasi tidak menimpa tujuan.
  LittleFS.remove(dst);
  return LittleFS.rename(tmp, dst);
}

bool Storage::begin() {
  if (!LittleFS.begin()) {
    DBG("[FS] mount gagal, format...");
    LittleFS.format();
    if (!LittleFS.begin()) return false;
  }
  LittleFS.remove(PATH_CONFIG_TMP);  // sisa penulisan yang terputus (file asli tetap utuh)
  return true;
}

bool Storage::loadConfig(DeviceConfig& out) {
  out.clear();
  File f = LittleFS.open(PATH_CONFIG, "r");
  if (!f) return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    DBG("[FS] config.json korup: %s", err.c_str());
    return false;
  }

  copyStr(out.ssid,       sizeof(out.ssid),       doc["ssid"] | "");
  copyStr(out.password,   sizeof(out.password),   doc["password"] | "");
  copyStr(out.serverUrl,  sizeof(out.serverUrl),  doc["server_url"] | "");
  copyStr(out.apiKey,     sizeof(out.apiKey),     doc["api_key"] | "");
  copyStr(out.deviceName, sizeof(out.deviceName), doc["device_name"] | "");
  copyStr(out.apPassword, sizeof(out.apPassword), doc["ap_password"] | "");
  if (strlen(out.apPassword) < 8) copyStr(out.apPassword, sizeof(out.apPassword), Cfg::kApDefaultPass);
  return true;
}

bool Storage::saveConfig(const DeviceConfig& in) {
  JsonDocument doc;
  doc["ssid"]        = in.ssid;
  doc["password"]    = in.password;
  doc["server_url"]  = in.serverUrl;
  doc["api_key"]     = in.apiKey;
  doc["device_name"] = in.deviceName;
  doc["ap_password"] = in.apPassword;

  File f = LittleFS.open(PATH_CONFIG_TMP, "w");
  if (!f) return false;
  size_t n = serializeJson(doc, f);
  f.close();
  if (n == 0) { LittleFS.remove(PATH_CONFIG_TMP); return false; }
  return fsReplace(PATH_CONFIG_TMP, PATH_CONFIG);
}

bool Storage::deleteConfig() {
  LittleFS.remove(PATH_CONFIG_TMP);
  return LittleFS.remove(PATH_CONFIG);
}
