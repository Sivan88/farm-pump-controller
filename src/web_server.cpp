#include "web_server.h"
#include "state.h"
#include "config.h"
#include "pump_control.h"
#include "storage.h"
#include "dashboard_html.h"
#include <WebServer.h>
#include <Update.h>
#include <time.h>
#include <sys/time.h>

static WebServer server(80);
static bool otaInhibited = false;
static bool otaError = false;
static bool restartPending = false;
static uint32_t restartAtMs = 0;

// ---- tiny JSON field extractors (avoids a library dependency) ----
static String jsonStr(const String& b, const char* key) {
  String k = String("\"") + key + "\"";
  int i = b.indexOf(k); if (i < 0) return "";
  i = b.indexOf(':', i + k.length()); if (i < 0) return "";
  int q1 = b.indexOf('"', i); if (q1 < 0) return "";
  String out;
  for (int i = q1 + 1; i < (int)b.length(); i++) {
    char c = b[i];
    if (c == '\\' && i + 1 < (int)b.length()) { out += b[++i]; continue; }
    if (c == '"') return out;
    out += c;
  }
  return "";
}
static long jsonNum(const String& b, const char* key, long dflt) {
  String k = String("\"") + key + "\"";
  int i = b.indexOf(k); if (i < 0) return dflt;
  i = b.indexOf(':', i + k.length()); if (i < 0) return dflt;
  return b.substring(i + 1).toInt() ? b.substring(i + 1).toInt() : (b.indexOf('0', i) == i + 1 ? 0 : dflt);
}
static int parseHHMM(const String& s, int dflt) {
  int c = s.indexOf(':'); if (c < 0) return dflt;
  int h = s.substring(0, c).toInt(), m = s.substring(c + 1).toInt();
  if (h < 0 || h > 23 || m < 0 || m > 59) return dflt;
  return h * 60 + m;
}
static String fmtHHMM(int mins) {
  char buf[6]; snprintf(buf, sizeof(buf), "%02d:%02d", mins / 60, mins % 60);
  return String(buf);
}
static void reply(bool ok, const String& msg) {
  server.send(ok ? 200 : 400, "application/json",
              String("{\"ok\":") + (ok ? "true" : "false") + ",\"message\":\"" + msg + "\"}");
}

