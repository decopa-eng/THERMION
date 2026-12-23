# Primary firmware segment fingerprints and exact IROM overlap

2026-12-24 — pinned official Panda_Breath 2b9596864c24d57048f6ae2f8554dceb617c3241. [Machine-readable evidence](primary-fingerprints-evidence.json). Only six primary application images used. Existing manifest already contained full and embedded digest verification; this pass independently repeats it and adds segment-level fingerprints and pairwise comparison.

## THM-BIN-001 — integrity and header contract
7,321,200 bytes fetched. 6/6 full-file SHA-256 match the existing manifest; 6/6 embedded SHA-256 and 6/6 ESP XOR match. SHA-256 known-answer tests for empty input and abc pass. 36 segment SHA-256 calculated. All 12 IROM/DROM payload offsets and virtual addresses agree modulo 65536. This is a file alignment observation, not a physical MMU/partition proof. All non-RTC segment fingerprints differ; six four-byte final segments have identical digest. All headers identical except entry point (1.x 0x40380438, 04.x 0x403802d8). Public [ESP-IDF v5.3.3 image header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/bootloader_support/include/esp_app_format.h) maps chip ID 5 to ESP32-C3, SPI mode 2 to DIO, flash size code 2 to 4 MB, speed nibble F to source-clock divider 1. Full min/max revision fields 3/199; legacy min field 3. These are header declarations, not measured physical flash size, source clock frequency or silicon revision. Embedded digest is not a signature.

## THM-BIN-002 — pairwise IROM fingerprints
Each source IROM divided into non-overlapping complete 64-byte blocks. Target searched at every 2-byte offset, retaining all rolling-hash candidates and accepting only exact byte equality. A source block counts once even with multiple target occurrences. Both directions computed for 15 unordered pairs (30 directed results). Trailing partial blocks excluded. Includes SDK/application code and padding if any. Not a code ownership or semantic similarity metric.

| Source | Target | Forward match | Reverse match |
|---|---|---:|---:|
| 1.0.1 | 1.0.2 | 7478/13346 (56.03%) | 7430/13343 (55.68%) |
| 1.0.1 | 1.0.3 | 4551/13346 (34.10%) | 4628/13754 (33.65%) |
| 1.0.1 | 1.0.4 | 4527/13346 (33.92%) | 4540/13867 (32.74%) |
| 1.0.1 | 1.0.5 | 4527/13346 (33.92%) | 4597/13855 (33.18%) |
| 1.0.1 | 04.00.00.02 | 417/13346 (3.12%) | 423/14905 (2.84%) |
| 1.0.2 | 1.0.3 | 4552/13343 (34.12%) | 4628/13754 (33.65%) |
| 1.0.2 | 1.0.4 | 4525/13343 (33.91%) | 4539/13867 (32.73%) |
| 1.0.2 | 1.0.5 | 4525/13343 (33.91%) | 4597/13855 (33.18%) |
| 1.0.2 | 04.00.00.02 | 437/13343 (3.28%) | 423/14905 (2.84%) |
| 1.0.3 | 1.0.4 | 5649/13754 (41.07%) | 5605/13867 (40.42%) |
| 1.0.3 | 1.0.5 | 5648/13754 (41.06%) | 5643/13855 (40.73%) |
| 1.0.3 | 04.00.00.02 | 427/13754 (3.10%) | 423/14905 (2.84%) |
| 1.0.4 | 1.0.5 | 6326/13867 (45.62%) | 6327/13855 (45.67%) |
| 1.0.4 | 04.00.00.02 | 443/13867 (3.19%) | 423/14905 (2.84%) |
| 1.0.5 | 04.00.00.02 | 442/13855 (3.19%) | 424/14905 (2.84%) |

The 1.x internal forward matches range 33.91–56.03%; 1.x to 04.x forward matches range 3.10–3.28%. This supports treating 04.x as a separate binary-analysis family, consistent with SDK and control architecture changes. It does not imply that the remaining bytes represent changed functionality: relocation, instruction scheduling, compiler/SDK version and code layout can change exact bytes. Cross-family reuse should not be assumed from this metric.

## THM-BIN-003 — method corroboration
Second independent candidate index based on the first four exact bytes, followed by full comparison, repeated 1.0.1/1.0.2 and 1.0.5/04.x in both directions. All four counts agreed. Five synthetic cases passed: duplicate source blocks counted independently, odd target offsets excluded, partial blocks excluded, short source, differing bytes after identical prefix rejected. Two SHA known-answer checks passed. New offline reproduction script uses hashlib and prefix indexing; its CLI has not yet been executed against the local upstream checkout in this session. Connector JS executed on the actual six BIN streams, including the selected independent repeat. Evidence stored without original bytes.

## Research implications
Prioritize common 1.x control neighborhoods for cross-version corroboration; analyze 04.x separately with its matching SDK. Fingerprints enable exact regression checks on research inputs, not safety acceptance. No changes to language/SDK choice, production thresholds or hardware. No physical P0 closure. No other firmware project consulted in this pass.
