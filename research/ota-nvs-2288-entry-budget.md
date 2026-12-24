# Stage 121 — Conditional NVS entry budget and partition-write shape for the OTA journal buffer

Agent 00 / 2026-12-24. Baseline 9f3a062cd9815b3f7e7e6e2292b525ff4dfb97bc. Signed upstream ESP-IDF v5.3.3 tag commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. Extends Stages 119–120. [Structured evidence](ota-nvs-2288-entry-budget-evidence.json).

## API binding closure

Stage 122 resolved the shared helper as an NVS nvs_set_blob call by matching direct branch destinations, argument flow, NVSHandle virtual slot +12 and the upstream ESP-IDF v5.3.3 declaration. The caller passes exactly 2,288 bytes for ota_journal_v2; ota_status_seq is a separate 8-byte BLOB. This is a strong static binary/source correlation; the vendor-reported 5.3.3-dirty tree may differ from signed upstream v5.3.3, and no ELF symbols or target run were available.

## One-chunk entry geometry

Pinned NVS geometry is 32-byte entries, 126 entries per page, and 4,000-byte maximum chunk payload. For the binary-confirmed 2,288-byte BLOB:
- payload entries: ceil(2288/32) = 72;
- rounded payload capacity: 2,304 bytes, of which the last entry has 16 bytes of 0xFF tail padding;
- one BLOB_DATA metadata entry plus one BLOB_INDEX entry;
- minimum total: 74 entries.

An otherwise empty page can fit those 74 entries, leaving 52 entry slots. The source writes new BLOB_DATA chunks first and then BLOB_INDEX. If the current page has insufficient tailroom, the blob is split across chunks/pages; the metadata cost becomes 73 + k entries for k data chunks. The NVS API binding and payload length are now established statically; the actual partition occupancy, free-tail position, and fragmentation remain unknown.

## Partition abstraction write-call shape

For a single chunk and an initially empty page with BLOB_INDEX remaining on that same page, Page::writeItem yields three single-entry writes (BLOB_DATA header, padded tail entry, BLOB_INDEX entry) plus one bulk data write (2,272 bytes): four NVSPartition::write calls carrying 2,368 bytes total.

The entry-state table stores 2-bit states, 16 entries per 32-bit word. The BLOB_DATA header, tail entry and BLOB_INDEX each update one state word; the 71-entry bulk range spans five or six state words depending on the starting slot. Across all 53 valid start positions for a contiguous 74-entry allocation in a 126-entry page, this gives 8–9 write_raw state-word calls (32–36 bytes). Combined with payload calls, the conditional partition-abstraction total is 12–13 API write calls and 2,400–2,404 requested bytes.

This is deliberately not called flash write amplification. Page activation/header writes, old-value coexistence, page compaction/reclaim, encryption-layer behavior, flash alignment/transactions, erase counts and actual physical program operations are outside the model. State-table writes may update the same word repeatedly; no coalescing is assumed.

## Fragmentation cases and risk boundary

Each extra BLOB_DATA chunk adds one chunk header; BLOB_INDEX remains one entry. The data entry count and state-table word count are page-position dependent. If the first chunk leaves less than one entry of tailroom, the writer marks the page full and requests a new page before writing the index. Therefore, even a single data chunk does not prove the index shares the same page in every real layout.

The host checker now verifies source-level entry/data/state-table call paths, 53 legal contiguous start positions for a 74-entry one-page fit, the 8–9 state-word write range, and 8 fragmentation metadata cases. [Stage 121 CI run 51587899156](https://github.com/decopa-eng/THERMION/actions/runs/51587899156), job 159445741856, checker commit 9f3a062cd9815b3f7e7e6e2292b525ff4dfb97bc succeeded: 29/29 NVS source/recovery groups, 53/53 page-start placements, 8/8 fragmentation cases. [Receipt](agent00-stage121-ci-result.json). No claim of flash endurance, measured RAM/CPU cost, target execution or physical P0 closure. Independent Clean-Room Firmware mandatory.

**Stage 123 journal integrity extension:** the confirmed 2,288-byte `ota_journal_v2` BLOB has a 32-bit magic at offset 0, format version 2 at offset 4, a 4×568-byte record array, and CRC32-LE over bytes [0,2280) stored at offset 2280. The final four bytes remain unexplained. See [Stage 123](ota-journal-schema-integrity.md).
