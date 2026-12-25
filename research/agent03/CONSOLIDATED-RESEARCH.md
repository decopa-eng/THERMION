# Agent 03 — BIQU factory firmware development intelligence

> **Main integration overlay — 2026-12-25.** The owner explicitly authorized transfer of all Agent 03 findings into main. The entire completed branch record below is preserved verbatim from [pinned source](https://github.com/decopa-eng/THERMION/blob/df012677d85f197abd1a390b8fa25b73a2169388/research/agent03/CONSOLIDATED-RESEARCH.md), Git blob `56da5e0c06d11e9057fd4f4a177b4bc76ae1028f`. Historical branch-only/no-merge statements describe the earlier work; this owner decision authorizes copying the research document and navigation, not merging unrelated development history. This supplement is classified as post-snapshot analyst research, not product acceptance or an independently approved implementation handoff. Its historical master references identify the prior catalogue blob, not the current navigation edition. All 26 desk criteria remain distinct from physical, product and measured optimization acceptance.


2026-12-25 | Revision 02 | Source-exposed analyst / same-agent review | Historical research input: 974acf7e145460b56a8538d341a7772c6bf34eaf | Observed main/branch common ancestor: 264dcc4a2b449b40d1bf93bf23f4a9e1f4db4a7e

**Current status:** bounded desk research complete, 26/26 acceptance criteria (100%); see A03-E022. This is not exhaustive firmware semantics, independent staffing, implementation acceptance, measured product performance or physical acceptance. The 21 prior checkpoint sections are retained as historical evidence; use E022's reconciliation and current disposition, not their historical progress percentages or superseded qualifications. No main merge. Original development under THM-POL-001 remains separate.

**Navigation:** E001–008 package, identity, region/boot/storage evidence; E009–012 control, tasks, sensing, persistence; E013–015 network/UI/TLS; E016–018 flash/RAM/CPU; E019 safety/timing/module crosswalk; E020 binary coverage/hardware/function inventory; E021 protocol, defensive security and alternatives; E022 final evidence synthesis, actionable priorities, regression and residual register.

This is a scoped evidence supplement to [research master Rev10](../CONSOLIDATED-RESEARCH.md), not admitted implementation input or product acceptance. THM-POL-001 applies. The owner assigned Agent 03 the 35-section factory package research directive; fan malfunction is resolved per owner and excluded, as are flasher development, recovery and factory programming reproduction. Normal actuator behavior, safety, storage, and resource architecture remain in scope. No private vendor artifacts are published. No hardware was accessed or actuated.

## A03-E001 — Intake and relevance classification (verified)
Local original archive SHA-256: e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f; 28,984,627 bytes. Outer archive: five files (three instruction images, one instruction DOCX and one factory ZIP). Inner archive: 33 non-directory entries, 26 unique SHA-256 identities. Fourteen binary entries resolve to seven distinct binary identities: one application, three bootloader identities, one partition table, one NVS image, one OTA metadata image. Remaining entries: three configuration files (architecture metadata only), 14 logs (metadata only; identifiers excluded), one release note (metadata only), one executable (excluded beyond relevant metadata). Instruction images and document excluded except potential architecture metadata. Outer/inner ZIP and DOCX container CRC checks passed. Original archive untouched. No executables run. This is artifact-level classification, not exhaustive document or log content analysis.

## A03-E002 — Image structure (verified)
Four distinct ESP images (application and three bootloaders) independently parsed with Python struct, XOR checksum starting at 0xEF and appended SHA-256 validation. All four checksum, digest and complete-length checks passed. These are integrity checks, not authentication or runtime proof. Application: 1,318,176 bytes, six segments, chip ID 5, entry 0x40380438. ESP application descriptor reports project panda_breath, version string 1, build timestamp Feb 25 2026 15:46:18, SDK v5.1.4-dirty. Filename date is not build date. Segment payload sizes: 370,848; 11,180; 11,164; 880,272; 44,592; 4 bytes respectively. These are serialized segment sizes, not total runtime RAM or measured CPU consumption. Bootloader identities differ despite identical lengths (21,648) and three segment layouts (6268, 2868, 12428 bytes). Generic and other-product temporary bootloader copies are identical; no applicability to Panda Breath inferred.

## A03-E003 — Storage constraints (verified static)
Partition table has six entries, validated MD5 record and erased padding; entries ordered and nonoverlapping, final boundary 0x400000. Two equal OTA application slots of 0x1e0000 bytes each; reference application occupies 1,318,176 bytes with 647,904 bytes nominal slot remainder. NVS 20,480 bytes and OTA metadata 8,192 bytes are entirely 0xFF. This is evidence of erased supplied images, not of a running unit's settings or reset behavior. No private NVS schema or credentials published. Other regions include SPIFFS and coredump. No physical flash capacity or rollback behavior inferred solely from the image layout.

## Development implications / crosswalk
- thm_update, thm_storage, thm_config: validate independently selected slot sizing, partition boundaries, erased/corrupt storage startup behavior, version migration and power-loss semantics. Reference layout is not an approved THERMION partition layout.
- thm_app and optimization work: reference build descriptor is an older dirty SDK baseline; do not substitute it for the selected SDK. Separate image-size evidence from link-map, static RAM, dynamic stack/heap, CPU and RF measurements.
- No GPIO, control algorithm, fault behavior, protocol or performance conclusions admitted from this intake. Preserve all physical P0 gates, original implementation provenance, private state and exclusive output authority.

## Reproduction and review
Python standard library zipfile.testzip, hashlib.sha256/md5, struct.unpack_from and XOR segment checksum. Recursively inspect ZIP members without executing or extracting paths; group non-directory artifacts by SHA-256. For ESP image start at byte 24, parse each little-endian address/length header and payload, align checksum end to 16-byte boundary and validate appended SHA-256. For partition entries parse 32-byte records and verify MD5 over entries; check ordered intervals and erased padding. Check all bytes for 0xFF in provided NVS and OTA images. No CI or target execution was performed. Same-agent review identified that identical size/layout does not imply identical bootloader and erased images cannot establish runtime defaults.

## Progress and continuation
Owner directive section 33 has 26 acceptance criteria; conservative equal-weight binary closure metric: criterion 1 (artifact relevance classification) closed, criteria 2–26 open. Total 1/26 = 3.85%, separate from project-wide progress and physical acceptance. Current topic artifact classification 33/33 inner and 5/5 outer files classified = 100%; deeper metadata/content research remains open. Next: verify toolchain and segment mapping against official SDK contracts, compare existing Agent 00 evidence and investigate application function/constant cross-references using available tools; document coverage, avoid repeating previous analyses. No background execution. Integrate this scoped supplement into master after cross-source reconciliation; existing master and active development state untouched to avoid concurrent edits.


## A03-E004 — Bootloader variant semantic delta and cross-source reconciliation (verified static)

Re-read the original archive and verified unchanged SHA-256; repeated both ZIP CRC checks and all four ESP checksum/digest validations. Exact pairwise comparison of the three unique bootloader identities establishes that all bytes outside the compile-time text, image checksum and appended digest are identical. The executable-address segments are identical. Current vs older: 5 text bytes and 1 checksum byte differ; current vs generic/RGB: 9 text bytes and 1 checksum byte differ; older vs generic/RGB: 8 text bytes and 1 checksum byte differ. All text differences occur within file offsets 0x1640–0x1653; checksum at 0x546f. Current filename dated Nov 28 contains compile-time text Nov 17 2025 13:24:24; older filename dated Nov 17 contains Nov 15 2025 11:58:04; generic/RGB contains Jul 14 2025 17:41:07. Times have no verified timezone. This resolves the semantic variant difference: these supplied envelopes differ in build timestamp metadata and dependent integrity fields, not executable bytes. It does not prove cross-product board compatibility, actual device boot state or source identity. No vendor code or assets reproduced.

Application descriptor and byte totals independently corroborate the existing master Rev10 historical OEM resource table (V1.0.3 candidate: 1,318,176 file bytes, 1,251,120 mapped flash bytes, 66,936 file-backed internal RAM bytes, 4 other bytes, 116 overhead). Exact release identity remains unresolved until matching a pinned release digest; do not infer version solely by size. Application SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. Resource classification uses segment address ranges; no dynamic RAM, CPU, RF or savings measurements. The six partition entries and their exact offsets/sizes match master Rev10 I.8 Stage 143; partition SHA-256 44a9e7571711282ceae73a5210ca53483080bab41e0229ad3b0c467e93254a92. New manufacturer-package corroboration replaces no historical evidence and is not a physical readback. Application slot utilization 67.0459%, nominal remainder 647904 B. No factory subtype entry; both supplied NVS and OTA images erased. Do not generalize this layout to 4.x.

Independent THERMION implications: distinguish content hashes from semantic executable deltas in release provenance; track build timestamps separately; require complete candidate image and appropriate layout validation. Existing AC15 / WF-14 / WF-16 / WF-20 and WF-09 storage obligations remain applicable, with no new physical admission or copied boot implementation. SDK version and static segment baseline support WF-15/WF-19 comparison, not a measured optimization gain.

Same-agent recheck: compare every pair of same-length bootloaders byte-by-byte before appended digest, parse segment bounds, confirm all remaining differences occur only inside the compile-time log text and checksum. No RISC-V objdump found on PATH; alternative analysis tools not yet evaluated. No CI/target run.

Progress: current topic, pairwise bootloader semantic delta, 3/3 comparisons resolved (100%). Overall criterion 1 remains closed; criterion 9 partially evidenced (static constraints established, boot/rollback lifecycle semantics remain open). Conservative 1/26 = 3.85% total; no inflated completion from partial evidence. Next: match the application against a pinned release digest and recover relevant hardware and safety cross-references using local static tooling or verified prior evidence. No physical operation or public vendor artifact upload.


## A03-E005 — Dedicated research branch and tool availability checkpoint

Owner directive (2026-12-25): isolate Agent 03 research on a separate branch. Active branch: `research/agent03-biqu`, created from main and retaining the previously published Agent 03 evidence. Historical main commits remain intact; do not rewrite main, merge this branch, or modify other agents' work without owner authorization. All subsequent Agent 03 research writes target this branch explicitly.

Local recheck: original archive SHA-256 and application SHA-256 match A03-E001/E004; both outer and nested ZIP CRC checks passed. LLVM objdump is available locally and its registered targets include riscv32 and riscv64; this resolves the prior tool-discovery gap, not yet instruction or function coverage. GNU RISC-V objdump and Capstone were not found in the current environment. Next: create a private temporary ELF view of executable segments for RISC-V analysis, validate addresses and decoding against image bytes, and compare the exact application digest to pinned prior research before repeating analyses. No vendor artifact upload or physical operation. No research acceptance criterion newly closed by branch creation; total remains 1/26 (3.85%). 


## A03-E006 — Byte-verified RISC-V linear decoding and segment-boundary correction

2026-12-25 | Source-exposed analyst, same-agent recheck | Active branch research/agent03-biqu. Input research blob 44ff9027385b37d8ebcf4283cbb50be5a9f0c096. Owner permits a separate standard free hosted CI workflow if useful; no private BIQU artifact may be uploaded. Local analysis sufficient for this checkpoint; no runner created.

### Method and findings

Rechecked original archive SHA-256, both ZIP CRC tests and exact application SHA-256 against E001/E004. Constructed a private analysis-only ELF32 little-endian RISC-V section view from the ESP segment payloads using Python struct. No program headers; not a loadable firmware image. Verified each section address, length and copied bytes against the original segments before analysis. LLVM objdump 17.0.0, `-d -z --mattr=+m,+c,+zicsr,+zifencei`. Initial run treating two contiguous internal executable segments as separate sections produced three unknown records spanning six bytes. Rechecking addresses revealed a valid 32-bit instruction straddling the segment boundary at 0x40382b9c. Joined the two contiguous virtual-address ranges without altering payload bytes; retained the original image segment metadata separately. Re-ran with zero-disassembly enabled, independently parsed every printed raw encoding, compared its little-endian bytes to the original image at the corresponding virtual address, and counted coverage, overlaps and unknown records.

| Virtual region | File-backed bytes | Linear decode records | 16-bit records | Byte coverage | Mismatches | Overlap bytes | Unknown records |
|---|---:|---:|---:|---:|---:|---:|---:|
| Internal executable contiguous range | 55756 | 20177 | 12476 | 55756 | 0 | 0 | 0 |
| Mapped executable range | 880272 | 310257 | 180378 | 880272 | 0 | 0 | 0 |
| Total | 936028 | 330434 | 192854 | 936028 | 0 | 0 | 0 |

Entry address 0x40380438 is present at a decoded record boundary. Initial omitted-zero and split-boundary artifacts were corrected. 100% byte-accounting and successful linear decoding do not establish that all these bytes are actual reachable instructions; embedded tables, padding, indirect targets, alignment and function boundaries require separate analysis. No execution, symbol recovery, reconstructed implementation or control-flow completeness claimed.

### Region disposition

All six application segments enumerated: mapped read-only region 370848 B (descriptor verified; data classification pending), internal initialized data 11180 B (semantic classification pending), two contiguous internal executable payloads 11164 and 44592 B (linear decode verified; semantic classification pending), mapped executable payload 880272 B (linear decode verified; semantic classification pending), other 4 B (semantic classification pending). Three distinct bootloader images have envelope and timestamp-only variant reconciliation; full behavioral analysis still open. Partition table and erased storage payloads already classified. Private temporary ELF views and disassembly not published.

### THERMION implications

Use virtual address continuity, not serialized segment boundaries, for static analysis. Preserve the original byte accounting separately from executable-region interpretation. Future analysis must distinguish verified instructions from candidate code and data; this is a tool-validation step, not a new hardware or safety claim. Existing independent implementation, resource, exclusive output authority and physical gates unchanged. No target, CI, flasher, repair or actuator work.

Exact digest searched in GitHub default-branch code search, no matching result; size search also returned no results. Search absence does not establish a release mismatch or prove that earlier agents lack an identical binary. Next: inspect pinned Agent 00 artifact provenance directly, then use verified local decode and data cross-references to identify novel hardware/peripheral and safety evidence. Preserve current branch isolation.

Progress: executable-region linear decoding and byte-accounting subtopic 936028/936028 = 100%. Overall 1/26 = 3.85%; criteria 2 and 3 remain open pending semantic and data-region coverage, criterion 9 remains partial. No new acceptance criterion closed. No inflated metric from instruction count.


## A03-E007 — Exact application identity and bounded web-resource compression experiment

2026-12-25 | Source-exposed analyst; same-agent recheck | Branch research/agent03-biqu | Input research blob bd3e6fba25a14ae6fbcf93a76785f599ab2fc234.

### Exact identity (VERIFIED, resolves E004/E006 uncertainty)

Reopened the owner-supplied ZIP locally; outer SHA-256 remains e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f. Both ZIP CRC tests passed. Both application occurrences have SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. Directly fetched [Agent 00 pinned manifest](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/manifest.json), blob d0927bd5ed78df922bf1bbc8a67e9d0d3d7ff713. It records exactly that digest for release 1.0.3, size 1318176, matching entry, SDK tag and all six segment lengths. Manifest upstream release Git blob: 7ecca878477126bdd4df0bdb240928211c3ef189. Thus factory application is digest-identical to the previously catalogued 1.0.3 application, despite its March 18 filename and generic embedded version field. This supersedes the identity uncertainty in E004/E006. No new application version established; no inference that packaged bootloader/storage variants are also identical to earlier releases. This corroboration relies on a pinned historical manifest, not a newly downloaded public release binary or independent review.

Reuse existing exact-image observations by reference; do not repeat 1.0.3 investigations solely because the artifact arrived via a new source. Prior candidate functions, hardware hypotheses and runtime limitations retain their original evidence classifications. Further local investigation should target material gaps and distinguish additional package-specific evidence.

### A bounded new optimization experiment (VERIFIED host-side)

Re-extracted the single mapped read-only HTML span using case-insensitive opening doctype and closing HTML markers; both unique in the region. Span 194404 bytes, strict UTF-8 decode successful. Exactly agrees with pinned manifest html_bytes. It represents 52.4215% of mapped read-only payload, 14.7480% of total serialized image; these are accounting fractions, not runtime memory or a complete UI inventory. No gzip magic candidates in that region; absence of this signature does not exclude other compression formats or resources elsewhere. Marker span excludes trailing bytes and is not proof of the precise HTTP response length.

Used local Python gzip.compress with mtime=0, zlib runtime 1.3.1; ran each level twice and verified deterministic identical output and lossless decompression to exact extracted bytes.

| gzip level | Compressed bytes | Removed bytes within isolated span | Span reduction | Removed bytes / original full image |
|---:|---:|---:|---:|---:|
| 1 | 47853 | 146551 | 75.3848% | 11.1177% |
| 3 | 44279 | 150125 | 77.2232% | 11.3888% |
| 6 | 40146 | 154258 | 79.3492% | 11.7024% |
| 9 | 39598 | 154806 | 79.6311% | 11.7440% |

All eight generated outputs remained local; neither vendor HTML nor compressed assets published. Level 9 improves over level 6 by only 548 bytes in this workload. This is a measured isolated data compression result, not an actual full-image reduction, THERMION asset estimate, HTTP performance measurement or approved compression setting. No vendor asset reuse permitted. Cross-reference [historical resource inventory](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/task-resource-inventory.md) blob aeb0b6c106675f2bbe6cb0fd060676ab06d9ed44: earlier 1.0.4→1.0.5 comparison concerns different inputs and only correlates compression and full-image delta; do not combine percentages.

### Independent development obligations

Route AC/UI and resource implications to thm_web_ui, thm_http, WF-12/15/19. Evaluate precompressed independently authored THERMION assets with reproducible host compression, correct content negotiation, encoding and caching metadata, bounded streaming without on-device decompression of whole assets, and a bounded unsupported-encoding response/fallback policy. Compare full candidate links with the same original content and selected providers, account for fallback duplication and transport overhead, measure runtime peak heap/stack and latency under concurrent sessions and verify safety-deadline isolation. Existing master Rev10 optimization and UI research remains authoritative; this is supplemental empirical evidence, not a new module or product admission.

### Disposition and continuation

Two bounded checks complete: exact application identity and four-level compression roundtrip/determinism (4/4 levels). No new full section-33 acceptance closure; total remains 1/26 = 3.85%. Remaining work: reconcile the exact-image prior evidence across acceptance domains before choosing material semantic gaps; inspect package-only boot/partition provenance and previously unresolved hardware/safety interfaces. No CI runner necessary, no physical actions. Main untouched. 


## A03-E008 — Boot/image admission and partition lifecycle constraint reconciliation

2026-12-25 | Source-exposed analyst / same-agent review | Branch research/agent03-biqu | Input research blob 3fdbdb7852642ee796cd5f7cd66d05170ee0be74.

### Reproducible static checks (VERIFIED)

Reopened the local owner-supplied package, confirmed SHA-256 e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f and both ZIP CRC checks. Grouped all ESP image occurrences by SHA-256 and independently parsed each of the four unique images: segment bounds, XOR checksum, 16-byte alignment, appended SHA-256 and exact end-of-file. All four passed, with zero bytes following the simple SHA-256 digest. Each has identical header compatibility fields: chip ID 5 (ESP32-C3), flash mode code 2 (DIO), speed nibble 15 (divide-by-one encoding), size nibble 2 (4 MiB), legacy revision byte 3, full minimum revision 3 (0.3), full maximum revision 199 (1.99), hash-present flag 1. These are serialized declarations, not measured silicon revision, flash capacity or clock frequency. Application descriptor magic 0xABCD5432 and secure_version 0; no signature tail in the supplied image. Neither digest presence nor secure_version establishes eFuse state, secure boot, encryption or anti-rollback enforcement.

Partition table: all six entries have the expected magic; sector-aligned offsets and lengths, 64 KiB aligned application offsets, ordered nonoverlapping intervals, correct MD5 record and erased padding. Final boundary exactly 4 MiB; two 1,966,080-byte OTA slots, no factory application partition, two-sector OTA metadata. Application consumes 67.0458984375% of one slot. All checks concern supplied images only.

### Lifecycle contract (CORROBORATED / conditional)

Authoritative comparison: [ESP-IDF v5.1.4 C3 image format](https://docs.espressif.com/projects/esp-idf/en/v5.1.4/esp32c3/api-reference/system/app_image_format.html), [v5.1.4 C3 OTA](https://docs.espressif.com/projects/esp-idf/en/v5.1.4/esp32c3/api-reference/system/ota.html), [target SDK 6.1.1 C3 OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/ota.html) (retrieved 2026-12-25; stable page reported 6.1.1). Both OTA contracts describe erased metadata selecting a factory app if present, otherwise the first available OTA slot. The supplied bootloader contains diagnostic text consistent with selecting OTA 0 in the absence of a factory app, considering alternate partitions when metadata is invalid, checking partition integrity and rejecting oversized/invalid images. These strings corroborate candidate behavior but do not prove reachable branches or successful fallback. Given erased supplied metadata and no factory subtype, OTA 0 is the documented SDK default *if valid and the implementation follows the documented contract*. Actual slot selection, rollback configuration, power-loss resilience and physical security state remain unverified; do not infer any from the package. The dirty OEM SDK tag prevents exact upstream equivalence.

### Original THERMION engineering obligations

Use the existing AC15/WF-14/WF-16/WF-20 and storage/configuration routes, not a new architecture or OEM flashing workflow. Candidate admission must independently check chip/revision, selected flash and partition geometry, complete image including signature/alignment overhead, authenticated update policy and bootloader compatibility. Distinguish selected slot, running slot, and verified usable fallback. Treat first boot confirmation, absent fallback, damaged metadata, interrupted update and configuration migration as distinct scenarios. Reject update admission when active image, hardware profile or trust policy is unqualified; keep outputs inhibited during boot and update qualification, and retain existing safe re-arm rules. Require actual target evidence before product acceptance; no copied code, vendor constants as unqualified hardware defaults, physical write or actuator activity.

Same-agent review: distinguish full revision field from legacy byte, clock divider from actual frequency, plain SHA-256 from secure signature and partition boundary from physical capacity. Raw source header fetch was unavailable via web; the versioned public API docs were retrieved successfully, and local esptool is absent. Python struct/hash checks used instead. No CI run needed.

### Progress and next action

Criterion 9 (relevant boot and partition *constraints* established) is now closed for bounded desk research; explicitly excludes unresolved OEM runtime rollback semantics, which remain tracked under lifecycle/verification and gap criteria. No physical/product gate closed. Criterion 1 remains closed, 24/26 criteria open: 2/26 = 7.69%. Current topic: 4/4 unique image header/integrity checks and 6/6 partition entries checked, 100% of the scoped static constraint checks. Next: use exact V1.0.3 identity to reconcile existing Agent 00 functional, hardware and safety evidence against acceptance criteria, identify genuine residual gaps before further disassembly, and continue on this branch only. Main untouched.


## A03-E009 — Exact-image thermal-control reconciliation and independent legacy timing checks

2026-12-25 | Source-exposed analyst, same-agent review | Branch research/agent03-biqu | Input research blob 4079bb70d59b182070e09538b24da2541f7b0839.

### Provenance and scope

Reopened the owner-supplied archive using Python zipfile/BytesIO. Outer and inner CRC tests returned no error. Application SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a matches E007 and the branch-pinned historical manifest (blob d0927bd5ed78df922bf1bbc8a67e9d0d3d7ff713). Reuse the historical evidence where it explicitly covers 1.0.3; do not transfer detailed 1.0.4 or 04.x-only paths by assuming version equivalence.

Directly reviewed primary catalogue blob 8862802a07540c663a5d20fc7abe680b913f794d, thermal-control-cross-version.md blob c36339586f6ff51eb6c889a54f91e4c61381e374, stage-07-thermal-timing.md blob 3cf200b996d8ab100649dd1291606389dd942314, stage-09-delay-refinement.md blob e585794e42fced1c11eac499d7f7c18670079674, sensor-status-freshness.md blob 23329cfcdd076f0a13923b2d10e01c1d0e5fc913, thermal-fault-routing.md blob adcfd935556bce3f10a9dc4668c4d0e615e8e3ff, sensor-publication-coherency.md blob 3fa4b19057c7ee01e8a9d78af512b93ed13d064a, and hardware-protection-partition-boundary.md blob bb60acdf16037c19320d1a74281d0be5d0c2336e. These are existing research, not eight newly independent findings. The last three detailed paths primarily concern 04.x or physical evidence; retain their original scope.

### Actual local static verification

Constructed temporary ELF32 RISC-V analysis sections for the two contiguous executable ranges using the verified image segment bytes. Used llvm-objdump with RV32 compressed/M/CSR/ifence decoding and independent Python bit-field extraction directly from the application bytes. No executable or disassembly published; temporary ELF removed automatically.

| Check | Observed outcome | Evidence boundary |
|---|---|---|
| Delay routine self-name | Expected null-terminated routine name present at the historical data reference; LLVM shows address construction in selected routine | Corroborates SDK function identification, not all call sites |
| Acquisition delay candidate | Explicit 500 argument and AUIPC/JALR sequence resolve to the identified delay routine | Ticks, not measured period |
| Control delay candidate | Newly inspected explicit 500 argument immediately precedes the previously reported control call candidate; independently resolved same target | Extends prior Stage 09 candidate, not proof every loop follows it |
| First supervision literal | Reconstructed 11999 via compressed LUI and signed ADDI; following unsigned comparison observed | Numeric operand, not an accepted time limit or complete elapsed path |
| Second supervision literal | Reconstructed 59999 via compressed LUI and signed ADDI; following unsigned comparison observed | Conditional local path, not a measured deadline |
| Regulation literal | Recovered 104 and unsigned conditional branch | No unconditional thermal limit or approved setpoint |
| Additional comparison literal | Recovered 79 and unsigned branch | No qualified physical meaning inferred |
| First logical request clear | Zero-byte store to the previously identified request location in the selected supervision fallthrough | Logical clear, not physical output state |
| Second logical request clear | Adjacent zero-byte store to the other historical request location | Same limitation; no all-path dominance or persistent latch established |

Nine selected verification groups checked. Corrected a provisional decoder assumption during review: looking four bytes before each large ADDI crossed an instruction boundary and produced meaningless high immediates. Looking two bytes before and decoding the actual compressed LUI, checking register agreement and sign extension, reconstructed both historical values. LLVM corroborated the following unsigned comparisons. This is a correction to the local verification method, not a discrepancy in historical firmware data. No exact vendor thresholds or timing values shall be adopted in THERMION.

### Architecture and safety reconciliation

Existing modular contract routes the control request through thm_regulation/heater/fan, coherent observation through thm_sensor, independent inhibit through thm_safety and physical write authority through thm_output_gate. The new checks strengthen the distinction between control-loop delay arguments, safety deadlines and logical request state. Use separately qualified monotonic age, explicit command/permit generation and applied-state feedback. No design change required solely from these observations. The exact-image evidence supports conditional threshold regulation and timed supervision but does not exclude other algorithms elsewhere. PID family, all-path supervision, actual sensor metrology, complete startup/shutdown and physical independent protection remain unverified. Preserve all five P0 gates. Use the Stage 57 coherent-publication and Stage 58 fault-routing findings as design-risk evidence only; their detailed 04.x control paths are not established for this 1.0.3 binary.

### Disposition and continuation

Local validation of the nine selected thermal/timing groups completed (9/9). This is not total thermal-control coverage. Criteria 1 and 9 remain closed; criterion 6 (thermal control investigation), 7 (safety requirements), 8 (real-time architecture), 19 (cross-source reconciliation) remain partial; total 2/26 = 7.69%. Next highest value: reconcile exact-version task registration, sensor publication and request ownership evidence against current requirements; avoid repeating 04.x-only analyses or inferring physical values. No hardware activity, CI execution, paid runner, proprietary upload or main write.


## A03-E010 — Exact V1.0.3 startup task topology and conditional RAM accounting

2026-12-25 | Source-exposed analyst; same-agent recheck | Input research blob 424ccc48f40ccc06a0f01d3fdede12aa8a980c78 | Dedicated branch only.

### Evidence and method

Reopened the original mounted archive; both ZIP CRC checks passed and application SHA-256 matches E007. Local Python 3 struct/zipfile/hashlib; temporary ELF32 RISC-V section view; LLVM objdump with RV32 M/C/CSR/ifence. Reviewed the exact V1.0.3 startup task-registration function, its internal branch destinations and the selected task-creation callee. Independently decoded all eleven AUIPC/JALR call pairs directly from original bytes, checked opcode/register agreement and sign extension; 11/11 resolve to the same task-creation candidate. Task name pointers resolved to null-terminated mapped read-only strings; three earlier thermal/button observations agree with [stage-08-evidence.json](../stage-08-evidence.json), blob ebdd2963d62b024e6e6c2ef7e1ec0c8bf88bf9fe. Also reread the nominal scheduler-period literal and its direct call target, matching Stage 08. No physical timing proof. Prior [task-resource-inventory.md](../task-resource-inventory.md), blob aeb0b6c106675f2bbe6cb0fd060676ab06d9ed44, reports expanded task scans for 1.0.4 and 04.x; do not transfer its 22-site counts to 1.0.3.

### Startup registration window — observed requests

| Role group | Sites | Requested stack bytes | Selected priority argument(s) |
|---|---:|---:|---|
| Wi-Fi role | 1 | 3072 | 10 |
| Web role | 1 | 2048 | 5 |
| DNS role | 1 | 1536 | 4 |
| Acquisition/control/local-input roles | 3 | 8192 + 4096 + 4096 | 9 each |
| NVS role, conditional | 1 | 2048 | 24 |
| Bambu MQTT/discovery pair, conditional | 2 | 2560 + 2560 | 9, 5 |
| Moonraker WebSocket/discovery pair, alternate branch | 2 | 2560 + 2560 | 9, 8 |

All eleven static sites belong to one bounded startup region. The two printer-related pairs are mutually exclusive on the inspected local path; the optional NVS registration is conditional and rejoins the common sequence. Names indicate candidate responsibilities, not full implementation semantics or live connectivity. Three existing thermal/local-input requests total 16384 B. The six common site arguments sum to 23040 B; adding either printer pair gives 28160 B; including the optional NVS site gives 30208 B. A naïve sum of all eleven site arguments is 35328 B and overcounts the mutually exclusive pairs by 5120 B for this path. These are conditional request sums, not live simultaneous allocation, measured peak RAM, a complete startup graph, or a guaranteed lower bound. The callee consumes seven input registers; the seventh argument is not established as a qualified core-affinity setting. Selected task creation return values are not immediately branched upon in the inspected caller. This raises a startup error-propagation research question, not proof of an unhandled device failure: other paths and lower-layer behavior remain open.

### Correction and development use

Initial inspection counted sites without path sensitivity; review of the two alternate branches corrected the accounting. Independent arithmetic and 11/11 target verification complete. The task creation callee exhibits separate allocation and failure branches; exact allocator overhead, TCB layout, execution context, actual stack use and full startup error handling are not established by this checkpoint. Do not copy vendor stack sizes, priorities, task names or scheduling structure into THERMION. For WF-04/15/19 and thm_runtime, thm_platform, thm_wifi and printer provider selection, budget by admitted composition and actual lifetimes; optional mutually exclusive providers need not imply simultaneously allocated stacks. Verify explicit error handling, absence of hidden task creation, actual selected graph, stack high-water, heap fragmentation, resource exhaustion and safety-deadline isolation. Preserve full modularity; 33 logical modules do not require 33 tasks. No vendor code or raw disassembly published.

Current bounded topic: startup call-target verification 11/11 (100%). Overall remains 2/26 = 7.69% because real-time architecture and RAM optimization acceptance criteria require additional evidence. Next: classify exact-image sensor publication/request handoff and close the associated bounded desk investigations using previous evidence where valid. No runner, hardware operation, product change or main write.


## A03-E011 — V1.0.3 sensor publication, request ownership and fault boundary

2026-12-25 | Source-exposed analyst; same-agent review | Input research blob 944c82fedc080b92950e2de10b388f036c5d76b9 | Active branch only.

### Reproducible exact-image evidence

Reopened owner ZIP and nested ZIP, checked both CRCs and exact application SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. Built a private temporary ELF32 section view preserving virtual addresses; decoded selected acquisition, control, initialization, ISR and output-wrapper windows with LLVM objdump. Independently decoded original binary bit fields for eight direct JAL targets, nine byte-store operands and four unsigned-byte load operands: 21/21 verified against the selected disassembly observations. ELF deleted automatically; no vendor code, raw bytes or disassembly published.

- Two sequential acquisition calls followed by a common flag-set helper and relative delay are verified for the exact image. The helper sets a byte to one; it does not itself establish a successful, calibrated, coherent sample pair or provide a successful-sample timestamp.
- The first acquisition has a calibration gate before its five-iteration loop. The second has a preliminary read before its separate gate, then a five-iteration loop. The selected status fields are updated within the loops, while the corresponding temperature stores occur afterward. Error branches invoke a common diagnostic/error-check candidate; all downstream behavior is not established.
- The two status stores use fixed record offsets +2 and +3; temperature stores select +0 or +1 using separate reads of a role-selector word. The second selected temperature mapping is opposite the first. This is materially different from assuming the paired role-based status publication documented for 04.x. The exact interpretation of status offsets as physical roles is unqualified. No observed device fault inferred.
- A separate initialization helper writes both temperature fields to the same numeric literal and clears both status fields. Its existence is not proof that all startup paths call it, that initialized values are measured, or that zero status always implies qualified validity.
- The exact control task obtains the same shared record and reads the two status fields separately. A selected nonzero-status branch clears a separate state field and calls two helper candidates before continuing to request-policy handling. This is not proof of an unconditional fault latch or complete output-off dominance.
- The IRAM callback reads the two logical request bytes, compares each with a cached byte, conditionally calls a distinct mapped-code wrapper and reloads the request before updating its cache. Both wrappers reach the same output driver with distinct constant pin arguments, corroborating historical THM-IRQ-001. The callback's IRAM placement alone cannot establish transitive cache-disabled safety. Cache updates are logical state, not actuator feedback or proof of physical load de-energization.

### Independent abstract verification

Enumerated all 16 combinations of two binary acquisition gates and two independently observed binary selector values, using two distinct fresh generation markers and two initially stale slots. Under this deliberately limited model, two cases publish both fresh markers to distinct slots; fourteen do not. This checks the necessity of coherent generation and validity contracts, not OEM execution, an actual failure frequency, proof that selector changes occur at runtime, or status/temperature correctness. Direct recheck of the legacy image avoids incorrectly treating the 04.x model as proof of V1.0.3 behavior.

### THERMION engineering disposition

Existing thm_sensor, thm_safety, thm_runtime and thm_output_gate contracts remain appropriate. Require atomic coherent observation with independently qualified role binding, per-channel successful-sample age, explicit validity and generation; distinguish initialized values from observations, and readiness/progress from validity. Test one-channel failure, calibration skip, stale fields, role changes, reset and fault during publication. Verify actual output state independently of cached logical requests. Maintain exclusive output authority and independently qualified hardware protection. Route AC sensor/thermal/runtime requirements to WF-05/06/07/08/17/18; do not introduce duplicate requirements or use vendor constants as safety settings.

Cross-source links: [irq-persistence-evidence.json](../irq-persistence-evidence.json), blob 5bd39f96c51ffd3464f12995c69681587423d472; [adc-filter-workload.md](../adc-filter-workload.md), blob 0a9e197fc4778c9160efd5e342c28d36a6bb242c. Their scope and original limitations retained. No reproduced physical fault, complete CFG, measured latency, PID identification or P0 closure. No CI, device access, vendor artifact upload or main write.

Current bounded topic: exact-image selected sensor-to-request anchors 21/21 verified; abstract selector/gate combinations 16/16 enumerated (100% of this bounded check). Overall remains 2/26 (7.69%); thermal, hardware and safety domains still partial. Next: audit exact-image persistence schema and lifecycle against erased supplied storage and prior NVS research, then reconcile remaining domain evidence without repeating identical-image analyses.


## A03-E012 — Exact-image persistence lifecycle and erased-storage evidence

2026-12-25 | Source-exposed analyst / same-agent review | Input research blob 5b7d1f1ea155fcbba6e1840f9cd4de29602051a0 | Dedicated branch only.

### Local verification (VERIFIED static)

Reopened the supplied package; outer SHA-256 e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f; both ZIP CRC tests passed. Two occurrences each of the application, NVS and OTA data agree by digest. Both NVS occurrences contain 20,480 erased bytes (SHA-256 1f55ffcddc1fce4d4ab43d09da1f8e58730a19bf3aadd78331c3eaaa8b9b4410); both OTA occurrences contain 8,192 erased bytes (SHA-256 7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f). No stored configuration or credentials available in these artifacts.

Used local Python 3 zipfile, hashlib and struct plus LLVM objdump on the private ELF analysis view. Compared every printed raw encoding in the selected persistence window directly against its mapped original image bytes: 351/351 instruction records matched. Independently decoded JAL destinations for the selected record calls and seven wrapper call edges, and compressed branch destinations for three error exits. Reconciled with prior exact-version record inventory, not a new schema import.

| Selected local path | Record calls | Requested payload bytes |
|---|---:|---:|
| Shared marker read before branch | 1 | 4 |
| Initialization writes | 8 | 565 |
| Matching-marker restore (excluding shared read) | 7 | 561 |
| Deferred worker writes, all selected sites | 8 | 565 |

24/24 selected record calls verified. Eight distinct record categories and their aggregate lengths match historical Stage 68. A preliminary sum of the initialization window included the shared 4-byte marker read; separating it from the eight writes corrected the interpretation from 569 to 565 B. The 565 B total is a sum of selected requested payload sizes, not actual NVS occupancy or a RAM budget. Private key names, values, record layouts and raw disassembly are not reproduced here.

The selected initialization checks a marker after reading it without an immediate returned-status check; on the other branch the expected marker is written before the remaining seven record writes. The matching-marker path makes seven further reads, with only selected returned-status handling; full range, schema and cross-record validation are not established. The wrapper opens a namespace and passes a mutable length pointer for the read candidate. No explicit returned-length comparison appears in that local wrapper. The read error, set error and commit error branches skip the local close-like call after successful open, corroborated by independent compressed-branch decoding (3/3) and call-target decoding (7/7). This identifies local cleanup gaps, not a reproduced handle leak; lower-layer lifetime effects remain unknown.

The worker examines nine selected masks (six ordinary record-processing branches, one marker branch and two follow-on coordination/action branches); one ordinary branch requests two record writes. Selected dirty bits are cleared before the corresponding writes, and no immediate returned-result branch appears after those ordinary writes. The producer helper updates a word using separate load/OR/store operations. Caller synchronization, complete producer coverage, retry behavior, restart semantics and actual durability remain unverified. Do not infer polling interval solely from the integer passed to an unqualified wait helper.

### Cross-source reconciliation and bounded model

Reviewed [Stage 25](../nvs-restore-error.md) blob 7847d08912434e4e505bc47f72d936e45c88261f, [Stage 67](../nvs-schema-deferred-write.md) blob c864a6caf5c1a0e65d1688bd3c0b60c92b3fe82a, [Stage 68](../nvs-cross-version-migration.md) blob 52c8318e9ea47e933f8915773b52f517c8b62aad, [Stage 69](../nvs-migration-fault-model.md) blob 69bc915d5290bb35380917e963eb727ff1efbf21. Stage 25 cleanup findings cover selected 1.0.4 and 04.x paths; the local V1.0.3 reread establishes its own three branch observations. The public SDK per-key contract and historical directional migration tests are not exact vendor dirty-build implementation proof.

A deliberately abstract eight-write successful-prefix model enumerated nine cut boundaries (0 through 8); seven intermediate cuts have the marker committed but an incomplete destination generation. All nine checked the stated invariant. This is a small exact-version specialization of Stage 69, not nine new independent discoveries, actual power-cut testing or proof of a field failure. Existing historical model counts and CI receipts remain unchanged.

### Independent THERMION implications and disposition

For thm_storage/thm_config, WF-09/14/17/19 and existing persistence/intent obligations: require exact schema/version/length/domain validation before coherent publication; scoped handle cleanup for all success/error paths; acknowledged durable generations distinct from submitted dirty intent; bounded retry, explicit write-failure outcome and recovery; separately validated startup defaults with inhibited outputs and deliberate re-arm. Test missing, malformed, shorter and longer data, failed open/read/write/commit, interrupted initialization, concurrent updates and migration under storage exhaustion. Do not treat one marker or one successful commit as a complete multi-record transaction. No requirement to copy vendor records, constants or layout, and no new architecture mandated by this evidence. Actual write frequency, flash wear, corruption recovery, synchronization and target power-loss behavior are verification obligations, not established facts.

Criterion 10 (persistent configuration behavior investigated) is closed for the bounded desk-research scope: supplied data state, exact-image selected schema, initialization/restore/deferred lifecycle, error paths, upstream contract and historical cross-version limitations have documented dispositions. Residual runtime and product acceptance obligations remain open under criteria 21/25 and existing safety gates. Criteria 1/9/10 closed, 23/26 open: 3/26 = 11.54%. Current bounded topic: 24/24 record calls, 10/10 wrapper edges and 9/9 abstract cut boundaries, all checked (100%). No new CI run, physical operation or paid runner; main unchanged. Next: exact-image network and protocol reconciliation, prioritizing Wi-Fi resource/reconnection evidence and avoiding repeated historical static scans.


## A03-E013 — Exact-image Wi-Fi configuration and bounded optimization evaluation

2026-12-25 | Source-exposed analyst, same-agent review | Input research blob da6064db7cc1e957863d4e754a8ed7ce6f4fc4f0 | Dedicated research branch only.

### Local evidence and independent cross-check

Reopened the mounted original ZIP and its nested ZIP with Python zipfile; both CRC tests returned no error. Selected application is 1,318,176 bytes, SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a, matching E007. Parsed all six segment headers. Reviewed [Stage 34](../wifi-outbox-resource.md), blob be4bdcf5d33e2c8e58291205cd6572304e7975b5, and its [structured evidence](../wifi-outbox-resource-evidence.json), blob 55fc077b714791f98d1203e67e575b8e38d5b6a8.

Created a temporary ELF32 RISC-V view of the mapped executable segment (not executable on target) and decoded the selected Wi-Fi initializer with llvm-objdump. Separately decoded C.LI, C.SWSP, ADDI, LUI, SB and JAL directly from the original bytes; propagated known register constants through the straight-line initialization window. All 23/23 expected stores matched (20 fields, two feature-capability words and structure magic); the direct call target matched 1/1. The first exploratory disassembly started inside an instruction; the independent verifier starts at the confirmed instruction boundary and raises an error for unsupported instructions. No source, raw bytes or disassembly published.

Confirmed selected requests: static RX 10, dynamic RX limit 32, static TX mode and count 16, dynamic TX count zero, management type/count 0/5, RX/TX AMPDU enabled, RX BA window 6, management short-buffer count 32, disconnected-PM flag one. Driver NVS enable field is zero in this particular configuration request; this does not disable application NVS, prove a runtime radio state, or establish effective connected power-save policy. Feature mask words are 1 and 0; no unverified feature interpretation. Call arguments are not measurements of allocation or actual throughput. These observations corroborate existing Stage 34, not a newly discovered independent firmware family.

Mapped read-only segment screening used contiguous printable ASCII spans of at least five bytes and case-insensitive substring matching. Counts: Wi-Fi 190, MQTT 25, WebSocket 49, HTTPD 33, mDNS 8, lwIP 72, DHCP 44, DNS 17, mbedTLS 29, ESP-TLS 6, Moonraker 3, NimBLE 0. Counts overlap and include diagnostics or embedded UI content; they do not establish active services, code size, authentication or protocol conformance. Zero NimBLE matches does not prove BLE absence. No endpoint, secret, or vendor UI content disclosed.

### Independent optimization comparison (desk scope)

Reconciled with [Agent 98 Wi-Fi memory/power contract](../agent98-wifi-memory-power-contracts-02.md), blob 3268465028e914e38594cffb8635999ac2d71c50, and [Agent 98 master](../AGENT98-CONSOLIDATED-RESEARCH.md), blob 5095161139e45d58aca4e2410621774665b5dda6. These preserve pinned ESP-IDF v6.1.1 public-contract evidence; no new SDK build or upstream source fetch in this checkpoint.

| Comparison profile | Nominal data-buffer reservation arithmetic | Decision boundary |
|---|---:|---|
| OEM static RX10/TX16 reference | (10+16)*1600 = 41600 B | Reference requests only, not THERMION baseline |
| RX6/TX16 with BA6 unchanged | (6+16)*1600 = 35200 B | 6400 B nominal difference; test throughput, loss and latency |
| RX10/dynamic TX | 10*1600 = 16000 B fixed RX portion | 25600 B static TX capacity removed from arithmetic, not a heap saving; dynamic frame allocation and failure risk remain |

Management buffers and allocator metadata excluded from all three rows; no combined profile assumed. Preserve finite dynamic RX ceiling, measure DMA-capable largest block and minimum free heap separately, verify actual target configuration and allocation ownership. No production buffer choice or power mode selected. Prior Agent 98 work already evaluates scan-result release, bounded reconnect/backoff, session lifecycle, DTIM/latency, security-feature retention and CPU0 contention; reuse those obligations rather than repeat SDK research.

Prioritized original THERMION experiment route: establish matched selected-provider baseline; vary static RX count separately, then TX allocation mode conditional on actual memory configuration; verify bounded scan cleanup, reconnect under AP loss and repeated failure, stale-session invalidation, offline operation and safe separation from thermal control. Measure packet loss, reconnect-time distribution, latency, peak internal/DMA heap, largest block and control deadline misses using the existing project verification framework. Never infer RF sensitivity, antenna performance, actual memory savings or deadline compliance from the reference image. No weakening of authentication or safety controls. No target, CI or hardware tests performed.

### Progress and continuation

Criterion 16 (Wi-Fi optimization opportunities evaluated) is closed for bounded desk research: exact-image selected configuration, documented alternative trade-offs and matched measurement obligations are recorded; actual target optimization and runtime verification remain open. Criteria 1/9/10/16 closed: 4/26 = 15.38%. Current bounded Wi-Fi initializer verification: 23/23 stores and 1/1 call target, all pass (100%). Criterion 11 network/protocol lifecycle remains open; next reconcile exact-image network paths with historical cross-version reports, including gaps in freshness, authentication, reconnect and ownership. No runner required, main unchanged by this checkpoint.


## A03-E014 — Exact-image printer protocol evidence and session-admission boundaries

2026-12-25 | Source-exposed analyst, same-agent review | Input research blob b642b519f8530776b3bd667616b7c968f1779c94 | Dedicated branch only.

### Actual local verification

Reopened the mounted owner package using Python zipfile/BytesIO. Outer and inner CRC tests returned no errors; the application length is 1,318,176 bytes and SHA-256 is dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a, matching E007. Parsed all six segment headers and used bounds-checked virtual-address mapping to read the selected ten-entry 32-bit little-endian pointer table from the initialized data segment. All ten pointers resolved to the expected complete NUL-terminated field names in mapped read-only data (10/10, exact order), matching [printer-telemetry-evidence.json](../printer-telemetry-evidence.json), blob 4427d440a6f83c98fa08ea5ecf14b48607b6b5e2. The observed field categories distinguish actual and target temperature, progress, state/error information and other telemetry. Do not import the proprietary internal table or assume every field is parsed, transmitted or fresh.

Scanned printable ASCII runs of at least five bytes in all six segments; filtered candidates containing JSON-RPC and the historical request ID, parsed candidates as complete JSON, and obtained exactly one matching object. It contains a Moonraker object-query method and six requested object categories: readiness, print progress, print state, extruder actual/target temperatures, bed actual/target temperatures and a macro object. All six categories and requested field shapes match [printer-telemetry-cross-version.md](../printer-telemetry-cross-version.md), blob b396f306b45991162d852bee41551d1d01f33e77. This is embedded request evidence, not a captured exchange or proof of consumption. No raw query, private endpoint, credential or vendor UI content published. Correction during review: an initial search for the slash-delimited string objects/query returned no hit; the valid embedded JSON-RPC method uses dot-delimited naming. A negative string scan alone would have produced a false protocol-absence conclusion.

### Version-bounded reconciliation

- [protocol-observations.md](../protocol-observations.md), blob 9bfd5a28adeaf5cbfd31362decfafb010cdc4689, places the selected Moonraker object-query evidence in V1.0.3–1.0.5 and HA discovery evidence in V1.0.4–1.0.5. Do not assert HA support or its absence in V1.0.3 solely from those findings.
- The detailed Bambu and Moonraker state-conversion, response dispatch and numeric-normalization paths in the telemetry report are V1.0.4 or 04.x observations, not independently traced V1.0.3 parser paths. Different provider state ordinals are not a common protocol contract; normalize by documented semantics rather than numeric coincidence.
- [auto-source-freshness.md](../auto-source-freshness.md), blob 6337be58aee9d1fc39ad8ab0e22250b8c3cb4111, distinguishes discovery, request retry, reconnect and per-field freshness; its specific timing and teardown observations are 04.x-only. [mqtt-memory-lifecycle.md](../mqtt-memory-lifecycle.md), blob 2981b145997a792ecca45929df8630c068babe2e, documents selected 04.x allocation and cleanup, not legacy allocation sizes or lifetimes. Do not project those values or behaviors onto the exact factory application.
- E010 establishes the two mutually exclusive printer startup branches in the selected V1.0.3 window. Together with E013 and the pointer/JSON evidence this supports separate provider adapters, but does not prove live interoperability, session authentication, provider teardown or transport freshness.

### Independently authored requirements-level truth table

Reviewed [MODULE-PORTS.md](../../spec/MODULE-PORTS.md), blob 0b2544ba2857e63ce10230a09aa751271ba29840: link epoch, WebSocket session retirement, advisory printer data and exclusive safety authority remain controlling. Local Python itertools.product enumerated a deliberately simple seven-boolean acceptance oracle (link, session, authentication, current epoch, complete required observation, validity, freshness). 128 combinations evaluated; 1 admitted as advisory data, 127 rejected. For each combination, evaluated both local-permit states (256 combinations); no advisory observation can grant a missing local permit. This is a truth-table consistency check of the stated proposed predicate, not implementation testing, a proof of concurrency or a newly demonstrated safety mechanism. Actual per-field ages, required-field selection, normalization, partial report handling, cancellation, stale epochs and local safety behavior require independent implementation and verification.

For thm_printer_common, selected printer providers, thm_wifi, thm_auth, thm_mqtt, thm_websocket and thm_modes: preserve distinct connection, authenticated session, observation validity and freshness state; version/epoch-tag observations, retain partial data only with explicit field provenance, reject obsolete session events and unknown or invalid values, keep external telemetry advisory. No vendor thresholds, schemas, credentials or implementation imported. No expansion of existing scope to unsupported printer providers, no physical actuation or test.

### Progress and continuation

Bounded exact-image telemetry evidence check: ten table entries and six query object categories checked (16/16, 100%). Criteria 1/9/10/16 remain closed (4/26 = 15.38%); criterion 11 is partial pending broader local HTTP/provisioning, session/security and lifecycle evidence reconciliation. No new acceptance criterion closed by the truth table. Next: inspect the relevant web/provisioning and security reports, distinguishing exact-version evidence from other release families, and route residual protocol requirements into existing verification tasks. No CI, target execution, paid infrastructure or main write.


## A03-E015 — Exact-image web resource inventory and TLS allocation boundary

2026-12-25 | Source-exposed analyst; same-agent review | Input research blob 059104eddce4f22bccacf39d8567332b5be5631a | Dedicated branch only.

### Actual local checks

Reopened owner ZIP and nested ZIP. Both CRC tests passed. Outer SHA-256 e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f; both application occurrences have SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. The mapped read-only segment contains one case-insensitive opening-doctype-to-closing-html span, 194404 B, consistent with E007. Strict UTF-8 decode succeeds. Remaining mapped read-only payload: 176444 B. No HTML, source, credential, URL, or proprietary asset reproduced.

Python HTMLParser (convert_charrefs=False), two independent runs of the same parser, identical results:

| Selected markup inventory | Count |
|---|---:|
| Script start tags | 8 |
| Script tags with src attribute | 0 |
| Style start tags | 4 |
| Link tags with href attribute | 1 |
| Input tags | 21 |
| Button tags | 26 |
| Form and iframe tags | 0 each |
| Attributes beginning with on | 35 |

Parser-reported script data byte lengths in encounter order: 1516, 1701, 1703, 1737, 2358, 4317, 2924, 120514. Style data lengths: 30374, 566, 332, 296. These are decoded markup parser data lengths, not independent resource sizes, source complexity, browser runtime allocations or compression contributions. No claim that a document is fully offline, safe or standards-conforming solely from its tag inventory; the link target and scripts' behavior are outside this check. Do not infer application features or vulnerability from attributes alone.

Rechecked generic marker counts by splitting the single HTML span from the remaining mapped read-only bytes, inserting a NUL separator to avoid accidental cross-boundary runs, then counting printable ASCII spans >=5 B containing case-insensitive substrings. WebSocket: 10 spans in HTML, 39 outside; HTTPD WebSocket marker: 0/7; authorization: 0/5; certificate: 0/9; captive: 0/1; DNS server: 0/1; DHCP: 0/44. These overlap and include diagnostics; no endpoints or handlers reconstructed. Absent cookie/CSRF markers in both sets do not establish security controls or their absence. The separate substring occurrence count of 12 WebSocket mentions within HTML is not the same metric as 10 matching printable spans. This reconciles the earlier E013 whole-segment count of 49 without interpreting all 49 as server-side code. Embedded interface evidence and server/library diagnostics are distinct from actual protocol reachability or authorization.

### Independent TLS operand reread

Reviewed [Stage 38 report](../tls-record-allocation.md), blob f28d9e8c04b9278f40ebd302b092cefb0e057ff7, and [structured evidence](../tls-record-allocation-evidence.json), blob 3280c52a5611e722e0c782192e50cd67f824f1a6. Direct bounds-checked virtual-address reads of original V1.0.3 bytes (no vendor execution) verified the six selected JAL target edges: two allocation calls, two error-cleanup calls and two normal-cleanup calls (6/6). Independently reconstructed both allocation arguments from C.LUI plus ADDI and C.LI: count one and sizes 16717 B and 4429 B (2/2). Checked both result-store offsets and source/base register agreement (2/2). Initial verification assumed ordinary 32-bit SW encoding and correctly failed on the first store. Added the RV32 compressed C.SW operand decoder, retaining standard SW support; rerun passed both offsets 96 and 156. This corrects verifier coverage, not the historical allocation evidence. All ten selected TLS groups verified.

Selected two-request sum 21146 B, not total TLS memory, not measured heap use or a production configuration. The separate error and normal cleanup targets are consistent with historical lifecycle observations but this reread does not prove their complete semantics, credential erasure, all-path cleanup, trust policy or negotiation. Historical detailed 04.x handshake-object sizes must not be attributed to V1.0.3. No need to repeat exact-image record allocation scans.

### Requirements crosswalk and disposition

Reviewed [BLE provisioning evidence](../ble-provisioning-cross-version.md), blob 1408582d287301b85b29de1ec03f6fbe55b489b1: detailed GATT/provisioning findings apply to 04.x, not the factory V1.0.3 binary. E013 generic absence screens cannot rule BLE in or out. Existing [module ports](../../spec/MODULE-PORTS.md), blob 0b2544ba2857e63ce10230a09aa751271ba29840, separate credential storage, authentication decision, trust policy, link/session generation, provisioning and application ingress. Retain these boundaries. Independent UI assets and bounded HTTP/WebSocket framing, input validation, origin/session checks where applicable, authenticated configuration admission, bounded provisioning lifecycle and retirement of stale sessions should be verified using the existing AC16/WF network/security test obligations. TLS peer identity/verification and credential lifetime must remain independent of resource optimization. For RAM budgeting, measure per-session and concurrent handshake/steady-state allocations, not just record buffers. No evidence supports removal of security features, a proprietary provisioning implementation, or a live service test.

Current bounded task: HTML inventory reproduced twice; TLS anchors 10/10 checked (100% of these selected checks). Network/protocol and security criteria 11/12 remain partial because actual V1.0.3 service registration, complete authentication/session lifecycles and protocol semantics are not established. Criteria 1/9/10/16 remain closed: 4/26 = 15.38%. Next: reconcile remaining protocol/security gaps with canonical acceptance obligations and prioritize independent flash/RAM/CPU optimization evidence; avoid repeated marker scans. No CI, target or physical operation, private artifact upload, or main write.


## A03-E016 — Flash budget reconciliation and optimization admission

2026-12-25 | Source-exposed analyst, same-agent review | Input research blob 9bb3b67069059fbcfaccf79e325360fa8f08adc7 | Dedicated branch only.

### Reproduced local evidence

Reopened the mounted owner package with Python zipfile; outer SHA-256 e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f, outer and inner CRC tests returned no errors, both application copies independently hashed to dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. Direct struct parsing of the six segment headers and payload lengths reconciles the 1,318,176 B file with 1,251,120 B mapped flash, 66,936 B file-backed internal RAM, 4 B other and 116 B image overhead. The serialized image's mapped read-only region is 370,848 B; selected HTML marker span is 194,404 B and the remainder is 176,444 B. These are disjoint accounting categories, not symbol attribution. No ELF/link map available for vendor firmware.

Reran E007's four gzip levels using Python gzip.compress(mtime=0), zlib runtime 1.3.1. Each level independently compressed twice with identical bytes and round-tripped exactly. All four compressed lengths equal E007. The supplied OTA slot is 1,966,080 B. Extended the prior calculation with an explicit fixed-other-bytes counterfactual, not a modified firmware artifact.

| Hypothetical isolated replacement | Compressed span B | Unaligned arithmetic image B | Nominal remaining slot B | Slot occupation |
|---|---:|---:|---:|---:|
| Original (no replacement) | 194404 | 1318176 | 647904 | 67.04590% |
| gzip level 1 | 47853 | 1171625 | 794455 | 59.59193% |
| gzip level 3 | 44279 | 1168051 | 798029 | 59.41015% |
| gzip level 6 | 40146 | 1163918 | 802162 | 59.19993% |
| gzip level 9 | 39598 | 1163370 | 802710 | 59.17206% |

The hypothetical image column is subtraction arithmetic only: it omits section/segment alignment changes, format and HTTP metadata, any extra decompression or transport code, fallback duplication and final link effects. Values are not valid binary sizes, deployment artifacts, THERMION savings or evidence that the slot should be resized. Level 9 gains only 548 B over level 6 for the isolated OEM span. Host-compression time was not benchmarked. No vendor asset published or reused for product development.

Screened each segment for maximal contiguous zero-byte runs with lengths >=16, >=32 and >=256. Only the initialized internal data segment contains runs >=256 (1968 aggregate bytes); mapped read-only data contains 1397 B in runs >=32, and all executable regions together contain zero runs >=32. These are nested thresholds, not additive categories. Zero-filled spans may contain required initialized data, alignment or other meaningful bytes. No claim that they can be deleted, relocated to BSS, or reduce actual RAM. This bounded negative/positive screen prevents interpreting image-wide zero-byte counts as removable padding.

### Cross-source admission and ranked experiments

Reviewed [manifest](../manifest.json) blob d0927bd5ed78df922bf1bbc8a67e9d0d3d7ff713: all six historical file sizes reconcile with their six segment lengths plus respectively 120/120/116/120/120/108 B overhead. The earlier 1.0.4 to 1.0.5 comparison measures different released images; the isolated V1.0.3 compression result must not be added to that release delta. The 04.x layout/feature set is not assumed to fit the factory package.

Reviewed [Agent 98 compiler/linker/logging/libc study](../agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md) blob d1dc51f718c61cfab12259c8ac9a0af931d2dd43, [save/restore and ISA gate study](../agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md) blob 13566307d72c3d85feca36a2897af271169ba5a5, and [architecture](../../spec/MODULAR-ARCHITECTURE.md) blob 8a5a26519978c42eb84bfb2757f87c0048445119. Their pinned SDK findings are reused by reference; no new upstream version verification in this checkpoint.

1. Compare original THERMION static UI assets with deterministic precompressed equivalents under identical features; include encoding negotiation, streaming and fallback cost. The OEM span is evidence of opportunity only.
2. Establish a matched independent release build and final map, attribute retained sections to selected providers, avoid unnecessary task/module duplication, use SDK dead-section elimination and explicit GNU C++23/Picolibc configuration. Do not infer savings from debug ELF size.
3. Evaluate size-oriented compiler profile, diagnostic string deduplication, silent assertions retaining abort behavior, log format and dynamic tag controls as separate variants. Preserve fault diagnostics and independent runtime validation.
4. Evaluate supported RISC-V save/restore libcalls only with a matched performance and stack regression; no assumed LTO support under the pinned 6.1.1 workflow and no forced Zcmp on C3.
5. Compare optional provider composition only where product requirements permit; never remove authentication, required diagnostics, local safety, rollback or fault protection for size.

For each experiment retain exact SDK/compiler/config/profile identifiers, source provenance, final app image and map, section attribution, partition fit including final format/signature overhead, static and peak RAM, stack, CPU/deadline and network regressions. No sum of overlapping nominal savings. Route to existing WF-15/19 resource verification; no new module/backlog or product profile change.

### Review and progress

Current bounded topic: 4/4 lossless deterministic compression variants revalidated, 6/6 local segment lengths reconciled with image accounting, 6/6 historical manifest file arithmetic checked and 6/6 segments screened for zero runs. Criterion 13 (firmware-size optimization opportunities investigated) closes for desk research only: exact reference budget, measured isolated resource comparison, alternatives with trade-offs and explicit matched-build obligations are documented. Actual independent product-build size and all runtime regressions remain unverified by this Agent 03 checkpoint. Criteria 1/9/10/13/16 closed; 5/26 = 19.23%. Next: reconcile static and conditional RAM accounting (E010/E013/E015) with explicit shared-region/peak-lifetime constraints, then CPU optimization evidence. No target operation, runner, proprietary upload, or main write.


## A03-E017 — Shared SRAM reservation verification and conditional RAM budgeting

2026-12-25 | Source-exposed analyst / same-agent review | Input research blob 0ed95c74b096227c6f81dcf438c6e0571e9e5d63 | Dedicated branch only.

### Verified local evidence

Reopened the original mounted package. Outer SHA-256 e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f; both ZIP CRC checks passed. Independently hashed both application copies and parsed six segment headers in each; all agree with E007.

Reviewed [Stage 91 static SRAM report](../static-sram-budget-cross-version.md), blob 13e06bd3de8056e3685eca357ff3a0d968a158b2, and [structured evidence](../static-sram-budget-cross-version-evidence.json), blob c9aa8376ccdc758786b640ffff2a147513ea7fa3. Using a bounds-checked virtual-address reader over original image bytes, independently read the four 8-byte little-endian reservation records at the documented table location. All four start/end pairs matched Stage 91. Mapped the two file-backed IRAM segments into their physical DRAM alias by subtracting 0x700000, sorted all three internal-RAM payload intervals, and checked nonoverlap and containment within the two shared SRAM reservation intervals. All three passed. The BSS endpoints are inherited from the pinned [Stage 61 startup analysis](../startup-request-initialization.md), blob c36aaee269bdb6f2037bc42ef38372de67f5d1a2, not newly decoded startup instructions in this checkpoint. Checked their arithmetic, adjacency and containment against the locally reread table.

| Exact V1.0.3 category | Bytes | Evidence class |
|---|---:|---|
| File-backed IRAM | 55756 | Local image |
| File-backed DRAM | 11180 | Local image |
| Selected BSS clear | 47552 | Historical decoded interval, arithmetic rechecked |
| Reserved alignment/gap difference | 56 | Derived from local table and above intervals |
| Shared SRAM static reservation | 114544 | Local reservation table |
| Shared SRAM descriptor span | 393216 | Historical SDK/descriptor evidence |
| Remainder before runtime ROM reservation and allocations | 278672 | Arithmetic only |
| Separate RTC reserved spans | 44 | Local reservation table |
| RTC descriptor remainder | 8148 | Arithmetic only, not general heap |

The 56 B difference consists of 52 B between aliased IRAM payload end and initialized DRAM start and 4 B before the selected BSS interval. The static reservation is 47608 B larger than the file-backed internal-RAM subtotal in E004/E016. Do not treat that earlier subtotal as the complete static SRAM budget. Do not double-count IRAM and DRAM aliases, add RTC capacity to the general heap, or claim the arithmetic remainder is available or allocatable RAM. Runtime ROM reservations, allocator metadata, startup-stack registration, SDK tasks and actual heap capabilities remain open. Stage 44 and Stage 45 document these constraints (blobs bea88002436d788db3e892fac57c6eb2a45ce6eb and 9ccc269d0e3b79669881a81e678af38d1c08588d); their detailed 04.x startup paths do not prove equivalent legacy runtime registration.

### Conditional request accounting — host arithmetic, not a memory measurement

Reconciled E010's conditional selected startup stack sums, E013's approximate static data-buffer request capacity and E015's selected TLS allocation arguments. Used Python itertools.product to enumerate 18 illustrative cases: printer choice none/A/B (mutually exclusive), optional NVS request off/on, and hypothetical 0/1/2 TLS contexts. The none case is a sensitivity scenario, not evidence of a reachable OEM startup configuration; TLS multiplicity is hypothetical. The calculation assumes distinct residency for the counted classes and simultaneous presence only for each modeled case. It does not measure actual lifetime or prove feasibility.

`partial = 114544 + 23040 + 5120 * (printer != none) + 2048 * nvs + 41600 + 21146 * tls_contexts`

| Hypothetical TLS contexts | Partial sum min–max B | Descriptor minus partial sum min–max B |
|---:|---:|---:|
| 0 | 179184–186352 | 206864–214032 |
| 1 | 200330–207498 | 185718–192886 |
| 2 | 221476–228644 | 164572–171740 |

Neither column is a measured peak, free heap, guaranteed upper/lower bound or safe headroom. Excludes all uncounted tasks/TCBs, queue and serialization storage, dynamic network payloads, TLS handshake/crypto objects, storage/cache workspaces, allocator fragmentation/metadata and runtime ROM reservations. Static Wi-Fi figure is approximate capacity, not exact allocation. Do not add these figures to another aggregate RAM estimate. Reviewed prior E016 slot arithmetic using all five rows; percentages round as recorded. No change to its result.

### Optimization and measurement priorities

Reviewed Agent 98 SRAM/IRAM contract (blob 497b493bdcb5201a631e8850368d676f8dfb8a71), capability-heap/measurement contract (blob b1f8f2259d4cb320c04aa3103af48863edee6e7e), TLS/OTA memory/security contract (blob 62887020a5112bdd6a3dec10778341649c4efce1), and selected queue evidence (blob 06afd9629a442e8bd4d058df5a18ff890c8350da). Reuse existing pinned SDK research, not new source verification. Queue object sizes documented for 04.x are not assigned to V1.0.3.

- First establish independent linked static IRAM/DRAM/BSS and retained-provider attribution. Use bounded state/queues, explicit ownership and lifetimes; avoid per-module tasks and duplicated buffers. Preserve cache-off code/data closure and independent output/safety authority.
- Then compare task composition, stack high-water, queue occupancy and bounded streaming versus whole-message buffering, recording actual allocation failures and peak simultaneous lifetimes. Do not replace queue synchronization with unqualified shared buffers or zero-copy lifetimes.
- Compare Wi-Fi buffer modes/counts separately as E013; measure exact internal DMA+8-bit capability intersection, largest block, total and low water; do not add overlapping capability totals.
- Compare selected TLS lifetime policies with full peer verification and endpoint compatibility. Measure handshake plus reconnect/OTA overlap, not merely steady-state record buffers. A dynamic-buffer candidate can increase churn, fragmentation and latency.
- Budget temporary storage/serialization/logging workspaces and error paths; retain diagnostic fault information, avoid allocation or blocking on critical paths, use separate instrumented and clean measurement builds. Use existing WF-15/19 and modular resource contracts; numerical per-component target budgets and minimum safe product headroom remain to be established from admitted independent builds and workload measurements.

### Review and progress

Current bounded RAM desk investigation: 4/4 reservation records, 3/3 aliased payload intervals, 18/18 conditional arithmetic cases checked; five E016 slot rows also rechecked. Criterion 14 (RAM optimization opportunities evaluated) closes for desk scope. This does not assert completed per-component product budgets, measured RAM reduction, physical acceptance or target verification. Criteria 1/9/10/13/14/16 closed: 6/26 = 23.08%. Next: CPU workload and real-time optimization reconciliation, prioritizing measurable original implementation alternatives and explicit timing gates. No CI, physical operation, private artifact upload, main write or paid resources.


## A03-E018 — Exact-image CPU workload and independent filter arithmetic experiment

2026-12-25 | Source-exposed analyst, same-agent review | Input research blob fbc73876a51b83377a1f953f00f9107d7fb1ed8f | Dedicated branch only.

### Actual local inspection

Reopened the mounted owner ZIP and nested ZIP using Python zipfile. Both CRC tests returned no error; outer SHA-256 e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f. Both application occurrences are byte-identical, length 1318176 B and SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. Parsed six segment headers and bounds-checked the selected 116-word float32 lookup region. All 116 values finite and all 115 adjacent comparisons strictly descending. No values distributed or adopted.

Constructed a private temporary ELF32 executable-section view of the mapped code segment, disassembled the selected lookup/filter functions and adjacent acquisition windows with LLVM objdump (RV32 M/C); temporary directory automatically removed. In this exact image, the selected lookup starts with indices 0 and 115, repeatedly narrows to adjacent indices, and performs endpoint comparison. The selected filter uses five slots, a modulo-five index, saturated populated count, channel stride 60 B and a populated-sample accumulation loop with final count conversion and division. This matches the legacy family structure previously traced in 1.0.4, not the 04.x 28-byte stride. Stride is not proof of an entire object allocation, and the lookup's numerical table does not establish physical calibration. Selected acquisition windows call lookup/filter candidates; no complete control-flow or cycle attribution claimed.

Reviewed [Stage 55](../adc-calibration-cross-version.md), blob e52f3b435135b6f76f46f515abeb6f16b5e1ec66, and [Agent 98 CPU/flash profiling](../agent98-cpu-flash-profiling-deep-dive-03.md), blob 86718afa769d416674a1f9420f94453a64b19f49. The 230 floating-helper calls plus two conversions estimate pertains to the selected 04.x workload, not a newly derived V1.0.3 total. No runtime latency, CPU utilization or physical accuracy measured here.

### Independently authored numerical experiment (actually executed, host only)

Evaluated a synthetic moving-average reference against an independent constant-work rolling integer sum. No vendor samples, constants, physical units, thresholds, calibration or implementation used; window five chosen to compare algorithmic complexity only. At each update remove the oldest sample if full, add new sample, compare accumulator against direct sum of the current window. Compute nearest integer mean with ties away from zero and compare with Python Fraction exact rational reference. The model uses Python arbitrary-precision integers but explicitly checks signed-width bounds. Exhaustively enumerated all 5^6 sequences of length six over {-2,-1,0,1,2}, then a separate seeded signed-32-bit stress stream of 100000 updates. No sample validity/fault policy modeled; passing arithmetic cannot admit any physical measurement.

| Check | Result |
|---|---:|
| Exhaustive synthetic sequences | 15625/15625 |
| All sequence prefix/update checks | 93750/93750 |
| Signed-32-bit stress updates (seed 20261225, extreme and random values) | 100000/100000 |
| Maximum observed absolute error in exhaustive domain | 1/2 integer unit |
| Maximum observed absolute accumulator in boundary stress | 10737418240 |
| Abstract binary-search split positions (116 items) | 116/116 |
| Midpoint tests across split positions | 6–7 |

A full five-sample signed-32-bit sum can require magnitude 10737418240, so a signed-32-bit accumulator is insufficient. A widened signed-64-bit accumulator has ample arithmetic range for this synthetic domain, including the tested rounding formula. No C++ implementation or target compiler behavior tested. The selected binary-search bound covers an ideal monotone comparison, not invalid floating-point inputs or actual OEM execution.

Reproduction of the independent model (Python standard library; pseudophysical integer units only):

```python
from collections import deque
from fractions import Fraction
from itertools import product
import random

def verify(stream):
    q, total, checked = deque(), 0, 0
    for x in stream:
        if len(q) == 5:
            total -= q.popleft()
        q.append(x)
        total += x
        assert total == sum(q)
        assert -(2**63) <= total < 2**63
        n = len(q)
        rounded = (1 if total >= 0 else -1) * ((2*abs(total)+n)//(2*n))
        assert -(2**31) <= rounded < 2**31
        assert abs(Fraction(total, n)-rounded) <= Fraction(1,2)
        checked += 1
    return checked

assert sum(verify(xs) for xs in product(range(-2,3), repeat=6)) == 93750
rng = random.Random(20261225)
assert verify(rng.choice([-(2**31), 2**31-1,
    rng.randint(-(2**31),2**31-1)]) for _ in range(100000)) == 100000
for split in range(116):
    lo, hi, comparisons = 0, 115, 0
    while hi-lo > 1:
        mid = (hi+lo)//2
        if mid <= split:
            lo = mid
        else:
            hi = mid
        comparisons += 1
    assert 6 <= comparisons <= 7
```

These are independently reproducible arithmetic checks, not a production filter. The alternative eliminates repeated summation work in principle, but integer conversion, widening and division can cost CPU cycles on RV32; no speedup asserted. Independently define numerical units, rounding, overflow, invalid-input/reset semantics and physical response before implementation; preserve coherent validity separate from arithmetic. Benchmark original independent algorithms, not the vendor implementation.

### CPU optimization acceptance

Cross-referenced [Agent 98 single-core scheduling/watchdog study](../agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md), blob c7ac30397c0ebb9fbf3fc282f752df7963e3f3aa. Its documented SDK default 100 Hz is distinct from E009/E010's historical selected OEM 1 kHz inference. No tick/priority change or watchdog relaxation authorized by this evidence.

Prioritize matched-profile profiling of sensor/calibration/filter workloads, direct bounded module interfaces and reduced redundant copying, event/coalescing work without loss of fault/STOP intent, network parser and TLS work outside critical paths, and compiler size/speed variants from E016. Do not raise task priorities, replace all floating point, or move code out of IRAM by assumption. Separate short cycle-count measurements with known clock/cache conditions, elapsed latency including waits, task utilization, and diagnostic traces. Characterize release jitter, deadline misses, maximum critical sections, stack and capability-heap under reconnect/scan, TLS, flash/cache contention and fault workloads. Actual physical deadlines, independent calibration/error bounds, target build, power-state behavior and performance acceptance remain open. Existing WF-15/19 and safety obligations unchanged.

Current bounded CPU desk investigation: exact-image selected filter/lookup review, 93750 exhaustive prefix and 100000 boundary stress checks, 116 abstract lookup cases. Criterion 15 (CPU optimization opportunities evaluated) closes for desk scope, not measured speed or complete real-time behavior. Criteria 1/9/10/13/14/15/16 closed: 7/26 = 26.92%. Criterion 8 remains open for real-time architecture evidence reconciliation. Next: map remaining acceptance criteria to existing exact-version functional/hardware/real-time and security evidence, resolve gaps without repeating completed optimization scans. No physical operation, CI, proprietary artifact upload, main write or paid resources.


## A03-E019 — Thermal, real-time, safety and modular requirement reconciliation

2026-12-25 | Source-exposed analyst; same-agent review | Input research blob a6f95138fc01e1bc12f4362e3d44c4e1625e1eba | Dedicated branch only.

### Local reproducibility and corrections

Reread the actual owner directive section 33: these are desk-research acceptance criteria, not product acceptance gates. Its explicit rule is to close justified desk work without waiting for unrelated physical validation. Retain the original equal-weight denominator of 26.

Reopened both supplied ZIP layers; CRCs passed, two application copies byte-identical, SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a. Bounds-checked six-segment mapping and direct Python struct/bit-field decoding verified acquisition and control delay arguments (500 each), scheduler period argument (1000), two AUIPC/JALR targets to the same previously identified delay routine, and one JAL scheduler-period target (6/6 selected groups). The relative delay is not a measured period. Rechecked three consecutive selected legacy control-init call edges, IRQ-registration edge and two IRQ-to-output-wrapper edges against Stage 62/17 (6/6). Initial direct-JAL-only decoder rejected the first IRQ output edge; corrected to accept only verified register-matched AUIPC/JALR pairs as well as JAL, with signed immediate reconstruction. The full six-edge recheck passed. This resolves a verifier limitation, not an observed device malfunction.

Actually reran E018's Python Fraction rolling-sum experiment: 93750 exhaustive prefix checks, 100000 seeded stress updates, maximum absolute accumulator 10737418240, maximum observed absolute rounding error 1/2, and 116 lookup split cases with 6–7 midpoint comparisons. All pass. No new independent test count is added to E018; this is a reproduction. No target cycle or plant measurement.

### Scoped evidence synthesis

Read the exact branch-pinned [thermal-control report](../thermal-control-cross-version.md) c36339586f6ff51eb6c889a54f91e4c61381e374, [IRQ timing](../irq-timing-cross-version.md) 44bee7e0278e4c4084cdfa816e171977ba887219, [control startup](../control-startup-order.md) 9acabb3fc02cb55953f9858846542155944f438a, [startup watchdog](../startup-watchdog.md) 1878aaa2ac9dc76c31e98191826d9eb147af088d, [scheduler selection](../scheduler-selection.md) 713874bbd2468738c3ef1979fcd03e65f779014c and [timer dispatch](../esp-timer-dispatch.md) 7d0dc18bd8211764d6c98532c2e6a8a888e921b1. The last two are detailed 04.x studies and public SDK comparisons, not exact legacy scheduler/timer body equivalence.

- Thermal investigation: E009/E011/E018 establish selected threshold regulation, conditional elapsed supervision, separate sampled temperature and validity handling, filtered acquisition and logical request handoff in the exact reference application. They do not establish exclusive PID/non-PID identity, exhaustive control-flow, physical limits, plant response, modulation topology, gains, anti-windup, cooling performance or actuator lifetime. Independent plant identification, qualified sensor calibration and matched original control-algorithm comparison are the appropriate discriminators, not additional scans of already verified literals. Cross-version detailed 04.x branches remain explicitly separate.
- Real-time investigation: E010 startup site topology/stack requests, locally reread tick/delay and init/IRQ edges, historical watchdog initial settings and shared-state observations distinguish task creation from execution readiness, relative delay from period/deadline, interrupt request from applied state, idle watchdog from control deadline. The legacy selected IRQ setup precedes two output configuration helpers; no assertion of actual early interrupts or unsafe electrical transitions. Historic 04.x scheduler/event/timer/queue studies guide risk identification only. Remaining indirect paths, dynamic task inventory, priority inversion, synchronization, timer backlog, cache-off closure and actual timing require the independent implementation and isolated target regression, not assumed vendor equivalence.
- Module implications: reviewed [MODULAR-RESEARCH-CROSSWALK](../../spec/MODULAR-RESEARCH-CROSSWALK.md) blob 182a52781867b7a319682905966cb39ccdb21f86 and existing module ports (E014/E015). The 33 logical components, explicit authority and observation ports, private state, bounded lifetime and provider substitution already accommodate the findings. No new dependency, module, feature or vendor contract is necessary from this evidence. Shared CPU/SRAM/flash/radio impacts remain full-image test obligations.

### Requirements-level failure-mode and fault-tree disposition

This is a qualitative desk crosswalk to existing AC/SAF obligations, not an approved product safety case or a quantitative risk assessment. No unsupported likelihood, severity score or safe thermal parameter. Retain all physical P0 gates.

| Failure mode / effect to investigate | Independent containment requirement | Existing obligations / discriminator |
|---|---|---|
| Missing, stale, swapped, biased or incoherent sensor observations; misleading valid state | Separate role, calibration and valid-sample epoch; independent raw supervision, reject unqualified heat intent | AC04–06/09; THM-OPEN-003; invalid/partial sample fixtures and qualified calibration |
| Event loss, delayed control, cache unavailable or task failure; stale output request | Independent deadline/permit revoke path, bounded callbacks, no dependency on ordinary event arrival for protection | AC03/08/19; OPEN-002/006; isolated event-loss and contention tests |
| STOP, restart, old epoch, conflicting requests or failed persistence; unintended re-arm | Retire authority on STOP/fault/reset, separate durable configuration/fault from live intent, new explicit authorized request and fresh permit | AC11/13/14; OPEN-002/005/008; reset, interrupted write and stale-callback fixtures |
| Invalid external telemetry, unauthorized or malformed commands; incorrect policy request | Advisory-only provider data, independent auth, valid current-generation observations; no output bypass | AC08/12/16/17; OPEN-002/008; protocol-negative and obsolete-session tests |
| Residual heat, absent qualified cooling, switch failure, supply/reset transient or common-cause loss | Qualify board and independent physical protection, actual feedback and safe thermal behavior; do not infer physical off from a cached byte | AC01/02/07/08; OPEN-001/002/003/004; qualified external evidence, not a software-only proof |
| Resource exhaustion, invalid configuration or maintenance interruption; loss of supervision | Inhibit heat admission on missing prerequisites, bounded failure handling, separate update/boot/confirmation state | AC14/15/18/19; OPEN-005/006/009; allocation failures and interrupted lifecycle tests |

Qualitative fault-tree top event: hazardous thermal energy or inadequate heat removal. Candidate branches include unintended electrical energization (invalid command reaching output, unavailable revoke path, stuck switch, reset/transient), excessive heat despite intended regulation (incorrect sensor/control state), or inadequate heat removal (cooling/residual-heat failure). Harm additionally depends on actual plant, exposure and effectiveness of independent barriers. Shared supply, sensing, timing and actuation dependencies can defeat multiple barriers; do not model them as independent without physical evidence. This qualitative decomposition is not a complete Boolean electrical fault tree, calibrated hazard probability or certification. All concrete physical discriminators remain in OPEN-001–005.

Abstract admission model executed locally: 12 independent boolean prerequisite labels (qualified board, boot readiness, coherent sensor, fresh sensor, fault-free status, qualified cooling, healthy deadline, valid configuration, explicit current intent, current epoch, supervisor permit, maintenance inactive). Enumerated 4096 combinations; exactly one satisfies the conjunctive predicate, 4095 denied. Separately checked all 12 single-missing-condition cases, each denied. This only verifies the proposed truth table and failure-deny invariant, not actual detection of those facts, timing, implementation, physical output or cooling behavior. State-machine obligation: inhibited/boot qualification -> ready without heat -> active only after explicit current authorization and permit; STOP/fault/reset/maintenance retire live authority, and re-entry requires the qualified fresh state and a new deliberate request. Fault durability, actual gate commit, delayed work, emergency hardware inhibition and protective cooling remain distinct. No automatic re-arm or forced fan-off rule inferred.

### Desk closure and remaining work

The branch [AGENT-HANDOVER](../../AGENT-HANDOVER.md) blob 9bdc2d9020dd69eadd4599e855db5564470a0dfd explicitly supersedes historical separate-agent staffing for original development via THM-POL-001. Preserve historical catalogue/backlog wording, apply current policy, never call this independently staffed review. No modification of the shared master or product requirements. Existing [open issues](../open-issues.md) blob 930b8a34398fa278dad442b1351d976de7852d0a remain open; current handover policy controls the historical staffing qualifier.

Close desk criteria 6 (thermal investigation with residual dispositions), 7 (actionable safety obligations), 8 (real-time investigation with explicit execution and timing boundaries), 17 (modular implications identified). No product AC/SAF/optimization receipt, implementation task or physical P0 closed. Total desk criteria 1/6/7/8/9/10/13/14/15/16/17 = 11/26 = 42.31%; 15 remain open. Selected local rechecks and abstract model completed; no claim of exhaustive binary semantics. Next high-value work: complete region-coverage and unique-image disposition, hardware interface and functional capability inventory, then alternative-technology evaluation and security/protocol residual dispositions. Preserve exact pinned evidence and do not reopen solved checks merely to increase test counts. No CI, physical operation, private artifact upload or main write.


## A03-E020 — Unique binary disposition, byte coverage and hardware/function inventory

2026-12-25 | Source-exposed analyst, same-agent review | Input blob ce5e2f7ff466c3f1055649ec64f8dfc0986fe985 | Dedicated branch only.

### Acceptance basis and actual local rechecks

Read the original mounted owner directive, section 33, directly. Criteria 2–5 require appropriate available analysis of unique relevant binaries, documented disposition of executable/data regions, systematic hardware-interface documentation, and classified relevant functionality. They do not require full source recovery or physical acceptance. Reopened the original nested ZIP; both archive CRC checks passed. Independently enumerated all binary occurrences by SHA-256, obtaining seven unique identities, and checked all four ESP image XOR checksums, aligned digest boundaries and appended SHA-256 values. Rechecked six partition records, nonoverlap, MD5 and erased tail; final address 0x400000. Both selected NVS and OTA images are entirely erased. These checks are not signature verification or installed-device evidence.

New local bootloader analysis: all three distinct bootloader envelopes have identical executable-region payloads. Used a temporary private ELF32 RISC-V view of both executable sections of the selected bootloader; LLVM objdump with M/C/Zicsr/Zifencei and zero disassembly enabled. Compared each reported instruction encoding, in address order, with original payload bytes. The initial output parser expected individual spaced bytes, whereas this LLVM build prints little-endian instruction words in hexadecimal; it found zero records and failed the coverage assertion. Corrected the parser to recognize 4/8 hexadecimal digits and reconstruct little-endian bytes. Rerun passed both section interval checks. Reproduced the E006 application result using the corrected parser, joining the contiguous IRAM spans before decoding.

| Unique executable payload / region | Bytes | Linear records | 16-bit records | Unknown decoder records |
|---|---:|---:|---:|---:|
| Application internal executable span | 55756 | 20177 | 12476 | 0 |
| Application mapped executable span | 880272 | 310257 | 180378 | 0 |
| Shared bootloader executable span A | 2868 | 933 | 432 | 0 |
| Shared bootloader executable span B | 12428 | 4458 | 2702 | 0 |

All records contiguous within their section and byte-matched, no missing or duplicated bytes. Application 936028 B / 330434 records; shared bootloader 15296 B / 5391 records. Count bootloader payload once, not three times. Linear decode covers the declared executable-address intervals, not actual reachable instructions, indirect destinations, complete function boundaries, embedded data distinction or all security/control semantics. No vendor disassembly, binary or implementation published. Temporary ELF files and analysis helper removed.

### Unique binary and region coverage ledger

| Identity / region | Byte extent | Disposition / evidence |
|---|---:|---|
| Application mapped read-only data | 370848 | Descriptor, UI span, lookup/field tables, strings and selected cross-references investigated (E002/E007/E013–016/E018). 194404 B selected HTML span; remaining 176444 B includes mixed constants, strings and other data, not fully semantically classified. No raw data published. |
| Application initialized DRAM | 11180 | Mapped/interval verified; selected table and publication-related records in E011/E014/E017. Full object layout and lifetimes unqualified. |
| Application internal executable (two contiguous segments) | 55756 | Complete byte-matched linear decode, selected startup/RTOS/IRQ edges; reachable CFG open. |
| Application mapped executable | 880272 | Complete byte-matched linear decode, selected domain anchors E009–E019. No exhaustive call graph or proprietary source reconstruction. |
| Application RTC initial data | 4 | Region mapped and counted separately; runtime retained-state semantics not established. |
| Application format overhead | 116 | Header, segment headers, alignment, checksum and digest; E002/E008. All bytes accounted for. |
| Three bootloader identities | 21648 each | 6268 B data, 15296 B executable, 84 B overhead each; E004/E008 plus new decode. Executable identity shared; data delta and checksum/digest differ with compile-time text. Boot selection, authentication, rollback and reset effects remain conditional, not runtime evidence. |
| Partition identity | 3072 | Six 32-byte records, one 32-byte MD5 marker, erased remainder. All bytes disposed. |
| NVS identity | 20480 | All erased; no persisted values to interpret; selected schema/lifecycle E012. |
| OTA metadata identity | 8192 | All erased; actual installed slot selection/rollback state unknown. |

The application payload categories total 1318060 B; plus 116 B overhead exactly 1318176 B. Each bootloader sum is 21648 B. Distinguish byte disposition, decoded instruction candidates and behavioral confidence. The non-runtime data regions are not automatically executable. No need to independently decode identical executable payloads or treat erased bytes as unknown firmware instructions. The original factory utility, configuration, screenshots, installation and logs remain restricted to the relevance classification in E001; do not reproduce excluded flasher/recovery procedures.

### Hardware and relevant functional coverage

Reviewed exact branch [manufacturer protection report](../hardware-protection-partition-boundary.md), blob bb60acdf16037c19320d1a74281d0be5d0c2336e; [control startup structured evidence](../control-startup-order-evidence.json), blob 28a48ce625e1766f694d735dcef8d37f26a3ba28; [button and mode study](../button-mode-cross-version.md), blob 88eae3c685098f5f878f40e2dc5c4f1789417c95; [mode/OTA study](../mode-ota-cross-version.md), blob c22b4d13fc9fa04fffbeaa67821de771aa6fa2fc. Reuse their historical public-contract observations with exact version scope; no claim of new manufacturer-page retrieval.

New direct local bounds-checked unpack of the exact V1.0.3 two 24-byte output configuration records and four 12-byte mode-selection records matched all six selected records. Both output records have single-bit GPIO masks, output mode value 2, zero pull requests and zero interrupt request. Four mode records have matching ordinal fields and pin columns, corroborating Stage 17. A pin or mode table is not a verified PCB net, active level, LED color or actual heat/fan assignment. Pin values already recorded in the historical sources; no new production board descriptor admitted.

| Relevant capability / interface family | Static evidence / confidence | Material open disposition |
|---|---|---|
| MCU, boot, flash and retention | Direct package header/chip/layout plus region checks; E002–008/E017/E020 | Installed board revision, physical flash, eFuse, reset/ROM/brownout and independently safe boot; OPEN-001/005 |
| Thermal sensing / calibration | Selected two-channel acquisition, lookup and filter, validity/generation concern E009/E011/E018 | Physical sensor identity/topology, tolerances, calibration, open/short/common cause; OPEN-003 |
| Output drivers / external event | Selected logical request-to-output edges and static config records, E009/E011/E019/E020; historical IRQ timing | Electrical source, polarity, actual load and feedback, independent cutout, stuck switch, residual heat; OPEN-001–004/006 |
| Local inputs and indicators | Selected historical exact-version initialization and mode table; six records locally corroborated | Button gesture delivery, boot-held state, actual indicator colors/polarity/board revisions; OPEN-007. Do not transfer 1.0.5/04.x event bodies to 1.0.3 |
| User-facing operation | Three named operating categories and separate activation evidenced by historical exact-version embedded UI; E015 inventory; E019 safety crosswalk | Complete transition/timer semantics, safe restart/re-arm, qualified drying/automatic policy; OPEN-002/008 |
| Persistent configuration and diagnostics | E012 selected schema/lifecycle; E008 coredump partition and E015 diagnostic strings | Real write durability, error propagation, access control, complete diagnostic semantics; OPEN-005/008 |
| Web UI, Wi-Fi, printer telemetry and transport | E013–015 exact-version resource/field/markup evidence; selected printer branch topology E010 | Service registration, endpoint authorization, framing, freshness and reconnect; OPEN-008, AC12/16–18. BLE detailed evidence is 04.x-only; HA evidence for 1.0.4/1.0.5 does not establish V1.0.3 support/absence |
| Boot/update and storage coordination | E008 partition/erased metadata; historical other-version update coordination only where attributed | Actual authenticated update/rollback, safe maintenance, recovery verification; OPEN-005. Factory programming reproduction excluded |
| Timebase, scheduling, supervision | E009/E010/E019, historical version-specific SDK paths | Measured deadlines, event loss, cache-off closure, watchdog and priority/stack behavior; OPEN-002/006/009 |
| Board power, mechanical and independent protection | Historical manufacturer envelope and manual switch evidence, no verified schematic | Actual PCB/load rating, isolation, protective earth where applicable, independent thermal cutoff, qualified enclosure and protection. OPEN-001/004. No energized test authorized |

Classification records static presence, partial behavior, contextual evidence or explicitly unknown capability. No inferred absence from a negative string screen, no feature-parity guarantee, no copied pinout, thresholds or user assets. Distinguish manufacturer-documented envelope from independent safety limits. The fan malfunction and factory flashing/recovery tasks remain excluded per owner. Keep normal fan/thermal control and safe update requirements in scope.

### Review and progress

Recomputed all five E016 slot-occupation values; all agree to five decimal places. No need to redo solved CRC or compression checks in subsequent turns. Criteria 2 (unique relevant binaries analyzed), 3 (region coverage disposition), 4 (systematic hardware findings) and 5 (relevant capability classification) close for desk scope with the explicit uncertainty ledger above; no claim that every function or hardware signal is resolved. Criteria 1–10 and 13–17 closed: 15/26 = 57.69%. Remaining 11/12 and 18–26, eleven criteria. Existing product/physical gates unchanged. Next: use existing protocol/security evidence and qualified independent alternative comparisons to complete criteria 11/12/18, then consolidate priorities, evidence and residual issues without inventing additional scope. No new CI, device activity, paid resources, proprietary artifact upload or main write.


## A03-E021 — Protocol/security residual disposition and independent technology selection matrix

2026-12-25 | Source-exposed analyst; same-agent review | Input blob 4015d1932c268dd929e04a53aab69b2134051136 | Dedicated branch only.

### Actual verification in this checkpoint

Read owner directive sections 16–18, 24, 32–33 from the mounted text. Reopened the original ZIP and nested ZIP and extracted one application occurrence into memory. Computed SHA-256 dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a, 1318176 B; parsed six segment headers. This checkpoint does not claim a new full archive CRC or executable decoding run. Repeated the case-insensitive printable-ASCII-span screen (minimum 5 B) on the mapped read-only segment, separated at the first complete HTML marker span: 194404 B HTML and 176444 B remainder. No raw vendor content printed or exported.

| Marker category | HTML spans | Non-HTML spans |
|---|---:|---:|
| WebSocket | 10 | 39 |
| HTTPD (generic) | 0 | 33 |
| Authorization | 0 | 5 |
| Certificate | 0 | 9 |
| MQTT | 0 | 25 |
| DHCP | 0 | 44 |
| DNS | 0 | 17 |
| mDNS | 0 | 8 |
| Captive | 0 | 1 |
| Wi-Fi (wifi substring) | 95 | 95 |
| TLS (generic) | 0 | 122 |
| SHA256 | 0 | 30 |
| NimBLE | 0 | 0 |

Counts overlap. The generic HTTPD and TLS predicates are not E015's narrower HTTPD-WebSocket and E013's ESP-TLS predicates; do not compare counts under different predicates. Generic BLE substring matches are too ambiguous for capability attribution and are not included. Positive strings do not establish active services, trust settings or protocol reachability. Rechecked all five E016 slot occupancy calculations independently; five-decimal outputs agree. No new savings claim.

### Protocol evidence ledger and cross-source comparison

Reviewed the branch's [unified master](../CONSOLIDATED-RESEARCH.md), blob 1048b3c633ffa43a434c1f85116f6def24d2cfc6, sections B/C, including provider research groups and AC16/17. Reuse E010/E013/E014/E015/E020 and existing version-scoped sources; do not transfer behavior from 04.x or auxiliary products.

| Surface | Factory V1.0.3 evidence | Residual and independent action |
|---|---|---|
| Wi-Fi, IP, DHCP/DNS, discovery | Selected initialization configuration and resource arguments; startup Wi-Fi and DNS-labelled roles; diagnostic markers | Actual STA/AP transition, DHCP ownership, DNS/mDNS, discovery and reconnect semantics unknown; retain bounded onboarding, offline operation, link/session retirement and measured reconnect obligations AC17/18 |
| Local web and application ingress | Embedded HTML inventory and WebSocket/HTTPD evidence; selected web task request; separate mode/activation observations | Actual HTTP method/routes, server registration, frame admission, authentication, access scope, polling/retry and state synchronization not established; implement original versioned interface and verify bounded authenticated admission |
| Bambu MQTT/UDP | Selected printer startup pair, numeric-field table and prior report/request anchors | Validate authorized model/version/dialect, complete versus delta baseline, separate actual/target/fan observations; never elevate connection or telemetry to heat permission |
| Klipper/Moonraker | Embedded object-query categories and alternate startup pair | Independently validate JSON-RPC result/correlation, subscriptions, readiness, field age and cache semantics; no proof of live session or supported printer |
| Snapmaker and Prusa | No exact-image support established | Existing Agent 01 provider contracts remain conditional candidates only; do not reuse raw ordinals, assume U1 equals upstream Moonraker, or infer actual chamber/fan capability from catalogue |
| BLE, HA, cloud | Detailed evidence attributed to different release families | No V1.0.3 support or absence claim; local-first design does not require proprietary cloud replication; optional provisioning method must be independently admitted |
| TLS, update, durable settings | Selected TLS allocation/lifecycle edges and erased supplied storage; simple image digests and layout | No installed trust policy, key protection, authenticated update, boot confirmation or rollback proof; maintain AC13–16 and P0 evidence gates |

Agent 01 BBL-02/03 corroborate the need for semantic field identity and full/delta baseline separation; KLP-03/04 support session, source-time and observation separation; SMK-06 flags the conditional cached-field versus global-eventtime distinction, not a reproduced product failure; PRU-02/03 separate local API, job, tool and server identities. Existing provider principles and module ports are sufficient for this supplement. No new provider or service approved. Detailed provider source code was not reread in this checkpoint; conclusions are scoped to the master and existing evidence references.

### Defensive security assessment — upstream sources checked 2026-12-25

Read Espressif's [ESP32-C3 v6.1.1 Security Overview](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/security/security.html) and [maintainer advisory index](https://github.com/espressif/esp-idf/security/advisories), plus three individual network advisories. The platform guide supports authenticated boot, confidential storage, verified TLS, secure onboarding and signed/authenticated maintenance with rollback verification. These are independent engineering requirements, not authorization to change eFuses, alter the physical device or adopt a production provisioning workflow.

| Upstream record | Scope / disposition for THERMION |
|---|---|
| [GHSA-g764-gwc3-75m5](https://github.com/espressif/esp-idf/security/advisories/GHSA-g764-gwc3-75m5), 2026-05-21 | DHCP-server parser robustness; affected role is DHCP server, not station-only operation. Listed affected and patched release branches do not resolve the exact 6.1.1 linked artifact. Require feature/patch-lineage check and bounded local onboarding regression. |
| [GHSA-3j8v-xgrq-5vg8](https://github.com/espressif/esp-idf/security/advisories/GHSA-3j8v-xgrq-5vg8), 2026-05-15 | WebSocket server handshake parser defect under a conditional configuration. Require retained-server feature and fixed-source verification, negative handshake tests before application authorization, and safe reset containment. Do not equate transport encryption with parser safety. |
| [GHSA-ch63-jxm5-vmvf](https://github.com/espressif/esp-idf/security/advisories/GHSA-ch63-jxm5-vmvf), 2026-10-30 | DNS cached-address handling defect under optional multi-address configuration; maintainer lists a release/v6.1 fix commit 98e6e7a. Verify inclusion in the exact pinned checkout and actual resolver configuration; keep default bounded behavior unless a tested need exists. No claim that v6.1.1 contains or lacks this fix. |

None of these is established as an exploitable condition in the supplied dirty OEM build or the independent product. The advisory index is not an exhaustive SBOM audit. Exact generated sdkconfig, final linked component versions/submodules, enabled features, license notices and patch ancestry are absent from this research supplement. Route their verification to AC16/18/22/25, THM-OPEN-008/009 and final build/release evidence. No new SDK version selected; maintain owner-selected 6.1.1 pending specific applicable correction evidence. Do not use the vendor dirty SDK descriptor to infer dependency patch status. No live service, exploit, malformed network packet, credential search, protected endpoint access or device test performed.

Threat/containment mapping: untrusted discovery and telemetry -> identity/scope and current-session observation before advisory use; malformed/oversized/duplicate input -> bounded parsing and explicit rejection before commit; stale/replayed sessions -> generation and correlation validation, idempotency or defined duplicate policy; resource exhaustion -> capped admission/queues, cleanup and backpressure isolated from local control; credential disclosure -> restricted storage and redacted logs; unauthorized maintenance -> verified transport/image/authority, staged activation and qualified rollback; dependency failure/reset -> independent safe output protection. Cover each with synthetic negative fixtures first; actual driver/protocol, memory-safety and hardware fault containment require isolated verification. Preserve all prior open physical P0 gates.

### Actual independent host oracle

Executed a Python standard-library synthetic JSON admission model (not OEM format, not a production parser or network test). Arbitrary test-only limits: 128 bytes, exact keys epoch/seq/sample, integer-only values, current epoch 2, sequence 5..255 and sample -100..100. Strict UTF-8/JSON, reject duplicate keys, nonfinite constants, unknown/missing fields and boolean-as-integer values. No vendor samples, secrets, endpoint or real thermal units. Actual output: **22/22 fixture cases, 100/100 grid cases (6 admitted), 88/88 authority consistency checks**. The latter are a deliberately simple Boolean invariant, not an implementation-security proof. The standalone host script is stored as a reproduction appendix below, not a product dependency. Limitations: JSON materialization is acceptable only for this small host model, no production heap/timing bound; transport fragmentation, session establishment, authentication implementation, sequence wrap, concurrent publication and physical safety require separate validation.

```python
# Synthetic requirements oracle, not production parser or OEM format.
import json,itertools
MAX_BYTES=128

def unique(pairs):
    d={}
    for k,v in pairs:
        if k in d: raise ValueError('duplicate')
        d[k]=v
    return d

def reject_constant(_): raise ValueError('nonfinite')

def admit(raw,current_epoch=2,last_seq=4):
    if len(raw)>MAX_BYTES: return False
    try:
        d=json.loads(raw.decode('utf-8','strict'),object_pairs_hook=unique,parse_constant=reject_constant)
        return type(d) is dict and set(d)=={'epoch','seq','sample'} and all(type(v) is int for v in d.values()) and d['epoch']==current_epoch and last_seq<d['seq']<=255 and -100<=d['sample']<=100
    except (ValueError,UnicodeError,RecursionError): return False

valid=b'{"epoch":2,"seq":5,"sample":0}'
fixtures=[(valid,True),(b'',False),(b'null',False),(b'[]',False),(b'{',False),(b'\xff',False),(valid+b' '+b' '*128,False),(valid+b'{}',False),(b'{"epoch":2,"seq":5,"sample":0,"sample":1}',False),(b'{"epoch":2,"seq":5,"sample":NaN}',False),(b'{"epoch":2,"seq":5,"sample":Infinity}',False),(b'{"epoch":2,"seq":5,"sample":true}',False),(b'{"epoch":2,"seq":5,"sample":0.0}',False),(b'{"epoch":2,"seq":5,"sample":{}}',False),(b'{"epoch":2,"seq":5}',False),(b'{"epoch":2,"seq":5,"sample":0,"unknown":1}',False),(b'{"epoch":1,"seq":5,"sample":0}',False),(b'{"epoch":2,"seq":4,"sample":0}',False),(b'{"epoch":2,"seq":256,"sample":0}',False),(b'{"epoch":2,"seq":5,"sample":101}',False),(b'{"epoch":2,"seq":5,"sample":-100}',True),(valid+b' '*(128-len(valid)),True)]
assert all(admit(x)==want for x,want in fixtures)
# Test normalized, synthetic input with oracle expressed separately.
rows=0; accepted=0
for epoch,seq,sample in itertools.product(range(4),[0,4,5,255,256],[-101,-100,0,100,101]):
    raw=json.dumps(dict(epoch=epoch,seq=seq,sample=sample)).encode()
    expected=epoch==2 and seq in (5,255) and sample in (-100,0,100)
    got=admit(raw); assert got==expected
    accepted+=got;rows+=1
# Separately check that valid observation can never grant missing permit.
checks=0
for raw,_ in fixtures:
    for auth,permit in itertools.product([False,True],repeat=2):
        authorized_observation=auth and admit(raw)
        request_eligible=authorized_observation and permit
        assert not request_eligible or (auth and permit)
        checks+=1
print('fixtures',len(fixtures),'grid',rows,'grid accepted',accepted,'authority checks',checks)
```

### Independent alternatives matrix (qualitative, not a product selection)

Apply directive section 24 across the existing architecture and resource studies. Hardware compatibility means suitability as a candidate for C3, not qualification of the owned board. Cost/determinism columns are expected trade-offs, not measured savings; no arbitrary numerical scores. All original algorithms/interfaces are to be independently authored. For SDK components use only the pinned public contracts with a verified dependency manifest, license/notice and maintained version; third-party candidates require explicit provenance, licensing, patch maintenance and retained-build checks. No license or maintenance certification from a component's presence in the catalogue.

| Domain and alternatives | Functional fit / C3 / modularity | Flash / RAM / CPU / timing trade-off | Reliability, safety, security and verification | Decision / value |
|---|---|---|---|---|
| Direct typed bounded ports vs dynamic plugins/event bus | Static composition preserves module substitution and private state | Avoid per-module task/queue overhead; direct calls need bounded execution | Verify graph, ABI, lifetimes, authority and whole-image budgets | Prefer existing static composition; high |
| Threshold/hysteresis, original PID or hybrid regulation | All candidates subject to qualified plant and actuator capabilities | Simple policy may be cheaper; PID/state/calibration overhead depends on implementation | Compare matched plant response, disturbance, saturation and independent supervision; no inherited gains or switching topology | Benchmark, no winner; high |
| Recomputed mean vs widened rolling sum vs median/other filters | Independently selected measurement/response contract | Rolling sum bounds repeated work but widening/division costs remain; median may reject spikes at additional work | E018 integer oracle only; require numerical and fault/age/response agreement | Compare rolling sum first; high |
| Relative polling vs deadline/event-driven bounded work | One C3 core; no new task per module | Events can reduce idle work, queue bursts/backlog can worsen tails | Loss/coalescing semantics, independent deadlines, STOP and cache-off closure | Retain explicit deadline and bounded event paths; high |
| Fixed-capacity values/queues vs dynamic/zero-copy | Choose ownership and lifetime at each port | Static budgets consume reserved space; heap or borrows vary with load | Measure overflow, allocation failure, fragmentation and retired callbacks; reject unsafe borrowing | Prefer bounded values at critical boundaries; high |
| JSON whole-message vs bounded parser/streaming; binary internal representation | Provider wire formats constrain boundary; independent internal types | Streaming may lower peak and copies, raises state-machine complexity; compact binary is not automatic wire compatibility | Require complete message admission, type/range/duplicate/fragment validation and bounded work; do not invent proprietary format | Retain JSON where required, compare bounded parser; high |
| Local HTTP/WebSocket vs MQTT vs polling | Different provider/delivery semantics; no universal transport | Persistent sessions trade steady heap for latency; polling cost and traffic can rise | Auth, version, ordering, per-field age, backpressure and offline control | Selected adapters only; benchmark feature-matched; high |
| Versioned whole-record vs multi-key or dual-generation NVS publication | Use public SDK storage through one owning service | Coalescing can reduce writes; whole records or dual generations increase transient storage | E012 durability boundary; interruption, wear, migration and explicit fault persistence tests | Choose only after durable-state contract and fault model; high |
| Native SDK HAL vs additional abstraction framework | Typed board-specific HAL with isolated raw output authority | Thin boundary can reduce dependencies; interface cost must be measured | Qualified board revision, pin conflict/reset and cache-safe closure | Existing architecture; high |
| Release compiler profile, save/restore, logging/libc and precompressed UI | E016 and pinned Agent 98 SDK constraints | Feature-equivalent map comparison; speed, stack, logging and streaming trade-offs | Retain safety checks, useful diagnostics, trust and reproducible artifact identity; no forced unsupported ISA/LTO | Ranked independent A/B experiments; high |
| Passive snapshots/counters vs unbounded tracing | Separate diagnostic and control contexts | Bounded capture avoids unnecessary formatting; tracing perturbs CPU/heap | Loss/age explicit, no mutable safety pointers; compare clean and instrumented builds | Prefer bounded production diagnostics; high |
| Public SDK security primitives vs bespoke crypto/provisioning | Maintained standard provider preferred where applicable | Verify actual linked crypto/TLS memory and flash | Peer/owner authentication, storage, release signing and recovery qualification; never reduce trust for optimization | Reject bespoke crypto absent justified requirement; high |
| Host oracle/contract tests vs isolated target stress vs physical acceptance | Complementary test layers, not interchangeable | Host cheapest; isolated target required for resource/timing; physical fixture for plant/barrier effects | Negative inputs, mutation, allocation failures, reset/rollback, independent qualified hardware verification | All applicable tiers; high |

Maintainability is favored through one owner per state, versioned interfaces and explicit decision receipts; avoid a separate framework or dependency unless it solves a demonstrated need. No new code in the product, adopted numerical parameters, provider admission, or build optimization result. All selected alternatives remain conditional on exact SDK/hardware, generated profile, licensing and matched verification. Historical Agent 98/99 and Agent 01 research already gives source routes; no duplicate research denominator.

### Progress and next action

Desk criteria 11 (relevant network/protocol investigation), 12 (defensive security implications), 18 (relevant alternatives assessed) close for bounded research only. Protocol support, complete implementation trust, SBOM/fix ancestry, actual target timing, performance and physical deployment acceptance remain explicitly unresolved. Criteria 1–18 closed: 18/26 = 69.23%. Remaining 19–26: consolidate cross-source corrections, priorities, applicable regression evidence, reproducibility, canonical branch integration and residual/final review. The historical main master is not changed. Do not merge this branch without owner authorization. Actual local checks in E021 include 22+100+88 = 210 synthetic cases and selected image/accounting rechecks; no CI run or hardware action. Keep separate from earlier case counts.


## A03-E022 — Final desk-research reconciliation, priorities and evidence audit

2026-12-25 | Source-exposed analyst; same-agent review | Input blob 27d6ac25b83516cf8d83acf49ff16fbd40b883d9 | Dedicated branch only.

### Acceptance scope and review method

Reread the owner's original 35-section directive, SHA-256 775a964045a0375bc15f8c522f59167adbf39579f2e129b47d76d9fff59aed76, in particular sections 29–34 and all 26 acceptance criteria in section 33. Close only evidenced desk work; keep requirement definition, implementation, host/target verification and physical acceptance separate. The owner's exclusions (resolved fan malfunction, factory flasher/recovery/installation reproduction) are unchanged. Normal thermal control, fan authority, maintenance, boot/storage and physical protection remain relevant. Current authority: [THM-POL-001](../../DEVELOPMENT-ROLE-POLICY.md), blob c4a7e480121e64269bf48bde2cc2bd7992f9e0e6; same-agent review is not independently staffed review. No reference code, private schemas, calibration tables, proprietary assets or credentials adopted.

Reread the complete E001–E021 checkpoint record through the GitHub connector. Extracted all 45 unique relative document links and resolved each against the dedicated branch in three batches of 15: 45/45 files available and 45/45 returned blob identities present in the prior checkpoint record. This is a navigation/hash audit, not proof of complete semantic review of every upstream report. The initial attempt to resolve all links in a single tool script exceeded the tool-call limit; batching corrected the issue, with no unresolved link failure. Reviewed the existing AC01–25 crosswalk, module ports and current role policy. Rechecked all three E021 public advisories against their maintainer pages (publication dates and titles agree); exact product dependency/fix applicability still requires final linked-profile and patch ancestry verification.

### Material additions and correction ledger

A final cross-source review identified useful existing exact-legacy evidence that previous Agent 03 summaries had not sufficiently connected. All seven following reports were directly fetched on this branch and read; they are historical primary evidence for the same V1.0.3 image (not new local code discovery).

| Source / identity | Corrected or refined interpretation | Development disposition |
|---|---|---|
| [Legacy WebSocket lifetime](../legacy-websocket-lifetime.md), c0d8acba3a3ab9f13c41dd5b47c4f6fe833fc2db; [shutdown](../legacy-websocket-shutdown.md), 9c95949c7b6786a2bd876e6eddb1374c5d007c64 | E015/E021 generic string evidence is not the strongest available legacy evidence. Selected five-image per-client copy, allocation, asynchronous admission, send/release and stop paths exist. V1.0.3 is included. Local unchecked allocation/queue paths are static concerns, not reproduced crashes or leaks. | AC18/19/20: explicit accepted-work ownership, rejected-admission cleanup, bounded stop/cancel/drain and retired callbacks; fault indication never depends on delivery. |
| [Mode restore/re-arm](../mode-restore-rearm.md), 3f4e076d277a89dded0f6f228a285e26ed7d3d8a; [fault work gate](../fault-work-gate-acceptance.md), 62ff06fab5a6ac38fca5f71f3b3789b819b0e824 | Refine E011's separate enable-like state byte: selected V1.0.3 sensor-status fault branch clears the live persisted mode record's work-gate byte; selected restore applies derived fields before its result branch. This links configuration and logical work gating, not an independent latch or actual automatic restart. | AC06/08/11/13/14: validate before publication; volatile authority must never follow restored preference; fresh deliberate start after all applicable qualifications. |
| [Legacy fault report durability](../legacy-fault-report-durability.md), 8d37816136f8c8788837aa67c84542486dc477f3 | The two selected post-clear helpers are reporting flag setters; their consumers clear before projection. The NVS dirty word is separate. Do not attribute these flag calls to persistence or imply durable fault capture. Selected sensor projection prioritizes one field, not proof of loss of another fault. | AC07/08/13/20: independent inhibition, coherent multi-fault diagnostics, explicit durable outcome and delivery status. |
| [Legacy drying time](../drying-cross-version.md), 52738ac668f1e6814d4c584aa862133a2a28ad9d | E020's timer uncertainty is narrower: all five legacy selected countdowns consume whole elapsed units and replace the baseline, discarding fractional remainder. This establishes a mathematical drift concern; not observed device drift. Completion/disable logical level commands are not physical off. | AC09/10/11/21: use an original monotonic duration contract; report remaining time separately; verify irregular scheduling, wrap, pause/cancel and restart semantics. |
| [MQTT trust](../mqtt-tls-verification.md), 4333813fd94c6042fd9786a5a61030f4ceffba90 | Detailed trust-constructor evidence is 04.x-only; cannot establish exact V1.0.3 peer identity settings. TLS resource evidence is not successful peer authentication. | AC16/18/22: verify the actual selected trust path, dependency configuration and all relevant rejection/cleanup cases. |

Preserve earlier source history; E022 is the controlling qualification for these refinements. Other corrections already established in E001–021: filename versus build timestamp (E002/E007), identical executable bootloader payloads versus distinct envelopes (E004/E020), simple hash versus authentication and erased storage versus installed state (E008), linear decode versus reachable CFG (E006/E020), nominal ticks versus measured latency and different SDK defaults (E009/E019), mutually exclusive printer tasks rather than simultaneous allocation (E010), legacy status routing versus later 04.x behavior (E011), requested length versus actual record validity and marker versus atomic generation (E012), selected Wi-Fi request versus measured allocation (E013), negative string evidence versus absent feature (E014/E015/E021), fixed-other-bytes compression counterfactual versus linked image (E016), loaded bytes versus complete static SRAM reservation (E017), arithmetic model versus actual CPU performance (E018). Use catalogue correction ledger C01–C12 and its successor reports for historical cross-agent evidence; no source rewriting, duplicate findings counted as independent discoveries, or invented threshold/gain/board mapping. E021's title/date advisory references were revalidated; no vulnerability in the OEM image or THERMION established.

### Prioritized independently usable development obligations

Reuse the existing 33-module architecture, 25 product AC domains, original SAF obligations and eight optimization receipts; this is a research crosswalk, not a new backlog or task closure. Preserve typed/versioned contracts, private mutable state, acyclic dependencies, provider substitution and exclusive output authority. Keep shared resource/timing regressions even for compatible private module changes.

| Priority / existing route | Actionable requirement | Measurable discriminator / evidence still required |
|---|---|---|
| P0 AC01–08, 11; board/hal/safety/output_gate | Qualify board identity, pin ownership, reset and independent hardware barriers; separate valid/fresh observation, intent, supervisor permit and physical effect | Actual qualified external protection and load feedback; reject stale/invalid/faulted/obsolete requests; safe initialization, STOP and revoke under lost events/flash/network contention |
| P0 AC09–10; sensor/regulation/heater/fan | Original calibration, numerics, filter and regulation selection; no OEM LUT/gain/threshold; qualified plant and cooling | Matched plant and disturbance tests, finite/range/overflow/fault handling, monotonic timing and bounded control work; no inferred safe switching limits |
| P0 AC11/13–15; modes/config/storage/update | Persistent preferences and validated fault records are distinct from live authority; durable completion, interrupted migration and staged maintenance with deliberate fresh re-arm | Missing/short/corrupt data, failed commit/retry, power interruption, rollback identity and qualified safe physical state; report receipt is not durable record |
| P0 AC12/16–18; auth/tls/api/provisioning and selected adapters | Authenticate owner/peer, scope commands, validate source and per-field epoch/age, limit frame/queue/resource work and retire sessions | Negative admission, duplicate/partial/oversized data, stale callbacks, disconnect and ownership/cancel cleanup; exact linked SDK/advisory applicability and licensing |
| P1 FW-03/04 | Same-feature full release image, independent compressed UI, retained sections, supported compiler/logging/libc/provider variants | Final linked app/map/partition fit and regression; no claim from isolated OEM resource arithmetic |
| P1 RAM-03/04 | Explicit ledger of static SRAM, stack, simultaneous lifetime/capability heap, bounded queues and transport allocations | Capability total/minimum/largest block, stack watermarks, allocation failure and session churn; no overlapping-pool summation |
| P1 CPU-03/04 | Measure short active cycles and end-to-end latency separately; compare original arithmetic and bounded scheduling, no watchdog weakening | Matched target cache/clock/profile, deadlines and jitter under adverse loads; instrumented versus clean build |
| P1 WIFI-03/04 | Selected buffer and session alternatives, bounded reconnect/scan, local-first offline operation | Controlled RF loss/RTT/throughput/reconnect distributions, DMA heap and control deadlines; no inferred RF or current saving |
| P2 AC19/22/23/25 | Maintain explicit ownership/ports, exact provenance and modular build isolation; no module-per-task requirement | Graph/include/link/contract and full-image resource regression; preserve source exposure, licenses and distinct test profiles |
| P3 AC12/20/21/24 | Versioned provider admission, bounded passive diagnostics and truthful local/web UI; independent monotonic drying session | Correct unknown versus zero, current versus target, completion versus physical off, missing/old provider fields and failed-report handling |
| P4 conditional optional alternatives | Retain only useful admitted capabilities and matched evidence; defer speculative features/dependencies | Reviewed functional need, licensing, hardware/profile fit and cost before scope expansion |

All four resource priorities are equal in importance; measure against the actual independent implementation rather than adopt OEM layout or timing. Order of execution: safety/board contract and isolated non-actuating foundation in the authorized lane; applicable host/contract tests; selected full linked profiles and matched isolated resource/timing experiments; qualified physical acceptance only after required gates. Follow the live project state and owner-approved workflow, not this branch's historical starting commit. No product task, AC, SAF, optimization receipt or physical P0 is newly closed by this desk research.

### Actual final host checks and reproducibility

Local Python 3.13.5, zlib 1.3.1. No external tools installed or vendor executable run. Used the original mounted ZIP in memory, not public CI. The bounded final checker (SHA-256 66026f9f4c6952e109ad07e5835f6e95e908c1babf19f1f370cd3ddb0f33e177) passed package counts, four unique ESP envelope checks, a deliberately corrupted application integrity negative control (rejected), six partition entries and MD5/tail, two erased store checks, four deterministic-version gzip round trips, reservation arithmetic, and 116 finite strictly monotone table entries. These are repeat checks of E001–020 plus one negative control, not new independent discoveries. Original ZIP hash unchanged. Reran the E021 published synthetic protocol model (local script SHA-256 bba2fd66fc0f2b98818a94f8982ec76e8312141c359463d207ec9647652f9c34): 22/22 fixture, 100/100 grid (6 admitted), 88/88 authority checks pass. Counts are not added a second time. Five E016 slot percentages independently agree. Cleaned residual private temporary disassembly/ELF derivatives from prior analysis; the supplied ZIP and directive are untouched. No private evidence uploaded.

An additional independently authored synthetic timing model actually executed, motivated by the new drying cross-reference: enumerate four elapsed intervals drawn from five abstract integer tick quantities, compare whole accumulated elapsed units versus sum of per-interval truncated units. 625/625 checked; 433 differ, maximum difference 3 whole units. This is arithmetic illustrating the requirement for absolute elapsed time or conserved fractional remainder, not an OEM timing measurement, a production tick setting or evidence of a device fault.

```python
from itertools import product
cases = different = worst = 0
for gaps in product((1000,1250,1500,1999,2000), repeat=4):
    lost = sum(gaps)//1000 - sum(x//1000 for x in gaps)
    assert 0 <= lost <= len(gaps)-1
    cases += 1
    different += lost != 0
    worst = max(worst,lost)
assert (cases,different,worst) == (625,433,3)
```

Final binary replay recipe (independently authored Python standard-library checker; run locally with the owner-authorized ZIP, never publish the source ZIP or extracted bytes). This compact recipe reproduces the final essential envelope/resource checks, rather than claiming an identical hash to the more extensive local checker above. Historical E006/E020 linear decoding additionally used LLVM objdump RV32 with M/C/Zicsr/Zifencei and byte matching; E009–018 document selected operand verification and limits.

```python
import gzip, hashlib, io, math, re, struct, sys, zipfile
from pathlib import Path
sha=lambda b: hashlib.sha256(b).hexdigest()
outer=Path(sys.argv[1]).read_bytes()
assert sha(outer)=='e0a51b80fba2af2ee82b10e599f02e2eb200c94690cda4a68a1c0d4e617b3c5f'
with zipfile.ZipFile(io.BytesIO(outer)) as z:
    assert z.testzip() is None
    assert sum(not i.is_dir() for i in z.infolist())==5
    with zipfile.ZipFile(io.BytesIO(z.read('出厂固件.zip'))) as n:
        assert n.testzip() is None
        blobs=[n.read(i) for i in n.infolist() if not i.is_dir()]
u={sha(b):b for b in blobs}
assert len(blobs)==33 and len(u)==26
app=u['dff7b17f1366da40e551246ea4813b050d7d0753bf4688a18e9c0c6db8efd79a']
def check(b):
    assert b[0]==0xe9 and b[23]==1
    off=24; xor=0xef; seg=[]
    for _ in range(b[1]):
        a,n=struct.unpack_from('<II',b,off);off+=8
        assert off+n<=len(b)
        data=b[off:off+n];off+=n;seg.append((a,data))
        for x in data:xor^=x
    end=(off+16)//16*16
    assert len(b)==end+32 and b[end-1]==xor
    assert hashlib.sha256(b[:end]).digest()==b[end:]
    return seg
s=check(app)
assert len(app)==1318176 and [len(p) for _,p in s]==[370848,11180,11164,880272,44592,4]
boot=[check(u[h]) for h in (
'd4321f3f93aac5205c59d49901d9c6f745481a8f7d05a34a1457e9e8ff4ae29a',
'0a45340520f536dac9fee3a658b5a3792415199fc48a0c6f1e9285d1ff7cd9d4',
'a78dd5adfdc34bbcda4d1ddeb88a82aea4c252a62876adb663be038ce8e70b48')]
assert all(x[1:]==boot[0][1:] for x in boot)
bad=bytearray(app);bad[32]^=1
try:check(bad)
except AssertionError:pass
else:raise AssertionError('corrupt image admitted')
pt=u['44a9e7571711282ceae73a5210ca53483080bab41e0229ad3b0c467e93254a92']
assert len(pt)==3072
end=0
for i in range(6):
    magic,typ,sub,off,n,label,flags=struct.unpack_from('<HBBII16sI',pt,32*i)
    assert magic==0x50aa and n>0 and flags==0 and off>=end
    end=off+n
assert end==0x400000 and pt[192:208]==bytes([235,235]+[255]*14)
assert pt[208:224]==hashlib.md5(pt[:192]).digest()
assert pt[224:]==bytes([255])*(len(pt)-224)
for h,n in (
('1f55ffcddc1fce4d4ab43d09da1f8e58730a19bf3aadd78331c3eaaa8b9b4410',20480),
('7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f',8192)):
    assert u[h]==bytes([255])*n
a,ro=s[0]
html=re.search(b'<!doctype html.*?</html>',ro,re.I|re.S)[0]
assert len(html)==194404
for level,n in ((1,47853),(3,44279),(6,40146),(9,39598)):
    p=gzip.compress(html,compresslevel=level,mtime=0)
    assert len(p)==n and gzip.decompress(p)==html
r=struct.unpack_from('<8I',ro,0x3c13a0a4-a)
assert sum(r[i+1]-r[i] for i in (4,6))==114544
f=struct.unpack_from('<116f',ro,0x3c0e65e8-a)
assert all(map(math.isfinite,f)) and all(x>y for x,y in zip(f,f[1:]))
print('PASS bounded package replay')
```

Run the appendix with assertions enabled (not python -O); use the stated Python/zlib version for exact compressed-size reproduction. No raw data printed. The compact appendix was replayed from the exact committed text during final QA: PASS. It is not an installer or firmware validator for arbitrary future packages.

### Preserved historical regression evidence

Directly reread [Stage 69 CI receipt](../agent00-stage69-ci-result.json), c390f04f003cf1285970771778c3ccbabb05891c: run 51513093976, job 159198949337, verified commit c8bf6e2c5d20ec7fcece859605508521106a4fec, completed/success; and [Stage 91 CI receipt](../agent00-stage91-ci-result.json), 09ceec144cce2e972d0640def3a2fadb9b32c783: run 51556965937, job 159342443244, verified commit d83b3f0320bd64961385459dfa2b47d61b2cacde, completed/success. The latter includes 12/12 new static SRAM reservation groups, 1170/1170 abstract re-arm edges, 12/12 traces, 25/25 selected legacy WebSocket ownership groups, 20/20 allocator/shutdown groups, 20/20 legacy drying groups, and the earlier selected NVS and primary-image checks. These are historical receipts for their tested commits, not fresh runs in this turn or independent product acceptance. Do not add cumulative receipts together or combine model counts with actual runtime tests. No CI workflow, tool, earlier receipt or regression suite modified. Current research supplement does not alter product code. No new CI needed for this doc/host-only checkpoint; private input stays local.

### Material unresolved issue disposition

All material unknowns identified by the scoped investigation are mapped to existing issue domains and evidence owners; closure here means classified and actionable, not resolved in hardware or implementation.

| Existing route | Residual / what would resolve it | Effect |
|---|---|---|
| THM-OPEN-001/004/007 | Actual board revision, typed physical net/polarity, reset/brownout/partial power, independent cutoff/stuck switch/PE where applicable, local switch/indicator behavior; qualified external evidence without unsafe energized tests | Physical deployment blocked |
| OPEN-002/003/006 | Complete original control and sensor/fault contract, role/calibration/uncertainty, actual cooling, plant, request/permit/feedback and measured independent revoke, cache-off/IRQ/event-loss/RTOS deadlines; isolated then qualified physical verification | Physical safety and actual timing open |
| OPEN-005 | Installed flash/layout/security state, authenticated boot/update/fallback, durable fault/config and interrupted migration/rollback evidence | No deployment; desk layout known only for supplied package |
| OPEN-008 | Actual protocol registration and complete session/auth/field semantics, provider capability/dialect, bounded parser and ownership behavior, access scopes, dependency security and endpoint trust; original implementation + isolated negative/interop tests | No asserted feature parity or security certification |
| OPEN-009 and eight optimization receipts | Exact linked SDK/compiler/flags/ELF/map/BSS/heap/stack, CPU and RF measurements under matched workloads, actual applicable patch/feature manifest | No claimed product resource gain or measured performance |
| OPEN-010 | Current THM-POL-001 owner-authorized original lane; source exposure/licensing/provenance; genuinely independent evidence only if claiming independent acceptance | Historical separate-staffing requirement superseded for original development; no independent claim |
| OPEN-011 | Original approved assets and accessible UI; actual implementation validation | Not a blocker to this binary desk investigation |
| Incomplete OEM reachable CFG, mixed data and indirect calls | E020 byte-coverage ledger, bounded historical and local anchors; remaining unknown semantics cannot justify copied code or safety conclusions; reopen only for a concrete material requirement not addressed by existing qualified evidence | No blanket full-decompilation/coverage claim; not a desk blocker |
| Factory programming/recovery and resolved incident | Excluded per owner; no reproduction, intervention or retained sensitive production evidence | Outside research scope |

No unresolved repository access blocker. No actual target/hardware execution, credential extraction, firmware upload, flashing, eFuse changes, or production installation. No absolute guarantee of flawlessness. Research reopening trigger: a material contradiction/new evidence, changed board/SDK/profile/provider, or a defined independent requirement whose evidence cannot be satisfied by the current record. Do not repeat binary scans merely to accumulate counts.

### Section 33 acceptance matrix (desk research only)

| # | Criterion | Current supporting evidence |
|---:|---|---|
| 1 | Artifact classification | E001 |
| 2 | Unique relevant firmware analysis | E002–008/E020; limitations recorded |
| 3 | Region coverage disposition | E006/E017/E020 |
| 4 | Hardware findings systematic | E009/E011/E019/E020 |
| 5 | Functional classification | E010/E012/E014/E015/E020/E022 |
| 6 | Thermal behavior | E009/E011/E018/E019/E022 |
| 7 | Actionable safety requirements | E019/E022, physical residuals open |
| 8 | Real-time architecture | E009/E010/E019 |
| 9 | Boot/partition constraints | E002–004/E008/E020 |
| 10 | Persistence investigation | E012/E022 |
| 11 | Protocol investigation | E013–015/E021/E022 |
| 12 | Defensive security evaluation | E008/E015/E021/E022 |
| 13 | Firmware-size alternatives | E007/E016 |
| 14 | RAM alternatives | E010/E013/E015/E017/E022 |
| 15 | CPU alternatives | E018/E019 |
| 16 | Wi-Fi alternatives | E013 |
| 17 | Modularity implications | E019/E022 |
| 18 | Technology comparison | E021 |
| 19 | Cross-source reconciliation | E007/E019–022; exact version qualification and legacy additions |
| 20 | Actionable priorities | E022 prioritized AC/receipt crosswalk |
| 21 | Reproducible verification | E006/E008/E012/E016–021 and actual E022 local checks; appendix |
| 22 | Applicable regression preserved | E022 historical receipt reread, no changed tests/receipts |
| 23 | Duplicate/obsolete/conflicting evidence corrected | E022 controlling correction ledger; history retained |
| 24 | Canonical integration | Dedicated canonical branch; commit c377345f7c1a18670ad4b4ad4d67d1ed1917ca3c read back and verified |
| 25 | Material unresolved issue disposition | E022 residual register, all existing product gates retained |
| 26 | Final review | E022 actual review, corrected checks, final appendix replay and 55/55 relative-source path/hash checks |

The final content audit, committed read-back and appendix replay close 26/26 desk criteria (100%). Initial content commit c377345f7c1a18670ad4b4ad4d67d1ed1917ca3c, blob 7063b7f4c54176d3edf43c84c90fe6c6fb8c1cab, verified by direct commit read-back. The exact published compact appendix was reproduced locally and executed successfully (PASS bounded package replay; script SHA-256 1bef2eacf336f38da80d9bc00eec0984a679c3f6a6c89d1cac30b2744b07e8c4). The 45 prior and 10 new relative-source links resolved, with all 55 referenced blob identities present. The acceptance matrix has exactly rows 1–26, and E001–E022 remain present. The final status receipt does not introduce a new technical claim or change the verified appendix. No change to main, current development stage, product acceptance or physical safety gate. This branch is the final owner-authorized research supplement; merging or modifying the canonical main master is not authorized by the branch instruction.


### Post-completion provenance audit — 2026-12-25

Reopened the exact owner directive (SHA-256 775a964045a0375bc15f8c522f59167adbf39579f2e129b47d76d9fff59aed76), including sections 32–35. Section 32 explicitly ends the improvement cycle when no known material deficiency remains within achievable scope and further repetition yields no meaningful engineering value. Reexecuted the existing local appendix (SHA-256 1bef2eacf336f38da80d9bc00eec0984a679c3f6a6c89d1cac30b2744b07e8c4) against the original mounted package: PASS bounded package replay. Reexecuted the existing protocol oracle (SHA-256 bba2fd66fc0f2b98818a94f8982ec76e8312141c359463d207ec9647652f9c34): 22 fixtures, 100 grid cases (6 admitted), 88 authority checks, all passed. These are reruns, not additional independent cases.

Repository compare exposed a provenance ambiguity: the original header's input-main SHA 974acf7e145460b56a8538d341a7772c6bf34eaf is an earlier research baseline, not the dedicated branch divergence point. Comparing against it also includes inherited unrelated development files. The observed common ancestor with main is 264dcc4a2b449b40d1bf93bf23f4a9e1f4db4a7e, whose Agent 03 document blob is 6b3f07ecef24b7787d9ff0b0b0c81ed871669ef1. At the verified pre-audit research head 286e1ab2245f220fbe9fcc4d83f62d2abcc662ff the branch was 19 commits ahead of that ancestor; the complete three-dot file difference contains only research/agent03/CONSOLIDATED-RESEARCH.md. Direct comparison from E005 checkpoint 8bdbb837d6da37d73ad8dda358c53d561cf16ca6 likewise contains only that document (18 commits). Main had continued separately; no merge or product-file modification attributable to this research lane. Header clarified, historical evidence unchanged. Do not treat this branch as a replacement for current main or merge inherited files indiscriminately.

No new material firmware research deficiency identified in these bounded checks. Desk completion remains 26/26 (100%); all original implementation, target and physical residual obligations remain. Reopening requires specific new evidence or a concrete unmet development requirement. No new CI, hardware operation or product change.


### Main integration receipt — 2026-12-25

Owner-authorized documentation transfer from `df012677d85f197abd1a390b8fa25b73a2169388` / `56da5e0c06d11e9057fd4f4a177b4bc76ae1028f` onto current main input `5686434ee40c330601541c6c4de9d0d5bf997544`. Existing E001–E004 content retained, E001–E022 and all 26 acceptance rows preserved. No proprietary input ZIP, executable, credential, vendor UI or raw disassembly transferred. Research branch retained. Original branch document remains byte-identifiable via the pinned source above. Main's master and research README provide navigation and a domain crosswalk; current project manifest records this as an unadmitted post-snapshot supplement. Historical inventory, revision counts, test receipts, safety requirements and product acceptance are unchanged.

Actual local integration rechecks: Python 3.13.5, existing package appendix SHA-256 `1bef2eacf336f38da80d9bc00eec0984a679c3f6a6c89d1cac30b2744b07e8c4` executed against the original authorized local archive — PASS bounded package replay (including corruption negative control); synthetic protocol model SHA-256 `bba2fd66fc0f2b98818a94f8982ec76e8312141c359463d207ec9647652f9c34` — 22 fixtures, 100 grid cases (6 admitted), 88 authority checks, PASS; E022 elapsed-time oracle — 625 cases, 433 differing truncated totals, maximum difference 3, PASS. These repeat previously defined models; do not increment discovery counts or infer runtime/physical performance. No new target or physical test, SDK policy change, or implementation approval.
