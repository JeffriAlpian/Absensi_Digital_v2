#include "../include/App.h"
#include "../include/Util.h"
#include <ESP8266WiFi.h>
#include <Wire.h>
#include <strings.h>

App::App() : _portal(_storage, _cfg) {
  _cfg.clear();
  memset(&_sync, 0, sizeof(_sync));
  memset(&_hb, 0, sizeof(_hb));
}

// =====================================================================
//  BOOT
// =====================================================================
void App::begin() {
  Serial.begin(115200);
  delay(50);
  DBG("\n=== Absensi RFID FW %s ===", FW_VERSION);

  _buzzer.begin();

  // 1) I2C: LCD & RTC
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  _lcd.begin();
  _lcd.hold("Absensi RFID", "FW v" FW_VERSION, 1500);
  _clock.begin();

  // 2) Storage
  bool fsOk = _storage.begin();
  if (!fsOk) _lcd.hold("FS Error!", "Cek Flash", 3000);
  _hasCfg = fsOk && _storage.loadConfig(_cfg);
  if (!_hasCfg) {
    _cfg.clear();
    copyStr(_cfg.apPassword, sizeof(_cfg.apPassword), Cfg::kApDefaultPass);
  }
  _queue.begin();
  DBG("[BOOT] cfg=%d pending=%u heap=%u", _hasCfg, _queue.count(), ESP.getFreeHeap());

  // 3) WiFi (lalu RC522 diinit setelah radio aktif/stabil)
  WiFi.persistent(false);   // jangan tulis kredensial ke flash SDK
  if (_hasCfg && _cfg.ssid[0] && _cfg.serverUrl[0]) startConnecting();
  else startPortal();
}

void App::radioInit() {
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setOutputPower(17.5f);
}

void App::initRfid() {
  if (_rfidReady) return;
  _rfid.begin();
  _rfidReady = true;
  _nextRfidHealthAt = millis() + Cfg::kRfidHealthMs;
}

void App::scheduleRestart(uint32_t now, uint32_t delayMs) {
  _restartPending = true;
  _restartAt = now + delayMs;
}

// =====================================================================
//  STATE: CONNECTING / PORTAL
// =====================================================================
void App::startConnecting() {
  _state = State::Connecting;
  WiFi.mode(WIFI_STA);
  radioInit();
  WiFi.setAutoReconnect(true);
  WiFi.begin(_cfg.ssid, _cfg.password);
  _connectDeadline = millis() + Cfg::kWifiConnectTimeoutMs;
  _dots = 0;
  _nextUiAt = 0;
  DBG("[WIFI] connecting ke '%s'", _cfg.ssid);
}

void App::loopConnecting(uint32_t now) {
  if (WiFi.status() == WL_CONNECTED) { onWifiConnected(now); return; }
  if (isDue(now, _connectDeadline)) {
    DBG("[WIFI] timeout -> AP Mode");
    startPortal();
    return;
  }
  if (isDue(now, _nextUiAt)) {
    _nextUiAt = now + 500;
    char l1[17];
    snprintf(l1, sizeof(l1), "Connecting%.*s", (_dots++ % 4), "...");
    _lcd.idle(l1, _cfg.ssid);
  }
}

void App::startPortal() {
  _state = State::Portal;
  WiFi.disconnect();
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_AP_STA);   // AP + STA agar bisa scan SSID
  radioInit();

  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(_apSsid, sizeof(_apSsid), "Absensi-%02X%02X%02X", mac[3], mac[4], mac[5]);
  if (strlen(_cfg.apPassword) < 8) copyStr(_cfg.apPassword, sizeof(_cfg.apPassword), Cfg::kApDefaultPass);

  _portal.begin(_apSsid, _cfg.apPassword);
  initRfid();   // RC522 baru diinit setelah radio aktif
  _uiStep = 0;
  _nextUiAt = 0;
  _savedShown = false;
}

void App::loopPortal(uint32_t now) {
  _portal.loop();

  if (_portal.saved() && !_savedShown) {
    _savedShown = true;
    _lcd.show("Config Tersimpan", "Restart...");
    _buzzer.play(Beep::Success);
  }
  if (_portal.shouldRestart()) {
    delay(150);
    ESP.restart();
  }

  // AP tanpa aktivitas & config sudah ada -> coba konek ulang (mis. router baru menyala)
  if (_hasCfg && _cfg.ssid[0] && _portal.idleMs(now) > Cfg::kPortalIdleRestartMs) {
    DBG("[AP] idle -> restart utk coba konek ulang");
    ESP.restart();
  }

  if (isDue(now, _nextUiAt)) {
    _uiStep = (_uiStep + 1) % 3;
    _nextUiAt = now + 3000;
  }
  switch (_uiStep) {
    case 0:  _lcd.idle("Setup WiFi AP:", _apSsid); break;
    case 1: {
      char l2[17];
      snprintf(l2, sizeof(l2), "%s", _cfg.apPassword);
      _lcd.idle("Password AP:", l2);
      break;
    }
    default: _lcd.idle("Buka Browser:", "192.168.4.1"); break;
  }
}

