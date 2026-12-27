# Farm Pump Firmware — Version Log

| Version | Date | Type | Changes | Hardware tested |
|---|---|---|---|---|
| v0.1.0-bench | 2026-12-25 | Bench | First build: WiFi dashboard, AUTO/MANUAL/OFF, night window 22:00–05:00, start <85% stop 90%, interlocks, simulated level/current, dashboard OTA upload, AP fallback. WiFi credentials compiled in. | No — compile only |
| v0.1.1-bench | 2026-12-26 | Bench | WiFi provisioning from dashboard (AP setup -> enter router SSID/password -> saved in NVS -> reboot joins router, wrong password falls back to AP, Forget WiFi). FULLFLASH image for first USB flash at 0x0. | No — compile only, awaiting noon bench hardware |
| v0.2 (planned) | — | Bench | EMQX Cloud MQTT telemetry/commands/alerts + MQTT-triggered remote OTA (HTTPS download, checksum, rollback, inhibited while pump runs). Broker ready 2026-12-26: Serverless Singapore n616080e, TLS 8883/WSS 8084, topic farm/tvl1/bw1, logins bw1/dash-sivan, ACL least-privilege, details in docs/EMQX-MQTT.md and Drive 04 Broker (EMQX). Build after hardware bench test, on Sivan's go-ahead; keep both Muse/Claude firmwares until bench decision. | — |

## Files per version
- `farm-pump-vX.Y.Z-bench-esp32s3-FULLFLASH.bin` — first USB flash only, offset 0x0
- `firmware-vX.Y.Z-bench-esp32s3.bin` — OTA update image
- `farm-pump-firmware-bench-vX.Y.Z.zip` — full project source + bins + README + this log
- SHA-256 checksums recorded with each release in chat/Drive log
