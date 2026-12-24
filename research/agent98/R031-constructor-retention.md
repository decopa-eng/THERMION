# THERMION — Agent 98 R031 | Constructor extraction, retention and priority ordering

**Date:** 2026-12-24  
**Baseline:** [6c4a9fa2f89b60aa005ef04495e514d695d9f89f](https://github.com/decopa-eng/THERMION/tree/6c4a9fa2f89b60aa005ef04495e514d695d9f89f)  
**Status:** ACTUAL GENERIC RV32 OBJECT EXPERIMENT COMPLETE / OFFICIAL FINAL-LINK AND PRODUCT ACCEPTANCE OPEN

## 1. Distinct scope

R006 measured host archive extraction and registration with ordinary and whole-archive links, including GC and LTO. R030 demonstrated early scalar observation through host translation-unit link order, and R017 examined retained target relocation dependencies. R031 does not repeat those host matrices. It establishes a new RV32-specific static witness of constructor-priority section layout, extraction versus retention, and explicit table-offset sorting. No OEM code, constructor sequence or product linker script is adopted.

## 2. Pinned SDK linker rule: R030 follow-up

- [components/esp_system/ld/esp32c3/sections.ld.in](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/esp32c3/sections.ld.in) — blob 7e9194b284e4b57619d6544769241d01c1e9f7e3; full small template; includes ld.flash.sections.
- [components/esp_system/ld/ld.flash.sections](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/ld.flash.sections) — blob 22cc9e2ae47a55f5ff3d9c13da6c72fc88ae752b; 111–130,139.
- [components/esp_system/ld/ld.common](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/ld.common) — blob a4a19c54fe174790c75d0762ece80aab35aeccdd; screened, no matching constructor terms.
- [components/esp_libc/src/picolibc/picolibc_init.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/picolibc/picolibc_init.c) — blob 2e6731b5bf3d00a710befeea060a9d1d33725c46; screened, no matching constructor terms.
- [components/esp_libc/src/init.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/init.c) — blob 38f73e840201b03ffe54b96c7bdabffd37339d16; screened, no matching constructor terms.

The C3 template includes the shared flash-section file, which explicitly retains preinitialization entries, sorts numbered initialization subsections by initialization priority, retains ordinary initialization entries, and supplies array boundary symbols. It excludes specified crtbegin/crtend files from the numbered/ordinary initialization selections. A separate system-initialization table also uses priority sorting. This resolves the earlier R030 narrow template-screen gap at source level, not actual generated script or final image order. Neither retention nor sorting proves archive-member extraction or execution. Exact configured linker invocation, resolved archive members, final table pointers and startup dispatch remain unverified.

## 3. Original executed fixture

[Root](R031-root.cpp), [member](R031-member.cpp), [research-only linker script](R031-order.ld), [reproducer](R031-run.py). Two invented members have constructor attributes with priorities 300 (a) and 200 (b), plus independently named anchor and unused functions. Each initializer references the deliberately undefined external observation function. These are synthetic priorities, not device or FreeRTOS priorities. No code calls device APIs. The root has no reference to either member. The script is an original minimal test of standard linker directives, not a copied SDK script.

Actual Clang 17 and LLD 17, RV32IMC/ILP32, GNU C++23, -Os, function/data sections, no exceptions/RTTI. The exact published harness compiled 3 objects and built 2 archives in reversed member order. Fourteen relocatable links and fourteen ELF header checks passed. All outputs are ELF32 RISC-V ET_REL, entry zero, no program headers. No executable produced or executed. The preliminary experiments were rerun with the published harness; only final harness totals are counted. Source Git blob/SHA256 identities and input/output hashes are retained. The output table uses raw file sizes, not loadable size or resource savings.

| Archive order | Extraction | GC | Init-array section order or sorted offsets | Retained named fixture functions | ET_REL bytes |
|---|---|---|---|---|---:|
| ab | ordinary | no | none | none | 996 |
| ab | ordinary | yes | none | none | 936 |
| ab | anchor | no | .init_array.300 | anchor_a, init_a, unused_a | 1720 |
| ab | anchor | yes | .init_array.300 | anchor_a, init_a | 1540 |
| ab | whole | no | .init_array.300, .init_array.200 | anchor_a, anchor_b, init_a, init_b, unused_a, unused_b | 2408 |
| ab | whole | yes | .init_array.300, .init_array.200 | init_a, init_b | 1864 |
| ab | whole | yes | 0: init_b; 4: init_a | init_a, init_b | 1728 |
| ba | ordinary | no | none | none | 996 |
| ba | ordinary | yes | none | none | 936 |
| ba | anchor | no | .init_array.300 | anchor_a, init_a, unused_a | 1720 |
| ba | anchor | yes | .init_array.300 | anchor_a, init_a | 1540 |
| ba | whole | no | .init_array.200, .init_array.300 | anchor_a, anchor_b, init_a, init_b, unused_a, unused_b | 2408 |
| ba | whole | yes | .init_array.200, .init_array.300 | init_a, init_b | 1864 |
| ba | whole | yes | 0: init_b; 4: init_a | init_a, init_b | 1728 |

## 4. Measured distinctions

- Ordinary archive selection: all four profiles retain no constructor or member symbol. Both initializers exist in the input objects, but neither is extracted. No callback dependency is visible because neither member enters the link.
- Explicit undefined anchor root: all four profiles extract a only, retain its 300-priority initialization entry and leave the external observation dependency unresolved. Section GC removes unused_a while preserving the anchor root and initialization entry.
- Whole-archive: all six profiles (including two sorted-script profiles) retain both initializers. The two unsorted GC profiles eliminate both unused functions and both non-root anchors, while preserving both constructor references and the external dependency. Thus member extraction and section reachability are distinct.
- In ordinary unsorted whole-archive ET_REL output, section order follows the tested archive order, including 300 before 200 for ab. It is not proof of runtime constructor order.
- The research script with explicit KEEP and SORT_BY_INIT_PRIORITY yields one INIT_ARRAY section of eight bytes in each sorted profile. Actual R_RISCV_32 relocation targets, sorted by byte offset rather than log presentation order, are init_b at 0 and init_a at 4 for both archive orders. The unsorted relocation listing itself can present offset 4 before offset 0. This is direct evidence of table offset layout, not resolved executable addresses or observed constructor invocation.
- Ten profiles retain the unresolved research_observe name, and four ordinary profiles do not. Sixteen initializer-target relocations observed across the fourteen outputs, counting repeated profiles. Ten distinct output hashes. An empty undefined set in an ordinary profile is not evidence that a registration-only member was included.
- File-size differences include ELF metadata and are not product footprint gains. No performance improvement or compiler-option change is proposed.

## 5. Independent acceptance objectives

1. Verify actual generated SDK linker inputs, archive extraction roots, section retention and resolved initialization table as separate evidence dimensions.
2. Trace actual startup dispatch and independent subsystem readiness, including initialization failure and pre-scheduler context. No initializer completion should be inferred from the presence of an object, a section or an unresolved relocation.
3. Require matched feature/registration coverage in any resource optimization comparison. An omitted constructor is not a valid optimization saving without independently established behavior equivalence.
4. Keep physical safe-state, current sensor validity and explicit re-arm requirements separate from C++ initialization and linker evidence.

[Measured receipt](R031-evidence.json). No official SDK final link, target execution, new OEM decompilation, production configuration, firmware, deployment, standards/certification survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
