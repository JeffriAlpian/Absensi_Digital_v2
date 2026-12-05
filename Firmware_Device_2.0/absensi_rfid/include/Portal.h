#pragma once
/*
 * Portal - captive portal AP Mode (192.168.4.1).
 * Form hanya berisi: SSID (scan), Password WiFi, Server URL.
 * API Key & Nama Device TIDAK diminta (didapat dari auto-provisioning).
 */
#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include "Config.h"
#include "Storage.h"

class Portal {
 public:
  Portal(Storage& storage, DeviceConfig& cfg);
  void begin(const char* apSsid, const char* apPass);
  void loop();
  bool saved() const { return _saved; }
  bool shouldRestart() const;
  uint32_t idleMs(uint32_t now) const { return now - _lastActivity; }

 private:
  void handleRoot();
  void handleScan();
  void handleSave();
  void handleNotFound();
  void sendEscaped(const char* s);
  void touch() { _lastActivity = millis(); }

  Storage& _storage;
  DeviceConfig& _cfg;
  ESP8266WebServer _server;
  DNSServer _dns;
  uint32_t _lastActivity = 0;
  bool _saved = false;
  uint32_t _restartAt = 0;
};
