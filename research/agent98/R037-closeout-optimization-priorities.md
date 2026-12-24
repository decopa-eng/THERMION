# THERMION — Agent 98 | Existing research close-out and owner-directed optimization priorities

**Date:** 2026-12-24  
**Baseline:** a653eb8a25a11c1c1d7c0916ead5c16da67a9444  
**Status:** R037 bounded offline close-out completed; prior research retained; optimization research is the next priority after bounded close-out. Product, final-link, runtime, physical and independent clean-room acceptance remain open.

## 1. Controlling owner instruction

Finish current investigations first, then concentrate especially on firmware size, RAM, CPU and Wi-Fi optimization. All four are high priority. Do not indefinitely extend arithmetic microbenchmarks or duplicate other agents' research. Preserve English canonical evidence, independently authored experiments, and the mandatory Independent Clean-Room Firmware boundary. No permission to change production configuration, copy reference code, energize, flash, or waive safety follows from this priority instruction.

## 2. Existing research inventory

The pinned repository contains 36 distinct numbered Agent 98 stages, 38 stage Markdown reports (including the separate R021 and R023 official result reports), and 42 stage-named JSON records. This is a file and stage inventory, not a claim that every historical assertion has been independently reproduced. The existing reports describe the completed bounded investigations and retain the open acceptance objectives.

| Stage group | Existing evidence scope | Remaining acceptance boundary |
|---|---|---|
| R001 | Virtual-target and clean-room admission feasibility | Actual emulator scope/execution and independent reviewer/implementer process |
| R002–R004 | Reproducibility, diagnostic lifetime, thermal observability, resource observations | Product build, physical sensors, timing, capture and workload measurements |
| R005–R006 | Image capacity, link reachability, archive/GC/LTO observations | Matched full product images and final maps |
| R007–R009, R011–R017 | Static instruction/relocation screening, actual SDK provider and partial-link costs | Complete final image dependency, placement and runtime closure |
| R010, R018–R019 | Persistence lifecycle, rollback compatibility, clocks and tick arithmetic | Actual partition, backend/clock behavior, effective target conversion and power-loss tests |
| R020–R023 | Numeric validity, compiler output, ABI/layout witnesses | Actual product contracts, final link and target execution; R022 reproduction renewed below |
| R024–R027 | Snapshot coherence, progress, notifications, epoch/retention models | Actual synchronization, scheduling, reset and product behavior |
| R028–R031 | Diagnostic re-entry, object lifetime, static startup and constructor extraction | Actual target runtime, failure paths and final startup dispatch; selected compile gaps closed below |
| R032–R036 | Range, rounding, specialization and signedness witnesses | Actual consuming domains, final target timing and product decisions; R032/R036 official compile gaps closed below |

The earlier report files and all raw/structured receipts stay intact. Later evidence qualifies, rather than silently rewrites, earlier results. No additional generic arithmetic expansion is planned unless needed to resolve a consequential optimization or acceptance question.

## 3. R037 actual close-out

