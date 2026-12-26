#pragma once
// ============================================================
//  Farm pump controller -- bench firmware configuration
//  WiFi credentials are entered after flashing from the dashboard
//  (AP setup mode) and stored in NVS. No code edit needed.
// ============================================================

#define FW_VERSION   "v0.1.1-bench"
#define HW_REVISION  "Bench DevKit"

// ---- WiFi (Jio router at farm / home router for bench) ----
// Leave placeholders to force AP setup mode "FarmPump-Setup".
#define WIFI_SSID     "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define AP_SSID       "FarmPump-Setup"
#define AP_PASSWORD   "farmpump123"      // min 8 chars
#define MDNS_NAME     "farmpump"         // http://farmpump.local

// ---- Time ----
// POSIX TZ string. IST = UTC+5:30 -> "IST-5:30". UAE would be "GST-4".
#define TZ_POSIX      "IST-5:30"
#define NTP_SERVER    "pool.ntp.org"

// ---- Tank (50,000 L, 5 m high, circular) ----
#define TANK_CAPACITY_L   50000.0f
#define TANK_HEIGHT_M     5.0f
#define FILL_RATE_L_MIN   125.0f         // measured estimate: 30,000 L / 4 h

// ---- Level source ----
// 0 = simulated level (rises while pump runs), 1 = potentiometer on ADC pin
#define LEVEL_SOURCE_POT  0
// Bench speed-up for simulated level: 60 = 1 min of filling per real second
// of pump run (40% -> 90% in ~3.3 min). Set 1 for real-time behaviour.
#define SIM_SPEED_DEFAULT 60

// ---- Control defaults (changeable from dashboard, stored in NVS) ----
#define DEFAULT_NIGHT_START_MIN  (22 * 60)   // 22:00
#define DEFAULT_NIGHT_END_MIN    (5 * 60)    // 05:00
#define DEFAULT_START_LEVEL_PCT  85          // AUTO start below this
#define DEFAULT_STOP_LEVEL_PCT   90          // stop at this
#define DEFAULT_MAX_RUN_MIN      270         // 4.5 h hard limit

// ---- Safety / timing ----
#define BOOT_START_DELAY_S   60     // pump never starts in first 60 s after boot
#define STARTING_TIME_MS     2000   // contactor pull-in simulation
#define STOPPING_TIME_MS     1000
#define DRY_CHECK_WINDOW_S   60     // bench: check level rise every 60 s of run
#define DRY_MIN_RISE_PCT     0.5f   // min rise in window, else dry-run/no-flow trip
#define DI_DEBOUNCE_MS       50
