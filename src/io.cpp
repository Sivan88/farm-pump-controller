#include "io.h"
#include "state.h"
#include "pins.h"
#include "config.h"

// Debounced digital input (active LOW, switch to GND).
struct Di {
  int pin; bool raw = true; bool stable = true; uint32_t since = 0;
  void init(int p) { pin = p; pinMode(pin, INPUT_PULLUP); raw = stable = digitalRead(pin); }
  bool closed() {  // true = switch closed to GND
    bool r = digitalRead(pin);
    if (r != raw) { raw = r; since = millis(); }
    if (millis() - since >= DI_DEBOUNCE_MS) stable = raw;
    return stable == LOW;
  }
};

static Di diChangeover, diPhase, diOverload, diFloatHH, diEstop;
static uint32_t lastLevelMs = 0;
static uint32_t sensorBadSince = 0;

void ioInit() {
  diChangeover.init(PIN_DI_CHANGEOVER);
  diPhase.init(PIN_DI_PHASE);
  diOverload.init(PIN_DI_OVERLOAD);
  diFloatHH.init(PIN_DI_FLOAT_HH);
  diEstop.init(PIN_DI_ESTOP);
  pinMode(PIN_DO_RELAY, OUTPUT);
  pinMode(PIN_DO_FAULT_LED, OUTPUT);
  pinMode(PIN_DO_BUZZER, OUTPUT);
  ioSetRelay(false);
  ioSetFaultLed(false);
  digitalWrite(PIN_DO_BUZZER, LOW);
  analogReadResolution(12);
  lastLevelMs = millis();
}

void ioSetRelay(bool on) {
#if RELAY_ACTIVE_LOW
  digitalWrite(PIN_DO_RELAY, on ? LOW : HIGH);
#else
  digitalWrite(PIN_DO_RELAY, on ? HIGH : LOW);
#endif
}
void ioSetFaultLed(bool on) { digitalWrite(PIN_DO_FAULT_LED, on ? HIGH : LOW); }
void ioBeep(int ms) { digitalWrite(PIN_DO_BUZZER, HIGH); delay(ms); digitalWrite(PIN_DO_BUZZER, LOW); }

void ioPoll() {
  g.in.changeoverBorewell = diChangeover.closed();
  g.in.phaseHealthy = diPhase.closed();
  g.in.overloadTripped = diOverload.closed();
  g.in.floatHH = diFloatHH.closed();
  g.in.estopHealthy = diEstop.closed();
  g.in.potRaw = analogRead(PIN_LEVEL_POT);

#if LEVEL_SOURCE_POT
  // Potentiometer = tank level. Rails held for >5 s = disconnected sensor.
  if (g.in.potRaw < 10 || g.in.potRaw > 4085) {
    if (!sensorBadSince) sensorBadSince = millis();
    g.in.sensorFault = (millis() - sensorBadSince > 5000);
  } else {
    sensorBadSince = 0;
    g.in.sensorFault = false;
    g.levelPct = constrain(g.in.potRaw * 100.0f / 4095.0f, 0.0f, 100.0f);
  }
#else
  g.in.sensorFault = false;
  // Simulated level: rises at FILL_RATE while running (x simSpeed for bench),
  // slow draw-down while stopped so AUTO cycles can be observed.
  uint32_t now = millis();
  float dtMin = (now - lastLevelMs) / 60000.0f;
  lastLevelMs = now;
  if (g.state == ST_RUNNING || g.state == ST_STARTING) {
    float risePctPerMin = (FILL_RATE_L_MIN / TANK_CAPACITY_L) * 100.0f;
    g.levelPct += risePctPerMin * g.set.simSpeed * dtMin;
  } else {
    g.levelPct -= 0.02f * g.set.simSpeed * dtMin;  // gentle consumption
  }
  g.levelPct = constrain(g.levelPct, 0.0f, 100.0f);
#endif

  // Simulated electricals (real CT / voltage sensing comes with PCB).
  float t = millis() / 1000.0f;
  g.voltageV = g.in.phaseHealthy ? 415.0f + 4.0f * sinf(t * 0.11f) : 0.0f;
  if (g.state == ST_RUNNING) {
    g.currentA = 7.2f + 0.25f * sinf(t * 0.7f);
    g.flowLMin = FILL_RATE_L_MIN;
  } else if (g.state == ST_STARTING) {
    g.currentA = 18.0f;  // DOL inrush indication
    g.flowLMin = 0;
  } else {
    g.currentA = 0;
    g.flowLMin = 0;
  }
}
