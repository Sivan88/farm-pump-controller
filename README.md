# Farm Pump Controller — Bench Firmware v0.1.1-bench

ESP32 WiFi firmware skeleton for the borewell pump + tank controller.
**No SIM modem** — the farm unit will join the Jio WiFi router; the ESP32
serves its own dashboard. This bench build tests dashboard connectivity,
OTA update and control logic with switches/LEDs/relay module.

> ⚠️ **Bench only.** Do not connect this to a real pump, DOL starter or
> panel. Real installation needs the custom PCB, interposing relay,
> hardwired E-stop/stop and supervised commissioning.

## Features

- Embedded mobile dashboard (dark) at `http://farmpump.local` or the board IP
- Tank level %/litres/depth (50,000 L, 5 m tank), pump state, simulated
  current/voltage/flow, input status pills, event log, last-fill report
- Modes **AUTO** (night window 22:00–05:00, start <85%, stop 90%),
  **MANUAL**, **OFF** — set from dashboard, stored in NVS
- Interlocks: changeover position, phase healthy, overload, float
  high-high, E-stop, level-sensor fault, max run time (4.5 h),
  dry-run/no-flow (level-rise check), 60 s boot hold-off
- OTA update from dashboard (`.bin` upload, progress, status);
  inhibited while pump runs; dual-partition rollback, app marked valid
  after successful boot
- WiFi provisioning from dashboard: first boot AP `FarmPump-Setup`
  (password `farmpump123`, open `http://192.168.4.1`), enter router
  SSID/password in WiFi setup card, saved in NVS, reboot joins router;
  wrong password falls back to AP after ~20 s; Forget WiFi button;
  mDNS `farmpump.local`, NTP, timezone IST default

## 1. WiFi credentials (no code edit)

Flash as-is. First boot creates AP `FarmPump-Setup` / `farmpump123`.
Join it, open `http://192.168.4.1`, dashboard WiFi setup card: enter
home/farm router SSID + password, Save WiFi & reboot. Credentials are
stored in NVS and survive OTA/power loss. Then use
`http://farmpump.local` on the router WiFi.

## 2. Build

VS Code + PlatformIO extension: open this folder, select environment
`esp32-s3-devkitc-1`, click **Build**. Or CLI:

```bash
pio run -e esp32-s3-devkitc-1          # ESP32-S3 DevKit N16R8 (primary)
pio run -e esp32dev                    # generic ESP32 DevKit (4 MB)
```

Output: `.pio/build/esp32-s3-devkitc-1/firmware.bin`

## 3. Flash first time (USB)

Easiest (Windows 11, no install): Chrome/Edge web flasher
(Adafruit WebSerial ESPTool), flash
`farm-pump-v0.1.1-bench-esp32s3-FULLFLASH.bin` at offset `0x0`.
The plain `firmware-v0.1.1-bench-esp32s3.bin` is the OTA image only.

Or PlatformIO **Upload** button, or:

```bash
pio run -e esp32-s3-devkitc-1 -t upload
pio device monitor                     # 115200 baud, shows IP address
```

If upload fails to connect, hold **BOOT**, tap **RESET**, release BOOT,
retry. Use a USB-C **data** cable.

## 4. OTA update (after first USB flash)

Dashboard → *Firmware OTA update* → choose new `firmware.bin` →
**Upload & update**. Pump must be stopped. Progress bar shows upload %;
device verifies, switches partition and reboots; dashboard reconnects
showing the new firmware version. A bad image rolls back automatically.

Test OTA: bump `FW_VERSION` in `include/config.h` to `v0.2.0-bench`,
build, upload the new `.bin` through the dashboard, confirm the version
changes after reboot.

## Bench wiring

Switches/buttons: GPIO → switch → GND (internal pull-up, closed = LOW).
Relay module: VCC→5 V, GND→GND, IN→relay GPIO (active LOW default,
`RELAY_ACTIVE_LOW` in `include/pins.h`).

| Function | ESP32-S3 GPIO | ESP32 DevKit GPIO | Closed switch means |
|---|---|---|---|
| DI changeover | 4 | 13 | Changeover at BOREWELL |
| DI phase healthy | 5 | 14 | Supply/phase healthy |
| DI overload | 6 | 27 | Overload TRIPPED (fault) |
| DI float high-high | 7 | 26 | Float UP (fault) |
| DI E-stop healthy | 15 | 25 | E-stop healthy (open = pressed) |
| Level potentiometer wiper | 1 (ADC) | 34 (ADC) | 0–3.3 V, ends to 3.3 V/GND |
| DO relay (pump cmd) | 16 | 33 | Relay energised = pump run |
| DO fault LED | 17 | 32 | LED + 330 Ω to GND |
| DO buzzer (optional) | 18 | 23 | Active buzzer to GND |

