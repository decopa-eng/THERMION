# Stage 114 — Multi-region heap metric aggregation and deduction scope

Agent 00 / 2026-12-24. Baseline 4247d896a6a9586c35318eed807be5c59148d134. Extends [Stage 112](heap-diagnostic-accounting.md) and [Stage 113](heap-monitor-lifetime.md). Pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63, heap_caps.c blob b34a9b4408202dcce373c7705d6de6c302325a85. [Structured model evidence](heap-aggregate-evidence.json).

## Source recurrence versus per-region capability semantics

For each matching heap, the pinned source aggregates total free and minimum free by summation after a fixed owner-size deduction; allocated bytes are reduced by owner size times each region's allocated block count. Largest free is accumulated as a maximum, but owner deduction is applied to the already aggregated maximum on every matching region. The public API describes largest-free as the largest request size for which a capability-qualified allocation succeeds. The meaningful source-level comparison is therefore:

- source recurrence: update max with current region, then subtract owner bytes again;
- candidate per-region normalization: subtract owner bytes from each eligible region's largest-fit metric, floor at zero, then max the normalized candidates.

The latter is a semantic comparison, not an assertion of intended API behavior; poison wrapper and TLSF have already normalized some of the underlying values. The loop's repeated deduction is independent of region identity issue in Stage 113.

## THM-A00-FIND-114-01 — Multi-region largest-fit normalization

With zero owner deduction both formulas agree. For a conditional RV32 four-byte owner field, a previously accumulated largest candidate can be reduced again when a subsequent matching region has a smaller value. The difference is sensitive to heap registration order. This is a source/abstract counterexample, not actual target API output, allocation success/failure, or a demonstrated product defect.

| Owner bytes | Synthetic combinations | Mismatches |
|---:|---:|---:|
| 0 | 363 | 0 |
| 4 | 363 | 206 |

The model uses 8/16/32 positive hypothetical per-region largest values, 1–5 regions, and never models zero/small-free unsigned underflow. 726 combinations executed connector-side. For summed free/minimum fields the source subtracts one owner width for every matching heap, a distinct formula from allocated-byte correction by allocated-block count; see illustrative cases in evidence. Whether all these deductions are correct depends on internal metric definitions and configuration; no claim of wrong public free/minimum values absent target validation.

## Stage 113 closure

[Run 51579175131](https://github.com/decopa-eng/THERMION/actions/runs/51579175131), job 159416641331, exact head 100efb8dcc7eb4890640473cd66fb957c47f142e, SUCCESS; 48/48 heap monitor identity cases. [Receipt](agent00-stage113-ci-result.json). Primary cumulative 7,489 unchanged. Stage 114 host replay pending. No target execution, heap instrumentation, production config change, measured savings, physical operation or P0 closure. Independent Clean-Room Firmware mandatory.

**CI correction:** initial Stage114 run 51579991463 failed on evidence/checker enumeration order only. Checker now matches evidence builder ordering; no arithmetic finding changed. Rerun pending. [Initial failure receipt](agent00-stage114-initial-ci-result.json).

**Stage 114 CI closure:** initial row-order mismatch and subsequent escaped-line-ending SyntaxError are retained in [receipt](agent00-stage114-ci-result.json). Corrected [run 51580943461](https://github.com/decopa-eng/THERMION/actions/runs/51580943461), job 159422554947, commit 3a7e052de98808e66977256559b619b49c34fe13 SUCCESS: 726/726 largest-free combinations and 12/12 summed-metric cases. Findings and source evidence unchanged; historical primary 7,489 unchanged.
