# Expansion 02 — recovery, executable overlap and field-report regression

Date 2026-12-24. Read-only investigation of official BIGTREETECH resources. No firmware distributed, no target execution, no other implementation used. Primary physical safety gates unchanged.

## Recovery images
[Measured recovery evidence](expansion-02-recovery.json). Two merged files, 3,176,800 bytes combined, scanned at 4096-byte alignment. Each contains XOR-valid bootloader and application, partition entry sequence at 0x8000, application at file offset 0x10000. Each table declares two 4.5 MiB slots, 20 KiB NVS, 8 KiB OTA metadata, 64 KiB coredump, 6.875 MiB file storage; Bamboo Feeder subtype 0x82, Sense Pro subtype 0x83. File offsets and declared partitions do not establish physical mapping or device rollback behavior. Partition MD5, bootloader embedded digest, secure boot, OTA state and physical recovery not verified.

Bamboo Feeder's 1,587,728-byte embedded app equals the entire previously inventoried standalone file. Sense Pro's 1,458,000-byte embedded app equals the validated image prefix of standalone 01.00.00.00, excluding its unexplained 5,840-byte trailer. Recovery package ends at app end; 01.01.00.03 does not match. No claim about purpose/authenticity of trailer; do not strip or deploy. Neither recovery file adds a unique application to the 57-image count.

## Exact multi-reference executable overlap
[Evidence](expansion-02-code-overlap.json). All hash candidate positions retained and exact bytes verified, avoiding missed collisions in prior single-candidate algorithm. 13,855 eligible sampled 64-byte Breath 1.0.5 executable flash blocks, 5 auxiliary images. Includes SDK and app code; not a function boundary analysis or attribution. No vendor code stored.

| Metric | Blocks | Percent |
|---|---:|---:|
| Any of five references | 5548 | 40.04% |
| None of five | 8307 | 59.96% |
| All five | 791 | 5.71% |
| Any same SDK reference | 5543 | 40.01% |
| All three same SDK references | 4551 | 32.85% |
| Same SDK only | 4197 | 30.29% |
| Other SDK only | 5 | 0.04% |

RGB 5526 (one more than old collision-limited count), Lux 4564, Jetpack 4570 (one more), Lungs 1285, Alarm 866. RGB alone matches 956 sampled blocks not found in the other four. The unmatched 8307 blocks are a prioritization corpus, not proof of unique application logic or code ownership. Exact match count is not a security or quality score.

## Field reports
[Issue evidence](expansion-02-issues.json). 13 selected issue bodies and six selected comment threads reviewed. These are external reports, not independent reproduction. Notably #31 specifies 1536-byte working and 1792-byte failing JSON with equivalent semantics; exact limit untested. #32 later reports AP reconnection worked. #39 reply says rollback procedure available through support; no procedure or binary obtained. #8 reply states firmware source not planned for publication due to temperature safety. No assumption that a closed issue equals resolved root cause.

[Independent synthetic fixtures](fixtures/moonraker-response-lengths.json) generated and checked in connector JS: 12 ASCII JSON documents with identical parsed values and exact lengths 316–8192 bytes. All temperatures are idle simulation values with no heat request. Fragment lengths sum to the document length, but no WebSocket network test, firmware execution or device control occurred. Proposed acceptance: valid within declared bound accepted independent of JSON whitespace/fragmentation; oversize rejects atomically with explicit diagnostic; stale telemetry must not persist as valid or authorize heat. Actual size limits to be set by independent resource measurements.

## Release-only files
Six application/ZIP release assets remain metadata-only. Direct binary transfer through connector unsupported; a direct public HTTPS download probe in local runtime returned DNS resolution failure (curl exit 6). Three PandaKnomi tag trees (V1.0.5, V1.1.0, V1.1.5) and PandaKnomi3D 01.00.00.02 tag tree contain prior archive application blobs, not corresponding release-only app/ZIP. PandaTouch slash-containing tag tree queries rejected by connector; not proof assets absent. Recovery ZIP/RAR and release bytes remain open. No attempt to use another project's dumps or bypass access controls.

## Status
57 distinct application images unchanged; two recovery containers and four component image observations additional, not new apps. Full organization audit, release assets, complete primary CFG, physical thermal safety and recovery remain open. All new evidence indexed; no hardware changes.
