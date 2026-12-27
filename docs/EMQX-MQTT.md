# EMQX Cloud MQTT — connection and integration plan

Status: broker created by Sivan on 2026-12-26. Firmware MQTT build
(v0.2) is deferred until after the hardware bench test, on Sivan's
go-ahead. This document records the broker setup so both competing
firmwares are compared on the same broker and topic base.

## Broker

- EMQX Cloud Serverless, project "Farm", deployment `n616080e`
- Region: ap-southeast-1 (Singapore)
- Address: `n616080e.aka.ap-southeast-1.emqxsl.com`
- Board: MQTT over TLS, port **8883**
- Dashboard: WebSocket over TLS, port **8084**,
  `wss://n616080e.aka.ap-southeast-1.emqxsl.com:8084/mqtt`
- CA certificate: `emqxsl-ca.crt` in Google Drive folder
  `04 Broker (EMQX)` (DigiCert Global Root G2)
- Connection details file in same Drive folder:
  `EMQX broker connection details`
- Free Serverless quota is far above one pump's usage
  (~45k of 1M session-minutes/month estimated). Keep spend limit 0.

## Logins and authorization (least privilege)

Passwords are **not** in this repo, Drive, or firmware image.
They stay in Sivan's password manager and are entered on the
board setup page / dashboard login only, stored in board NVS.

- `bw1` — the board
  1. `farm/tvl1/bw1/cmd` Subscribe Allow
  2. `farm/tvl1/bw1/cmd` Publish Deny
  3. `farm/tvl1/bw1/#` Publish Allow
- `dash-sivan` — the dashboard
  - `farm/tvl1/+/cmd` Publish Allow
  - `farm/tvl1/#` Subscribe Allow
- All other users: `#` Publish & Subscribe Deny

## Topic base

`farm/tvl1/bw1` (tvl = Tirunelveli site, bw1 = borewell 1).
Planned v0.2 topics under this base: `cmd` (dashboard -> board),
telemetry/status, events/alerts, fill report, OTA status,
last-will offline indication. Exact payload spec to be frozen
before v0.2 build, matching the bench-test winner's needs.

## v0.2 integration rules

- Local AUTO night-fill and interlocks run independent of cloud;
  MQTT is monitoring, alerts, remote manual and remote OTA trigger.
- Broker address/port/username/password/CA entered on board setup
  page after flashing, saved in NVS — no code edit, no recompile,
  no credentials in GitHub/Drive/bin.
- Remote OTA: MQTT command carries version + HTTPS .bin URL +
  SHA-256; board downloads over HTTPS into inactive OTA partition,
  verifies checksum, reboots, reports new version; inhibited while
  pump running; rollback on failed boot.
- TLS with CA verification on port 8883; reconnect with backoff;
  retained status + last-will for offline detection.
