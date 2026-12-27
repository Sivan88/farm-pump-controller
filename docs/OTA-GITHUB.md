# OTA update from GitHub — design for v0.2

Status: design only. Current v0.1.1 OTA is local dashboard .bin
upload. Remote GitHub OTA is built in v0.2 after hardware bench
test, on Sivan's go-ahead, together with EMQX MQTT.

## Release pipeline (already working)

1. Muse builds firmware, bumps version, updates CHANGELOG.
2. Source pushed to GitHub `Sivan88/farm-pump-controller`.
3. `.bin` files pushed as Base64 in `releases/<version>/` with
   `SHA256SUMS.txt` (connector push is text-only).
4. GitHub Action decodes, verifies SHA-256, publishes GitHub
   Release `<version>` with FULLFLASH + OTA .bin assets.
5. Same package archived in Google Drive with version log.

## Real-use update flow (farm, pump at 30 km)

1. Sivan opens remote dashboard (phone, home). Dashboard shows
   board firmware version from retained MQTT status, and latest
   GitHub release version.
2. Sivan taps "Update to vX.Y.Z" and confirms. Dashboard publishes
   MQTT command to `farm/tvl1/bw1/cmd` with version, OTA .bin
   download URL (GitHub Release asset) and SHA-256.
3. Board checks safety first: pump stopped, not starting, supply
   healthy. If pump is running or inside fill window with fill
   pending, update is refused/postponed and reason published.
4. Board downloads .bin over HTTPS from GitHub (public repo, no
   token needed on board), streams into inactive OTA partition,
   verifies SHA-256 before switching boot partition.
5. Board publishes progress/status by MQTT, reboots, new firmware
   self-tests (WiFi, inputs, control loop) and marks itself valid.
6. Dashboard shows new version + "OTA success". If boot/self-test
   fails, bootloader rolls back to previous firmware and board
   reports rollback reason. WiFi/MQTT credentials and settings in
   NVS survive both update and rollback.

## Rules

- Manual trigger only. No silent auto-update of a pump controller.
- Never OTA while pump running/starting; prefer daytime, outside
  22:00-05:00 fill window, tank not critical.
- SHA-256 mandatory; version must be newer (no accidental downgrade
  unless Sivan explicitly forces a rollback release).
- Public repo = board needs no GitHub token. If repo ever goes
  private, do not put a GitHub token in firmware; use signed
  short-lived download URL via MQTT command instead.
- Board checks for new release only on dashboard request or once
  daily, respecting GitHub API rate limits; MQTT command path
  needs no GitHub API call from board at all.
- Local dashboard OTA upload and USB full-flash remain recovery
  paths if cloud/GitHub is unreachable. Local AUTO control never
  depends on GitHub, EMQX or internet.
