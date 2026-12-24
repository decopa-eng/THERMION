# THERMION — Agent 98 R023 | Mixed-language ABI and linker acceptance boundaries

**Date:** 2026-12-24  
**Baseline:** [3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be](https://github.com/decopa-eng/THERMION/tree/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be)  
**Status:** ACTUAL HOST COMPILE/ET_REL LINK EXPERIMENT COMPLETE / OFFICIAL SDK RUN COMPLETED / PRODUCT ACCEPTANCE OPEN

## 1. Distinct research question

R022 addressed binary data layout. R023 asks whether a successful C/C++ symbol resolution can detect inconsistent ABI-affecting options on separately compiled translation units. The fixtures are original, invented and unrelated to any vendor record. No private schema, device operation or product implementation.

## 2. Actual C23 and C++23 host compilation

The exact [bilingual source](R023-cross-language.h) was copied locally as probe.c and probe.cpp. GCC/g++ 14.2.0 (Debian), x86_64, GNU C23/C++23, -Os, freestanding, separate function/data sections. Three option modes per language: baseline, -fshort-enums and -fpack-struct=1. Six actual compilations, six ET_REL header checks, twelve section extractions and thirty member-value checks passed. Exact source hash and object hashes are retained. The same language-paired mode has identical sampled layout and static bytes in this fixture.

| Mode | Size B | Alignment B | Enum B | Valid offset | Stamp offset | Count offset |
|---|---:|---:|---:|---:|---:|---:|
| base | 32 | 8 | 4 | 8 | 16 | 24 |
| short_enum | 24 | 8 | 1 | 2 | 8 | 16 |
| packed | 18 | 1 | 4 | 5 | 6 | 14 |

Ordinary host accessors each retain two instructions (five bytes), but operate at mode-dependent offsets. This does not establish equivalent target access cost.

## 3. Actual separate-translation-unit linkage witness

The [C++ caller](R023-caller.cpp) declares two C-linkage functions read_stamp and read_valid and passes a correctly declared object in its own translation unit. Three actual caller compilations under the same three modes were performed. The caller's extracted sample bytes match each corresponding C++ fixture. Before linking, each caller has precisely the two expected undefined function names. Three C provider objects from section 2 were used with all three caller modes, forming nine explicit GNU ld 2.44 relocatable links.

All nine links succeeded and every result passed ET_REL/no-program-header checks. Every result had an empty nm -u output. No resulting object was executed.

| Caller mode | Provider mode | Stamp observation | Valid observation |
|---|---|---|---|
| base | base | matches_sample | matches_sample |
| base | short_enum | different_raw_value | different_raw_value |
| base | packed | different_raw_value | different_raw_value |
| short_enum | base | different_raw_value | different_raw_value |
| short_enum | short_enum | matches_sample | matches_sample |
| short_enum | packed | different_raw_value | different_raw_value |
| packed | base | outside_object | different_raw_value |
| packed | short_enum | different_raw_value | different_raw_value |
| packed | packed | matches_sample | matches_sample |

The last two columns are **static raw byte/range classifications**, not runtime observations. Provider access offsets were obtained from its actual compiled layout and disassembly. The raw field is examined only when its expected width lies within the caller's sampled object. No incompatible pointer dereference or invalid bool/enum read is executed. In the packed-caller/base-provider case, the expected eight-byte load at offset 16 exceeds the eighteen-byte object boundary by six bytes. No assertion that actual memory corruption occurred.

Three matching-mode links yield the intended sampled values; all six mixed-mode links accept the external symbol names despite at least one incompatible raw field. This is concrete evidence that C linkage and a successful linker return do not establish agreement on object layout. No inference of general linker behavior with LTO, different ABI metadata, diagnostics, or final SDK links.

### Reproduction

Copy the bilingual source to probe.c and probe.cpp. For each mode separately compile with gcc -std=gnu23 or g++ -std=gnu++23 and -Os -ffreestanding -ffunction-sections -fdata-sections, appending no extra flag, -fshort-enums, or -fpack-struct=1, respectively. Use -c only. Extract .research.layout and .research.sample via llvm-objcopy --dump-section and parse nine little-endian uint32 descriptors. Compile R023-caller.cpp under each C++ mode, extract .research.caller and compare bytes; link caller and each C provider with ld -r. Inspect readelf -h, nm -u and llvm-objdump -dr. Never execute mixed-mode links. The measured receipt preserves all exact object and link SHA256 values; binaries remain temporary.

## 4. Official SDK experiment

[Workflow](https://github.com/decopa-eng/THERMION/blob/0030461303b891dcbc5f292661d68d96384d7a42/.github/workflows/agent98-r023-cross-language-abi.yml), [run 51513668150 / job 159200831298](https://github.com/decopa-eng/THERMION/actions/runs/51513668150/job/159200831298). Owner-authorized standard free Ubuntu runner; pinned SDK6.1.1 container and Picolibc, generated separate GNU C23/C++23 commands. Six planned compile-only objects, descriptor and initializer extraction, thirty planned field checks, symbol and disassembly receipts. No component archive or application link, no target execution. Observed status completed, conclusion success. This snapshot is not a completed official measurement.

## 5. Independent evidence objectives

- Check C/C++ interface ABI at both producer and consumer, including actual per-TU compiler flags and configuration. Linkage names, matching headers and successful symbol resolution alone are insufficient.
- Keep native ABI, serialized format and semantic validity distinct. Verify widths, alignment, offsets and independently defined versioned interfaces; no specific product layout selected.
- Verify any future mixed-language adapter with independently qualified target compiler and runtime evidence; do not exercise incompatible pointers on hardware. No product flags or ABI policy altered.
- Actual final SDK link, physical safety, runtime timing and clean-room implementation acceptance remain open.

[Measured and launch evidence](R023-evidence.json). No OEM decompilation, firmware, deployment, standards survey or physical gate closure. Independent Clean-Room Firmware remains mandatory.
