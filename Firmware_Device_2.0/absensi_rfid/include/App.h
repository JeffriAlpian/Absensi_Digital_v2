#pragma once
/*
 * App - orkestrasi firmware (state machine non-blocking).
 *
 * Urutan init (anti brownout): I2C (LCD & RTC) -> WiFi -> SPI/RC522.
 *
 * State:
 *   Connecting   : mencoba STA maks 20 dtk
 *   Portal       : AP Mode + captive portal (config belum ada / WiFi gagal)
 *   Provisioning : WiFi OK, api_key kosong -> polling /api/device/provision
 *   Disabled     : server membalas 403 (device dinonaktifkan)
 *   Ready        : siap scan; heartbeat, sync antrean, OTA, remote command
 */
#include <Arduino.h>
#include "Config.h"
#include "Storage.h"
#include "OfflineQueue.h"
#include "Display.h"
#include "Clock.h"
#include "Buzzer.h"
#include "RfidReader.h"
#include "ApiClient.h"
#include "Portal.h"
#include "OtaManager.h"

class App {
 public:
  App();
  void begin();
  void loop();

 private:
  enum class State : uint8_t { Connecting, Portal, Provisioning, Disabled, Ready };

  struct SyncBatch {
    bool active;
    uint8_t n;
    uint8_t idx;
    uint16_t consumed;
    QueueRecord rec[Cfg::kSyncBatch];
    bool sent[Cfg::kSyncBatch];
  };

  // --- alur state ---
  void startConnecting();
  void startPortal();
  void onWifiConnected(uint32_t now);
  void enterReady(uint32_t now);
  void loopConnecting(uint32_t now);
  void loopPortal(uint32_t now);
  void loopProvisioning(uint32_t now);
  void loopReady(uint32_t now);

  // --- hardware ---
  void radioInit();
  void initRfid();
  void pollRfid(uint32_t now);

  // --- kartu & absensi ---
  void onCard(const char* uid, uint32_t now);
  void handleResetCard(uint32_t now);
  void processAttendance(const char* uid, uint32_t now);
  void showCatatResult(const CatatResult& res, const char* uid);
  void queueOffline(const char* uid);

  // --- jaringan ---
  void doHeartbeat(uint32_t now);
  void handleCommand(const char* cmd, uint32_t now);
  void syncTick(uint32_t now);
  void finishSync();

  // --- UI ---
  void refreshIdleText(uint32_t now);
  void scheduleRestart(uint32_t now, uint32_t delayMs);

  Storage _storage;
  DeviceConfig _cfg;
  bool _hasCfg = false;
  Display _lcd;
  Clock _clock;
  Buzzer _buzzer;
  RfidReader _rfid;
  ApiClient _api;
  OfflineQueue _queue;
  Portal _portal;
  OtaManager _ota;

  State _state = State::Connecting;
  bool _rfidReady = false;

  // timer (selalu dibandingkan dengan isDue/isTimeBefore)
  uint32_t _connectDeadline = 0;
  uint32_t _nextProvisionAt = 0;
  uint32_t _nextHeartbeatAt = 0;
  uint32_t _nextSyncAt = 0;
  uint32_t _nextRfidPollAt = 0;
  uint32_t _nextRfidHealthAt = 0;
  uint32_t _nextUiAt = 0;
  uint32_t _restartAt = 0;
  bool _restartPending = false;

  bool _backoffActive = false;
  uint32_t _backoffUntil = 0;
  bool _resetArmed = false;
  uint32_t _resetArmedUntil = 0;

  // UI
  char _apSsid[24] = {0};
  char _idleL1[17] = {0};
  char _idleL2[17] = {0};
  uint8_t _uiStep = 0;
  uint8_t _dots = 0;
  bool _savedShown = false;

  SyncBatch _sync;
  HeartbeatResult _hb;
};
