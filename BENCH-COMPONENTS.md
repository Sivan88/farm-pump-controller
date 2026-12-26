# Bench-test components — minimal list (UAE / Amazon.ae / noon)

Goal: test dashboard connectivity, OTA update and control logic with real
hardware at minimum cost. **Bench only — nothing here connects to the real
pump, starter or panel.**

## Buy now (bench)

| # | Item | Notes |
|---|------|-------|
| 1 | ESP32-S3 DevKit (N16R8, 16 MB flash / 8 MB PSRAM), USB-C | Primary board. If much cheaper, a generic ESP32 DevKit (WROOM-32, 4 MB) also works — firmware has an `esp32dev` build env and pin map for it. |
| 2 | 1-channel 5 V relay module, opto-isolated | Simulates pump contactor command. Listen for click / watch its LED. |
| 3 | Breadboard (830 tie-points) | |
| 4 | Jumper wires, male-to-male + male-to-female pack | |
| 5 | 10 kΩ potentiometer | Tank-level simulation (optional; level is simulated in firmware by default, pot is for later sensor-input testing). |
| 6 | 5× toggle switches or push buttons | Simulate changeover, phase healthy, overload, float HH, E-stop inputs. Toggle switches are easier for steady states. |
| 7 | LEDs (red + green) with 330 Ω resistors, or an LED module | Fault indication. Relay module already has an LED for pump output. |
| 8 | USB-C **data** cable | Charge-only cables will not flash. Check it transfers data. |
| 9 | 5 V phone charger (any spare) | Power the board away from laptop after flashing. |
| 10 | Active buzzer 5 V (optional) | Fault beep. Skip if cost matters. |
| 11 | Small multimeter (only if you don't already own one) | Continuity / 3.3 V checks. |

Search terms: "ESP32-S3 DevKit N16R8", "1 channel relay module 5V optocoupler",
"breadboard jumper wire kit", "toggle switch SPST", "10k potentiometer".

## Do NOT buy yet

These belong to the farm installation in India, after KiCad/PCB design is
finalised: SIM/4G modem (dropped — Jio WiFi router instead), hydrostatic
level transmitter, float switches (real), current transformers, contactor /
interposing relay for the DOL starter, phase-failure relay, 24 V PSU,
battery + charger, DIN-rail enclosure, panel wiring/cables.

## Wiring summary

Full pin table is in `README.md`. All switch inputs go between the GPIO and
GND (internal pull-ups, no resistors needed). Relay module: VCC→5 V (USB pin),
GND→GND, IN→relay GPIO.
