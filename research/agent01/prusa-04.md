# AJAN 01 — Prusa stage 04: historical status schema

2026-12-24. [Evidence](prusa-04-evidence.json). Four historical tags plus pinned master; 20 path/blob records, 18 unique path/blob pairs. Four distinct status renderer blobs and three UI sources read. No full repository audit.

- v6.0.0: [status source](https://github.com/prusa3d/Prusa-Firmware-Buddy/blob/0de68b877b7304b770b128e1d8e9c689e4a19492/lib/WUI/nhttp/status_renderer.cpp).
- v6.2.0: [status source](https://github.com/prusa3d/Prusa-Firmware-Buddy/blob/7205c4ccdb25250e5ff1cc53fc8cae47f0090069/lib/WUI/nhttp/status_renderer.cpp).
- v6.3.0: [status source](https://github.com/prusa3d/Prusa-Firmware-Buddy/blob/18b4c3cea3f9920098b4474ed04d81473d293241/lib/WUI/nhttp/status_renderer.cpp).
- v6.4.0: [status source](https://github.com/prusa3d/Prusa-Firmware-Buddy/blob/b91eeda0c16a9931126ea065f2fa2bcc8a983b8d/lib/WUI/nhttp/status_renderer.cpp).
- master pinned: [status source](https://github.com/prusa3d/Prusa-Firmware-Buddy/blob/cf37f497cc034886fbd0d87f95111f624ae99c1c/lib/WUI/nhttp/status_renderer.cpp).

- Five nontruncated trees; 20 path/blob records, 18 unique path/blob pairs. v6.2.0 and v6.3.0 status renderer and basic_gets are identical by blob.
- Four distinct status renderers inspected; same selected field set, active nozzle identity and optional job/time structure. Flow source differs in master snapshot.
- No chamber field in selected renderer across snapshots. This is not proof that every other local interface lacks chamber data.

- [src/printer/components/updateConnectionStatus.js](https://github.com/prusa3d/Prusa-Link-Web/blob/a67f306bc878009be0e27864a01a1837e5c4cf06/src/printer/components/updateConnectionStatus.js#L12): Undefined connection flag treated as unsupported in display. UI visibility is not proof of connectivity.
- [src/printer/components/dataFormat.js](https://github.com/prusa3d/Prusa-Link-Web/blob/a67f306bc878009be0e27864a01a1837e5c4cf06/src/printer/components/dataFormat.js#L184): Missing values generally formatted separately, progress has zero fallback; fan shown in RPM. Display defaults are not readings.
- [src/printer/components/temperature_graph.js](https://github.com/prusa3d/Prusa-Link-Web/blob/a67f306bc878009be0e27864a01a1837e5c4cf06/src/printer/components/temperature_graph.js#L11): Graph scale and rolling history are presentation choices, not a device capability or physical limit.

26/26 independent synthetic checks executed. [Results](prusa-04-tests.json). No live API, firmware build, device or physical validation. CI separate. Earlier stage 02 remains uncommitted; no retry of that operation. Historical tags selected for source comparison, not a minimum supported firmware claim.
