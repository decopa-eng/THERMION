# THERMION — Agent 98 R014 | Helper-specific resource attribution and residual-symbol ambiguity

**Date:** 2026-12-24  
**Baseline:** [fa6db97e15bb5610be76c117756023160e09dd8d](https://github.com/decopa-eng/THERMION/tree/fa6db97e15bb5610be76c117756023160e09dd8d)  
**Status:** PRIOR MAP ANALYSIS + REAL LOCAL HOST METHOD CHECK COMPLETE / TARGET RUN IN_PROGRESS / PRODUCT ACCEPTANCE OPEN

## 1. Research scope

R013 established five resolved compiler/runtime helper definitions, thirteen extracted archive members and twelve residual symbols in an explicit grouped SDK partial link. Its 10,193-byte TEXT result includes all selected member sections and is not an individual helper cost or product footprint. R014 isolates the incremental question: how much of that cost is shared, selected by each feature, or removable by section retention? This investigation uses independently authored research fixtures, the official SDK and existing measured evidence. It does not modify product firmware, invoke hardware, reconstruct OEM code or repeat Agent 02's libc archive comparison.

## 2. First-extraction map analysis

Read and traversed all thirteen map rows from the pinned [R013 evidence](https://github.com/decopa-eng/THERMION/blob/fa6db97e15bb5610be76c117756023160e09dd8d/research/agent98/R013-evidence.json) (blob 51bb6358145e22cf33d5ba33b5c130f1dcfb3504). Follow each recorded requesting member until its first probe trigger.

| First recorded trigger | Members attributed by this specific first-trigger forest | Count |
|---|---|---:|
| `__cxa_guard_acquire` | cxx_guards.cpp.obj, abort.c.obj, assert.c.obj, memcpy.c.obj, memset.S.o, strlen.c.o, libc_stdlib_itoa.c.o, libc_stdlib_utoa.c.o, libc_string_strcat.c.o | 9 |
| `__atomic_fetch_add_4` | stdatomic.c.obj, memcmp.c.obj | 2 |
| `__udivdi3` | _udivdi3.o, _clz.o | 2 |

All thirteen rows are accounted for. This is a partition of the **recorded first extraction reasons**, not a complete dependency graph. The atomic64 and guard-release functions share members that were extracted by other first triggers; a different link order or feature subset can change first triggers and costs. Do not assign member bytes exclusively to the listed first trigger, or treat thirteen member rows as thirteen executed calls.

## 3. Real local GNU linker method validation

Executed original small x86_64 C fixtures locally with GCC 14.2.0 and GNU ld 2.44, separate function/data sections and optimization -Os. A common archive member defines helper_a and helper_b; helper_b refers to an intentionally unresolved external function. Four feature masks choose neither, a, b or both. Both ordinary relocatable extraction and relocatable linking with --gc-sections -u research_root were actually run (eight ET_REL outputs, no program headers). GNU size results:

| Mask | Mode | TEXT bytes | a retained | b retained | unknown_dependency in nm -u |
|---:|---|---:|---|---|---|
| 0 | extract | 47 | false | false | false |
| 0 | gc | 47 | false | false | false |
| 1 | extract | 126 | true | true | true |
| 1 | gc | 101 | true | false | true |
| 2 | extract | 126 | true | true | true |
| 2 | gc | 102 | false | true | true |
| 3 | extract | 135 | true | true | true |
| 3 | gc | 135 | true | true | true |

All DATA/BSS values were zero. The two one-helper cases extract the same whole archive member. In mask 1 the selected root retains helper_a, discards helper_b and reduces TEXT by 25 bytes. Mask 2 reduces TEXT by 24 bytes. The joint case retains both. These are host fixtures, not SDK, RISC-V or product costs.

### Important counterexample: undefined-symbol presence is not relocation reachability

A second actual local inspection used the following minimal original fixture:

```c
/* roots.c */
extern int helper_a(int);
int research_root(int x) {return helper_a(x);}

/* provider.c */
extern int unknown_dependency(int);
int helper_a(int x) { return x+1; }
int helper_b(int x) { return unknown_dependency(x); }
```

```sh
gcc -Os -ffunction-sections -fdata-sections -c roots.c provider.c
ar rcs provider.a provider.o
ld -r -o extract.o roots.o provider.a
ld -r --gc-sections -u research_root -Map=gc.map -o gc.o roots.o provider.a
nm -u extract.o
nm -u gc.o
readelf -Wr extract.o
readelf -Wr gc.o
```

Both actual nm -u outputs listed unknown_dependency. The ordinary partial object contained R_X86_64_PLT32 to unknown_dependency in .rela.text.helper_b. After root-based section GC, that relocation and helper_b section were absent; the map recorded the 5-byte discarded .text.helper_b. The remaining root relocation references helper_a. The unwind relocation section also retained an R_X86_64_NONE record. Thus an undefined symbol can remain in a relocatable symbol table after the referencing section and relocation are discarded.

**Research implication:** a residual nm symbol count must be reported separately from referenced undefined symbols in retained relocations, direct/indirect instruction evidence and final-link requirements. No inference that the official RISC-V linker necessarily exhibits this same behavior. This experiment used local temporary files; no binary hashes or full logs retained. The reproduction commands and observed metrics are preserved, not a target measurement or general safety proof.

## 4. Exact target experiment launched

A new owner-authorized standard public Ubuntu runner uses the previously validated SDK container digest, verifies the SDK revision, selects Picolibc, compiles the relevant SDK component archives once and reuses them across sixteen original feature subsets. The [probe](R014-mask-probe.cpp) has no application entry point, hardware access or execution. Four bits select unsigned wide division, atomic32, atomic64 and dynamic local static initialization.

The [attribution harness](R014-attribution.py) reads the actual SDK-generated compilation command, checks the effective GNU C++23 flag, compiles each mask, checks expected input dependencies and performs two GNU ld -r modes per mask:

- extract: ordinary grouped explicit archive extraction without section GC.
- root_gc: same input and archives with --gc-sections -u research_root. The output remains ET_REL, not a linked application.

Planned totals are sixteen independent input profiles, thirty-two partial links and forty-eight ELF-header checks. These are planned operations, **not completed tests**. For each mode the harness records TEXT/DATA/BSS, object length and SHA256, selected helper definitions, residual symbol list, archive extraction rows and map hash. All expected helpers must remain defined; the original seed input remains intentionally unresolved for guard profiles. No stub supplies a missing SDK runtime function. The current harness does not yet classify retained relocation references separately from undefined symbol-table entries; the host counterexample makes that limitation explicit. No product section mapping or final ROM selection is implied.

[Workflow](https://github.com/decopa-eng/THERMION/blob/dbbfc7ddf942336bc4fecbbf07d76c7106c39fa4/.github/workflows/agent98-r014-helper-attribution.yml), commit dbbfc7ddf942336bc4fecbbf07d76c7106c39fa4, blob 93226df83ec93904baaebf9ea8198668aed61bf1. [Run 51503868032, job 159168724314](https://github.com/decopa-eng/THERMION/actions/runs/51503868032/job/159168724314). Latest observed state: in_progress, conclusion not reported. Preserve this launch snapshot; do not infer completed metrics.

## 5. Analysis method for future measured matrix

For one mode and one size category, let C(S) be the measured linked size for a feature subset S. Baseline-adjusted cost is C(S)-C(empty). For each feature i, compare its marginal cost C(S union {i})-C(S) over all subsets not containing i. There are eight contexts per feature (32 comparisons per mode). For each pair i,j, the second difference C(S union {i,j})-C(S union {i})-C(S union {j})+C(S) describes nonadditivity for each remaining context (24 comparisons per mode). Do not infer sign or magnitude before actual measurements. Distinguish input code change, extracted overhead and retained section difference. The same formula can be applied to dependency sets without pretending counts measure latency.

Target results must retain exact config and archive hashes, differentiate unresolved names from actual references, review unexpected assertions or linker errors and avoid comparing feature-unequal profiles as equivalent. Final Flash/RAM, actual cache-off closure, heap/stack, timing, physical validation and independent clean-room admission remain OPEN. No standards/certification survey, new OEM decompilation, deployment or product configuration change.

[Machine-readable evidence and launch snapshot](R014-evidence.json).
