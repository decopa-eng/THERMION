# Independent requirements (draft)

Owner decisions: C++23, ESP-IDF 6.1.1 target, THERMION name and approved slogan; independent repository. Owner decision (2026-12-24, latest and controlling): Independent Clean-Room Firmware is mandatory for THERMION. The prior permission for verbatim copying, direct reuse or adaptation of EmberCore/EmberBase implementation is revoked; a hybrid implementation is not authorized. Authorized analysts may examine Panda Breath, EmberCore, EmberBase and other permitted references, but only independently verified implementation-neutral behavioral specifications, public hardware/protocol/SDK contracts and original test evidence may pass to independent implementers. No reference firmware source, decompiled code, derived implementation, private schemas, vendor UI/assets, calibration tables or binary components may be incorporated into THERMION application code. Official SDK and independently reviewed, licensed general-purpose dependencies are a separate category; no reference-project implementation may be relabeled as a dependency. Preserve provenance, licensing, confidentiality, independent review and all safety gates. The mandatory clean-room process is not yet attested as independently staffed or fully demonstrated. Exact SDK/toolchain and full product build remain subject to verification.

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

No numerical thresholds, control gains or GPIO polarity approved for implementation. Proposed architecture: HAL, sensor acquisition/calibration, supervisor, regulation, fan, mode manager, configuration, network, printer integration, local UI, update and diagnostics. Prefer verified SDK-native dependencies and independently authored application code. Validate all hardware-specific calibration and control settings independently; no reference-project LUT, code or implementation transfer. All requirements draft until reviewed and tested.

## Owner modularity decision (2026-12-25)

Fully modular firmware is mandatory. See [MODULAR-ARCHITECTURE.md](MODULAR-ARCHITECTURE.md) for proposed component boundaries, explicit versioned contracts, private ownership, dependency direction and verification rules. A compatible private implementation change must not require unrelated module edits; whole-image and applicable safety, timing and resource regressions still required. This does not admit a GPIO, gain, threshold, provider, implementation, physical operation or waiver. All existing safety and clean-room requirements remain controlling.

## Modularity refinement (2026-12-25)

[Revision 02](MODULAR-ARCHITECTURE.md) supersedes the 27-component proposal with 33 logical components, explicit project graph, private actuator provider, separated application API/transport and non-actuating profile exclusions. Internal design checks only. Actual independent admission, generated build graph, semantic contracts, resource and physical validation remain open.

Rev 02.3 design refinement: [research crosswalk](MODULAR-RESEARCH-CROSSWALK.md) and [runtime ports](MODULE-PORTS.md) clarify neutral functional obligations; all existing draft SAF and product acceptance gates remain open. No approved physical values or product implementation.


## Current document coordination (workflow Rev04)

The requirements remain draft. Workflow Rev04 links all tasks to candidate research sources and evidence in [research application](RESEARCH-APPLICATION.md). Authorized analysts/reviewers verify applicability and corrections before proposing neutral requirements; independent implementers receive separately reviewed neutral contracts only. No change to the 14 SAF requirements, thresholds, scope or admission. [Current project manifest](../CURRENT-PROJECT.json).


## WF-01 neutral specification candidate

[Behavioral specification Rev02](neutral/BEHAVIORAL-SPECIFICATION.md) extends the draft into observable obligations without changing the 14 SAF. [Risk register](neutral/RISK-REGISTER.md) and [review submission](WF02-REVIEW-SUBMISSION.md). No independent acceptance or physical values. Current analyst trace is separately restricted from implementer use.
