# Independent requirements (draft)

Owner decisions: C++23, ESP-IDF 6.1.1 target, THERMION name and approved slogan; independently maintained repository. Owner decision (2026-12-24, superseding the earlier no-copy/no-adaptation restrictions): EmberCore and EmberBase may be consulted, researched, reverse-engineered, reused verbatim and directly adapted for THERMION. Reuse is conditional on established rights to use and, where applicable, publish the exact material, compatible licenses, required notices and obligations, confidentiality and documented source provenance. Review and validate each candidate for the THERMION target and safety requirements; authorization to reuse is not acceptance of a component, hardware setting or deployment. Do not publish material without publication rights, secrets or confidential data. Strict clean-room implementation is no longer a project-wide requirement. SDK availability and exact compiler must be verified for the final product build.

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

No numerical thresholds, control gains or GPIO polarity approved for implementation. Proposed architecture: HAL, sensor acquisition/calibration, supervisor, regulation, fan, mode manager, configuration, network, printer integration, local UI, update and diagnostics. Prefer verified SDK-native dependencies and suitable original or authorized reused code. Validate all hardware-specific calibration and control settings independently. No unauthorized vendor LUT/code transfer. All requirements draft until reviewed and tested.
