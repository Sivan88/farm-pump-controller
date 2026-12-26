#include "pump_control.h"
#include "state.h"
#include "config.h"
#include "io.h"
#include "storage.h"
#include <time.h>

// ============================================================
//  Pump control: state machine + interlocks + night-fill AUTO.
//  Hardwired protections (E-stop, DOL stop) stay outside this
//  code on the real panel; here they are simulated inputs.
// ============================================================

static void setState(PumpState s) {
  if (g.state != s) {
    g.state = s;
    g.stateSinceMs = millis();
    logEvent(String("State -> ") + stateName(s));
  }
}

int minutesNow() {
  time_t now = time(nullptr);
  if (now < 1000000000) return -1;
  struct tm t; localtime_r(&now, &t);
  return t.tm_hour * 60 + t.tm_min;
}

bool inNightWindow() {
  int m = minutesNow();
  if (m < 0) return false;
  int a = g.set.nightStartMin, b = g.set.nightEndMin;
  if (a == b) return true;
  if (a < b) return m >= a && m < b;
  return m >= a || m < b;            // window wraps midnight (22:00-05:00)
}

// Returns "" if start allowed, else human-readable inhibit reason.
static String startInhibit(bool forAuto) {
  if (millis() - g.bootMs < BOOT_START_DELAY_S * 1000UL)
    return "Boot delay, pump held off after power-on";
  if (!g.in.estopHealthy) return "E-stop pressed";
  if (!g.in.changeoverBorewell) return "Changeover not at BOREWELL";
  if (!g.in.phaseHealthy) return "Phase failure / supply unhealthy";
  if (g.in.overloadTripped) return "Overload tripped";
  if (g.in.floatHH) return "Tank high-high float up";
  if (g.in.sensorFault) return "Level sensor fault";
  if (g.levelPct >= g.set.stopLevelPct) return "Tank at/above stop level";
  if (forAuto) {
    if (minutesNow() < 0) return "Clock not synced (NTP)";
    if (!inNightWindow()) return "Outside night window";
    if (g.levelPct >= g.set.startLevelPct) return "Level above AUTO start level";
  }
  return "";
}

static void doStart(const char* why) {
  ioSetRelay(true);
  g.runStartMs = millis();
  g.fillStartPct = g.levelPct;
  g.dryWindowStartMs = millis();
  g.dryWindowStartPct = g.levelPct;
  setState(ST_STARTING);
  logEvent(String("Pump start: ") + why);
}

static void doStop(const char* why, bool fault) {
  ioSetRelay(false);
  if (g.state == ST_RUNNING || g.state == ST_STARTING) {
    g.lastFill.valid = true;
    g.lastFill.startPct = g.fillStartPct;
    g.lastFill.endPct = g.levelPct;
    g.lastFill.litres = (g.levelPct - g.fillStartPct) / 100.0f * TANK_CAPACITY_L;
    g.lastFill.durationS = (millis() - g.runStartMs) / 1000;
    storageSave();  // persist level
  }
  logEvent(String(fault ? "Pump TRIP: " : "Pump stop: ") + why);
  if (fault) {
    g.faultReason = why;
    ioSetFaultLed(true);
    ioBeep(200);
    setState(ST_FAULT);
  } else {
    setState(ST_STOPPING);
  }
}

void pumpInit() {
  g.bootMs = millis();
  g.stateSinceMs = millis();
  setState(g.set.mode == MODE_OFF ? ST_OFF : ST_READY);
  logEvent(String("Boot, mode ") + modeName(g.set.mode) + " (pump held off " +
           BOOT_START_DELAY_S + " s)");
}

bool pumpRequestStart(String& why) {
  if (g.state == ST_RUNNING || g.state == ST_STARTING) { why = "Already running"; return false; }
  if (g.state == ST_FAULT) { why = "Fault latched: " + g.faultReason; return false; }
  if (g.set.mode == MODE_OFF) { why = "Mode is OFF"; return false; }
  why = startInhibit(false);
  if (why.length()) { logEvent("Manual start refused: " + why); return false; }
  doStart("manual command");
  return true;
}

