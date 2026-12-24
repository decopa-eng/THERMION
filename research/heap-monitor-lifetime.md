# Stage 113 — Heap minimum monitor lifetime, observer cost and region identity

Agent 00 / 2026-12-24. Baseline 47b747999b8d10aea899b16e52dc51324f57edad. Exact public SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63. Extends [Stage 112](heap-diagnostic-accounting.md), Stage 92 and Stage 98. No OEM instruction scan, SDK patch or application implementation. [Evidence](heap-monitor-lifetime-evidence.json).

## Monitoring lifecycle and cost

The pinned [heap_caps.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/heap_caps.c#L323-L385) monitor start holds a monitor lock, counts registered list nodes on first entry, allocates a size_t array, initializes it and resets per-region minima while retaining the earlier minima. For RV32 the requested array payload is conditionally 4N bytes for N registered nodes, before allocator/debug overhead. This allocation itself can affect the observed heap; it occurs before selected per-region reset operations. No actual N, latency or memory measurement. Stop restores the lower of saved and current per-region minima and frees the snapshot. [multi_heap.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/multi_heap.c#L469-L484) confirms individually locked reset/restore, not a simultaneous global snapshot.

The public header documents ESP_FAIL on repeated start, while the selected implementation reuses an existing array, resets the monitored minima again and returns ESP_OK. This is a source-contract discrepancy requiring actual profile verification; not a reproduced defect. Selected first-start allocation uses an assertion on failure, not a visibly handled ESP_ERR_NO_MEM return. The stop null check precedes its lock; no conclusion about concurrent reachability from this excerpt. Treat monitoring as a controlled diagnostic lifetime, not a nested per-task measurement service. [Public header](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/include/esp_heap_caps.h#L256-L275).

## THM-A00-FIND-113-01 — Region identity during monitoring

The saved array uses list positions rather than region identities. The count is retained to bound subsequent iteration. The selected [runtime registration path](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/heap_caps_init.c#L325-L340) sets a post-startup region minimum to zero and inserts the new node at the list head. A count bound does not by itself preserve the association between earlier entries and current region positions. If such registration occurs during a monitoring interval, the selected restore loop can pair a saved value with a different region and omit a formerly indexed tail region. No real target registration, actual misreported minimum or scheduler interleaving was reproduced.

Independent synthetic model: 2 or 3 initial regions, zero/one/two newly prepended regions, two invented saved minima choices per alternating region and two hypothetical interval minima. Compare bounded positional restore with identity-matched restore; new regions have initial minimum zero. No changes other than prepending, no allocation or real heap execution.

| New regions | Combinations | Positional association differs | Restored values differ |
|---:|---:|---:|---:|
| 0 | 16 | 0 | 0 |
| 1 | 16 | 16 | 14 |
| 2 | 16 | 16 | 14 |

48 combinations executed connector-side. Equal numerical values can hide an identity mismatch. Counts are not probabilities, reachable path counts or runtime tests. Distinguish source observation and abstract counterexample from actual SDK behavior. No production mitigation, SDK modification or diagnostic disablement selected.

## Independent measurement requirements

Record region set/identity and diagnostic flags, serialize monitoring ownership, establish region stability or invalidate incompatible intervals, handle allocation failure explicitly in the reviewed measurement harness, and use external timestamps to compare sampled aggregate minima with per-region low watermarks. A measurement scope is not a real-time control primitive. Preserve safety and diagnostic coverage. Actual provider, generated config, target behavior and resource cost remain open.

Stage 112 [run 51578329593](https://github.com/decopa-eng/THERMION/actions/runs/51578329593), job 159413810845, exact head 3cbdcfaf5dd3445237a54976fe92a2e6e7d6646c SUCCESS, 128 abstract cases separately tracked. [Receipt](agent00-stage112-ci-result.json). Primary suite 7489 unchanged. [Stage 113 replay](../tools/verify_agent00_heap_monitor_lifetime.py) registered, CI pending. No physical tests, deployment, measured savings or P0 closure. Independent Clean-Room Firmware mandatory.