static String statusJson() {
  char timeBuf[24] = "";
  time_t now = time(nullptr);
  bool synced = now > 1000000000;
  if (synced) { struct tm t; localtime_r(&now, &t); strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &t); }
  uint32_t runS = (g.state == ST_RUNNING || g.state == ST_STARTING)
                      ? (millis() - g.runStartMs) / 1000 : 0;
  String o = "{";
  o += "\"firmware\":\"" FW_VERSION "\",\"hardware\":\"" HW_REVISION "\",";
  o += "\"buildDate\":\"" __DATE__ " " __TIME__ "\",";
  o += "\"mode\":\"" + String(modeName(g.set.mode)) + "\",";
  o += "\"state\":\"" + String(stateName(g.state)) + "\",";
  o += "\"levelPct\":" + String(g.levelPct, 2) + ",";
  o += "\"litres\":" + String(g.levelPct / 100.0f * TANK_CAPACITY_L, 0) + ",";
  o += "\"depthM\":" + String(g.levelPct / 100.0f * TANK_HEIGHT_M, 3) + ",";
  o += "\"currentA\":" + String(g.currentA, 2) + ",";
  o += "\"voltageV\":" + String(g.voltageV, 0) + ",";
  o += "\"flowLMin\":" + String(g.flowLMin, 0) + ",";
  o += "\"runSeconds\":" + String(runS) + ",";
  o += "\"fault\":\"" + g.faultReason + "\",";
  o += "\"inhibit\":\"" + g.inhibitReason + "\",";
  o += "\"inNightWindow\":" + String(inNightWindow() ? "true" : "false") + ",";
  o += "\"timeSynced\":" + String(synced ? "true" : "false") + ",";
  o += "\"time\":\"" + String(timeBuf) + "\",";
  o += "\"wifiSta\":" + String(g.wifiSta ? "true" : "false") + ",";
  o += "\"wifiSsid\":\"" + g.wifiSsid + "\",";
  o += "\"ip\":\"" + g.ipAddress + "\",";
  o += "\"otaStatus\":\"" + g.otaStatus + "\",\"otaBytes\":" + String((unsigned long)g.otaBytes) + ",";
  o += "\"inputs\":{";
  o += "\"changeoverBorewell\":" + String(g.in.changeoverBorewell ? "true" : "false") + ",";
  o += "\"phaseHealthy\":" + String(g.in.phaseHealthy ? "true" : "false") + ",";
  o += "\"overloadTripped\":" + String(g.in.overloadTripped ? "true" : "false") + ",";
  o += "\"floatHH\":" + String(g.in.floatHH ? "true" : "false") + ",";
  o += "\"estopHealthy\":" + String(g.in.estopHealthy ? "true" : "false") + ",";
  o += "\"sensorFault\":" + String(g.in.sensorFault ? "true" : "false") + ",";
  o += "\"potRaw\":" + String(g.in.potRaw) + "},";
  o += "\"settings\":{";
  o += "\"nightStart\":\"" + fmtHHMM(g.set.nightStartMin) + "\",";
  o += "\"nightEnd\":\"" + fmtHHMM(g.set.nightEndMin) + "\",";
  o += "\"startLevel\":" + String(g.set.startLevelPct) + ",";
  o += "\"stopLevel\":" + String(g.set.stopLevelPct) + ",";
  o += "\"maxRunMin\":" + String(g.set.maxRunMin) + ",";
  o += "\"simSpeed\":" + String(g.set.simSpeed) + "},";
  o += "\"lastFill\":{";
  o += "\"valid\":" + String(g.lastFill.valid ? "true" : "false") + ",";
  o += "\"startPct\":" + String(g.lastFill.startPct, 1) + ",";
  o += "\"endPct\":" + String(g.lastFill.endPct, 1) + ",";
  o += "\"litres\":" + String(g.lastFill.litres, 0) + ",";
  o += "\"durationS\":" + String(g.lastFill.durationS) + "},";
  o += "\"events\":" + eventsJson();
  o += "}";
  return o;
}

static void handleCommand() {
  String body = server.arg("plain");
  String cmd = jsonStr(body, "cmd");
  String val = jsonStr(body, "value");
  if (cmd == "start") {
    String why; bool ok = pumpRequestStart(why);
    reply(ok, ok ? "Pump starting" : why);
  } else if (cmd == "stop") {
    pumpRequestStop("manual command"); reply(true, "Pump stopped");
  } else if (cmd == "reset") {
    String why; bool ok = pumpResetFault(why);
    reply(ok, ok ? "Fault reset" : why);
  } else if (cmd == "mode") {
    if (val == "AUTO") pumpSetMode(MODE_AUTO);
    else if (val == "MANUAL") pumpSetMode(MODE_MANUAL);
    else if (val == "OFF") pumpSetMode(MODE_OFF);
    else return reply(false, "Unknown mode");
    reply(true, "Mode " + val);
  } else if (cmd == "set_level") {
    long v = jsonNum(body, "value", -1);
    if (v < 0 || v > 100) return reply(false, "Level 0-100");
    g.levelPct = v; storageSave();
    logEvent("Bench level set to " + String(v) + "%");
    reply(true, "Level set");
  } else if (cmd == "set_time") {
    long epoch = jsonNum(body, "value", 0);
    if (epoch < 1000000000) return reply(false, "Bad epoch");
    struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
    settimeofday(&tv, nullptr);
    logEvent("Clock set from dashboard");
    reply(true, "Clock synced");
  } else {
    reply(false, "Unknown command");
  }
}

static void handleSettings() {
  String body = server.arg("plain");
  g.set.nightStartMin = parseHHMM(jsonStr(body, "nightStart"), g.set.nightStartMin);
  g.set.nightEndMin = parseHHMM(jsonStr(body, "nightEnd"), g.set.nightEndMin);
  long sl = jsonNum(body, "startLevel", g.set.startLevelPct);
  long tl = jsonNum(body, "stopLevel", g.set.stopLevelPct);
  long mr = jsonNum(body, "maxRunMin", g.set.maxRunMin);
  long ss = jsonNum(body, "simSpeed", g.set.simSpeed);
  if (sl < 5 || sl > 95 || tl < 10 || tl > 99 || tl <= sl)
    return reply(false, "Levels invalid: stop must be above start");
  g.set.startLevelPct = sl; g.set.stopLevelPct = tl;
  g.set.maxRunMin = constrain(mr, 1, 600);
  g.set.simSpeed = constrain(ss, 1, 600);
  storageSave();
  logEvent("Settings saved");
  reply(true, "Settings saved");
}

