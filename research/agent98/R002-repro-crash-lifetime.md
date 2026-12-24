# THERMION — Agent 98 R002 | Reproducibility, crash confidentiality and cross-domain lifetime evidence

> **Evidence correction (R017, 2026-12-24):** The original host execution claim, including its first-attempt narrative, lacked a verified execution record when reported. Do not rely on that historical execution provenance. The exact published script has now actually been run locally with exit status 0; see [replacement verified host receipt](R002-host-repro-verification.json). All four object/ELF equality outcomes and all sixteen sizes match the historical report; eight path-mapped artifact hashes match, while eight path-containing artifact hashes differ. This corroborates the controlled result without retrospectively validating the old execution claim. The historical report is retained below for audit, with the new receipt authoritative for host observations. The separate abstract lifetime model is unaffected.


**Date:** 2026-12-24  
**Baseline:** [f2d351f1d9a8f6c0c6dab0f140861dcaf7741f29](https://github.com/decopa-eng/THERMION/tree/f2d351f1d9a8f6c0c6dab0f140861dcaf7741f29)  
**Pinned SDK:** [ESP-IDF 6.1.1, 051e4c4eb20346e043cdd47bc388fde75ff8af63](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** PINNED CONTRACT REVIEW / HOST EXPERIMENT PASS / ABSTRACT MODEL PASS / TARGET VALIDATION OPEN

## 1. Incremental research scope

A98-004, A98-005 and A98-007 complement AC18/19/20/22/23/25 and existing Agent 00 scheduler, resource and cache analyses, Agent 02 component/link evidence and Agent 99 provenance work. These are targeted public SDK contract reviews and original research; no reference firmware implementation was recovered or transferred by this stage. International thermal/electrical standards and certification research remains excluded. No existing safety gate changed.

## 2. A98-004 — Byte-identical artifacts are a separate evidence level

The pinned [docs/en/api-guides/reproducible-builds.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/reproducible-builds.rst) describes an opt-in reproducible-build configuration, path normalization, omission of SDK-generated dates and sorted build inputs. The option is off by default. Application code using date/time macros may defeat reproducibility. The documented scope is application ELF/BIN under defined changes to directory and build time; it does not establish deterministic arbitrary generators, packaging, signing, transitive dependencies or host environments. The build system generates debugger path remapping; preserve that map with the exact ELF in controlled storage, not public diagnostic output.

### Original host experiment

Local x86_64 Linux GCC 14.2.0, GNU C++23, O2, debug data, SHA-1 linker build ID; two differently named directories and controlled SOURCE_DATE_EPOCH values (2000-01-01 versus 2000-01-02 UTC). The one original source prints file/date/time macros. Compile object and linked host executable separately in each directory, run all eight host executables, hash exact artifact bytes. No ESP-IDF toolchain, SDK target app or cross-compiler was executed.

| Profile | Object equality | ELF equality | Checkout path bytes in ELF |
|---|---|---|---|
| baseline | DIFFER | DIFFER | Found |
| path_only | DIFFER | DIFFER | Not found in selected scan |
| epoch_only | DIFFER | DIFFER | Found |
| both | MATCH | MATCH | Not found in selected scan |

The path-only profile produced equal ELF lengths (19976 B) but distinct hashes. Equal size is not byte identity. With both controls, exact object SHA256 c4ae276f5435d971f13723dd0cca92e8971735bc73d60ac1834d800f49c68bd3 (8896 B) and ELF SHA256 6934aff09f862326e3d0205af81a0f7c49a7403086ea49e91cea641c4f57c555 (19976 B) matched. Both output strings used /RESEARCH/probe.cpp and the same fixed date/time. Three negative profiles correctly differed. An initial execution failed its equality assertion because the object command accidentally dropped its last argument (the path map in mapped profiles). The corrected invocation retained the full common argument list and used separate working directories; all four object and four ELF pair expectations passed. Initial failure is a harness error, not GCC or IDF incompatibility. First-attempt hashes were not retained. The published reproduction script uses a temporary-directory cleanup wrapper; the corrected executed probe used equivalent build commands without that wrapper. No assertion that the published wrapper itself was run.

**Acceptance plan:** separate repeat build in isolated clean workspaces from a genuinely independent builder, target SDK pin, resolved dependency hashes, toolchain/container identity, locale, timestamps, generated config/partition/asset order and compiler/linker flags. Hash raw output set (ELF, application BIN, bootloader, partition table, merged image where applicable); classify metadata-only and semantic differences without substituting a normalized comparison for raw byte identity. Keep signed/distributed artifacts a separately defined comparison class. Never infer trustworthy firmware from identical bytes. No product reproducibility claim.

## 3. A98-005 — Crash capture is a sensitive data and memory budget surface

Pinned sources: [components/espcoredump/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/espcoredump/Kconfig), [docs/en/api-guides/core_dump.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/core_dump.rst), [components/espcoredump/include/esp_core_dump.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/espcoredump/include/esp_core_dump.h), [components/esp_app_format/include/esp_app_desc.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_app_format/include/esp_app_desc.h).

| ID | Documented behavior and independent question |
|---|---|
| CR01 | Core dump destination defaults to none in the selected Kconfig. Actual product config remains unbuilt. If enabled, flash and UART are distinct disclosure paths. |
| CR02 | The crashed task stack/registers are always included when enabled, irrespective of configured task count; other captured tasks are priority-ordered. Limiting count does not prove removal of secrets. |
| CR03 | Full internal DRAM capture includes data, BSS and heap; defaults off. The Kconfig suggests at least 128 KiB storage reservation for this option, not a guaranteed sufficient size. Avoid assuming redaction of a live memory image. |
| CR04 | SHA256 checksum is corruption detection, not authentication, encryption, provenance or authorization. Base64 UART encoding is not confidentiality. |
| CR05 | Flash capture requires actual partition capacity; custom layout must reserve a nonoverlapping region. Flash encryption documentation calls for encrypted partition treatment and a controlled extraction path; an encrypted store does not guarantee confidential decoded output. |
| CR06 | Preserve matching ELF and image identities. The app descriptor contains a 32-byte ELF hash; the panic string length is configurable and short buffers can truncate the digest. A displayed prefix, firmware version label or same file size is not full artifact identity. |
| CR07 | Default max-task setting 64 (if enabled); log strings in DRAM, with documented approximately 5 KiB saving if disabled. Reserved crash stack selectable; zero uses the existing crashed/ISR context, risking a constrained stack. Config ranges and defaults are conditional; no actual stack or savings measured. |
| CR08 | First-dump retention option defaults off; enabling it can preserve the first event at the cost of later evidence. Distinguish retained, replaced, erased, missing, partial and unverified captures. Boot integrity checking is conditional on flash capture and costs work; measure independently. |
| CR09 | Crash-path writes, serial output, watchdog behavior and fault recovery are not bounded by successful normal logging. Do not make logging, crash upload or evidence capture prerequisites for protective action. |
| CR10 | Keep raw captures private, use synthetic canaries only in authorized test environments, publish minimized derived observations. Require explicit bounded capture scope, access/retention policy and exact artifact identity; don't treat absence of canary as universal secrecy. |

The documentation gives a sizing expression based on task count, TCB and stack maximum plus constant/per-task overhead. It is a planning floor, not a validated upper bound for every configured ELF/DRAM capture. No actual partition size or task-stack estimate is adopted from the OEM. Candidate disposition: default no raw public capture; optional isolated development-only capture evaluated separately. This is a research recommendation, not a new product configuration.

## 4. A98-007 — Timer retirement, epoch and compound failures

Pinned [components/esp_timer/include/esp_timer.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_timer/include/esp_timer.h) and [docs/en/api-reference/system/esp_timer.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/esp_timer.rst) distinguish callback dispatch from clock time, task serialization from ISR context and light sleep from deep sleep. A normal stop disarms future scheduling but does not preempt in-flight callbacks. Blocking stop is context-sensitive: task context may wait with a timeout; ISR does not block; the timer's own callback may receive success while that callback is still executing and will finish after returning. Foreign ISR-dispatch callback may produce NOT_FINISHED. Do not equate a success code in every context with completed reclamation. The header also documents polling active state and the need to stop before deletion. Actual synchronization and object ownership must be independently qualified; no callback implementation is proposed here.

Light sleep advances the timer by elapsed sleep and can dispatch overdue callbacks after wake; skip-unhandled configuration has different behavior. Deep sleep restarts the application's timer epoch. Task callbacks may be delayed by higher-priority work or flash activity. Neither callback count, successful scheduling nor periodic heartbeat proves sample freshness or a physical safety deadline.

### Original compound-evidence classifier

An intentionally conservative abstract review classifier explores context (task, ISR, own callback, foreign callback), result (OK, timeout, not finished, invalid), and six Boolean observations (in-flight callback, current boot, current generation, retirement evidence, freshness, active fault). This tests candidate reclamation evidence, not heater authorization. Model scope includes impossible tuples to challenge incomplete classification; it is not a reachability proof. Eligibility means only the all-evidence task-context case meets the deliberately narrow review criterion.

| Check | Result |
|---|---:|
| Combinations | 1024 |
| Review-eligible | 1 |
| Not eligible | 1023 |
| Single-predicate omission mutants detected | 8/8 |

All tuples matched the explicit task-context/all-observations oracle. Each omitted predicate changes at least one classification; exact counts and first witnesses in JSON. Executed in connector JavaScript. This is a finite Boolean model, not a concurrent SDK test, proof of correctness, or validated firmware algorithm. In particular the context restriction is intentionally conservative; other correct synchronized designs may exist.

### Timebase ambiguity demonstration

For an illustrative unsigned 32-bit tick counter, the same old/new pair (10,20) corresponds to elapsed 10, 4294967306, or 8589934602 ticks after zero, one or two full cycles respectively. A one-wrap pair (4294967290,4) yields modular difference 10. Cross-boot equality of numeric age is also ambiguous. Five synthetic examples recorded; no product tick type, frequency, wrap period, allowed age or safety timing is assumed. Modular subtraction alone does not establish age without a proven maximum separation and same epoch. Distinguish physical observation time, receipt time, timebase/boot epoch, source generation and consumption time.

### Nonduplicative next evidence

Exercise actual timer stop/delete and in-flight ownership only in an authorized nondeployable independent test environment. Combine delayed dispatch, storage interruption, queue pressure, obsolete source observations and reboot with independent output-observation oracles. Test fresh observations after restart without restoring stale permission. Record actual scheduler and hardware bounds separately. Keep existing Agent 02 ownership tests, Agent 00 firmware reverse-engineering and Agent 99 historical experiments distinct; do not sum their counts.

## 5. Source and evidence integrity

Seven pinned SDK text/header sources were read at the exact SDK revision; blob identities in [R002 evidence](R002-evidence.json). One attempted Kconfig path (components/esp_app_format/Kconfig) returned 404 and was not used. Host experiment receipts are actual local GCC results, not GitHub CI logs. [Original reproduction script](R002-host-repro.py) and [machine-readable receipts](R002-evidence.json) are research artifacts only. No third-party implementation code, vendor assets, credentials, actual crash records or reference calibration tables transferred. No firmware built, flashed, emulated or physically operated. No measured product resource gain or acceptance claimed. A98-004 host demonstration complete / target reproducibility open; A98-005 static configuration review complete / crash-path testing open; A98-007 compound model complete / actual concurrent and physical evidence open. A98-001 remains excluded.
