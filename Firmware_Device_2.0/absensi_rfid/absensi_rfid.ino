/*
 * Absensi Digital RFID - Firmware v2.1.0
 * Wemos D1 Mini (ESP8266) + MFRC522 + LCD I2C 16x2 + DS3231
 *
 * File ini sengaja tipis: seluruh logika ada di include/ dan src/.
 * Include library di bawah hanya untuk membantu Arduino IDE
 * menemukan dependensi yang dipakai oleh src/*.cpp.
 */
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266httpUpdate.h>
#include <WiFiClientSecure.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <ArduinoJson.h>

#include "include/App.h"

static App app;

void setup() { app.begin(); }
void loop()  { app.loop();  }
