#include "../include/Portal.h"
#include "../include/Util.h"
#include <ESP8266WiFi.h>

// ---------------- HTML (PROGMEM) ----------------
static const char HTML_A[] PROGMEM =
  "<!DOCTYPE html><html><head><meta charset=utf-8>"
  "<meta name=viewport content='width=device-width,initial-scale=1'>"
  "<title>Setup Absensi</title><style>"
  "body{font-family:sans-serif;max-width:420px;margin:0 auto;padding:16px;background:#f4f6f8}"
  "h2{margin:0 0 12px}label{display:block;margin:14px 0 4px;font-size:14px}"
  "input{width:100%;padding:10px;box-sizing:border-box;border:1px solid #bbb;border-radius:6px;font-size:16px}"
  "button{margin-top:16px;width:100%;padding:12px;border:0;border-radius:6px;background:#1565c0;color:#fff;font-size:16px}"
  ".g{background:#78909c;margin-top:8px}small{color:#666}"
  "</style></head><body><h2>Setup Absensi RFID</h2><form method=POST action=/save>"
  "<label>SSID WiFi</label>"
  "<input id=s name=ssid list=n maxlength=32 required autocomplete=off value=\"";

static const char HTML_B[] PROGMEM =
  "\"><datalist id=n></datalist>"
  "<button type=button class=g onclick=sc()>Scan ulang WiFi</button><small id=m></small>"
  "<label>Password WiFi</label>"
  "<input name=pass type=password maxlength=64 placeholder='Kosongkan jika WiFi terbuka'>"
  "<label>Server URL</label>"
  "<input name=server maxlength=80 required placeholder='https://absensi.sekolah.id' value=\"";

static const char HTML_C[] PROGMEM =
  "\"><button type=submit>Simpan &amp; Restart</button></form>"
  "<script>function sc(){var m=document.getElementById('m');m.textContent=' Memindai...';"
  "fetch('/scan').then(function(r){return r.json()}).then(function(d){"
  "if(d.scanning){setTimeout(sc,1500);return}"
  "var l=document.getElementById('n');l.innerHTML='';"
  "d.networks.forEach(function(x){var o=document.createElement('option');o.value=x.ssid;"
  "o.label=x.ssid+' ('+x.rssi+' dBm)';l.appendChild(o)});"
  "m.textContent=' '+d.networks.length+' jaringan. Ketik/pilih SSID.'"
  "}).catch(function(){m.textContent=' Gagal scan'})}sc();</script></body></html>";

static const char HTML_OK[] PROGMEM =
  "<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
  "</head><body style='font-family:sans-serif;padding:24px'><h3>Tersimpan &#10003;</h3>"
  "<p>Perangkat akan restart dan mencoba terhubung ke WiFi. Jika berhasil, perangkat otomatis "
  "mendaftar ke server (lihat kode pairing di LCD).</p></body></html>";

static const char HTML_BAD[] PROGMEM =
  "<!DOCTYPE html><html><body style='font-family:sans-serif;padding:24px'><h3>Input tidak valid</h3>"
  "<p>SSID dan Server URL wajib diisi. <a href=/>Kembali</a></p></body></html>";

Portal::Portal(Storage& storage, DeviceConfig& cfg)
    : _storage(storage), _cfg(cfg), _server(80) {}

void Portal::begin(const char* apSsid, const char* apPass) {
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(apSsid, apPass, 1, 0, 4);   // WPA2 (bukan open), maks 4 klien

  _dns.setErrorReplyCode(DNSReplyCode::NoError);
  _dns.start(53, "*", WiFi.softAPIP());   // captive: semua domain -> 192.168.4.1

  _server.on("/", HTTP_GET, [this]() { handleRoot(); });
  _server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  _server.on("/save", HTTP_POST, [this]() { handleSave(); });
  _server.onNotFound([this]() { handleNotFound(); });
  _server.begin();

  touch();
  WiFi.scanNetworks(true);   // scan async; hasil diambil via /scan
  DBG("[AP] %s ip=%s", apSsid, WiFi.softAPIP().toString().c_str());
}

void Portal::loop() {
  _dns.processNextRequest();
  _server.handleClient();
  if (WiFi.softAPgetStationNum() > 0) touch();   // ada klien terhubung = aktif
}

bool Portal::shouldRestart() const {
  return _restartAt != 0 && isDue(millis(), _restartAt);
}

