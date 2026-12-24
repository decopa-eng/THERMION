# Ajan 99 — R006: persistent state, interrupted updates and flash workload

Date: 2026-12-24. Previous [R005](R005-network-lifetime.md). Independent Clean-Room Firmware objective: exposed comparative analyst quarantine. No private implementation admitted; original public baseline and independent-review requirement unchanged.

## Scope and provenance

Pinned private EmberCore and EmberBase trees from R002 retained, both untruncated. Five EmberCore source/header files fetched for screening (transaction implementation/header, policy, portal and application runtime); transaction pair read in full, three additional selected ranges read in policy/runtime. Four EmberBase records reviewed (host NVS runtime, journal mock batch, scenario reconciliation and storage/OTA ABI boundaries), bounded excerpts. Four THERMION records reviewed at [2a77a1a275ce1ef88bcde33547eae1e080f5b564](https://github.com/decopa-eng/THERMION/tree/2a77a1a275ce1ef88bcde33547eae1e080f5b564). No private source snippets, paths, schemas, keys, thresholds, credentials, algorithms or test corpus republished. This is a sanitized public question ledger, not a complete reproducible private-source receipt or exhaustive source audit.

## Independently sourced SDK evidence

Retrieved version-specific public documentation 2026-12-24:

- [ESP-IDF 6.1.1 ESP32-C3 NVS API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/storage/nvs_flash.html), lines 139–145 (unstable power), 1004 and 1264 (fragmentation), 1392–1416 (commit and close), 1422–1448 (statistics): commit is needed for documented persistence; close alone does not establish it. Implementation may write earlier. Available-entry totals alone do not establish capacity for a particular long string/blob. Unstable power can impair erase and initialization; factory defaults and writable recovery require separate consideration. No assumption of atomic multi-key product transaction from the generic commit contract.
- [ESP-IDF 6.1.1 ESP32-C3 OTA API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/ota.html), rollback process, state origin, anti-rollback and rollback-possible API: app confirmation and selection are distinct; actual bootloader configuration, an eligible previous image and security policy determine recovery availability. Confirmation or reboot alone does not prove physical safety. No eFuse, partition, bootloader or deployment decision made.
- [ESP-IDF ESP32-C3 filesystem considerations](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/file-system-considerations.html), search-result excerpt only (stable v6.1): flash sector endurance and wear levelling are relevant, but a general estimate is not a component-specific lifetime. No numerical endurance rating adopted.

## Research questions and validation designs

All OPEN / analyst questions. These are independent abstract test objectives, not copied solutions or accepted normative requirements. Existing P0s remain unchanged.

| ID | Question | Independent verification objective | Existing relation |
|---|---|---|---|
| A99-102 | A successful write API is confused with persistence | Distinguish operation return, commit result and reboot read-back; record unknown outcomes separately. | SAF-012, OPEN-005/008 |
| A99-103 | Closing a handle is treated as a commit | Mock independent close and durability outcomes; check exact public SDK contract rather than infer persistence. | OPEN-008/009 |
| A99-104 | Two separately stored values appear valid but belong to different versions | Use a generic pair of related observations; classify same-version, mixed-version and unknown read-back independently. See executed enumeration below. | SAF-009/012 |
| A99-105 | Recovery proceeds with malformed or only partially validated metadata | Independent benign fixtures for missing, truncated, unsupported and invalid records; no changes until independently justified validity and ownership checks. | SAF-012 |
| A99-106 | Checksum integrity is mistaken for authentication | Review independent origin/trust evidence separately from accidental-corruption detection. No private format or algorithm adopted. | OPEN-005/008 |
| A99-107 | An error is treated as proof that nothing changed | Model failure with old, new or unknown persistent observation; do not infer previous contents from status alone. | SAF-012 |
| A99-108 | Recovery is interrupted a second time | Enumerate repeated interruption and re-entry at abstract operation boundaries; define accepted evidence for eventual coherent state and unresolved outcomes. | SAF-009/012 |
| A99-109 | Reset-to-default and ordinary interrupted-update recovery have incompatible purposes | Independently review owner intent and retained safety information; do not automatically restore data the user intended to remove or erase necessary safety evidence. | SAF-008/012 |
| A99-110 | Validated configuration and authority to resume are conflated | Separate preference restoration, fault status, current input validity and new operating authorization; no inherited resume policy. | SAF-009/011 |
| A99-111 | Background persistence publishes stale in-memory information | Test abstract successive edits and delayed write results; independently establish identity of the value reported as durable. | SAF-012, OPEN-008 |
| A99-112 | A no-change write optimization ignores prior uncertain durability | Compare equal logical values with known versus unknown persistent state; optimize only when justified by independent evidence. | OPEN-005/009 |
| A99-113 | Storage capacity is assessed from total free entries only | Use approved SDK host fixture for fragmented capacity, allocation and write results; no device write performed. | OPEN-005/009 |
| A99-114 | Initialization with long update history behaves like empty storage | Compare independent populated/empty host fixtures and measured initialization latency, with no assumed hardware timing or watchdog policy. | SAF-008/012 |
| A99-115 | Writable recovery is confused with immutable factory information | Verify independently sourced hardware identity and factory-data preservation; distinguish authorized reset, storage recovery and data retention. | OPEN-001/005 |
| A99-116 | Logical erase is assumed to physically remove sensitive bytes | Independently assess storage confidentiality, backups and retention; no real private data inspected or erased. | OPEN-008 |
| A99-117 | Download completion is treated as install success | Separate transfer completeness, image identity/verification, boot selection, first boot and reviewed confirmation. | SAF-012, OPEN-005 |
| A99-118 | Rollback is assumed available merely because a second slot exists | Require actual boot-chain, previous-image eligibility and recovery evidence, including failed rollback outcome. | OPEN-005 |
| A99-119 | First-boot readiness combines observations from incompatible moments | Model coherent versus temporally mismatched evidence; define independently reviewed readiness and physical safety evidence. | SAF-001/008/012 |
| A99-120 | Host NVS tests are mistaken for flash interruption qualification | Keep host backend, configured target, actual flash power loss and product-level recovery separate; preserve omitted and failed cases. | OPEN-005/009 |
| A99-121 | Logical checkpoint count is treated as physical erase count | Quantify abstract workload first; measure actual bytes, GC/erase distribution and component endurance before predicting lifetime. | OPEN-005/009 |

## Executed independent analytical checks

Actual connector JavaScript execution, 2026-12-24. No private code, SDK or actual flash operated.

### A. Two related observations

Enumerated two abstract read-back fields A/B, each old/new/unknown (3 x 3 = 9 combinations). Classification: old/old = coherent-old; new/new = coherent-new; old/new and new/old = mixed; any unknown = unknown. Observed counts: 1 coherent-old, 1 coherent-new, 2 mixed, 5 unknown. All nine combinations accounted for; 4 aggregate assertions passed (total, coherent, mixed, unknown counts). This is classification only: no probabilities, no claim that every combination is reachable on NVS, no actual recovery procedure or storage implementation tested.

### B. Write workload sensitivity

Independent illustrative assumption: exactly one logical checkpoint request at each fixed interval, continuously for a 365-day year. No batching, changed-value suppression, failure, retry, wear amplification or concurrent traffic included. Computed day/year counts in JavaScript; the four annual counts verified against interval x count = 365 x 86400 seconds (one aggregate assertion).

| Illustrative interval (seconds) | Logical requests/day | Logical requests/365 days | Relative to hourly |
|---:|---:|---:|---:|
| 10 | 8640 | 3153600 | 360x |
| 60 | 1440 | 525600 | 60x |
| 300 | 288 | 105120 | 12x |
| 3600 | 24 | 8760 | 1x |

No checkpoint period proposed. These are logical requests, not physical sector erases or endurance estimates. Safety-critical state cannot be delayed solely to optimize wear. For actual lifetime evidence require exact flash part/revision and rated endurance under relevant conditions, partition occupancy, physical erase distribution, write amplification, update workload, power-failure behavior and retention margin. No measured Flash lifetime claimed.

## Cross-check with existing independent THERMION records

- [NVS restore/error](../nvs-restore-error.md): selected generic restore/cleanup behavior and distinct stricter OTA read path; no induced power loss or demonstrated flash durability. A99-102/103/105/107.
- [OTA integrity](../ota-integrity-cross-version.md): six app-image boundaries and selected checks; physical boot-chain and expected digest trust not established. A99-106/117/118.
- [OTA recovery validation](../ota-recovery-validation.md): selected metadata consistency and confirmation paths, not tested actual rollback. A99-104/108/119.
- [Ajan 02 SDK R013](../agent02/sdk-r013.md): existing independent persistence and OTA evidence reconciliation; reported historic incidents not reproduced by this pass. No duplication of those results or adoption of private fixtures.
- Historical private host and mock results remain reference-scope only. Some mock persistence uses immediate writes and status-only commit; host SDK profile excludes certain configurations and long cases. No new runtime evidence or independent verification of those reported passes.

## Accounting and next

20 new research questions (A99-102–121), cumulative 121. Five private source/header files screened (two full reads, three focused ranges), four private records, four THERMION records, two exact-version public guides and one public guide search excerpt. Executed nine abstract combinations and four arithmetic workload scenarios; five aggregate assertions passed. Zero target builds, firmware tests, actual flash writes/erases, power interruptions, source imports, newly accepted requirements, new primary binary decoding or physical safety closures. Independent staffing attestation remains open. Next: deduplicate accumulated questions, prioritize remaining evidence gaps, review diagnostics, build/resource measurement and evidence admission rather than repeating broad coverage. Existing project requirements and other agents' records unchanged.
