# Ajan 99 — R007: comparative research consolidation and diagnostic evidence

Date: 2026-12-24. Independent Clean-Room Firmware. Exposed analyst quarantine, not a production input or a clean-room attestation. Previous [R006](R006-persistence-ota.md).

## Integrity and scope

At fixed THERMION revision [5af54d16d2bd58f5cd2a8b86b088a0a6030aa628](https://github.com/decopa-eng/THERMION/tree/5af54d16d2bd58f5cd2a8b86b088a0a6030aa628), fetched all six previous records and parsed every A99 table row. Actual counts and returned blob identities:

| Record | Rows | Blob |
|---|---:|---|
| R001 | 28 | fd8f5a5096e8e9e3a14f4e7524798b90f1e86f79 |
| R002 | 13 | fcdf71f217e0d71ffbd15f65727f933b78e8f8f7 |
| R003 | 20 | 5c771aaf10c270280d6e4ea814ec886226623e7a |
| R004 | 20 | d475a645ba9fc9b833c00fd43b2c8c06e79b70b7 |
| R005 | 20 | aa0f0190c3309b96ee3da7d10cef85f69f1033e2 |
| R006 | 20 | 630235a089aa4e217c0d80f36ec1c20c1dda5ad2 |

121 unique contiguous identifiers, zero missing or duplicated identifiers. This is a row/identity audit, not independent validation of prior technical claims. Five further public project records consulted (README, draft requirements, open issues, two agent handoffs). Five private EmberCore diagnostic/build source files fetched at unchanged R001 pinned revision: event/console capture, read-only capture, build source verification, manifest generation and embedded asset verification; four small files reviewed, larger manifest file structurally screened. No private implementation, paths, constants, schemas, test fixtures, credentials or raw source transferred. No new EmberBase source reads this round; prior comparative records included in the consolidation. No additional primary firmware decoding.

## Work packets — consolidate rather than inflate counts

Proposed primary assignment of every existing A99 item to one review packet. IDs below are numeric suffixes of A99-xxx. Shared dependencies are intentional; each original row remains intact. These are grouping labels, not adopted implementation architecture or new acceptance gates. Actual connector JS check: 121 memberships, 121 unique, zero missing and zero duplicates. Semantic grouping is analyst judgment, not independently reviewed proof of equivalence.

| Packet | Existing IDs | Count | Next evidence required |
|---|---|---:|---|
| W01 physical isolation/output proof | 001,042,043,052,056,067 | 6 | Existing OPEN-001/002/004: qualified board identity, reset/partial-power off behavior, actual load/airflow and independent protection; physical P0 remains. |
| W02 sensor validity/metrology | 002,003,029,049,063,065,066,068,069,070,071 | 11 | OPEN-003: independent physical role, topology, calibration uncertainty, time-coherent valid samples; no inherited LUT or limits. |
| W03 control authority and fault response | 004,035,044,046,047,048,050,051,053,054,055,060,073,110 | 14 | OPEN-002/006 and draft SAF: reviewed abstract local supervisor and fault/restart evidence; physical timing separate. |
| W04 persistent configuration | 007,008,045,057,072,102,103,104,105,107,108,109,111,112,113,114,115,120 | 18 | OPEN-005/008: independent SDK semantics and bounded offline storage tests; actual interruption evidence separate. |
| W05 image and recovery | 005,034,117,118,119 | 5 | OPEN-005: actual boot-chain and eligible recovery witness; no flash/OTA execution. |
| W06 observation validity | 006,010,011,015,058,082,083,086,087,092,094,097,098,099 | 14 | OPEN-008: current provider identity, observation freshness and exact public protocol semantics; coordinate Ajan 01. |
| W07 trust and authorization | 009,012,016,017,026,027,033,106,116 | 9 | OPEN-008/010: separate identity, permitted operation, privacy and integrity; independently review public contracts. |
| W08 asynchronous ownership | 013,014,036,037,038,062,064,084,085,088,089,090,091,093,095,096,100 | 17 | OPEN-006/008/009: actual configured SDK lifetime contracts, outstanding work and resource retirement evidence; coordinate Ajan 02. |
| W09 diagnostic evidence | 018,019,024,030,076 | 5 | Boot/build identity, loss accounting and observation overhead; abstract trace executed below. |
| W10 resource measurement | 023,040,074,075,077,081,121 | 7 | OPEN-006/009: comparable compile/link/runtime workload, allocation headroom, storage wear; no inherited budget. |
| W11 configured build provenance | 021,039,061,078,079,101 | 6 | OPEN-009: resolved graph, effective C++23, linked ABI/libc/map and independent receipt; coordinate Ajan 02. |
| W12 evidence admission | 020,022,025,028,031,032,041,059,080 | 9 | OPEN-010: independent review, strict staffing/authority, complete negative and unexecuted results, clear test scope. |

The packet ledger is not exhaustive of THERMION: OPEN-007 button/LED evidence and OPEN-011 visual asset remain in their existing lanes; no ownership transfer. All 14 SAF entries remain draft and all 5 P0 entries remain open. No requirements accepted or closed.

## Diagnostic and optimization evidence

Comparative source screening suggests distinct review dimensions, already covered by W09/W10/W11/W12: truncated/overwritten log capture versus true absence, observation failure versus zero, identity-bound timing, raw build identity versus normalized comparisons, and artifact containment versus actual execution. A successful private build gate is not a public THERMION qualification. No private capture mechanism or implementation adopted. No performance gains measured.

Public independent documentation search results checked on 2026-12-24:

- [ESP32-C3 minimizing RAM usage](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/performance/ram-usage.html) returned v6.1.1: task stack watermark units are bytes on ESP32-C3; reducing network buffers trades RAM against performance; stack protection mechanisms are not complete proof against every overflow.
- [ESP32-C3 speed optimization](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/performance/speed.html) returned v6.1: timer calls have overhead, short benchmarks can be sensitive to flash-cache effects. This is stable-series documentation, not independently pinned v6.1.1 content.
- [ESP32-C3 ESP Timer](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/esp_timer.html) returned v6.1: higher-priority work can delay task-dispatched callbacks. Timer resolution is not a deadline guarantee. No actual target timing measured.

Only search excerpts reviewed here, not full versioned document sections. These links support research direction; exact SDK build/package behavior needs pinned evidence.

Proposed measurement packet (no thresholds or build changes): match SDK/compiler/libc, effective flags and resolved packages; compare app/bootloader/map, static IRAM/DRAM, per-task minimum free stack in bytes, current/minimum/largest capability-specific heap, allocation failures, execution and response latency distributions, event loss and comparable workloads. Isolate observer overhead by paired runs with only observation setting varied. Measure startup, idle, combined communication/diagnostics, recovery and fault-model workload under authorized non-actuating conditions. Do not substitute missing data with zero, extrapolate host timing to ESP32-C3 or claim physical off from an output command. No target runs performed.

## Executed independent diagnostic trace

Actual connector JavaScript execution. Arbitrary abstract observation values, not temperatures or private protocol data. Input in arrival order (boot, relative time, observation):

| Row | Boot | Time | Value/status |
|---:|---|---:|---|
| 1 | A | 1 | 12 |
| 2 | A | 2 | 15 |
| 3 | A | 3 | read error |
| 4 | A | 4 | absent |
| 5 | B | 1 | 4 |
| 6 | B | 2 | 6 |
| 7 | B | 1 | 99 |
| 8 | unknown | 8 | 50 |

For this illustrative evidence policy, classify read error, missing boot, absent value, or regression relative to last accepted time in that boot separately; otherwise update count and maximum for that boot. This is a simple test-only aggregation rule, not a production logger, a complete timing policy or a replay/security mechanism.

Result: 4 accepted observations, 1 read error, 1 absent, 1 time regression, 1 unknown boot. Boot A count 2 and maximum 15; B count 2 and maximum 6. Ten assertions executed and passed: all input rows accounted for, five outcome counts, two maxima and two segment counts. No real log, device, network, credential or firmware exercised. W09 scenario only; no requirement admission or timing certification.

## Handoff and actual blockers

Current README and requirements still prohibit EmberCore/EmberBase inputs; the owner's Ajan 99 comparative assignment remains the limited analyst exception, not permission to publish or incorporate private product code. Exposed analyst is not an independently unexposed implementer. Independent disposition remains the key admission blocker. Ajan 01 and 02 own their independent lanes; do not duplicate their upstream work or count their test results as Ajan 99 executions. Exact target linkage/runtime, measured resource deltas and physical safety remain open. No source import, code change, test against firmware, target build, new safety closure or policy change.

R007 accounting: 121 historical questions consolidated into 12 packets (no new IDs); 11 public THERMION records read, five private diagnostic/build source files screened, three public SDK search excerpts reviewed, 10/10 abstract trace assertions. Next focus: W12 independent provenance and evidence-admission readiness, then concrete unfilled W09/W10/W11 measurements with independently admissible inputs. Do not create repeated speculative rows or use private implementations in THERMION; no background work implied.
