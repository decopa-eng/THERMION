# THERMION — Agent 98 R009 | Instruction-aware indirect-transfer screening

> **Evidence correction (R020, 2026-12-24):** The historical local-execution claim, first-attempt narrative and local archive/network-access account lacked verified execution evidence when reported. The exact published assembly and scanner have now actually been rerun in the local Clang 17 environment. Both object SHA256 values, lengths, relocation counts, RELAX counts and local-jump encodings match; 30 fixture classifications and three decoder rejections passed. [Verified rerun receipt](R009-clang-verification.json) is authoritative for the new local execution. The earlier historical account remains for audit, not as proof of past execution. The separate R011 official GCC run is unaffected. Its results are recorded in R011; the old status line below is historical.


**Date:** 2026-12-24  
**Baseline:** [7653082a98c2da5548f10a094ee6c57f245bfd77](https://github.com/decopa-eng/THERMION/tree/7653082a98c2da5548f10a094ee6c57f245bfd77)  
**Status:** REAL RV32IMC OBJECT FIXTURES / 30 CLASSIFICATIONS PASS / OFFICIAL COMPILER RERUN BLOCKED

## 1. Scope and existing evidence

R007 and R008 establish actual generic RV32IMC compiler output and symbolic relocation graphs. R008 used manual indirect-call labels; an empty symbolic graph could conceal a register-indirect transfer. R009 adds a small independent instruction-pattern screen to remove that specific manual dependency in controlled fixtures. No OEM code, reference implementation, actual board configuration or executable firmware is used. Agent 00/02 investigations of cache-off closure are not repeated.

Re-read Agent 02 [official compiler CI run 51475767351](https://github.com/decopa-eng/THERMION/actions/runs/51475767351), job 159075905051, head bd101c6351f6bd82ba53b512cbdb3df9822f9dd0. The live run metadata reports completed/success. Job log shows archive digest check OK, Espressif GCC 15.2.0 esp-15.2.0_20251204, ELF32 RISC-V object and successful no-undefined-symbol check. This is historical Agent 02 evidence for its own source, not an Agent 98 test of these fixtures or SDK final-link evidence. Locally the official compiler was absent; a bounded HEAD request to its public release archive failed DNS resolution (curl error 6). No archive downloaded, no new CI dispatched, no permission or network control bypass attempted. The locally installed generic Clang 17 backend was used instead.

## 2. Original controlled instruction fixtures

Fifteen separate executable-marked input sections in one original assembly file, assembled twice with generic Clang 17, target riscv32-unknown-elf, RV32IMC, ILP32, default relaxation and -mno-relax. These are ET_REL analysis inputs only; no application entry point, final link, hardware accesses or execution.

The [RISC-V ELF ABI](https://docs.riscv.org/reference/abi/riscv-elf-object-files.html) describes symbolic procedure call relocation on the AUIPC/JALR pair and optional RELAX metadata; [linker relaxation](https://docs.riscv.org/reference/abi/riscv-elf-linker-relaxation.html) explains transformations to shorter transfers. The [compressed instruction chapter](https://docs.riscv.org/reference/isa/unpriv/c-st-ext.html) distinguishes C.JR/C.JALR from C.EBREAK and related register forms. These are format/ISA references, not electrical or thermal safety standards research.

The original Python fixture decoder reads ELF32 little-endian section headers and RELA/symbol entries, walks instruction parcels of 2 or 4 bytes, recognizes selected transfer encodings and correlates adjacent AUIPC/JALR with CALL/CALL_PLT relocation and register identity. It preserves undefined symbolic targets. Conventional return patterns are explicitly labeled, not certified return-address integrity. A PC-relative direct jump pattern is not proof of a safe destination. No-transfer-observed covers only selected recognized encodings, not all possible instructions, exceptions or paths.

## 3. Actual results

| Fixture | Observed encoding, default | Classification (both profiles) |
|---|---|---|
| reg_call | 000500e7 | INDIRECT_UNKNOWN |
| reg_tail | 00050067 | INDIRECT_UNKNOWN |
| ordinary_return | 00008067 | RETURN_PATTERN |
| offset_return | 00408067 | INDIRECT_UNKNOWN |
| direct_call | 000080e7 | SYMBOLIC_PAIR_UNRESOLVED |
| direct_tail | 00030067 | SYMBOLIC_PAIR_UNRESOLVED |
| unbound_pair | 000080e7 | INDIRECT_UNKNOWN |
| local_jump | 0000006f | DIRECT_JUMP_PATTERN |
| ordinary_alu | No selected transfer | NO_TRANSFER_OBSERVED |
| compressed_call | 9502 | INDIRECT_UNKNOWN |
| compressed_tail | 8502 | INDIRECT_UNKNOWN |
| compressed_return | 8082 | RETURN_PATTERN |
| compressed_break | No selected transfer | NO_TRANSFER_OBSERVED |
| compressed_move | No selected transfer | NO_TRANSFER_OBSERVED |
| compressed_add | No selected transfer | NO_TRANSFER_OBSERVED |

| Profile | Object bytes | Relocation records | RELAX records | Classifications |
|---|---:|---:|---:|---:|
| Default | 2132 | 5 | 2 | 15/15 |
| No relaxation | 2028 | 2 | 0 | 15/15 |

Six unresolved register-indirect witnesses, two conventional return patterns, two unresolved symbolic pairs, one direct jump pattern and four no-selected-transfer cases per profile. Total 30 classifications across 15 distinct fixtures; do not count variants as independent hazards. Three decoder boundary cases (truncated parcel, truncated instruction, unsupported longer encoding) rejected as expected. Exact hashes and per-fixture results are recorded in the JSON.

### Important negative result and correction

The first run passed the per-fixture expected-label assertions but failed a cross-profile assertion that compared the entire result dictionary including raw instruction encodings. The local jump is 0000006f in the relaxation-enabled object with an R_RISCV_JAL relocation at offset zero, but 0040006f with relaxation disabled and the local displacement already encoded. Both are direct jump patterns. Comparing normalized classifications, section lengths, event offsets/widths and the tracked symbolic-pair target fields rather than raw words corrected the harness; all 30 classifications and three boundary cases then passed. Both actual raw words are preserved. This comparison does not prove semantic equivalence of arbitrary targets or final machine code.

Two distinct sequences (relocation-backed direct call and unbound AUIPC/JALR) contain the same JALR word 000080e7; only the former has the tracked symbolic relocation. Treating every JALR as an unresolved dynamic call would produce a false classification for the symbolic pair, while treating any preceding AUIPC as sufficient proof of a resolved target would be unjustified. A named undefined symbol remains unresolved. Compressed C.JR/C.JALR are recognized without confusing the selected C.EBREAK, C.MV and C.ADD encodings with those transfers.

## 4. Reproduction and boundedness

```sh
clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -c R009-branches.S -o relax.o
clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -mno-relax -c R009-branches.S -o norelax.o
readelf -Wr relax.o
llvm-objdump -dr relax.o
python3 R009-scan.py relax.o norelax.o
```

The original [assembly](R009-branches.S) and [scanner](R009-scan.py) were executed locally as above. No binary files are published. The receipt includes exact local SHA256 and Git blob identities for both sources and SHA256 of both objects. The script is not hardened for arbitrary ELF inputs; it assumes trusted generated fixtures, known sections and normal Python execution (assertions enabled). It does not verify every opcode, mixed code/data, relocation addend semantics, direct jump destinations, branches, returns, jump tables, all symbol kinds or dynamic dataflow. Defined symbolic pairs, legacy CALL and compressed direct jumps are not covered by the executed fixture set, even though some patterns are handled in the code. Do not use it as an automatic safety gate.

## 5. Follow-up acceptance objectives

- Bind the exact official Espressif GCC profile and independently reviewed final target map to future static evidence. No inference that generic Clang lowering is identical.
- Combine instruction screening with transitive code/data graph, actual region ranges and final disassembly; unresolved transfers remain unknown until their possible destinations are independently established.
- Verify direct target resolution, non-code regions, final-link relaxation and branch reachability separately. Pattern matching is not control-flow closure.
- Preserve raw artifacts, configuration and measured physical validation in separate evidence tiers. No product code or deployment decision based on this tool.

[Machine-readable evidence](R009-evidence.json). All existing physical P0 and clean-room admission gates remain open. No new OEM decompilation, target execution, firmware, code transfer, standards survey or production tool qualification. A98-001 remains excluded.
