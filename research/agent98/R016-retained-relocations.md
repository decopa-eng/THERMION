# THERMION — Agent 98 R016 | Retained relocation evidence and symbol-table ambiguity

**Date:** 2026-12-24  
**Baseline:** [87819f97d75f3683ca13fedb89ea73879e430696](https://github.com/decopa-eng/THERMION/tree/87819f97d75f3683ca13fedb89ea73879e430696)  
**Status:** LOCAL RISC-V METHOD CHECK COMPLETE / OFFICIAL SDK RUN IN_PROGRESS / PRODUCT ACCEPTANCE OPEN

## 1. Incremental purpose

R015 demonstrated substantial root-based section retention differences while undefined-symbol and archive-extraction arrays remained identical across all sixteen profiles. R014's GNU x86_64 example showed a discarded reference can leave an undefined symbol-table entry. Neither establishes actual retained reference categories in official RISC-V SDK objects. This study adds a bounded binary-level inventory and tests it against original assembly fixtures; no reference project implementation or OEM code is imported.

## 2. Independent inventory semantics

The [original scanner](R016-reloc.py) reads ELF32 little-endian RISC-V ET_REL files with no entry/program headers, checks section and symbol table layout, reads SHT_REL and SHT_RELA entries, classifies the section being relocated according to SHF_ALLOC, and counts named undefined global/weak references by symbol, section identity and relocation type. The inventory partitions the named undefined symbol set into:

| Class | Meaning in the specific scanned object |
|---|---|
| alloc_referenced | At least one nonmarker relocation in an SHF_ALLOC section names this undefined symbol. |
| nonalloc_only | A named reference exists only in sections without SHF_ALLOC, including possible debug metadata. |
| no_nonmarker_reference | Undefined name exists but no tracked nonmarker relocation names it. |

R_RISCV_NONE (0) and R_RISCV_RELAX (51) records are counted separately from named references. Other records referring to symbol-table index zero are separately counted; the scanner does not silently treat them as unresolved external names or prove they are harmless. It does not interpret every relocation/addend, instructions, linker relaxation, branches, indirect target sets, runtime pointer contents, weak fallback behavior or final placement. SHF_ALLOC is not a real memory address or evidence of runtime reachability. Section indices are retained because names may repeat. The parser supports only this bounded generated-object format; no arbitrary/untrusted-input hardening or production safety-verifier admission.

## 3. Actual local RISC-V method check

Local Clang 17, RV32IMC/ILP32, two original assembly source files compiled into two input objects. Explicit LLD relocatable links, ordinary and root-GC, both with no executable or execution. The root tail-calls helper_a. A separate unused helper_b tail-calls an undefined name; an independent nonallocated section contains a word relocation to another undefined name. These are synthetic fixtures, no device accesses.

| Observation | Ordinary extract | Root GC |
|---|---:|---:|
| Named undefined symbols | 2 | 0 |
| Alloc-referenced undefined names | 1 | 0 |
| Nonalloc-only undefined names | 1 | 0 |
| Unreferenced undefined names | 0 | 0 |
| Raw relocation records | 5 | 3 |
| Allocated-section records | 4 | 2 |
| Nonallocated-section records | 1 | 1 |
| RELAX markers | 2 | 1 |
| Nonmarker null-symbol records | 0 | 1 |

Actual readelf cross-check confirms that the ordinary object's .rela.text.helper_b CALL_PLT names unresolved_alloc and .rela.research_debug R_RISCV_32 names unresolved_metadata. In the GC object, helper_b's relocation section is absent; the nonallocated R_RISCV_32 record remains with index zero and addend zero, while both named undefined symbols disappear. This is not the same behavior as the historical GNU host example where a name remained. Do not extrapolate one linker's symbol retention to another.

Three actual negative parser inputs (empty file, truncated section table, wrong ELF class) were rejected. These checks do not qualify a secure parser. Both output hashes and three exact source SHA256/Git blob identities are recorded. Local source blobs match the files committed here.

Reproduction in a temporary directory (copy repository sources with names root.S, provider.S and reloc.py):

```sh
clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -c root.S -o root.o
clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -c provider.S -o provider.o
ld.lld -r -o extract.o root.o provider.o
ld.lld -r --gc-sections -u research_root -o gc.o root.o provider.o
python3 reloc.py extract.o gc.o
readelf -Wr extract.o
readelf -Wr gc.o
```

## 4. New official SDK experiment

The owner-authorized free public Ubuntu 24.04 runner uses the same pinned SDK6.1.1 container and Picolibc configuration as R014/R015. Reuse the original R014 source without modification and select only seven masks (0,1,2,4,6,8,15): empty, wide division, each atomic width, both atomic widths, guard and all features. The new [harness](R016-harness.py) adds relocation inventory to the previously successful explicit partial-link method. Each linked object must have an undefined-symbol inventory matching nm -u and an exhaustive three-way classification. Seven input compilations, fourteen ET_REL links, twenty-one header checks and fourteen inventories are planned; these are not completed target test counts until the run is verified.

[Workflow revision](https://github.com/decopa-eng/THERMION/blob/4be4275274ed002b28c68fb716f264fcb55000db/.github/workflows/agent98-r016-retained-relocations.yml), [run 51506176310 / job 159176309999](https://github.com/decopa-eng/THERMION/actions/runs/51506176310/job/159176309999). Observed state in_progress, conclusion not reported. Setup, checkout and source preparation observed successful. Final target evidence requires separate completed-run log extraction, exact archive identity comparison and actual inventories. The experiment deliberately avoids a final application link, product code, target execution and physical mapping.

## 5. Evidence boundary and next steps

A retained named relocation is stronger evidence than a symbol name alone, but still not full control/data-flow reachability or proof of memory-region safety. Final relocation resolution may change or remove records; physical addresses, ROM selection, compiler helpers and runtime context must be established independently. No product policy, flag or dependency admission, physical P0 closure, OEM decompilation or standards/certification survey.

[Machine-readable local and launch evidence](R016-evidence.json). Independent Clean-Room Firmware remains mandatory.