[Official standard public free runner 51538157953](https://github.com/decopa-eng/THERMION/actions/runs/51538157953), job 159280339100, completed success; exact head 3ca49f3f2b725eda0186e1aa4207e9dd2bc126d7. Pinned SDK 6.1.1 commit 051e4c4eb20346e043cdd47bc388fde75ff8af63; Picolibc, GCCLIB float library and unicore. GCC 15.2.0 and GNU ld 2.45. Eight unchanged source blob identities and profile completion markers verified against the run revision. Full log and embedded JSON retrieved; [actual receipt](R037-closeout-evidence.json) retains the raw rows and generated command. Response files were not expanded. The original closure harness performs eleven compile-only operations, creates two archives, performs eight relocatable links and checks nineteen ELF headers. No target executable, firmware or target execution.

| Existing gap | Verified R037 result |
|---|---|
| R032 official numeric code generation | SDK Os and O2 symbol bytes: narrow8/promoted8/wrapped32/subtract32/wide32/builtin32 = 16/12/12/20/20/22 in both profiles; no undefined symbols. Generic Clang result not automatically applicable. |
| R036 official mixed signedness | SDK Os symbols mixed/cast/math/wide/nonnegative/small = 6/6/10/24/14/6 B; O2 = 6/6/10/26/14/6 B. No undefined symbols. Mathematical ordering and domain validation remain separate. |
| R030 official initialization object evidence | Dynamic provider and both consumers contain init-array sections. Constant provider does not. Four objects, no runtime or complete dispatch proof. |
| R031 official relocatable archive extraction and sorting | GNU ld -r: ordinary selection omits both members, explicit root retains only a, whole-archive with GC retains both initializers and discards unused functions/unrooted anchors. Both archive orders, sorted research script yields relocation offsets 0=init_b, 4=init_a. Unresolved research_observe intentionally preserved. No final SDK image or resolved execution addresses. |
| R022 reproducibility | Actual independent exact script rerun: 9 objects, 162 field checks, 9 equal-length witnesses, 9/9 historical object SHA256 identities match. [New receipt](R022-rerun-verification.json); historical execution date is not asserted. |

All numerical byte sizes are isolated symbol sizes, not product Flash savings. The R031 script is the original independent research-only script, not the full generated SDK linker script. The R037 compile/partial-link scope is complete; it does not close R031's final-link gap or R030 target startup execution.

## 4. Transition gate and residual obligations

The bounded offline scopes R001–R036 are recorded, and R037 addresses the identified close-out batch. This is a proposed completion boundary for the prior desk/compile phase, not a claim of exhaustive research or product acceptance. Do not hold the optimization workstream indefinitely for additional microbenchmarks that require no immediate decision. Any specific unresolved static evidence that becomes material to a measured optimization must be carried forward and resolved before the related claim; actual effective target tick conversion, final image/provider/ABI placement, runtime and emulator qualification have not been universally demonstrated.

The canonical [open issues](../open-issues.md) and [draft requirements](../../spec/requirements.md) are controlling and unchanged: THM-OPEN-001–005 remain P0, all fourteen SAF requirements remain draft, and THM-OPEN-009/010 remain open at product level. No physical or clean-room waiver. No full target link or hardware authorization inferred. Product/physical test requirements are not evidence of desk-research failure, nor may they be declared complete on that basis.

## 5. Next research program — four mandatory high-priority lanes

| Lane | First research questions | Required comparable evidence |
|---|---|---|
| OPT-FW — firmware/Flash | Build-size accounting; component and symbol attribution; registration, LTO, GC, debug/log/UI and dependency footprint; ROM versus Flash; image/OTA fit | Raw image/ELF/map identity, mapped loadable sections, linked component and symbol deltas, signed image and slot margin where applicable. Same admitted features and flags except the variable under test. |
| OPT-RAM — RAM | Static .data/.bss, IRAM/DRAM use, stack budgets, heap region capabilities, allocator overhead, fragmentation, task/queue and network-buffer lifetimes | Static RAM categories, per-task stack high-water bytes, minimum/current/largest allocatable block for matching capability sets, allocation failures, peak simultaneous residency under startup/idle/network/fault/OTA scenarios. |
| OPT-CPU — CPU | Actual control/communication/diagnostic workload, floating and wide arithmetic helper paths, task wakeups, polling, synchronization and interrupt overhead; compiler optimization trade-offs | Measured execution and response latency distributions, deadline misses, CPU utilization, interrupt/task counts and feature-equivalent code size. Static instruction counts are only screening evidence, never cycle or energy measurements. |
| OPT-WIFI — Wi-Fi | SDK configuration and power-save contracts; scan/connect/reconnect behavior, RF/RSSI and packet loss, MQTT/HTTP/TLS workload, buffers and retry/keepalive behavior, coexistence and local-control isolation | RSSI with test conditions, connection/reconnection latency, delivery/loss and jitter, useful throughput, heap/CPU/stack changes, retries and energy only if measured. Network absence must not compromise independent thermal safety. |

First consolidate a single reproducible baseline and a shared comparison matrix. Reuse Agent 00's heap, task, pbuf, TLS and Wi-Fi resource evidence and Agent 02/99's dependency/build findings rather than duplicating them. No assumed numerical savings, arbitrary target budget, reduction of safety checking, security/authentication weakening or production flag choice. Pursue measured improvement only after matched functional and safety constraints are maintained. Separate firmware bytes, RAM bytes, CPU time and network quality; do not collapse them into an unqualified optimization percentage.

## 6. Pinned prior report index

- [R001-virtual-target-clean-room.md](R001-virtual-target-clean-room.md) — blob c11b01920c5cfcebf24f51879b1f2c77dcc94586
- [R002-repro-crash-lifetime.md](R002-repro-crash-lifetime.md) — blob f3d4ba60553406920da489379582f67fe19b9ecf
- [R003-thermal-observability.md](R003-thermal-observability.md) — blob 91b0a54ef9da1180ae1575658a2491e86e2ad9d2
- [R004-resource-measurement.md](R004-resource-measurement.md) — blob c6a3155f9206b51f8ff6fdb4f8a18bfbb31383ad
- [R005-image-capacity.md](R005-image-capacity.md) — blob 3b67adb08574be0eafd6e62e4aa5b88f51382b71
- [R006-link-reachability.md](R006-link-reachability.md) — blob f312c43407666aaebac5c86f0e01fc80d1c8e0ab
- [R007-cache-closure.md](R007-cache-closure.md) — blob 2c3f59e337521b502c4705de9c1276f23d69f6a7
- [R008-relocation-graph.md](R008-relocation-graph.md) — blob fad78bf7dfa71886b4f63b21326505952bce4d0a
- [R009-indirect-transfer.md](R009-indirect-transfer.md) — blob e79897d8c502b3629489f0be3124b3253ccc0d17
- [R010-storage-lifecycle.md](R010-storage-lifecycle.md) — blob cc26cb8ecfd6293bc900173544b3d06d3a6bb670
- [R011-official-compiler.md](R011-official-compiler.md) — blob 54dc1f85c7d41a153d56031d53d86a6645e2da10
- [R012-sdk-providers.md](R012-sdk-providers.md) — blob 576adf707c6f356ce0f706daab066ea421471e4c
- [R013-provider-closure.md](R013-provider-closure.md) — blob 96ef414833ea1f8f426fb2cb5bd2594d4997c2be
- [R014-helper-attribution.md](R014-helper-attribution.md) — blob 6cafb08d3c66c4ea357c327ff8f3487e32a0b66b
- [R015-measured-helper-costs.md](R015-measured-helper-costs.md) — blob c37d724482715970f97285174423207e9316af5c
- [R016-retained-relocations.md](R016-retained-relocations.md) — blob 0760f1d2c75772cdf8d7c8e2c2c2fdb41ad8a98f
- [R017-measured-relocations.md](R017-measured-relocations.md) — blob 30a5295ba7c4f8d17818612c5e823b9a75f3c6c8
- [R018-versioned-persistence.md](R018-versioned-persistence.md) — blob 130c143f687ca6067007a12b978bdfaa40d54c77
- [R019-time-domain-boundaries.md](R019-time-domain-boundaries.md) — blob b3d0e70c1955c170f167866ee166ff6302048a57
- [R020-numeric-validity.md](R020-numeric-validity.md) — blob a2d13002130a070b1292fd6f9d999d40b85566cd
- [R021-numeric-codegen.md](R021-numeric-codegen.md) — blob 5faf1e9799fee7d3210c7e2d8854ad228d0d77a6
- [R021-sdk-result.md](R021-sdk-result.md) — blob cc494d791f4e1d2d25caf5e08dd7b3a0eb18d29a
- [R022-binary-layout.md](R022-binary-layout.md) — blob 15af1c9ed9f84d3d5d5faf459901a39339ca654b
- [R023-mixed-language-abi.md](R023-mixed-language-abi.md) — blob c97e567aae81f6ddc9851cc872284eb4d74a4703
- [R023-sdk-result.md](R023-sdk-result.md) — blob af93bb45bd3d793c73b9267123b2a342dbdb52a1
- [R024-snapshot-coherency.md](R024-snapshot-coherency.md) — blob f199906e5f6f582bb7331e50cd9f6e493780e3a0
- [R025-progress-priority.md](R025-progress-priority.md) — blob 1610df8a0b71f268233060ce3da295e2ba654eab
- [R026-notification-loss.md](R026-notification-loss.md) — blob f65093d7d5646998b756c20b1afea42b842c3c94
- [R027-boot-identity.md](R027-boot-identity.md) — blob 7fc32b6a1da4fee16995980dbae876644585aa87
- [R028-diagnostic-reentry.md](R028-diagnostic-reentry.md) — blob 06c11b677ec0780f96728cccecf4dfe45ed2f655
- [R029-lifetime-termination.md](R029-lifetime-termination.md) — blob 1d99d9238bd0fb413f6be3e0d767d190b6cc7447
- [R030-startup-order.md](R030-startup-order.md) — blob 16d9bdc6b3da9f447a7f931e50e2ec0dbdb7003e
- [R031-constructor-retention.md](R031-constructor-retention.md) — blob b191e03008affd861924246baf2d7c7fce7fbdaf
- [R032-integer-range.md](R032-integer-range.md) — blob 578361e1d894302452426609f21d923e31ff9829
- [R033-rounding-quantization.md](R033-rounding-quantization.md) — blob 8b2e95cb684338aa723b797cb638b81939898eea
- [R034-sdk-rounding.md](R034-sdk-rounding.md) — blob a4bb511bf5096ee6afa51c826dccca5e951b50e3
- [R035-constant-divisor-sdk.md](R035-constant-divisor-sdk.md) — blob 2066651e9e5d7f198fe84e834df22b7fc7f9ab34
- [R036-mixed-signedness.md](R036-mixed-signedness.md) — blob d3fad8b9ddfb03910a8aeb034e882a8b560b21a3

All substantive work remains in English. This record is a bounded analyst close-out and prioritization decision, not an independent implementation admission. No new OEM decoding, product changes, device operation, deployment, standards/certification survey or P0 closure.
