# Research backlog / safety gates

P0 items remain open and block deployment; not blanket blockers on offline research.

| ID | Priority | Required evidence |
|---|---|---|
| THM-OPEN-001 | P0 | PCB revision, GPIO-to-load mapping, active levels, reset/ROM and brownout behavior; safe bench with load isolated |
| THM-OPEN-002 | P0 | Heater/fan control flow, mutually exclusive/required states, shutdown latency and fault latching |
| THM-OPEN-003 | P0 | NTC topology, calibration, tolerances, stale/invalid/fault data handling |
| THM-OPEN-004 | P0 | Independent physical thermal cutout, switch stuck-on fault, power isolation and protective earth as applicable |
| THM-OPEN-005 | P0 | Flash partition, bootloader, secure boot/eFuse configuration, OTA rollback and recovery |
| THM-OPEN-006 | P1 | Verified function boundaries, indirect calls, CFG and measured task timing (nominal 1 kHz tick strongly corroborated in Stage 08) |
| THM-OPEN-007 | P1 | Button/LED functions and hardware revision differences |
| THM-OPEN-008 | P1 | NVS schema, HTTP/WebSocket/MQTT behavior and network authentication |
| THM-OPEN-009 | P1 | ESP-IDF v6.1.1 tag verified; exact C++23 compiler flags, toolchain, libraries and build compatibility still open |
| THM-OPEN-010 | P1 | Mandatory independent clean-room analyst/implementer separation, reviewed implementation-neutral handoff, source provenance, licensing and confidentiality verification remain OPEN. Latest owner decision (2026-12-24) revokes verbatim reuse and direct adaptation of reference firmware, including EmberCore/EmberBase. No independent staffing attestation or safety waiver. |
| THM-OPEN-011 | P2 | Approved logo asset import and accessible small-size variant |

Do not energize hardware or treat the original firmware's observed limits as a safety proof. No deployment until applicable physical and software safety evidence is reviewed.
