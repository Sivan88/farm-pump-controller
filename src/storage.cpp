#include "storage.h"
#include "state.h"
#include "config.h"
#include <Preferences.h>

static Preferences prefs;

void storageLoad() {
  prefs.begin("farmpump", true);
  g.set.mode = (Mode)prefs.getUChar("mode", MODE_MANUAL);
  g.set.nightStartMin = prefs.getInt("nStart", DEFAULT_NIGHT_START_MIN);
  g.set.nightEndMin = prefs.getInt("nEnd", DEFAULT_NIGHT_END_MIN);
  g.set.startLevelPct = prefs.getInt("startLvl", DEFAULT_START_LEVEL_PCT);
  g.set.stopLevelPct = prefs.getInt("stopLvl", DEFAULT_STOP_LEVEL_PCT);
  g.set.maxRunMin = prefs.getInt("maxRun", DEFAULT_MAX_RUN_MIN);
  g.set.simSpeed = prefs.getInt("simSpeed", SIM_SPEED_DEFAULT);
  g.levelPct = prefs.getFloat("level", 40.0f);
  g.wifiSsid = prefs.getString("wifiSsid", "");
  g.wifiPassword = prefs.getString("wifiPass", "");
  prefs.end();
}

void storageSave() {
  prefs.begin("farmpump", false);
  prefs.putUChar("mode", (uint8_t)g.set.mode);
  prefs.putInt("nStart", g.set.nightStartMin);
  prefs.putInt("nEnd", g.set.nightEndMin);
  prefs.putInt("startLvl", g.set.startLevelPct);
  prefs.putInt("stopLvl", g.set.stopLevelPct);
  prefs.putInt("maxRun", g.set.maxRunMin);
  prefs.putInt("simSpeed", g.set.simSpeed);
  prefs.putFloat("level", g.levelPct);
  prefs.putString("wifiSsid", g.wifiSsid);
  prefs.putString("wifiPass", g.wifiPassword);
  prefs.end();
}
