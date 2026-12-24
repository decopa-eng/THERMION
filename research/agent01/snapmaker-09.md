# AJAN 01 — Snapmaker 09: documented capabilities and release metadata

2026-12-24. [Evidence](snapmaker-09-evidence.json). Five pinned repositories, 2335 tree blobs (not content audit); nine selected source/docs plus six release metadata records. No firmware binaries retrieved.

- Artisan: Artisan_V2.8.1_20260626, EN/CN metadata agreement. Release metadata describes revised multi-zone bed heating, flame detection and dual-nozzle lift detection. No safety settings transferred.
- SM2: Snapmaker2_V1.21.0_20260213, EN/CN metadata agreement. Direct Snapmaker Orca network connection feature and repeat-job UI described.
- J1: J1_V2.8.0_20251217, EN/CN metadata agreement. Direct Snapmaker Orca machine connection feature described.

- [Snapmaker/Documentation/README.md](https://github.com/Snapmaker/Documentation/blob/21b388462921e914c3f5a21e8796239face29767/README.md#L1): API documentation index.
- [Snapmaker/Documentation/_gcode/M1006.md](https://github.com/Snapmaker/Documentation/blob/21b388462921e914c3f5a21e8796239face29767/_gcode/M1006.md#L1): Documents toolhead information, not guaranteed protocol-identification reply. Prior serial fallback is client heuristic.
- [Snapmaker/Documentation/_gcode/M1005.md](https://github.com/Snapmaker/Documentation/blob/21b388462921e914c3f5a21e8796239face29767/_gcode/M1005.md#L1): Firmware and module version metadata example. Not hardware authenticity proof.
- [Snapmaker/Documentation/_gcode/M155.md](https://github.com/Snapmaker/Documentation/blob/21b388462921e914c3f5a21e8796239face29767/_gcode/M155.md#L1): Periodic temperature reporting conditional on firmware compile capability. No configuration change performed or recommended.
- [Snapmaker/Documentation/_gcode/M115.md](https://github.com/Snapmaker/Documentation/blob/21b388462921e914c3f5a21e8796239face29767/_gcode/M115.md#L1): Firmware/capability report optional extended fields. Missing capability cannot imply false or true.
- [Snapmaker/server-api-test/README.md](https://github.com/Snapmaker/server-api-test/blob/6a11b67f57ab48d5c1cb4fa1514c0a516fff90a0/README.md#L1): Service uptime monitoring, unrelated to direct printer temperature telemetry; excluded. No service endpoints accessed.
- [Snapmaker/SnapmakerCuraPlugin/README.md](https://github.com/Snapmaker/SnapmakerCuraPlugin/blob/717cd07ec4a18d6d4fb345e1f328a091f1dac4e3/README.md#L32): Cura plugin distribution and predefined material metadata; material settings are not measured temperature.
- [Snapmaker/SnapmakerCuraPlugin/network_plugin/SACP.py](https://github.com/Snapmaker/SnapmakerCuraPlugin/blob/717cd07ec4a18d6d4fb345e1f328a091f1dac4e3/network_plugin/SACP.py#L87): Static receive validation concerns: header handling before minimum length, incomplete marker condition, data-checksum mismatch does not reject. Independent parser must reject malformed or invalid-integrity input. No exploit or vendor runtime test.
- [Snapmaker/SnapmakerCuraPlugin/network_plugin/SACPNetworkedPrinterOutputDevice.py](https://github.com/Snapmaker/SnapmakerCuraPlugin/blob/717cd07ec4a18d6d4fb345e1f328a091f1dac4e3/network_plugin/SACPNetworkedPrinterOutputDevice.py#L73): Read callback does not visibly retain incomplete prefix/body; duplicate dispatch condition makes second branch unreachable in this selection. Independent bounded streaming and distinct lifecycle handling required. No vendor execution or connection.

Luban-test selected tree comparison: 26 paths, 9 identical, 17 different, 0 absent upstream. No semantic/ancestry claim. Release metadata and optional capability declarations do not prove installed firmware, actual access, sample freshness or physical safety. No imported manufacturer code, thresholds or commands.

29/29 new independent synthetic checks executed; [results](snapmaker-09-tests.json). No native vendor execution or actual network/hardware verification. Free CI separate. Prusa deferred until explicit owner command. Remaining research should target only concrete unresolved Snapmaker integration evidence, not duplicate generic source reviews.