void Portal::sendEscaped(const char* s) {
  char chunk[72];
  size_t n = 0;
  for (; *s; ++s) {
    char one[2] = {*s, 0};
    const char* rep = one;
    switch (*s) {
      case '&':  rep = "&amp;";  break;
      case '<':  rep = "&lt;";   break;
      case '>':  rep = "&gt;";   break;
      case '"':  rep = "&quot;"; break;
      case '\'': rep = "&#39;";  break;
      default: break;
    }
    size_t l = strlen(rep);
    if (n + l >= sizeof(chunk)) { chunk[n] = 0; _server.sendContent(chunk); n = 0; }
    memcpy(chunk + n, rep, l);
    n += l;
  }
  if (n) { chunk[n] = 0; _server.sendContent(chunk); }
}

void Portal::handleRoot() {
  touch();
  _server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  _server.send(200, "text/html; charset=utf-8", "");
  _server.sendContent_P(HTML_A);
  sendEscaped(_cfg.ssid);
  _server.sendContent_P(HTML_B);
  sendEscaped(_cfg.serverUrl);
  _server.sendContent_P(HTML_C);
  _server.sendContent("");
}

static void jsonEscape(const char* in, char* out, size_t cap) {
  size_t o = 0;
  for (; *in && o + 3 < cap; ++in) {
    unsigned char c = (unsigned char)*in;
    if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
    else if (c >= 0x20) out[o++] = (char)c;
  }
  out[o] = 0;
}

void Portal::handleScan() {
  touch();
  int n = WiFi.scanComplete();
  if (n < 0) {                                   // sedang scan / belum pernah / gagal
    if (n != WIFI_SCAN_RUNNING) WiFi.scanNetworks(true);
    _server.send(200, "application/json", "{\"scanning\":true}");
    return;
  }
  _server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  _server.send(200, "application/json", "");
  _server.sendContent("{\"scanning\":false,\"networks\":[");
  int shown = 0;
  for (int i = 0; i < n && shown < 20; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0) continue;
    char esc[72], row[128];
    jsonEscape(s.c_str(), esc, sizeof(esc));
    snprintf(row, sizeof(row), "%s{\"ssid\":\"%s\",\"rssi\":%d}", shown ? "," : "", esc, (int)WiFi.RSSI(i));
    _server.sendContent(row);
    shown++;
  }
  _server.sendContent("]}");
  _server.sendContent("");
  WiFi.scanDelete();   // panggilan /scan berikutnya memulai scan baru
}

void Portal::handleSave() {
  touch();
  String ssid = _server.arg("ssid");
  String pass = _server.arg("pass");
  String server = _server.arg("server");
  ssid.trim();
  server.trim();

  if (ssid.length() == 0 || ssid.length() > 32 || pass.length() > 64 ||
      server.length() == 0 || server.length() > 80) {
    _server.send_P(400, "text/html; charset=utf-8", HTML_BAD);
    return;
  }

  // Normalisasi URL: tambahkan http:// jika tanpa skema, buang '/' di akhir.
  char url[97];
  if (server.startsWith("http://") || server.startsWith("https://"))
    copyStr(url, sizeof(url), server.c_str());
  else
    snprintf(url, sizeof(url), "http://%s", server.c_str());
  size_t ul = strlen(url);
  while (ul > 0 && url[ul - 1] == '/') url[--ul] = 0;

  DeviceConfig next = _cfg;   // pertahankan api_key, device_name, ap_password
  copyStr(next.ssid, sizeof(next.ssid), ssid.c_str());
  copyStr(next.password, sizeof(next.password), pass.c_str());
  if (strcmp(next.serverUrl, url) != 0) {   // server berubah -> API key lama tidak berlaku
    next.apiKey[0] = 0;
    next.deviceName[0] = 0;
  }
  copyStr(next.serverUrl, sizeof(next.serverUrl), url);
  if (strlen(next.apPassword) < 8) copyStr(next.apPassword, sizeof(next.apPassword), Cfg::kApDefaultPass);

  if (!_storage.saveConfig(next)) {
    _server.send(500, "text/plain", "Gagal menyimpan konfigurasi");
    return;
  }
  _cfg = next;
  _saved = true;
  _server.send_P(200, "text/html; charset=utf-8", HTML_OK);
  _restartAt = millis() + 2000;   // beri waktu respons HTTP terkirim
  if (_restartAt == 0) _restartAt = 1;
}

void Portal::handleNotFound() {
  touch();
  _server.sendHeader("Location", "http://192.168.4.1/", true);
  _server.send(302, "text/plain", "");
}
