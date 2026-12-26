#pragma once
#include <Arduino.h>

// Shared application state. Control logic owns it; web layer reads it.
enum Mode : uint8_t { MODE_AUTO, MODE_MANUAL, MODE_OFF };
enum PumpState : uint8_t { ST_OFF, ST_READY, ST_STARTING, ST_RUNNING, ST_STOPPING, ST_FAULT };

struct Settings {
  Mode mode = MODE_MANUAL;
  int nightStartMin = 22 * 60;
  int nightEndMin = 5 * 60;
  int startLevelPct = 85;
  int stopLevelPct = 90;
  int maxRunMin = 270;
  int simSpeed = 60;
};

struct Inputs {
  bool changeoverBorewell = false;
  bool phaseHealthy = false;
  bool overloadTripped = false;
  bool floatHH = false;
  bool estopHealthy = false;
  bool sensorFault = false;
  int potRaw = 0;
};

struct FillReport {
  bool valid = false;
  float startPct = 0, endPct = 0, litres = 0;
  uint32_t durationS = 0;
};

struct AppState {
  Settings set;
  Inputs in;
  PumpState state = ST_OFF;
  float levelPct = 40.0f;          // simulated / pot-derived tank level
  float currentA = 0.0f;           // simulated motor current
  float voltageV = 415.0f;         // simulated supply voltage
  float flowLMin = 0.0f;
  String faultReason = "";
  String inhibitReason = "";       // why start is currently not allowed
  uint32_t bootMs = 0;
  uint32_t runStartMs = 0;
  uint32_t stateSinceMs = 0;
  bool timeSynced = false;
  bool wifiSta = false;
  String wifiSsid = "";       // saved router SSID (password never exposed)
  String wifiPassword = "";
  String ipAddress = "";
  String otaStatus = "idle";       // idle|receiving|success|failed|inhibited
  size_t otaBytes = 0;
  FillReport lastFill;
  float fillStartPct = 0;
  // dry-run check bookkeeping
  uint32_t dryWindowStartMs = 0;
  float dryWindowStartPct = 0;
};

extern AppState g;

const char* modeName(Mode m);
const char* stateName(PumpState s);
void logEvent(const String& msg);
String eventsJson();
