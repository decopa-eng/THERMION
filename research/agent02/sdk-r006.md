# THM-A02-R006 — SDK 6.1.1, GNU C++23 and independent non-actuator contract
24/12/2026 | Ajan 02 | Research only.

## Scope and coordination
Baseline main b7536ec0b48e22c9c39996af0f5b53a4efc46a11, tree c9884ef6ef1186fb8de88a2284a9718acc8bc56e, complete. Agent 00 stage 25 reports resolved routing-state read-back and dirty-write result uncertainty; Agent 01 stage 07 remains Snapmaker. This pass examines official SDK contracts and synthetic persistence/identity properties; no direct primary-BIN decoding or third-party replacement implementation consulted. Owner previously authorized standard free hosted GitHub runner if necessary. Public repository confirmed; no paid runner, secrets, artifact upload or hardware access.

## Immutable SDK evidence
ESP-IDF v6.1.1 commit 051e4c4eb20346e043cdd47bc388fde75ff8af63. Paths relative to [pinned tree](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63):
- tools/tools.json, blob cb3c9af548a60af831b01b6032d7e3e87b5e97bc: recommended riscv32-esp-elf esp-15.2.0_20251204; Linux x86_64 archive 393927372 bytes, SHA-256 ace5aae6afe98f754947be043d40173e2e22ace57754b11a394b7238eefa01cf. Manifest assertion, not local download verification.
- tools/cmake/toolchain-esp32c3.cmake, blob 9833188d7db04241ff3e962d83be0e7e6044e51e: riscv32-esp-elf prefix.
- tools/cmake/toolchain.cmake, blob d31f276affef1aecafc786452603df4f22c0cc21: GCC driver selection and response-file flags.
- tools/cmake/build.cmake, blob 1def8e5690e91dee1154ecadebda8e7891131908, lines 200–214, 217–262: chip default GNU C23 and GNU C++26; Linux target language fallback separately selected. Official [C++ guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/cplusplus.html) corroborates component-level override and limitations.
- components/esp_libc/Kconfig, blob 4ebdf757a4be31f867593d51ed4002d32b1decfe: default Picolibc except Clang default Newlib. Old components/newlib/Kconfig and components/libc/Kconfig returned 404 at pin; corrected path esp_libc. [C support](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-guides/c.html).
- components/esp_libc/sbom_picolibc.yml, blob 4056cc422171149f65f4f3fc07fa05ff991df1db, version 1.8.10; sbom_newlibc.yml, blob 5fdb0f72bf76dfb98df16b3bb7cff2ff21ddca28, version 4.5.0. SBOM declaration, not link-map proof.
- Kconfig, blob 0ccdeb5cc6ef0aa9b844268467acb4d2de4a9cd3: compiler optimization, exceptions/RTTI, stack check and runtime options. components/esp_common/Kconfig, blob 43a74a454483e4d7bad76440327773ff4346110b: error-name lookup tradeoff. No production Kconfig decision made.

## Eight follow-up findings
| ID | Priority | Finding / proposed acceptance |
|---|---|---|
| SDK-01 | P1 | Exact recommended cross compiler identified; verify download digest, version and ELF attributes independently. Do not equate host GCC with cross compiler. |
| SDK-02 | P1 | Default chip C++26 conflicts with owner-selected C++23. Require explicit per-component language options, actual last effective standard in compile commands/response files and exact macro probe; do not change SDK-wide sources. |
| SDK-03 | P1 | Picolibc is manifest default for GCC; confirm actual sdkconfig, linked libraries and map. Newlib and Picolibc SBOM version declarations are not measured size or speed. |
| SDK-04 | P1 | Exception/RTTI-free model compiles locally with strict warnings and UBSan. Production decision needs actual SDK compatibility, failure paths and resource measurements. |
| SDK-05 | P0 | Separate typed GPIO/pad domains; all 256 byte inputs checked. 15 exposed GPIOs, 7 unavailable, 234 outside chip range. Candidate table is not actual PCB authorization. |
| SDK-06 | P0 | Agent 00 stage 25 notes deferred persistence and unchecked selected result. Independent synthetic model invalidates eligibility after dirty/failing commit, reset, fault, clear or remap; not NVS implementation or actual safe re-arm proof. |
| SDK-07 | P0 | Wraparound arithmetic checked at two synthetic boundary examples. Modular subtraction alone is ambiguous after complete wrap or reset; require epoch and bounded observation interval. No numeric product timing adopted. |
| SDK-08 | P1 | Resource claims require matched build flags, actual target objects/link maps and measured stack/heap/timing. Local host object size is not target RAM/flash or full firmware size. No GPIO API access in probe. |

