# THERMION — Paired optimization evidence intake

2026-12-26 | Rev250 | Offline byte-integrity and envelope checks only; no acceptance or physical authority.

Run on a locally held, separately reviewed evidence bundle:
`node tools/check_optimization_intake.cjs manifest.json artifact-directory`.

The manifest schema is defined by the executable checker. One checkpoint per bundle; scope must be UNREVIEWED_PRODUCT_EVIDENCE_INTAKE_ONLY. Every required artifact is a nonempty regular file with an explicit flat ASCII filename, byte count and SHA-256. No path traversal, symlink, reused filename (case-insensitive), oversized file or incomplete role inventory. Files are read without following symlinks on the Linux CI platform. Supply exact 40-hex source commit and decimal run/job IDs as strings for baseline and candidate. Shared feature and toolchain manifest hashes must match both sides. Runtime bundles also require shared workload, bench and instrumentation manifest hashes, the same board identity and identical scenario ID sets. Distinct source/config and execution identities required. The schema is initially limited to source/config comparisons, not same-commit/same-config compiler-flag-only experiments. Each bundle declares a single change ID and attaches a change manifest; actual isolation of that change is subject to review. No sensitive evidence needs to be committed to the public repository.

| Checkpoint | Route | Required raw evidence per side (additional common context is mandatory) |
|---|---|---|
| FW-03 | WF-15/16 | ELF, MAP, BIN, sdkconfig, partition table, boot context, section/provider inventory, build log |
| FW-04 | WF-16/19 | ELF, MAP, BIN, sdkconfig, partition and boot context, build/repeat logs, repeat artifact manifest, functional/safety results, update fit |
| RAM-03 | WF-17/19 | Artifact manifest, sdkconfig, heap and task stack samples, instrumentation comparison, workload results |
| RAM-04 | WF-17/19 | Artifact manifest, sdkconfig, residency, allocation failures, cleanup, deadlines and workload results |
| CPU-03 | WF-17/19 | Artifact manifest, sdkconfig, counter validation, cycles, latency, PM residency, instrumentation comparison, workload results |
| CPU-04 | WF-18/19 | Artifact manifest, sdkconfig, deadlines, jitter, faults, stress and workload results |
| WIFI-03 | WF-17/19 | Artifact manifest, sdkconfig, delivery, throughput, loss, RTT, reconnect, resources and workload results |
| WIFI-04 | WF-17/19 | Artifact manifest, sdkconfig, interruptions, pressure, stale commands, local control and workload results |

The test harness creates synthetic arbitrary bytes deliberately. Successful checks mean files and declared matching envelope are present and hash-consistent, not that those files are actual valid ELF/BIN, genuine review records or calibrated samples. Semantic measurement parsers, source/CI provenance verification, actual review authenticity, actual workload equivalence, signed/recovery applicability and independent acceptance remain distinct. No closure, deployment or physical operation can result from this tool. The fixed index remains 8/16. Actual product and runtime bundles are absent.

Next priority: prepare an explicit feature/provider disposition dossier for WF-15/16 from the existing neutral feature and decision registers; obtain actual qualified inputs and independent product admission. Only then establish the first complete product link; use this intake to preserve matching artifact identity. Do not repeat mock micro-optimizations in place of that work.

## Rev250 verification / Rev251 follow-up

Exact Rev250 5dbf724754119f6319fd4c1aefba7fe9a8c43da0 all four workflows successful; run 51984056894 job 160726941290: 10 positive, 220 rejected negative scenarios, 8 checkpoint envelopes, product_acceptance false. [Scope dossier](PRODUCT-SCOPE-DOSSIER.md) prepared, CI pending. No actual product or runtime bundle received.

## Rev252 — FW-03 static content inspection

Rev251 scope-dossier CI passed (51984770659 job 160729209419). D07 prior [SDK link](WF03-LINK-RECEIPT.json) and [SDK repeat](WF03-REPRO-RECEIPT.json) receipts establish bounded SDK feasibility, not actual product dependencies or repeatability. D12 [generated image](WF14-SDK-IMAGE-REV07-RECEIPT.json) establishes generated artifact structure, not actual installed board/boot/recovery state. Neither decision is closed.

