// ============================================================
//  Farm borewell pump + tank controller -- BENCH firmware
//  ESP32 WiFi only (Jio router at farm). No SIM modem.
//  Bench only: relay drives LED/relay module, NOT a real pump.
// ============================================================
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <time.h>
#include "esp_ota_ops.h"
#include "config.h"
#include "state.h"
#include "io.h"
#include "storage.h"
#include "pump_control.h"
#include "web_server.h"

static void startWifi() {
  // Credentials saved from dashboard (NVS) take priority; compiled-in
  // placeholders mean "not provisioned yet" -> AP setup mode.
  String ssid = g.wifiSsid.length() ? g.wifiSsid : String(WIFI_SSID);
  String pass = g.wifiSsid.length() ? g.wifiPassword : String(WIFI_PASSWORD);
  bool haveCreds = ssid.length() && ssid != "YOUR_WIFI_SSID";
  if (haveCreds) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.print("Connecting to WiFi");
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
      delay(250); Serial.print(".");
    }
    Serial.println();
  }
  if (haveCreds && WiFi.status() == WL_CONNECTED) {
    g.wifiSta = true;
    g.ipAddress = WiFi.localIP().toString();
    logEvent("WiFi connected, IP " + g.ipAddress);
  } else {
    // AP fallback: phone joins FarmPump-Setup, opens 192.168.4.1
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    g.wifiSta = false;
    g.ipAddress = WiFi.softAPIP().toString();
    logEvent(String("AP setup mode: ") + AP_SSID + " -> http://" + g.ipAddress);
  }
  if (MDNS.begin(MDNS_NAME)) logEvent(String("mDNS: http://") + MDNS_NAME + ".local");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nFarm Pump Controller " FW_VERSION " (" HW_REVISION ")");
  Serial.println("Build: " __DATE__ " " __TIME__);

  storageLoad();
  ioInit();
  pumpInit();
  startWifi();

  // NTP + timezone (IST default). In AP mode there is no internet:
  // use dashboard "Sync clock from phone" for AUTO window tests.
  configTzTime(TZ_POSIX, NTP_SERVER);

  webInit();

  // OTA rollback: this image booted and reached running state,
  // so mark it valid; a bad image that never gets here rolls back.
  esp_ota_mark_app_valid_cancel_rollback();
  logEvent("Firmware marked valid (rollback cancelled)");
}

void loop() {
  static uint32_t lastTick = 0;
  webTick();
  if (millis() - lastTick >= 100) {   // 100 ms control tick, never blocks on network
    lastTick = millis();
    ioPoll();
    pumpTick();
  }
}