// =====================================================================
//  WIFI CONNECTED -> PROVISIONING / READY
// =====================================================================
void App::onWifiConnected(uint32_t now) {
  DBG("[WIFI] ok ip=%s rssi=%d", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  initRfid();
  _api.configure(_cfg.serverUrl, _cfg.apiKey);
  if (_cfg.apiKey[0]) {
    enterReady(now);
  } else {
    _state = State::Provisioning;
    _nextProvisionAt = now;
    _lcd.show("Provisioning...", "Hubungi server");
  }
}

void App::enterReady(uint32_t now) {
  _state = State::Ready;
  _nextHeartbeatAt = now + 3000;   // heartbeat pertama setelah boot selesai
  _nextSyncAt = now + 5000;
  _nextUiAt = 0;
  _lcd.show("Ready to Scan", "");
  DBG("[STATE] Ready (device=%s)", _cfg.deviceName);
}

void App::loopProvisioning(uint32_t now) {
  if (WiFi.status() != WL_CONNECTED) {
    _lcd.idle("WiFi Terputus", "Menyambung...");
    return;
  }
  if (!isDue(now, _nextProvisionAt)) return;

  ProvisionResult r = _api.provision();
  switch (r.status) {
    case ProvisionStatus::Pending:
      _state = State::Provisioning;
      _nextProvisionAt = now + Cfg::kProvisionPollMs;
      _lcd.idle("Pair Code:", r.pairingCode[0] ? r.pairingCode : "Wait Admin...");
      break;

    case ProvisionStatus::Active:
      copyStr(_cfg.apiKey, sizeof(_cfg.apiKey), r.apiKey);
      copyStr(_cfg.deviceName, sizeof(_cfg.deviceName), r.deviceName);
      if (!_storage.saveConfig(_cfg)) DBG("[FS] gagal simpan api_key");
      _api.setApiKey(_cfg.apiKey);
      _buzzer.play(Beep::Success);
      _lcd.hold("Terdaftar!", _cfg.deviceName, Cfg::kResultHoldMs);
      enterReady(now);
      break;

    case ProvisionStatus::Disabled:
      _state = State::Disabled;
      _nextProvisionAt = now + Cfg::kDisabledPollMs;   // cek berkala siapa tahu diaktifkan lagi
      _lcd.idle("Device Disabled", "Hubungi Admin");
      break;

    default:
      _nextProvisionAt = now + Cfg::kProvisionPollMs;
      _lcd.idle("Server Error", "Retry 10s...");
      break;
  }
}

// =====================================================================
//  MAIN LOOP
// =====================================================================
void App::loop() {
  const uint32_t now = millis();
  _buzzer.update();
  _lcd.update();

  if (_restartPending && isDue(now, _restartAt)) ESP.restart();

  pollRfid(now);
  if (_rfidReady && isDue(now, _nextRfidHealthAt)) {
    _rfid.checkHealth();
    _nextRfidHealthAt = now + Cfg::kRfidHealthMs;
  }

  switch (_state) {
    case State::Connecting:   loopConnecting(now);   break;
    case State::Portal:       loopPortal(now);       break;
    case State::Provisioning:
    case State::Disabled:     loopProvisioning(now); break;
    case State::Ready:        loopReady(now);        break;
  }

  _clock.tick(WiFi.status() == WL_CONNECTED);
}

void App::loopReady(uint32_t now) {
  refreshIdleText(now);
  _lcd.idle(_idleL1, _idleL2);

  if (WiFi.status() != WL_CONNECTED) return;   // auto-reconnect aktif; taps masuk antrean

  if (isDue(now, _nextHeartbeatAt)) doHeartbeat(now);
  syncTick(now);
}

void App::refreshIdleText(uint32_t now) {
  if (!isDue(now, _nextUiAt)) return;
  _nextUiAt = now + 1000;

  char d[11], t[9];
  if (!_clock.read(d, t)) copyStr(t, sizeof(t), "--:--:--");
  const char* net = (WiFi.status() == WL_CONNECTED) ? "ON" : "OFF";
  uint16_t q = _queue.count();
  if (q) snprintf(_idleL2, sizeof(_idleL2), "%s %-3s Q%u", t, net, q);
  else   snprintf(_idleL2, sizeof(_idleL2), "%s %s", t, net);
  copyStr(_idleL1, sizeof(_idleL1), _rfid.ok() ? "Ready to Scan" : "RFID Error!");
}

// =====================================================================
//  RFID & ABSENSI
// =====================================================================
void App::pollRfid(uint32_t now) {
  if (!_rfidReady || !isDue(now, _nextRfidPollAt)) return;
  _nextRfidPollAt = now + Cfg::kRfidPollMs;
  char uid[Cfg::kUidLen];
  if (_rfid.poll(uid, sizeof(uid))) onCard(uid, now);
}

void App::onCard(const char* uid, uint32_t now) {
  DBG("[RFID] UID %s", uid);
  if (strcasecmp(uid, UID_RESET) == 0) { handleResetCard(now); return; }

  switch (_state) {
    case State::Ready:
    case State::Portal:
      processAttendance(uid, now);
      break;
    case State::Disabled:
      _lcd.hold("Device Disabled", "Hubungi Admin", Cfg::kResultHoldMs);
      _buzzer.play(Beep::Error);
      break;
    default:
      _lcd.hold("Belum Aktif", "Tunggu Admin..", Cfg::kResultHoldMs);
      _buzzer.play(Beep::Error);
      break;
  }
}

// Kartu reset: tap 2x dalam 5 detik -> hapus /config.json -> restart ke AP Mode.
void App::handleResetCard(uint32_t now) {
  if (_resetArmed && isTimeBefore(now, _resetArmedUntil)) {
    _resetArmed = false;
    _storage.deleteConfig();
    _lcd.show("Config Dihapus", "Restart...");
    _buzzer.play(Beep::Alert);
    scheduleRestart(now, 1500);
  } else {
    _resetArmed = true;
    _resetArmedUntil = now + Cfg::kResetConfirmMs;
    _lcd.hold("Reset Config?", "Tap lagi 5 dtk", Cfg::kResetConfirmMs);
    _buzzer.play(Beep::Double);
  }
}

void App::processAttendance(const char* uid, uint32_t now) {
  if (!_cfg.apiKey[0]) {
    _lcd.hold("Belum Setup", "Hubungkan WiFi", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Error);
    return;
  }

  bool online = (_state == State::Ready) && (WiFi.status() == WL_CONNECTED);
  if (_backoffActive) {
    if (isTimeBefore(now, _backoffUntil)) online = false;   // server baru saja gagal -> langsung antrean
    else _backoffActive = false;
  }

  if (online) {
    _lcd.show("Memproses...", "");
    CatatResult res;
    int code = _api.catat(uid, nullptr, nullptr, res);

    if (code == 200) { showCatatResult(res, uid); return; }
    if (code == 401) { _lcd.hold("API Key Salah", "Hubungi Admin", Cfg::kResultHoldMs); _buzzer.play(Beep::Error); return; }
    if (code == 403) { _lcd.hold("Device Disabled", "Hubungi Admin", Cfg::kResultHoldMs); _buzzer.play(Beep::Error); return; }
    if (code == 422) { _lcd.hold("Data Invalid", uid, Cfg::kResultHoldMs); _buzzer.play(Beep::Error); return; }

    // timeout / gagal koneksi / HTTP lain -> simpan offline
    _backoffActive = true;
    _backoffUntil = millis() + Cfg::kServerBackoffMs;
  }
  queueOffline(uid);
}

void App::showCatatResult(const CatatResult& res, const char* uid) {
  const char* nama = res.nama[0] ? res.nama : "-";
  const char* st = res.status;

  if (strcmp(st, "masuk") == 0) {
    _lcd.hold(nama, "MASUK", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Ok);
  } else if (strcmp(st, "pulang") == 0) {
    _lcd.hold(nama, "PULANG", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Ok);
  } else if (strcmp(st, "sudah_masuk") == 0) {
    _lcd.hold(nama, "Sudah Masuk", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Double);
  } else if (strcmp(st, "sudah_masuk_pulang") == 0) {
    _lcd.hold(nama, "Sudah Pulang", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Double);
  } else if (strcmp(st, "tidak_terdaftar") == 0) {
    _lcd.hold("Tdk Terdaftar", uid, Cfg::kResultHoldMs);
    _buzzer.play(Beep::Error);
  } else {
    _lcd.hold(res.nama[0] ? res.nama : "Info Server", res.message, Cfg::kResultHoldMs);
    _buzzer.play(Beep::Error);
  }
}

void App::queueOffline(const char* uid) {
  QueueRecord r;
  copyStr(r.uid, sizeof(r.uid), uid);
  if (!_clock.read(r.tanggal, r.jam)) {
    // Tanpa waktu valid, timestamp akan salah -> lebih baik ditolak daripada data keliru.
    _lcd.hold("RTC Error", "Waktu Invalid", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Error);
    return;
  }
  if (_queue.push(r)) {
    char l2[17];
    snprintf(l2, sizeof(l2), "Antrean: %u", _queue.count());
    _lcd.hold("Offline Saved", l2, Cfg::kResultHoldMs);
    _buzzer.play(Beep::Double);
  } else {
    _lcd.hold("Antrean Penuh", "Hubungi Admin", Cfg::kResultHoldMs);
    _buzzer.play(Beep::Error);
  }
}

// =====================================================================
//  HEARTBEAT / COMMAND / OTA
// =====================================================================
void App::doHeartbeat(uint32_t now) {
  _rfid.checkHealth();               // rfid_ok akurat bila modul lepas/rusak
  bool rtcOk = _clock.checkHealth();

  HeartbeatInfo info;
  info.rssi = WiFi.RSSI();
  info.freeHeap = ESP.getFreeHeap();
  info.uptime = millis() / 1000;
  info.rfidOk = _rfid.ok();
  info.rtcOk = rtcOk;
  info.offlinePending = _queue.count();

  bool ok = _api.heartbeat(info, _hb);
  _nextHeartbeatAt = now + (ok ? Cfg::kHeartbeatMs : Cfg::kHeartbeatRetryMs);
  if (!ok) {
    if (_hb.httpCode == 403) _lcd.hold("Device Disabled", "Hubungi Admin", Cfg::kResultHoldMs);
    return;
  }

  // 1) Sinkron waktu bila RTC error/belum valid
  if (!_clock.isValid() && _hb.unixTime > Cfg::kMinValidUnix) _clock.setFromUnixUtc(_hb.unixTime);

  // 2) Remote command
  if (_hb.command[0]) {
    handleCommand(_hb.command, now);
    if (_restartPending) return;
  }

  // 3) OTA
  if (_hb.otaAvailable && _hb.otaUrl[0] && _hb.otaVersion[0] &&
      strcmp(_hb.otaVersion, FW_VERSION) != 0) {
    _ota.run(_lcd, _hb.otaUrl, _hb.otaVersion);   // sukses -> reboot; gagal -> lanjut normal
  }
}

void App::handleCommand(const char* cmd, uint32_t now) {
  DBG("[CMD] %s", cmd);
  if (strcmp(cmd, "reboot") == 0) {
    _lcd.show("Remote Reboot...", "");
    _buzzer.play(Beep::Alert);
    scheduleRestart(now, 1500);
  } else if (strcmp(cmd, "reset_config") == 0) {
    _storage.deleteConfig();
    _lcd.show("Remote Reset...", "Masuk AP Mode");
    _buzzer.play(Beep::Alert);
    scheduleRestart(now, 1500);
  } else if (strcmp(cmd, "sync_now") == 0) {
    _nextSyncAt = now;   // segera sync antrean
  }
}

// =====================================================================
//  SYNC ANTREAN OFFLINE (non-blocking: 1 request per panggilan)
// =====================================================================
void App::syncTick(uint32_t now) {
  if (!_cfg.apiKey[0] || !isDue(now, _nextSyncAt)) return;

  if (!_sync.active) {
    if (_queue.count() == 0) { _nextSyncAt = now + 2000; return; }

    uint16_t consumed = 0;
    uint8_t n = _queue.loadBatch(_sync.rec, Cfg::kSyncBatch, consumed);
    if (consumed == 0) {                     // file hilang/kosong tapi counter tidak nol
      _queue.recount();
      _nextSyncAt = now + 2000;
      return;
    }
    _sync.active = true;
    _sync.n = n;
    _sync.idx = 0;
    _sync.consumed = consumed;
    memset(_sync.sent, 0, sizeof(_sync.sent));
    if (n == 0) { finishSync(); _nextSyncAt = now + Cfg::kSyncGapMs; return; }  // semua baris rusak -> dibuang
  }

  if (_sync.idx >= _sync.n) {
    finishSync();
    _nextSyncAt = now + Cfg::kSyncGapMs;
    return;
  }

  const QueueRecord& r = _sync.rec[_sync.idx];
  CatatResult res;
  int code = _api.catat(r.uid, r.tanggal, r.jam, res);

  if (code == 200 || code == 422) {          // 200 = diterima; 422 = data tidak valid (dibuang agar tidak menyumbat)
    _sync.sent[_sync.idx] = true;
    _sync.idx++;
    _nextSyncAt = millis() + Cfg::kSyncGapMs;   // jeda agar server tidak kebanjiran
  } else {
    finishSync();                            // simpan progres, hentikan putaran
    _nextSyncAt = millis() + ((code == 401 || code == 403) ? Cfg::kSyncAuthRetryMs : Cfg::kSyncRetryMs);
  }
}

void App::finishSync() {
  if (!_sync.active) return;
  if (!_queue.commitBatch(_sync.rec, _sync.sent, _sync.n, _sync.consumed)) {
    DBG("[Q] commit gagal (file asli tetap utuh)");
  }
  _sync.active = false;
}