Normal bench switch positions for a start: changeover **closed**,
phase **closed**, overload **open**, float HH **open**, E-stop **closed**.

Level source: simulated rise at 125 L/min × `simSpeed` (default 60×, so
40%→90% in ~3.3 min) while running. Set `LEVEL_SOURCE_POT 1` in
`config.h` to drive level from the potentiometer instead — holding the
pot still while running trips dry-run/no-flow after 60 s (good test).
Dashboard slider also sets simulated level directly.

## Test sequence

1. **Dashboard connect** — flash, open serial monitor, note IP, open
   dashboard on phone (same WiFi) or join `FarmPump-Setup` AP.
2. **Interlock check** — set switches to normal positions above; input
   pills go green. Open changeover switch → start refused with reason.
3. **Manual run** — mode MANUAL → Start. Relay clicks, state
   STARTING→RUNNING, level rises, stops automatically at stop level.
4. **Trip tests** — while running: close overload switch → FAULT trip,
   fault LED on. Open it, Reset fault. Repeat with float HH, phase,
   changeover, E-stop (open it).
5. **AUTO night fill** — set night window to include current time,
   level slider below start level, mode AUTO → auto-start. Note: in AP
   mode use *Sync clock from phone* first (no NTP without internet).
6. **OTA** — stop pump, upload a rebuilt `.bin` with bumped version,
   watch progress, confirm new version after reboot. Try OTA while
   running → refused with inhibit message.
7. **Power-cycle** — mode/settings/level restored from NVS; pump does
   not start during first 60 s.

## REST API

```bash
curl http://farmpump.local/api/status
curl -X POST http://farmpump.local/api/command -H 'Content-Type: application/json' \
     -d '{"cmd":"mode","value":"AUTO"}'
curl -X POST http://farmpump.local/api/command -H 'Content-Type: application/json' \
     -d '{"cmd":"start"}'        # also: stop | reset | set_level | set_time
curl -X POST http://farmpump.local/api/settings -H 'Content-Type: application/json' \
     -d '{"nightStart":"22:00","nightEnd":"05:00","startLevel":85,"stopLevel":90,"maxRunMin":270}'
curl -F firmware=@firmware.bin http://farmpump.local/api/ota
```

## Code layout

```
include/config.h      version, WiFi, tank, timing constants
include/pins.h        bench pin map (S3 + ESP32)
include/state.h       shared state, settings, inputs
src/main.cpp          WiFi STA/AP, mDNS, NTP, main loop (100 ms tick)
src/pump_control.cpp  state machine, interlocks, AUTO night fill
src/io.cpp            debounced DIs, level simulation/pot, relay/LED
src/web_server.cpp    dashboard + REST API + OTA upload
src/dashboard_html.h  single-page dashboard (no external assets)
src/storage.cpp       NVS persistence (Preferences)
```

## Known bench limitations

- Current/voltage/flow are simulated; real CT + voltage sensing comes
  with the PCB. Level is simulated or potentiometer, not a transmitter.
- No contactor feedback input on bench (STARTING is timed 2 s).
- SMS fallback dropped with the modem; remote access beyond farm LAN
  (e.g. from home 30 km away) needs a later decision — VPN/Tailscale on
  the Jio router, or a cloud MQTT bridge. Dashboard logic/API stays same.
- Dry-run window is 60 s for bench; tune for real fill rate at
  commissioning (design basis: <5 cm rise in 15 min).

## Roadmap (after hardware bench test)

- v0.2: EMQX Cloud MQTT (TLS) telemetry/commands/alerts + MQTT-triggered
  remote OTA (MQTT command -> HTTPS download -> inactive partition ->
  verify -> reboot -> report version; inhibited while pump runs).
  Local AUTO control stays independent of cloud.
  Broker is ready: EMQX Cloud Serverless (Singapore),
  `n616080e.aka.ap-southeast-1.emqxsl.com`, board TLS 8883,
  dashboard WSS 8084, topic base `farm/tvl1/bw1`, board login `bw1`,
  dashboard login `dash-sivan`. Passwords are never stored in this
  repo/Drive/bin; entered on board setup page, kept in NVS.
  Full details: [docs/EMQX-MQTT.md](docs/EMQX-MQTT.md)
- Release system: source in GitHub `Sivan88/farm-pump-controller`;
  .bin files pushed as Base64 in `releases/<version>/` and decoded,
  SHA-256 verified and published as GitHub Release assets by
  `.github/workflows/decode-firmware.yml`; archive + log also in
  Google Drive `Farm Digitizing/Firmware`.
