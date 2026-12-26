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
