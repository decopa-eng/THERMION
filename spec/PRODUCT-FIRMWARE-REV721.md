# Rev721 / PF-06 — Passive diagnostic history and resource presentation

Input main `0d903118ca9c270280b2a331805c75897b57e72a`; [candidate](review/CANDIDATE-PRODUCT-DIAGNOSTICS-REV721.json). **VERIFIED_SCOPED** ([exact receipt](review/CANDIDATE-PRODUCT-DIAGNOSTICS-REV721-VERIFIED.json)); SDK 10/10, Chromium 19/19, native 5515/5515 per profile, C3 link-only 695120 B. Software only.

The previous UI merely reported unknown resources and did not expose the original bounded event owner as a coherent diagnostic journey. Reuse MockDiagnostics, eight entries, explicit receipt/capture age (fixture ticks), evicted/rejected counters, reset/session discontinuity and stale/invalid/unavailable states. No retained payload on invalid/expired observation, no text/secret ingestion, no persistent history or fault clearance. Scoped RAM fixture uses the existing ResourceSample contract (global internal 8-bit-capable heap; overlapping DMA is not additive), strict separate age and consistency. Flash fixture represents generated slot capacity (fixture bytes, not installed geometry); the exact selected ELF/map/app/partition evidence is produced independently by target CI. CPU and RF stay unavailable, reset reason explicitly synthetic. Current target boot sampler and reset reporting are unchanged. No actual device sample, listener or status endpoint admission. Chromium isolated fixture validates/clears bounded exact SDK JSON, GET only; no authority.

## Original task crosswalk (product tasks remain open)

| Task | Objective | Scoped disposition |
|---|---|---|
| THM-WP-DIA-01 | Central logs | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-02 | Error codes | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-03 | Fault history | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-04 | CPU telemetry | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-05 | RAM telemetry | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-06 | Stack telemetry | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-07 | Wi-Fi telemetry | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-08 | Reset reason record | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-09 | Watchdog diagnostics | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-10 | Core dump policy | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-DIA-11 | Diagnostic overhead measurement | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-TST-11 | Allocation failure tests | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |
| THM-WP-TST-12 | Concurrency/race tests | Scoped diagnostic owner, presentation and static build evidence; actual product/workload measurements and acceptance remain gated |

PF-12 qualified real device workload, RAM/CPU/RF timing and matched product resource evidence remain open. Formal product tasks 0/342; historical optimization 8/16 unchanged.
