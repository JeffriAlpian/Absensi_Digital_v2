#include "../include/OtaManager.h"
#include "../include/ApiClient.h"
#include "../include/Config.h"
#include <ESP8266WiFi.h>
#include <ESP8266httpUpdate.h>
#include <memory>

static Display* g_lcd = nullptr;
static int g_lastPct = -1;

static void onProgress(int cur, int total) {
  if (!g_lcd || total <= 0) return;
  int pct = (int)(((int64_t)cur * 100) / total);
  if (pct == g_lastPct || ((pct % 5) != 0 && pct != 100)) return;
  g_lastPct = pct;
  char l2[17];
  snprintf(l2, sizeof(l2), "Flash %d%%", pct);
  g_lcd->show("Updating OS...", l2);
}

bool OtaManager::run(Display& lcd, const char* url, const char* version) {
  char l2[17];
  snprintf(l2, sizeof(l2), "v%s", version);
  lcd.show("Updating OS...", l2);
  DBG("[OTA] %s", url);

  const bool https = strncmp(url, "https://", 8) == 0;
  if (https && ESP.getFreeHeap() < MIN_HEAP_TLS) {
    lcd.hold("OTA Gagal", "Heap rendah", 3000);
    return false;
  }

  g_lcd = &lcd;
  g_lastPct = -1;
  ESPhttpUpdate.rebootOnUpdate(true);
  ESPhttpUpdate.onProgress(onProgress);

  auto ret = HTTP_UPDATE_FAILED;
  if (https) {
    std::unique_ptr<WiFiClientSecure> c(new WiFiClientSecure());
    tlsConfigure(*c);
    ret = ESPhttpUpdate.update(*c, url);
  } else {
    WiFiClient c;
    ret = ESPhttpUpdate.update(c, url);
  }
  g_lcd = nullptr;

  if (ret == HTTP_UPDATE_OK) return true;   // normalnya sudah reboot sebelum sampai sini

  if (ret == HTTP_UPDATE_NO_UPDATES) {
    lcd.hold("OTA: Tdk Ada", "Update", 3000);
  } else {
    snprintf(l2, sizeof(l2), "Err %d", ESPhttpUpdate.getLastError());
    DBG("[OTA] gagal: %s", ESPhttpUpdate.getLastErrorString().c_str());
    lcd.hold("OTA Gagal", l2, 3000);
  }
  return false;
}