After the existing Node envelope check, use `python3 -B tools/check_fw03_static.py manifest.json artifact-directory --application-label LABEL` on a trusted offline workspace. LABEL is the explicitly declared application label from the supplied generated table, not a selection of an installed or active slot. The checker re-verifies the four static byte roles on both sides. The initial subset is unsigned ESP32-C3/Picolibc images and identical configuration and partition-table bytes only. Checks include ELF32/RISC-V structural accounting, image checksum and appended digest, first-segment application descriptor and embedded full ELF digest, declared unflagged application capacity and baseline/candidate byte deltas. No physical addresses or installation instructions are returned. Signed/flagged/other layouts require separately reviewed support. Node and Python checks are separate readings; maintain an immutable trusted workspace. Neither is an authenticity, product acceptance, effective toolchain, MAP/provider or feature-equivalence check. Nine synthetic methods added; actual product bundle absent, CI pending. Physical operation not authorized.

## Rev253 — shared parser cross-check on generated mock bytes

Rev252 all four workflows passed; nine Python methods verified in run 51985497237 job 160731497757. The same static parser is now used in the bounded mock link to cross-check in-memory ELF/BIN, sdkconfig and generated partition table against existing exact receipts. The two linked compositions differ (41/57 units); this is a real-generated-input parser test, not matched product optimization evidence. Existing disposable artifact cleanup remains intact. The embedded ELF digest is a consistency observation, not proof of equivalent executable payload, authentication or bootability. Eleven synthetic methods are expected in Rev253; actual SDK-generated cross-check CI pending. No actual product bundle or independent acceptance received.

## Rev254 — actual generated parser validation and historical evidence leads

Rev253 all ten workflows passed. The normal, fixed and mapped full-link runs yielded five successful generated-artifact cross-checks; the generated single-app mock capacity was 1048576 bytes, baseline/full image 156064/169872 bytes. The owner-held historical post-recovery diagnostics (two passive captures on 2026-12-25) report ESP32-C3 rev 1.1, 4 MB flash, ESP-IDF 5.3.5 bootloader and an OTA partition layout. This is not the generated mock layout and cannot be treated as a factory specification, current installed state, qualified product recovery or admitted device geometry. No private raw material or identifiers are published. D07/D12 remain unresolved for product admission; no WF05 task is closed. Two new synthetic tests exercise explicit OTA labels with different artificial capacities and duplicate subtype rejection. Actual product partition selection, write offsets and deployment are outside scope.

## Rev255 — executable section byte observation

Rev254 all four workflows passed (51987049328 job 160736407702, 13 static methods). A matching embedded ELF hash is insufficient to prove executable payload correspondence. The shared observer now compares nonempty allocated executable file-backed ELF section bytes with a uniquely containing image segment at the declared virtual address. It reports exact matches, byte mismatches, unmapped/partial/ambiguous sections and entry value equality; it does not emit addresses or executable bytes. A complete section match is limited to those sections and does not prove full payload equivalence, loader semantics, provenance or bootability. Three synthetic methods added; actual generated mock coverage pending CI. No physical authorization or checkpoint closure.

## Rev256 — retain actual executable correspondence and distinguish entry/range coverage

Rev255 all nine workflows passed. Five generated mock build observations each matched both eligible executable sections and ELF/BIN entry values: baseline 121980 bytes, full 135786 bytes. The existing mock cross-check now requires complete exact executable section correspondence and equal entry values. The stronger observation independently records whether executable ELF virtual ranges are disjoint and the entry belongs to exactly one matched executable section. Equal header values or per-section byte matches alone cannot establish those properties. Two additional synthetic methods cover entry boundaries/mismatch and overlap. New stronger target observations and guard CI pending. The bounded comparison is not an authenticated product image, full payload equivalence, a loader policy check, bootability or deployment permission.

## Rev257 — correct synthetic fixture failures and retain observed stronger correspondence

Rev256 eight of nine workflows passed; development run 51988202389 job 160740092645 failed two of 18 static methods because synthetic payload and XOR footer construction were incorrect. All five generated mock builds independently passed and returned true for unique matched executable entry membership, disjoint ranges and combined unambiguous correspondence. Rev257 fixes the synthetic packing using actual section bytes and calculated XOR, and requires those three fields in the bounded full mock guard. A targeted local independent reproduction passed six cases, not the full repository suite. New CI pending. No change to production code, resource limits, product admission or physical authorization.
