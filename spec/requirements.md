# Independent requirements (draft)

Owner decisions: C++23, ESP-IDF 6.1.1 target, THERMION name and approved slogan; independent repository and independently authored implementation. Owner clarification (2026-12-24): comparative research and reverse engineering of EmberCore/EmberBase are permitted; independently verified technical findings and behavioral concepts may inform THERMION. Verbatim source copying and direct implementation reuse/adaptation are prohibited. Maintain provenance, licensing and confidentiality; research does not automatically satisfy requirements. SDK availability and exact compiler not yet verified.

| ID | Requirement |
|---|---|
| THM-SAF-001 | Default to safe output state; verify actual board-level off behavior under reset and partial power. |
| THM-SAF-002 | Detect sensor open circuit. |
| THM-SAF-003 | Detect sensor short circuit. |
| THM-SAF-004 | Independently supervise PTC overtemperature. |
| THM-SAF-005 | Independently supervise chamber overtemperature. |
| THM-SAF-006 | Detect inadequate heat rise or contradictory actuator/sensor behavior. |
| THM-SAF-007 | Reject stale, invalid and implausible samples; separate raw safety checks from smoothing. |
| THM-SAF-008 | Watchdog and fault state must lead to safe behavior. |
| THM-SAF-009 | Power interruption must not cause unsafe automatic heating. |
| THM-SAF-010 | Enforce heater/fan interlocks based on verified physical needs. |
| THM-SAF-011 | Safety supervisor independent of regulation algorithm and network control. |
| THM-SAF-012 | Safe update, recovery and configuration-failure behavior. |
| THM-SAF-013 | Verify independent physical thermal protection. |
| THM-SAF-014 | Evaluate switch stuck-on and other single-point failures. |

No numerical thresholds, control gains or GPIO polarity approved for implementation. Proposed architecture: HAL, sensor acquisition/calibration, supervisor, regulation, fan, mode manager, configuration, network, printer integration, local UI, update and diagnostics. Prefer verified SDK-native dependencies and independent code. No vendor LUT/code copied. All requirements draft until reviewed and tested.
