# Ajan 99 — R001: isolated comparative research intake

Date: 2026-12-24. Owner assignment: examine EmberCore and EmberBase in depth; record findings in THERMION while retaining **Independent Clean-Room Firmware**.

## Authority, exposure and publication boundary

The pre-existing THERMION README, spec and Ajan 00 handover expressly prohibit EmberCore/EmberBase consultation and incorporation. The owner's new assignment is a narrow exception for Ajan 99 comparative analysis and publication of sanitized findings only, not a grant to import implementations, adopt interfaces or waive independent evidence. Ajan 99 has now seen source-tree names and documentation from both repositories and is therefore an exposed analyst, not an unexposed implementer. Initial parallel documentation reads occurred before the prior README restriction was discovered. Do not assert strict independently staffed clean-room compliance. Keep this directory out of implementation inputs; another reviewer must independently establish any requirement from official Panda Breath behavior, publicly documented hardware/protocol/SDK contracts or original tests. The old prohibition remains for other workstreams unless the owner explicitly changes it. No production code, source snippets, private credentials, numeric limits, pin assignments, exact compatibility schemas, UI assets, proprietary fixtures or implementation algorithms are published here. Both reference repositories are private; THERMION is public. The owner requested publication of findings, not publication of raw private contents.

## Source receipt (documentation and inventory only)

| Reference | Observed default branch snapshot | Inspected evidence |
|---|---|---|
| EmberCore | main, 55c540765a47111ed879872805a4ba192e6f6807cd22e8e198275a27bef0e3e4 | Root README, archive index, firmware build README, qualification guide, API response notes, opening user-guide sections, recursive path inventory |
| EmberBase | main, 04e434ed67c3edb485ed37a86c93bbbabb91aa02 | README, AGENTS, opening handoff, intended-behavior register excerpts, resource/recovery notes, latest research-exit roadmap, recursive path inventory |
| THERMION | main, e18c21bdb62aee4ac82cca3c849e339be8214141 (observed during research; concurrent updates expected) | README, research index, draft requirements, open issues, Ajan 00 handover, recursive path inventory |

The connector reported 478 / 1713 entries respectively for the two reference trees, with truncation false. Counts include directories; not counts of examined code files. Branch heads were checked after initial reads; file requests used default main, not immutable refs. Thus the snapshot-to-blob association is provisional until re-read at fixed commits. No archives, binary payloads, raw source implementation bodies, secrets, or live devices were examined. Documentation may be stale and references may be historical. No inherited test was independently reproduced.

## Findings ledger — analyst observations, not THERMION requirements

All IDs below are **DOC / OPEN**: documentation-derived research leads, not validated implementation contracts. Suggested negative tests are independent abstract scenarios, not copied fixtures or actual executed tests. P0/P1 denotes proposed priority within this analyst queue, not new project gates.

