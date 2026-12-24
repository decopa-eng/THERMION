# Stage 91 — Six-image static SRAM reservations and comparable resource baseline

Agent 00 / 2026-12-24. Official six images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](static-sram-budget-cross-version-evidence.json). Extends Stages 32, 44–45 and 61 with five previously unrecorded legacy reservation tables. No vendor code or binary bytes distributed.

## THM-RES-057A — Legacy reservation table provenance

All five legacy applications contain the same selected four-record start/end table structure previously resolved for 04.x. Each table is referenced by a count helper with both start and end materializations, and by a separate copy path. The selected start/end difference is 32 bytes (four eight-byte records). The legacy selected copy call resolves to the ROM memcpy candidate. This matches the public [ESP-IDF v5.1.4 reserved-region preparation](https://github.com/espressif/esp-idf/blob/v5.1.4/components/heap/port/memory_layout_utils.c#L33-L80); the SDK also documents a conditional runtime ROM reservation. Stage 45 resolved that runtime start acquisition for 04.x, not a file-backed amount. No exact legacy runtime heap topology or actual registration established.

## THM-RES-058A — Comparable static budget including BSS

| Image | IRAM payload | DRAM payload | BSS clear | Static SRAM reserved | SRAM remainder before runtime ROM |
|---|---:|---:|---:|---:|---:|
| 1.0.1 | 55688 | 11172 | 25632 | 92624 | 300592 |
| 1.0.2 | 55688 | 11172 | 25648 | 92640 | 300576 |
| 1.0.3 | 55756 | 11180 | 47552 | 114544 | 278672 |
| 1.0.4 | 55756 | 11204 | 51104 | 118128 | 275088 |
| 1.0.5 | 55756 | 11204 | 51288 | 118320 | 274896 |
| 04.00.00.02 | 65756 | 14016 | 49936 | 130000 | 263216 |

All quantities are bytes. The two shared SRAM reservation intervals are adjacent and contain the file-backed IRAM alias, DRAM and selected startup BSS interval. The reserved total exceeds their payload sum by 132/132/56/64/72/292 bytes respectively. This includes alignment gaps and, in 1.0.5, an additional eight bytes between the selected BSS end and the reservation end. The purpose of this tail is unresolved; do not label it free. The RTC descriptor is separate: static remainder is 8148 B in legacy and 8164 B in 04.x, before runtime constraints. Not interchangeable with general heap.

## THM-RES-059A — Cross-version interpretation

04.x reserves 11872 B more shared SRAM than 1.0.4, even though its file is 114496 B smaller. The loaded internal-RAM payload grows 12812 B, selected BSS decreases 1168 B, and the gap/residual increases 228 B. Their sum reconciles exactly to the reservation delta. Relative to 1.0.5, 04.x reserves 11680 B more. Relative to 1.0.1, 37376 B more. These are static comparisons, not equivalent-feature performance benchmarks. The arithmetic remainder subtracts only the selected static table from the known 393216-byte descriptor span; runtime ROM reservation, allocator metadata, stack/task allocations, network buffers and capability-specific registration remain outside this total. Do not add the RTC remainder to a general heap figure or subtract non-concurrent request sums as measured residency.

Independent review priorities: compare the actual independent build map against these baselines, separately record flash, static SRAM, capability-specific heap, peak transient residency and task high-water marks. Profile deterministic thermal timing without trading away supervision or cache-off closure. No vendor layout, numerical performance target or resource reduction adopted; actual improvements require a matched independent build and measurement. No target execution, deployment or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host replay checks two selected groups per image. CI evidence recorded separately.

**CI execution follow-up:** [run 51556965937](https://github.com/decopa-eng/THERMION/actions/runs/51556965937), job 159342443244, exact commit d83b3f0320bd64961385459dfa2b47d61b2cacde. Success; 12/12 new selected reservation/interval groups and all 47 prior PASS summary lines verified. [CI result](agent00-stage91-ci-result.json). No runtime heap or performance measurement.
