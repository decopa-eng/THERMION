# Stage 116 — OTA journal write ordering and persistent sequence boundary

Agent 00 / 2026-12-24. Baseline 537fd8b2589fb7700472b6839391b3e9d127c7fa. Official 04.00.00.02 image from pinned commit 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Extends [OTA integrity](ota-integrity-cross-version.md), [journal validation](ota-recovery-validation.md) and [persistence/OTA acceptance questions](agent99/R006-persistence-ota.md). No private implementation, credentials, vendor binary or physical operation.

## THM-A00-OTA-116-01 — Selected journal writer ordering

The selected writer at 0x4200fe8c builds the 0x4f544131 magic at blob offset 0, version 2 at offset 4, computes CRC-32 over the first 2280 bytes using the selected ROM crc32_le routine 0x40000628, and stores the result at offset 2280. It then calls a shared storage helper at 0x4200a1f4 with a 2288-byte record request. The local code does not identify the final NVS API symbol, prove its exact namespace/key, expose every helper branch, or demonstrate a successful durable commit. The 2288-byte in-memory journal size is not a flash write-amplification or physical erase count.

## Sequence persistence is a distinct path

At 0x42012220 a two-word sequence candidate is incremented with carry; low/high words are stored at a shared record object offsets 32 and 36, followed by helper 0x4200fc00, another helper 0x42000096, and later a call to the journal writer at 0x4200fe8c. The selected ordering therefore supports "sequence RAM update precedes journal writer invocation." It does not prove that the sequence is part of the journal blob, that the writer commits it atomically with journal records, or that separate backing stores are synchronized. This sharpens the Stage 27 statement that the relationship is unresolved.

## Read-side validation and failure behavior

The read side invokes CRC at 0x42011e8e, compares stored and calculated values, and selected invalidation helper calls ROM memset at 0x40000354 with a 2288-byte clearing extent. This is RAM invalidation behavior. It is not proof of flash erase or atomic replacement. A missing record follows a separate path. No malformed record was injected.

## Required independent acceptance

For a clean-room record, specify atomicity and durability independently: distinguish a successful write call, explicit commit result, reboot read-back, cross-record sequence coherence and authenticated origin. Design benign host interruption models at every logical boundary, classify unknown outcomes explicitly, and test repeated reset/re-entry. A CRC protects accidental corruption, not authorization. No copied schema, magic, field offsets, storage policy, or vendor numerical state accepted as THERMION design. No flash write/eFuse/OTA action, no product configuration, no physical P0 closure.

Eight selected local semantic groups are added to the pinned-image replay. CI is pending. No new full-CFG claim or resource savings. Independent Clean-Room Firmware mandatory.

**Stage 116 CI closure:** first run 51581891018/job 159425723493 failed because checker began a ROM AUIPC/JALR call pair at the JALR half; corrected entry address and [run 51582023736](https://github.com/decopa-eng/THERMION/actions/runs/51582023736), job 159426180349, commit 93d8c096626114ab94ff88891b6be6e8880d9a99 SUCCESS, with 8/8 OTA journal order groups and prior primary regressions. [Receipt](agent00-stage116-ci-result.json). Primary suite now 7,497 (530 OEM static, 8 public SDK source, 6,953 synthetic/abstract, 6 arithmetic). No target/flash operation or durability proof.

**Stage 117 refinement:** [NVS BLOB transaction research](ota-nvs-blob-transaction.md) establishes pinned SDK set_blob write-through and commit no-op semantics; Panda helper identity remains unresolved and no durability/power-cut claim is made.
