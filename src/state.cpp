#include "state.h"
#include <time.h>

AppState g;

const char* modeName(Mode m) {
  return m == MODE_AUTO ? "AUTO" : (m == MODE_MANUAL ? "MANUAL" : "OFF");
}
const char* stateName(PumpState s) {
  switch (s) {
    case ST_OFF: return "OFF";
    case ST_READY: return "READY";
    case ST_STARTING: return "STARTING";
    case ST_RUNNING: return "RUNNING";
    case ST_STOPPING: return "STOPPING";
    case ST_FAULT: return "FAULT";
  }
  return "?";
}

// Small ring buffer of events for the dashboard log.
static const int MAX_EVENTS = 24;
static String events[MAX_EVENTS];
static int eventHead = 0, eventCount = 0;

void logEvent(const String& msg) {
  char ts[16] = "--:--:--";
  time_t now = time(nullptr);
  if (now > 1000000000) {
    struct tm t; localtime_r(&now, &t);
    strftime(ts, sizeof(ts), "%H:%M:%S", &t);
  }
  String line = String(ts) + "  " + msg;
  events[eventHead] = line;
  eventHead = (eventHead + 1) % MAX_EVENTS;
  if (eventCount < MAX_EVENTS) eventCount++;
  Serial.println(line);
}

static String jsonEscape(const String& s) {
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

String eventsJson() {
  String o = "[";
  int start = (eventHead - eventCount + MAX_EVENTS) % MAX_EVENTS;
  for (int i = 0; i < eventCount; i++) {
    if (i) o += ",";
    o += "\"" + jsonEscape(events[(start + i) % MAX_EVENTS]) + "\"";
  }
  o += "]";
  return o;
}
