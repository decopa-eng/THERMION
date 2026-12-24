# THERMION — Agent 98 R008 | Relocation-graph evidence and unresolved indirect calls

**Date:** 2026-12-24  
**Baseline:** [3f5f5364cbb04e3954342a1218db578622d59e3e](https://github.com/decopa-eng/THERMION/tree/3f5f5364cbb04e3954342a1218db578622d59e3e)  
**Status:** FOUR REAL RV32IMC INPUT OBJECTS / TWO PARTIAL LINKS / TWELVE FIXTURE CLASSIFICATIONS PASS / FINAL TARGET CLOSURE OPEN

## 1. Incremental objective and boundary

R007 demonstrated that compiler-generated helpers, vtables, static guards, TLS and data references can escape a root input section. Agent 00 Stage 44 and Agent 02 AC03 already establish the general cache-off concern. R008 investigates a concrete next step: extract a section-dependency graph from actual original RISC-V relocation records, preserve unresolved references and demonstrate why a relocation-only scanner cannot certify indirect calls. No new OEM disassembly, reference code transfer or actual firmware application. The existing no-actuator and independent implementation boundaries remain in effect.

The public [RISC-V ELF ABI v1.0 object-file documentation](https://docs.riscv.org/reference/abi/v1.0/riscv-elf-object-files.html) and [linker relaxation documentation](https://docs.riscv.org/reference/abi/riscv-elf-linker-relaxation.html) were consulted for relocation and relaxation interpretation. These are public technical format references, not an electrical/thermal standards survey. R007 contains the previously verified exact ESP-IDF 6.1.1 contract pins; they are not counted as newly read sources here.

## 2. Original experiment

Actual local toolchain: generic Clang 17.0.0, LLD 17.0.0, GNU readelf and llvm-objdump. The official Espressif GCC package remains unexecuted in this round. Two original C++23 source files define six roots and four provider symbols, using arbitrary research section names. The six root functions represent a direct internal reference, direct external reference, read-only external table, internal pointer referencing external code, undefined provider and register-indirect parameter call. Labels internal/external are synthetic classes, not actual physical memory placement.

Compile both translation units twice (relaxation enabled/default and disabled with -mno-relax); combine each pair using ld.lld -r. All four inputs and both combined objects were created successfully. Combined outputs are ELF32 little-endian ET_REL, EM_RISCV, RVC soft-float ABI. No ELF executable, application image or bootable artifact was generated or executed. One unresolved symbol intentionally remains.

| Profile | Input object files | Combined object bytes | Relocation records | RELAX markers | Unique graph edges |
|---|---:|---:|---:|---:|---:|
| Default relaxation | 2 | 2948 | 15 | 7 | 6 |
| No relaxation | 2 | 2864 | 8 | 0 | 6 |

Both extracted graphs agreed exactly. Removing the seven RELAX records changed metadata and file size; the 84-byte difference is not a measured code/Flash saving. Two address relocations to one symbol are not two unique dependencies. The pointer slot has a separate R_RISCV_32 relocation to the external function; traversing data as well as code exposes the additional edge.

## 3. Actual fixture results

The original Python scanner parses the generated ELF header, section table, symbol table and RELA records and builds a graph by section. It ignores only R_RISCV_RELAX markers in these fixtures, de-duplicates section edges, recursively visits referenced sections, preserves undefined symbols and adds manually inspected indirect-call flags. The observed disassembly of root_indirect contains jalr a1 at offset 0xc; root_param contains jalr a2 at offset 0x8. The latter has no symbolic relocation identifying its runtime destination.

| Root fixture | Static evidence | Disposition in both profiles |
|---|---|---|
| root_clean | Direct reference to internal code class | NO_EXTERNAL_EDGE_OBSERVED |
| root_direct | Direct reference to external code class | EXTERNAL_WITNESS |
| root_data | Address references to external table | EXTERNAL_WITNESS |
| root_indirect | Internal pointer slot references external code; indirect call observed | EXTERNAL_WITNESS |
| root_unknown | Named undefined provider remains | UNKNOWN |
| root_param | Register-indirect call; no destination relocation | UNKNOWN |

Twelve classifications (six distinct fixtures across two compiler profiles) matched the explicit expected outcomes. Per profile: three external witnesses, two unknown, one no-external-edge-observed. The last classification is deliberately not named SAFE. Both profiles are variants of the same six fixtures, not twelve independent hazards.

**Key counterexample:** root_param has no outgoing relocation graph edge but still performs a register-indirect call. A tool that equates an empty graph with cache independence would misclassify this observed machine-code pattern. Manual indirect-call annotations in this probe are fixture-specific and are NOT an automatic disassembler or complete indirect-target analysis.

## 4. Reproduction

Copy the original source artifacts to a temporary directory as roots.cpp and providers.cpp. The names match the locally executed experiment; a different compiler or source path may affect metadata. Run:

```sh
for p in relax norelax; do
  flags=''
  [ "$p" = norelax ] && flags=-mno-relax
  for src in roots providers; do
    clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -Os -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections $flags -c "$src.cpp" -o "$src-$p.o"
  done
  ld.lld -r "roots-$p.o" "providers-$p.o" -o "combined-$p.o"
done
readelf -Wr combined-relax.o
llvm-objdump -dr combined-relax.o
python3 R008-scan.py combined-relax.o combined-norelax.o
```

Source identities and actual object hashes, lengths, graph edges and classifications are in [R008-evidence.json](R008-evidence.json). The binaries and full tool outputs were not uploaded. The scanner was executed locally against both generated objects. It is intentionally limited to trusted fixtures: not a hardened parser, does not handle all ELF variants, special symbols, relocation/addend semantics or arbitrary code. No production tool admission is claimed.

## 5. Candidate target-closure research objectives

| ID | Objective |
|---|---|
| A98-R008-01 | Use exact official GNU C++23 compiler and final target map to establish actual region addresses and provider identities, not guessed section labels. |
| A98-R008-02 | Traverse code and data references; distinguish multiple relocation records, relaxation markers, symbol identities and unique dependency edges. |
| A98-R008-03 | Independently inspect final machine instructions and direct/indirect branches; record unresolved possible targets as unknown. Retained relocations alone are not complete final-image evidence. |
| A98-R008-04 | Include linker-script mapping, merged constants, jump tables, runtime pointers, guards and compiler helpers in transitive closure; independently review known limitations and configuration-specific behavior. |
| A98-R008-05 | Verify any future analysis against positive and negative independently authored fixtures and actual target evidence before relying on its results. Avoid equating a static finding with physical protection or deadline assurance. |

## 6. Disposition

R008 is concrete static feasibility evidence beyond R007 isolated compilation. Four input object compilations, two relocatable links, twelve classifications, six unique graph edges per profile, two manually examined register-indirect call sites. Final official SDK link, actual physical memory mapping, generalized control-flow analysis, cache-off runtime and all existing physical safety gates remain OPEN. No application code, firmware, device operation, external reference implementation or production flags changed. A98-001 excluded. Independent Clean-Room Firmware remains mandatory.