void pumpRequestStop(const char* why) {
  if (g.state == ST_RUNNING || g.state == ST_STARTING) doStop(why, false);
}

bool pumpResetFault(String& why) {
  if (g.state != ST_FAULT) { why = "No fault latched"; return false; }
  // Fault condition must be cleared before reset is accepted.
  if (!g.in.estopHealthy) why = "E-stop still pressed";
  else if (g.in.overloadTripped) why = "Overload still tripped";
  else if (g.in.floatHH) why = "High-high float still up";
  else if (!g.in.phaseHealthy) why = "Phase still unhealthy";
  else if (g.in.sensorFault) why = "Level sensor still faulty";
  else {
    g.faultReason = "";
    ioSetFaultLed(false);
    setState(g.set.mode == MODE_OFF ? ST_OFF : ST_READY);
    logEvent("Fault reset");
    return true;
  }
  return false;
}

void pumpSetMode(int mode) {
  g.set.mode = (Mode)constrain(mode, 0, 2);
  storageSave();
  logEvent(String("Mode -> ") + modeName(g.set.mode));
  if (g.set.mode == MODE_OFF) {
    if (g.state == ST_RUNNING || g.state == ST_STARTING) doStop("mode OFF", false);
    else if (g.state != ST_FAULT) setState(ST_OFF);
  } else if (g.state == ST_OFF) {
    setState(ST_READY);
  }
}

void pumpTick() {
  uint32_t now = millis();
  bool running = (g.state == ST_RUNNING || g.state == ST_STARTING);

  // ---- Trip conditions while running (checked first, always) ----
  if (running) {
    if (!g.in.estopHealthy) return doStop("E-stop pressed", true);
    if (!g.in.changeoverBorewell) return doStop("Changeover moved away from BOREWELL", true);
    if (!g.in.phaseHealthy) return doStop("Phase failure", true);
    if (g.in.overloadTripped) return doStop("Overload tripped", true);
    if (g.in.floatHH) return doStop("Tank high-high float", true);
    if (g.in.sensorFault) return doStop("Level sensor fault", true);
    if (g.levelPct >= g.set.stopLevelPct) return doStop("Stop level reached", false);
    if (now - g.runStartMs > (uint32_t)g.set.maxRunMin * 60000UL)
      return doStop("Max run time exceeded", true);
    if (g.set.mode == MODE_AUTO && minutesNow() >= 0 && !inNightWindow())
      return doStop("Night window ended", false);
    // Dry-run / no-flow: level must rise while running.
    if (g.state == ST_RUNNING && now - g.dryWindowStartMs > DRY_CHECK_WINDOW_S * 1000UL) {
      float rise = g.levelPct - g.dryWindowStartPct;
      if (rise < DRY_MIN_RISE_PCT) return doStop("Dry-run / no flow (level not rising)", true);
      g.dryWindowStartMs = now;
      g.dryWindowStartPct = g.levelPct;
    }
  }

  // ---- State transitions ----
  switch (g.state) {
    case ST_STARTING:
      if (now - g.stateSinceMs >= STARTING_TIME_MS) setState(ST_RUNNING);
      break;
    case ST_STOPPING:
      if (now - g.stateSinceMs >= STOPPING_TIME_MS)
        setState(g.set.mode == MODE_OFF ? ST_OFF : ST_READY);
      break;
    case ST_READY:
      if (g.set.mode == MODE_AUTO) {
        String why = startInhibit(true);
        g.inhibitReason = why;
        if (why.length() == 0) doStart("AUTO night fill");
      } else {
        g.inhibitReason = startInhibit(false);
      }
      break;
    case ST_OFF:
      g.inhibitReason = "Mode is OFF";
      break;
    case ST_FAULT:
      g.inhibitReason = "Fault: " + g.faultReason;
      break;
    default:
      g.inhibitReason = "";
      break;
  }
}