## Actual local execution
Original [sdk-r006-contract.cpp](sdk-r006-contract.cpp), source commit 7dec44d6ef2ed3c1f391132b3580688d3253c99d, local SHA-256 35a393832630dee2b3dc89a3cd2ab2c12e4e34ebb91c31ecd3f14934a068d08d; Git blob a18171d1eb4841dda86547a54344134edc590506 reread identical. GCC Debian 14.2.0-19 (14.2.0), local x86_64 environment; cross compiler and idf.py not installed in local environment.

Each of -O0, -O2, -Os built and ran with flags:
```
g++ -std=gnu++23 <optimization> -Wall -Wextra -Wconversion -Wshadow -Werror -fno-exceptions -fno-rtti -fsanitize=undefined -fno-sanitize-recover=all sdk-r006-contract.cpp -o probe
./probe
```
All three returned identical output:
```
PASS pads=15 unavailable=7 invalid=234 predicates=64 admitted=1 sequences=32768 steps=163840 eligible_final=569 cplusplus=202302
```
32768 event sequences, each five steps; 163840 transition evaluations per run; 256 pad inputs and 64 Boolean predicates. 569 final eligible states in model, not a safety rate. Model checks selected invariants only; no exhaustive real-state coverage. No UBSan finding in these runs. Separate local object-only build (-Os, THM_OBJECT_ONLY, no sanitizer) reported size text 84/data 0/bss 0; nm -u produced no output. This object contains only a synthetic predicate probe after optimization; not target size or thermal control implementation.

## Free hosted runner experiment
[Workflow](../../.github/workflows/agent02-r006-toolchain.yml) creation commit a05eba7cb21d84f6bf2db480763289e3dec1d341; [first run 51475704721](https://github.com/decopa-eng/THERMION/actions/runs/51475704721), job 159075687602. Log confirms default Ubuntu GCC 13.3.0 fails strict __cplusplus == 202302L assertion. Host step failed, cross step skipped. This is a compiler-environment mismatch, not a product failure; exact macro gate intentionally retained. Workflow updated in bd101c6351f6bd82ba53b512cbdb3df9822f9dd0 to choose g++-14 explicitly. Second run status is recorded separately when observed. Cross step verifies official archive digest then compiles only RV32IMC/ILP32 relocatable object, checks ELF32/REL/RISC-V and no undefined symbols; no SDK project link, firmware image, target execution, flash, artifact or external cache. Even a pass establishes toolchain object feasibility only, not ESP-IDF component build, Picolibc link or safe GPIO behavior.

## Boundaries
71 cumulative overlapping findings including eight new. Physical P0 gates and THM-OPEN-009 full target SDK build remain open. No production firmware, source reuse, pin assignment authorization, hardware operation or safety gate closure. Next: verify corrected CI, then isolated SDK component compile-only with actual sdkconfig and flag audit, followed by independent resource baseline; preserve Agent 00 and Agent 01 scope. No asynchronous completion promised.

## Verified corrected runner outcome
[Run 51475767351](https://github.com/decopa-eng/THERMION/actions/runs/51475767351), job 159075905051, completed successfully. Actual job log: GCC 14.2.0 host PASS with identical model counts, official toolchain SHA-256 check OK, Espressif GCC 15.2.0 version confirmed, ELF32 / REL / RISC-V header checks PASS, 32 bytes text / zero data and BSS, no undefined symbols. [Structured evidence](sdk-r006-ci.json), commit 95ad296185b3eb2c5357c28f2a2861124ba96a5d. This closes the standalone cross-compiler object feasibility subquestion only; the full IDF 6.1.1 component build and actual Picolibc link remain untested. No firmware image or device operation. Four host executions of the same model (three local, one hosted), not four distinct sets of tests.
