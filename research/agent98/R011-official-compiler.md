# THERMION — Agent 98 R011 | Official Espressif compiler cross-validation

**Date:** 2026-12-24  
**Research baseline:** [1b4205e77b09b4c75a34c657def978b8e5ae8216](https://github.com/decopa-eng/THERMION/tree/1b4205e77b09b4c75a34c657def978b8e5ae8216)  
**Executed revision:** [cff5b61ae664b4e988c073fe6e11022bf040b948](https://github.com/decopa-eng/THERMION/tree/cff5b61ae664b4e988c073fe6e11022bf040b948)  
**Status:** OFFICIAL COMPILER STATIC RESEARCH PASS / SDK FINAL LINK AND PHYSICAL ACCEPTANCE OPEN

## 1. Actual run and source provenance

Owner-authorized free standard GitHub-hosted runner: [run 51501534422, job 159161039794](https://github.com/decopa-eng/THERMION/actions/runs/51501534422/job/159161039794) completed successfully. Run head and workflow blob ef5b422d2347266604f949267452e7fbf0a1bf08 verified. The full job log was read and parsed; no new execution dispatched in this analysis turn. Compiler archive SHA256 check returned OK; actual compiler Espressif GCC 15.2.0 esp-15.2.0_20251204, linker GNU ld 2.45. Effective GNU C++23 macro 202302L confirmed. This closes the official-compiler access gap for these fixtures only.

All six source Git blob identities printed in the job match pinned remote files; SHA256 values preserved from the log. Prior local Clang receipts were read at the same revision. No independent binary download or hash recalculation in this report. Original inputs are nondeployable research fixtures.

| Source | Git blob |
|---|---|
| R007-rv32-probe.cpp | c5ea74c8b259f88a8eae09f9754160d65048a76e |
| R008-roots.cpp | 8f2d2e314fd8a0d5bc8e2faadc7469304aba8d60 |
| R008-providers.cpp | f242f4de04b0a5af89b9a9f39f8cdd0ebe0f4e8e |
| R008-scan.py | 9813a962a31caab244b435d15b56feb93f7202dc |
| R009-branches.S | beeed3926f91ba99f43eaca99f982c861468d4d3 |
| R009-scan.py | 80d098797dbb59c9f5790ef7c6f4edad5e93b660 |

## 2. Official compilation receipts

Eight input object compilations and two partial links produced ten ELF32 RISC-V ET_REL outputs. The workflow checked all ten ELF headers. No executable or firmware image generated. GNU size categories below are not disk lengths or final image cost.

| Object | Text (B) | Data (B) | BSS (B) |
|---|---:|---:|---:|
| branches-norelax.o | 64 | 0 | 0 |
| branches-relax.o | 64 | 0 | 0 |
| combined-norelax.o | 148 | 0 | 0 |
| combined-relax.o | 148 | 0 | 0 |
| providers-norelax.o | 30 | 0 | 0 |
| providers-relax.o | 30 | 0 | 0 |
| r007-default.o | 220 | 4 | 16 |
| r007-no_guard.o | 206 | 4 | 16 |
| roots-norelax.o | 118 | 0 | 0 |
| roots-relax.o | 118 | 0 | 0 |

## 3. R007 exact-source cross-compiler observations

Official GNU C++23, RV32IMC/ILP32, -Os, freestanding, exceptions and RTTI disabled and separate function/data sections. Second profile additionally disables thread-safe statics for research comparison only. Historical generic Clang 17 comparison, not a contemporaneous matched final target build.

| Function | Clang default | GCC default | Clang no-guard | GCC no-guard |
|---|---:|---:|---:|---:|
| direct | 6 | 6 | 6 | 6 |
| wide_div | 18 | 18 | 18 | 18 |
| dynamic_local | 68 | 68 | 56 | 54 |
| constant_local | 4 | 4 | 4 | 4 |
| atomic32 | 22 | 12 | 22 | 12 |
| atomic64 | 24 | 14 | 24 | 14 |
| indirect | 6 | 6 | 6 | 6 |
| instance | 10 | 10 | 10 | 10 |
| lookup | 18 | 18 | 18 | 18 |
| tls | 14 | 14 | 14 | 14 |

| Observation | Clang default | GCC default | Clang no-guard | GCC no-guard |
|---|---:|---:|---:|---:|
| .research_code bytes | 190 | 170 | 178 | 156 |
| Guard object bytes | 8 | 8 | 1 | 8 |
| .rela.research_code entries | 43 | 39 | 38 | 35 |

Default GCC code section is 20 bytes smaller than historical Clang fixture (190 versus 170); both atomic functions shrink by 10 bytes each. Both compilers retain the same named undefined helpers for each profile. In GCC, changing the static-initialization flag reduces input code by 14 bytes, yet guard object remains 8 bytes; Clang's corresponding guard shrank to 1 byte. Disabling thread-safe statics does not necessarily shrink storage. It changes synchronization semantics and is not recommended as a general optimization. No product flags changed.

Default GCC undefined symbols: __udivdi3, __cxa_guard_acquire, seed, __cxa_guard_release, __atomic_fetch_add_4, __atomic_fetch_add_8. Alternate profile retains __udivdi3, seed, __atomic_fetch_add_4, __atomic_fetch_add_8. The log corroborates 32-bit inline divu, vtable (12 B), lookup table (32 B) and TLS (4 B). Actual providers, placement, transitive closure, context restrictions and execution remain unknown.

## 4. R008 relocation graph re-evaluation

| Profile | Clang/LLD file bytes | GCC/GNU ld file bytes | Relocations (both) | Unique edges (both) |
|---|---:|---:|---:|---:|
| relax | 2948 | 2720 | 15 | 6 |
| norelax | 2864 | 2636 | 8 | 6 |

Both official partial links passed the original scanner: 12 classifications across six distinct fixtures. Exact section-edge graphs and root disposition labels match prior Clang/LLD receipts. Three external witnesses, two unknown and one no-external-edge-observed per profile. Cross-toolchain repeatability for the same controlled inputs, not new independent hazards or general tool validation. R008 indirect annotations remain manually assigned.

## 5. R009 instruction pattern re-evaluation

Both official assembler profiles passed the scanner: 30/30 classifications, 15 distinct fixtures and three boundary rejections. Labels match historical Clang records. Raw encoding differences: 1. Profile relax, local_jump: GCC 0040006f; Clang 0000006f. A local jump with relocation evidence can already contain its displacement; relocation and raw encoding must be interpreted together. No full instruction equivalence, direct-target resolution or complete CFG claim.

| Profile | Clang object length | GCC object length | Relocations | RELAX markers |
|---|---:|---:|---:|---:|
| relax | 2132 | 2832 | 5 | 2 |
| norelax | 2028 | 2728 | 2 | 0 |

Object file differences are not final firmware-size differences. Counts remain separate from prior executions and from product evidence. The scanner is not a safety verifier.

## 6. Disposition

- Verified archive identity, exact language mode, ten object header checks and both research scanners in one free standard hosted job.
- Compiler comparison shows code generation and guard-storage differences without changes in named undefined-symbol sets. Final providers and physical placement remain open.
- Candidate next independent research: exact SDK/Picolibc provider and final-address evidence in a separately qualified nondeployable research scope; reuse Agent 02 isolated SDK evidence rather than duplicate it.
- No new OEM decompilation, firmware build, actuator access, deployment, physical safety gate closure or clean-room policy change. Standards/certification research excluded.

[Machine-readable extracted evidence](R011-evidence.json). Derived from live completed run and pinned historical receipts.