// ---- WiFi provisioning: save router credentials to NVS, reboot to STA ----
static void handleWifi() {
  String body = server.arg("plain");
  String ssid = jsonStr(body, "ssid");
  String pass = jsonStr(body, "password");
  if (ssid == "__forget__") {
    g.wifiSsid = ""; g.wifiPassword = ""; storageSave();
    logEvent("WiFi credentials forgotten, rebooting to AP setup");
    reply(true, "WiFi forgotten. Rebooting to FarmPump-Setup AP.");
  } else {
    if (ssid.length() < 1 || ssid.length() > 32) return reply(false, "SSID must be 1-32 characters");
    if (pass.length() && (pass.length() < 8 || pass.length() > 63))
      return reply(false, "WiFi password must be 8-63 characters (or empty for open network)");
    if (g.state == ST_RUNNING || g.state == ST_STARTING)
      return reply(false, "Stop pump before changing WiFi (device reboots)");
    g.wifiSsid = ssid; g.wifiPassword = pass; storageSave();
    logEvent("WiFi credentials saved for SSID " + ssid + ", rebooting");
    reply(true, "Saved. Device rebooting and joining " + ssid + ". Reconnect phone to that WiFi, open http://farmpump.local");
  }
  restartPending = true;
  restartAtMs = millis() + 1500;
}

// ---- OTA: multipart .bin upload via Update library ----
static void handleOtaUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaInhibited = (g.state == ST_RUNNING || g.state == ST_STARTING);
    otaError = false;
    g.otaBytes = 0;
    if (otaInhibited) {
      g.otaStatus = "inhibited";
      logEvent("OTA refused: pump running");
      return;
    }
    g.otaStatus = "receiving";
    logEvent("OTA upload started: " + up.filename);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {  // writes to inactive OTA partition
      otaError = true; g.otaStatus = "failed";
      logEvent("OTA begin failed: " + String(Update.errorString()));
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (otaInhibited || otaError) return;
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      otaError = true; g.otaStatus = "failed";
      logEvent("OTA write failed: " + String(Update.errorString()));
    } else {
      g.otaBytes += up.currentSize;
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (otaInhibited || otaError) return;
    if (Update.end(true)) {  // verify + set boot partition
      g.otaStatus = "success";
      logEvent("OTA success, " + String((unsigned long)g.otaBytes) + " bytes, rebooting");
    } else {
      otaError = true; g.otaStatus = "failed";
      logEvent("OTA verify failed: " + String(Update.errorString()));
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    g.otaStatus = "failed";
    logEvent("OTA aborted by client");
  }
}

static void handleOtaDone() {
  if (otaInhibited) return reply(false, "OTA inhibited: pump is running. Stop pump first.");
  if (otaError || g.otaStatus != "success")
    return reply(false, "OTA failed. Previous firmware kept (rollback partition).");
  reply(true, "OTA success: " + String((unsigned long)g.otaBytes) + " bytes.");
  restartPending = true;
  restartAtMs = millis() + 1500;  // let response flush first
}

void webInit() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", DASHBOARD_HTML); });
  server.on("/api/status", HTTP_GET, []() { server.send(200, "application/json", statusJson()); });
  server.on("/api/command", HTTP_POST, handleCommand);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.on("/api/ota", HTTP_POST, handleOtaDone, handleOtaUpload);
  server.onNotFound([]() { server.send(404, "application/json", "{\"ok\":false,\"message\":\"not found\"}"); });
  server.begin();
  logEvent("Web dashboard started");
}

void webTick() {
  server.handleClient();
  if (restartPending && millis() > restartAtMs) {
    logEvent("Rebooting into new firmware");
    delay(100);
    ESP.restart();
  }
}
