# Ajan 99 — R009: source-identity audit and measurement completeness

2026-12-24. Research-only, Independent Clean-Room Firmware. Previous [R008](R008-admission-performance.md). No new private source exposure. Exposed comparative analyst is not an independently unexposed implementer.

## Pinned repository receipt

Public THERMION revision [1db31a30ff2efe3260266ccfc55ccef377f183c9](https://github.com/decopa-eng/THERMION/tree/1db31a30ff2efe3260266ccfc55ccef377f183c9). Complete recursive inventory: 288 entries, not truncated. Read the Agent 02 historical acceptance index and its thirteen report files, current resource R018 report and JSON, Agent 00 lwIP report and JSON, Agent 02 handoff, R008, current requirements and backlog. Total 22 distinct repository files read; tree metadata separately retrieved. No private code/credentials/fixtures, primary binary bytes, device operations, new runner, product changes or new primary decoding.

## Actual provenance audit

Using connector JavaScript at the same fixed revision:
1. Parsed the [Ajan 02 acceptance index](../agent02/acceptance-index-01.json), blob 1ada49ed7b4bc8e32bdd702cfccc2634f566ef40.
2. For every manifest entry, compared expected blob with the current pinned tree and returned fetch-file blob. For every indexed record, checked that the indicated 1-based line contains the stated identifier and priority; checked expected versus actual count for each file.
3. Compared group memberships with the set of indexed IDs; compared referenced gate and requirement IDs with the current draft/backlog.
4. Parsed all 12 R008 source-identity table entries and compared against the pinned tree. These 12 are additional reference entries, not necessarily 12 distinct files beyond the thirteen indexed sources.

| Source file relative to research/agent02 | Expected/observed records | Blob and line checks |
|---|---:|---|
| dragonbreath-01.md | 17/17 | match |
| dragonbreath-02.md | 12/12 | match |
| dragonbreath-03.md | 12/12 | match |
| pin-audit-01.md | 12/12 | match |
| pin-audit-02.md | 10/10 | match |
| sdk-r006.md | 8/8 | match |
| dragoncore-01.md | 18/18 | match |
| dragon-family-02.md | 12/12 | match |
| dragon-family-03.md | 12/12 | match |
| dragon-family-04.md | 10/10 | match |
| dragon-family-05.md | 10/10 | match |
| sdk-r012.md | 8/8 | match |
| sdk-r013.md | 10/10 | match |

Result: 13/13 manifest blob references match both tree and fetch; 151/151 indexed lines contain expected ID and priority; 151 unique indexed IDs, 151 assignments in 25 groups, no missing or unknown assignments, no duplicates. All 14 referenced draft safety requirements and all 10 referenced technical gate IDs exist. R008 source ledger 12/12 matches. No mismatch found in this specified audit. No raw-byte cryptographic digest independently computed, no external upstream link/claim verification, no semantic equivalence or completeness beyond the recorded index, no acceptance of its claims. These checks do not convert 151 records into unique hazards or add them to the 121 Ajan 99 historical leads. The two indexes have different scopes and may overlap.

## Latest evidence disposition — no duplicated CI or primary decoding

[Ajan 02 R018](../agent02/resource-r018.md), blob cd58cb6ff8e383e2688c59ec4fb5e46f3e5e4a3e, [receipt](../agent02/resource-r018-evidence.json), blob 27c33bd42702609e0b7c34fa70b032b2bc30eff3: Ajan 02 reports full log verification of the previously observed successful [run 51483108018](https://github.com/decopa-eng/THERMION/actions/runs/51483108018). SDK 6.1.1 / effective GNU C++23 / generated Picolibc config and managed MQTT 1.2.0 component archive compile are evidenced at isolated component tier. Ajan 99 checked the structured receipt, not the complete original runner log. Actual arithmetic from the two reported archive object TEXT values: 19219 + 297 = 19516 B; probe separately 6 B. This does not include separate message/outbox archives or transitive closure, final link placement or dead stripping. Zero DATA/BSS for these listed objects is not zero total RAM usage. 1011 Ninja actions are not tests. No actual linked libc, complete app ELF, runtime or dependency admission.

[Agent 00 lwIP stage 35](../lwip-mailbox-resource.md), blob 907d14899952694c446ed6b79f029adf22d5a22e, [receipt](../lwip-mailbox-resource-evidence.json), blob 872595547571023f2a8891b182b34ab9efe918f5: six static image records agree on selected 32 slots / 3584 stack bytes / priority 18. Arithmetic 32 x 4 = 128 B pointer slots plus 8 B selected mailbox object = 136 B, excludes queue control block, allocator overhead, pointed-to messages and pbufs. Additional six-slot path has 24 B pointer slot arithmetic, unresolved role. Generic task wrapper linkage is not an extra concurrent task. The historical values are not THERMION defaults; TLS buffer configuration, actual lifetime and live allocation are unmeasured. No new OEM decoding by Ajan 99.

## Fresh public SDK measurement-contract review

Opened exact v6.1.1 ESP32-C3 docs on 2026-12-24, independently of earlier comparative reference review.

- [FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/freertos_idf.html), lines 1208–1260: an undersized status-array capacity may return zero records, not a system without tasks. Formatted task and runtime-stat calls are diagnostic aids that affect execution and depend on configuration/clock. Idle-task runtime is a slack surrogate only under explicitly stated scheduler conditions, including tickless-idle and idle-priority constraints. The source's task creation units and formatted listing description also differ in wording; verify the exact configured API and units before normalization.
- [Heap debugging](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/heap_debug.html), lines 419–439 and 1292–1317: an overflowed trace is incomplete; a dump taken while new records arrive may contain duplicates. Unfreed-in-window allocations do not by themselves establish permanent leakage. Capture mode, count, capacity, high-water mark, total alloc/free counts and overflow state are relevant receipt fields. Instrumentation overhead and retained-resource lifetime remain separate.

No SDK code copied. No trace or target stats collected. These two documents justify observation-quality questions, not numeric acceptance thresholds.

## W09/W10/W11: concrete missing receipt fields and acceptance order

Extend the *proposed* R008 measurement receipt, not a new product architecture. All runtime metrics NOT_MEASURED by Ajan 99.

| Evidence class | What must be recorded to interpret result | Current state |
|---|---|---|
| Build identity | Exact source, compiler, resolved dependencies, generated options, actual final artifact and map | partial isolated-component evidence only |
| CPU window | Runtime-counter clock/unit, width and overflow policy; boot and task identity; start/end counter and elapsed interval; scheduler configuration; missing/new/deleted tasks | no product runtime data |
| Deadline response | Scheduled/actual start and completion, valid observation and use timestamps, misses, workload, measurement interference | no product timing evidence |
| Heap trace | Trace mode and interval, overflow and concurrent-dump state, count/capacity, alloc/free/failed operations and lifecycle endpoint | no product trace |
| Fragmentation | Capability-specific region scope, total/largest free blocks, observed allocation request and result | no measured baseline |
| Network peak | Same authorized workload and transport features, handshake vs steady state, queue/pbuf lifetimes, reconnect/failure workload | static evidence only |
| Comparison | Same functional scope, build/workload and measurement tier; independent correctness/safety evidence before interpreting benefit | no feature-equivalent baseline |

Order: obtain independent admission (OPEN-010), exact build/link evidence (OPEN-009) within independently authorized research profile, then passive measurement with observer overhead accounted for and actual runtime identity. Never trade safety margin for resource reduction. Physical safety and deployment gates remain separate.

## Accounting and handoff

R009: 13/13 report identity checks, 151/151 indexed line checks, 25 group membership reconciliation, 14 requirement and 10 technical gate reference existence checks, 12/12 R008 source identity checks, two public SDK documents opened, selected structured resource arithmetic independently cross-checked. No new synthetic fixture or CI run (avoid inflating counts), no actual Flash/RAM/CPU measurement or new reverse engineering of primary binaries this turn. 121 Ajan 99 leads/12 packets unchanged; all open. Five physical P0 gates unchanged. Ajan 02's isolated component compile result is real partial evidence; full target link, actual runtime, independent admission remain unresolved. Existing written project exclusion of EmberCore/EmberBase inputs remains in force for implementation; comparative assignment discrepancy still unresolved. No strict clean-room attestation. Next meaningful work: verify concrete new independently admissible build/measurement evidence as it exists; do not repeat historical audits without a changed input, new question or evidence gap. No further private-source inspection needed for this measurement lane at present.
