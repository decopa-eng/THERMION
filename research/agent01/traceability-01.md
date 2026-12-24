# AJAN 01 — Cross-ecosystem requirement traceability 01

2026-12-24. [Evidence ledger](traceability-01-evidence.json). A new audit of recorded result files, not another execution. At pinned audit revision 0d23bf9ebaaeb1e52db1a3a191c3140d51ac6247, 22 expected JSON files contain 868 passing case records, unique case names within each file. Current write-parent tree preserves all corresponding blobs. Workflow list checked against the same 22 paths. No claim of distinct behavior across suites.

| Family | Recorded passing cases |
|---|---:|
| auxiliary | 56 |
| Bambu | 165 |
| Klipper | 190 |
| Snapmaker | 333 |
| Prusa | 124 |
| Total | 868 |

Separate host experiment (288 distinct cases in two build variants) is not part of this ledger. See [prior consolidation](prusa-10.md).

## Draft requirement traceability — no acceptance change

### Source and model identity
Draft: THM-SAF-007, THM-SAF-011. Backlog: THM-OPEN-008, THM-OPEN-010.

Model catalogue, selected tool, server/bridge and actual printer are separate metadata dimensions. Provider-specific identity evidence must be independently reviewed.

Evidence: [research/bambulab-02.md](../../research/bambulab-02.md), [research/agent01/klipper-01.md](../../research/agent01/klipper-01.md), [research/agent01/snapmaker-08.md](../../research/agent01/snapmaker-08.md), [research/agent01/prusa-03.md](../../research/agent01/prusa-03.md), [research/agent01/prusa-06.md](../../research/agent01/prusa-06.md).

Still missing: Authorized device identity and exact installed build, reviewed provider contract.

### Observation semantics
Draft: THM-SAF-007. Backlog: THM-OPEN-003, THM-OPEN-008.

Receipt time, remote event time, omitted fields, zero and physical sample time are not interchangeable. Cached fields and model capability do not certify current measurement.

Evidence: [research/bambulab-01.md](../../research/bambulab-01.md), [research/agent01/klipper-04.md](../../research/agent01/klipper-04.md), [research/agent01/snapmaker-03.md](../../research/agent01/snapmaker-03.md), [research/agent01/prusa-04.md](../../research/agent01/prusa-04.md).

Still missing: Read-only actual observations with independently established provenance and age; local metrology remains separate.

### Temperature source role
Draft: THM-SAF-004, THM-SAF-005, THM-SAF-007, THM-SAF-011. Backlog: THM-OPEN-003, THM-OPEN-008.

Bed, nozzle, board, dryer and optional chamber fields have different roles. Selected PrusaLink renderer lacks chamber field. Remote provider information cannot substitute for calibrated local sensing.

Evidence: [research/bambulab-02.md](../../research/bambulab-02.md), [research/agent01/klipper-01.md](../../research/agent01/klipper-01.md), [research/agent01/snapmaker-08.md](../../research/agent01/snapmaker-08.md), [research/agent01/prusa-01.md](../../research/agent01/prusa-01.md), [research/agent01/prusa-07.md](../../research/agent01/prusa-07.md).

Still missing: Actual model-specific field availability, sensor provenance and independent physical calibration.

### Status and job metadata
Draft: THM-SAF-007, THM-SAF-011. Backlog: THM-OPEN-008.

Machine, job, displayed state and accessory state are distinct; unknown or incomplete metadata remains unverified.

Evidence: [research/bambulab-02.md](../../research/bambulab-02.md), [research/agent01/klipper-01.md](../../research/agent01/klipper-01.md), [research/agent01/snapmaker-05.md](../../research/agent01/snapmaker-05.md), [research/agent01/prusa-05.md](../../research/agent01/prusa-05.md).

Still missing: Actual state transition traces and independent review; no status-to-output policy established.

### Parser and resource evidence
Draft: THM-SAF-007, THM-SAF-011. Backlog: THM-OPEN-006, THM-OPEN-008, THM-OPEN-009.

Host-only bounded projection and synthetic checks are not target timing or allocation evidence. Display-client success and optional endpoint tolerance are not complete observations.

Evidence: [research/agent01/README.md](../../research/agent01/README.md), [research/agent01/ci-04.json](../../research/agent01/ci-04.json), [research/agent01/klipper-02.md](../../research/agent01/klipper-02.md), [research/agent01/snapmaker-04.md](../../research/agent01/snapmaker-04.md), [research/agent01/prusa-09.md](../../research/agent01/prusa-09.md).

Still missing: Independent configured target build, measured resources and authorized runtime evidence.

### Physical authority and restart
Draft: THM-SAF-001, THM-SAF-002, THM-SAF-003, THM-SAF-004, THM-SAF-005, THM-SAF-006, THM-SAF-008, THM-SAF-009, THM-SAF-010, THM-SAF-011, THM-SAF-012, THM-SAF-013, THM-SAF-014. Backlog: THM-OPEN-001, THM-OPEN-002, THM-OPEN-003, THM-OPEN-004, THM-OPEN-005.

External ecosystem research cannot establish board-level physical protection, output behavior, update recovery or sensor calibration.

Evidence: [spec/requirements.md](../../spec/requirements.md), [research/open-issues.md](../../research/open-issues.md), [research/auxiliary-final.md](../../research/auxiliary-final.md).

Still missing: All existing P0 evidence and formal review; no deployment or new safety closure.

All 14 current draft SAF IDs referenced, none closed. All five P0 gates remain open. No changes to requirements, safety policy, firmware, workflow or device state. Existing Prusa stage 02 write gap remains open. Further useful progress requires independently admissible, actual provider/runtime and target evidence rather than duplicating source inventories or synthetic counts.