| ID | Priority | Sanitized comparative finding / failure distinction | Independent research question / suggested non-actuating test |
|---|---|---|---|
| A99-001 | P0 | Displayed actuator state is not actual current, rotation or airflow. Passive software checks do not prove physical protection. | Link official device observations to the existing THM-SAF/OPEN items; separate demand, actual actuation and unknown feedback; physical evidence remains required. |
| A99-002 | P0 | Display filtering and instantaneous protective observations have distinct meanings. | Inject a fault between valid synthetic samples; verify a display average cannot mask the safety decision; no inherited filtering window. |
| A99-003 | P0 | Multiple temperature sources can represent different physical locations; equal cold readings cannot identify wiring. | Independently verify channels and mapping; test contradictory, absent and implausible synthetic data without adopting private calibration. |
| A99-004 | P0 | Regulation calculations, output authorization and independent hardware protection are separate evidence domains. | Fault injection into a non-actuating controller model; an invalid calculation must not authorize heat; independently qualify hardware. |
| A99-005 | P0 | Reset, recovery and update results cannot be inferred solely from a successful application build. | Analyze official boot/OTA contracts, reset-state evidence, interruption and recovery model; no inherited partition table. |
| A99-006 | P0 | Connection status, receipt age, field validity and authority at use time are distinct. | Synthetic delayed/partial observations, clock reversal, disconnect and new generation; no inherited freshness constants. |
| A99-007 | P0 | Persisted configuration success, live connectivity and permission to actuate are not interchangeable. | Model success/failure at each boundary; stale or uncertain state cannot acquire new authority. |
| A99-008 | P0 | Different power-loss/configuration outcomes need distinct treatment; destructive recovery cannot be assumed safe. | Independently derive missing/corrupt/I/O-failed configuration handling and interruption outcomes from official storage contracts. |
| A99-009 | P1 | Network read-only monitoring and command authority need separate scopes; multiple observing sources need not imply multiple controllers. | Synthetic authorization and source-switch matrix; no inherited wire IDs or role names. |
| A99-010 | P1 | Partial printer reports and optional job metadata can age independently from connection health. | Verify field-specific semantics using official printer evidence (coordinate with Ajan 01); test omissions, late metadata and ambiguous job identity. |
| A99-011 | P1 | Readiness, configured status and actual transport establishment need different lifecycle outcomes. | Mock start failure, delayed readiness, reconfiguration and stale result; no private SDK wrappers. |
| A99-012 | P1 | Transport encryption and verified peer identity are different properties; legacy compatibility does not certify security. | Check public printer/SDK authentication capabilities and time/trust requirements; no inherited exceptions, credentials or insecure defaults. |
| A99-013 | P1 | Fragmented messages and callback-owned data introduce length and lifetime risks. | Public SDK ownership docs and synthetic non-NUL/fragment/oversize/drop cases; no imported parser. |
| A99-014 | P1 | Returning from a callback, empty queue, releasing one lock and destroying a provider are different milestones. | Independently establish actual public SDK retirement guarantees for pending events, workers and caller lifetimes; no assumption of equivalence. |
| A99-015 | P1 | Replacing a connection can invalidate prior asynchronous responses even if the transport eventually succeeds. | Synthetic generation A/B response order, cancellation and late completion; independent design only. |
| A99-016 | P1 | Retained messages and replayed control commands have different security implications from retained status. | Public MQTT standard and synthetic replay tests; no inherited protocol schema. |
| A99-017 | P1 | Network provisioning access does not itself authorize product control. | Independently assess setup/recovery authentication and scope; test setup-only and unauthorized control requests. |
| A99-018 | P1 | Logging, capture and telemetry may be bounded, lost, overwritten or unavailable. | Explicit loss accounting, no blocking critical path, synthetic allocation failure and bounded overflow; no inherited capacities. |
| A99-019 | P1 | Boot-local timing and counters cannot safely be joined across resets without identity context. | Synthetic reset, rollover, missing field and duplicate observation; separate software demand from energy measurement. |
| A99-020 | P1 | A completed evidence file set is not equivalent to a passed test or independently authenticated provenance. | Independently check content hashes, capture completeness and acceptance classification; reject partial reports. |
| A99-021 | P1 | Dependency declarations, configured dependency graph, ABI headers and final linked objects are different proof levels. | Pin official SDK/toolchain and measure actual configured build, link and map provenance when authorized; do not inherit component graph. |
| A99-022 | P1 | Host tests, isolated target links and full product integration are distinct; negative results must remain visible. | A matched matrix: host, sanitizer, target compile/link, runtime and physical stages; never upgrade a host PASS into physical PASS. |
| A99-023 | P1 | Resource comparisons require equivalent configuration and workload. | Independently define flash/RAM/stack/CPU/latency measurements and failure cases; do not adopt reference budgets. |
| A99-024 | P1 | Versioned firmware, UI, API and running-image identity can differ. | Check independent identity and compatibility policy, including mismatch and absent fields; no copied API names or UI. |
| A99-025 | P1 | Research-to-implementation admission and product deployment acceptance are separate decisions. | Explicit evidence-to-requirement traceability and independent review; current THERMION physical gates unchanged. |
| A99-026 | P1 | Bounded discovery, scanning and diagnostics can consume network/CPU resources and disclose device identity. | Evaluate independent limits, user intent, no automatic trust and data minimization using public SDK docs; no live scan. |
| A99-027 | P1 | Wireless peer observations can lack authenticated identity and must not be treated as authorization merely because they parse. | Public protocol security review and abstract spoof/replay rejection policy without adopting private wire formats. |
| A99-028 | P1 | Runtime errors, unexecuted checks and skipped cases need distinct accounting. | Independent evidence model covering FAIL/BLOCKED/NOT_RUN/UNKNOWN; reject a false complete-pass claim. |

## Verification disposition

28 leads recorded; 0 independently validated in this round, 0 test executions, 0 physical operations, 0 source imports, 0 accepted requirements, 0 safety gate closures. References' historic PASS/FAIL claims are not THERMION evidence. The existing project requirements and open-issues ledger remain authoritative; this is quarantine research, not a firmware implementation artifact.

## Continuity

Ajan 99 resumes from the live THERMION main and this file; use immutable source refs for the next evidence pass and reconcile concurrent research commits. Next priorities: (1) reconcile the prior blanket prohibition with the narrow owner exception and reviewer separation; (2) confirm document provenance at pinned refs; (3) classify detailed thermal, storage, transport and build evidence without importing private code; (4) independently corroborate leads with official/public sources and existing THERMION results; (5) request independent reviewer disposition before anything is admitted to implementation. Keep other agents' records untouched. No background work is implied.
