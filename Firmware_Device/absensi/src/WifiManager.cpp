#include "../include/WifiManager.h"
#include "../include/Globals.h"
#include "../include/Config.h"
#include "../include/Display.h"
#include "../include/OfflineData.h"

bool checkInternetConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    internetAvailable = false;
    Serial.println("❌ WiFi tidak terhubung");
    return false;
  }

  Serial.println("🔍 Mengecek koneksi internet...");
  displayDebug("Checking", "Internet...");

  // Coba 1: Ping ke Google DNS (8.8.8.8)
  bool pingSuccess = false;

  // Simulasi ping sederhana dengan koneksi TCP ke port 80
  WiFiClient pingClient;
  pingClient.setTimeout(3000);  // Timeout 3 detik

  if (pingClient.connect("8.8.8.8", 80)) {
    pingClient.stop();
    pingSuccess = true;
    Serial.println("✅ Ping ke 8.8.8.8 berhasil");
  } else {
    Serial.println("❌ Ping ke 8.8.8.8 gagal");
  }

  // Coba 2: Akses ke server NTP
  bool ntpSuccess = false;
  WiFiUDP udp;

  if (udp.begin(123)) {  // Port NTP
    unsigned long ntpStart = millis();
    while (millis() - ntpStart < 2000) {
      if (udp.parsePacket()) {
        ntpSuccess = true;
        break;
      }
      delay(10);
    }
    udp.stop();

    if (ntpSuccess) {
      Serial.println("✅ Koneksi NTP berhasil");
    } else {
      Serial.println("❌ Koneksi NTP gagal");
    }
  }

  // Coba 3: Akses ke server absensi (jika ada konfigurasi)
  bool serverSuccess = false;
  if (serverUrl_DomainOnly != "") {
    HTTPClient http;
    http.setTimeout(3000);

    String testUrl = "http://" + serverUrl_DomainOnly + "/ping";  // Endpoint ping sederhana

    if (http.begin(client, testUrl)) {
      int httpCode = http.GET();
      http.end();

      if (httpCode == 200 || httpCode == 404 || httpCode == 403) {
        // Status code apapun kecuali timeout menunjukkan server merespons
        serverSuccess = true;
        Serial.println("✅ Server absensi merespons");
      } else {
        Serial.println("❌ Server absensi tidak merespons");
      }
    }
  } else {
    // Jika tidak ada server, anggap server test success
    serverSuccess = true;
  }

  // Internet dianggap tersedia jika minimal 1 dari 3 test berhasil
  internetAvailable = (pingSuccess || ntpSuccess || serverSuccess);

  if (internetAvailable) {
    Serial.println("✅ Internet tersedia");
  } else {
    Serial.println("❌ Internet tidak tersedia");
  }

  return internetAvailable;
}

void connectWiFi() {
  displayDebug("Connecting WiFi", ssid, 0, false);
  Serial.println("🔄 Connecting WiFi to: " + ssid);

  // Optimasi WiFi stack
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setOutputPower(WIFI_TX_POWER); // Reduksi lonjakan arus RF agar tidak brownout saat peripheral aktif

  WiFi.begin(ssid.c_str(), password.c_str());

  int attempts = 0;
  int maxAttempts = WIFI_TIMEOUT_SEC * 2; // 20 detik (delay 500ms per loop)

  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    if (attempts % 4 == 0) {
      String dots = "";
      for (int d = 0; d < (attempts / 4) % 4; d++) dots += ".";
      displayDebug("Connecting WiFi" + dots, ssid, 0, false);
    }
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    apModeActive = false;

    displayDebug("WiFi Connected", WiFi.localIP().toString(), 1500);
    Serial.println("\n✅ WiFi Connected! IP: " + WiFi.localIP().toString());

    // Cek koneksi internet setelah WiFi terhubung
    checkInternetConnection();

    // Sinkronisasi data offline jika internet tersedia
    if (internetAvailable) {
      sendOfflineData();
    }
  } else {
    wifiConnected = false;
    internetAvailable = false;
    Serial.print("\n❌ WiFi Connection Failed! Status code: ");
    Serial.println(WiFi.status());
  }
}

void checkWiFiAndInternet() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiConnected = false;
    internetAvailable = false;
    Serial.println("⚠️ WiFi terputus, mencoba koneksi ulang...");

    if (ssid != "") {
      WiFi.reconnect();

      // Tunggu hingga 6 detik untuk rekoneksi
      unsigned long start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 6000) {
        delay(200);
        yield();
      }

      if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        displayDebug("WiFi Reconnected", "Checking...", 1500);
        Serial.println("✅ WiFi reconnected!");
        checkInternetConnection();

        if (internetAvailable) {
          sendOfflineData();
        }
      } else {
        internetAvailable = false;
      }
    }
  } else {
    wifiConnected = true;
    checkInternetConnection();
  }
}
