# AJAN 01 — Snapmaker 06: source identity and field reports

2026-12-24. [Evidence](snapmaker-06-evidence.json). 65/65 prior source records matched pinned Git trees, 63 distinct source paths across 14 snapshots. This is not semantic revalidation.

- [Snapmaker/SnapmakerJ1-Firmware-Issues #1](https://github.com/Snapmaker/SnapmakerJ1-Firmware-Issues/issues/1), 2022-12-15: Copy-mode preview reportedly differed from running screen in per-tool temperatures/materials. Distinguish preview metadata and actual observations.
- [Snapmaker/Snapmaker-Artisan-Firmware-Issues #1](https://github.com/Snapmaker/Snapmaker-Artisan-Firmware-Issues/issues/1), 2023-03-14: UI enhancement request for elapsed time, speed and enclosure controls, not confirmed protocol defect.
- [Snapmaker/Luban #1824](https://github.com/Snapmaker/Luban/issues/1824), 2022-12-22: DHCP address change reportedly required confirmation; name-based workaround and stable identifier requested. Mutable name/address not trusted identity.
- [Snapmaker/Luban #2382](https://github.com/Snapmaker/Luban/issues/2382), 2023-10-14: SACP serial readiness reportedly regressed on macOS 14 with Luban 4.9.1. Separate transport and application readiness.
- [Snapmaker/Luban #2435](https://github.com/Snapmaker/Luban/issues/2435), 2023-11-23: Original serial connection reportedly regressed from Luban 4.8.2 to 4.9.0. Original-specific support remains open.
- [Snapmaker/Luban #2467](https://github.com/Snapmaker/Luban/issues/2467), 2024-03-06: Serial permission error reportedly only visible in log. Explicit denial status, no bypass.
- [Snapmaker/Luban #2189](https://github.com/Snapmaker/Luban/issues/2189), 2023-05-27: Artisan laser job reportedly lacks remaining-time display. Missing ETA not zero; distinguish job type.
- [Snapmaker/u1-moonraker #5](https://github.com/Snapmaker/u1-moonraker/issues/5), 2026-09-13: Reporter sees config and settings missing from cached subscription but present in HTTP query. Source corroborates conditional omission mechanism.
- [Snapmaker/u1-klipper #15](https://github.com/Snapmaker/u1-klipper/issues/15), 2026-09-19: Reporter questions power-supply fan table semantics. No proposed settings adopted or verified.
- [Snapmaker/u1-klipper #18](https://github.com/Snapmaker/u1-klipper/issues/18), 2026-10-15: Third-party modified firmware reportedly has part fan timing discrepancy. Not proof of official runtime behavior; separate request, schedule and observation.

All ten issue bodies read. No comments, attachments or actual device reproduction. [Pinned Moonraker source](https://github.com/Snapmaker/u1-moonraker/blob/5c6acec791005d9d845537ae736d7e688fb51224/moonraker/components/klippy_connection.py#L968) conditionally corroborates issue 5: excluded fields can remain missing when cached object existence is accepted. Explicit field coverage is necessary; a missing field is not zero or a fresh measurement. No vendor code or suggested thermal configuration copied.

26/26 independent synthetic checks executed in connector JS. [Results](snapmaker-06-tests.json). No native firmware, real network, physical safety or target validation. CI separate. Original-specific authorized interface remains open. Stay within Snapmaker until owner explicitly directs Prusa.
