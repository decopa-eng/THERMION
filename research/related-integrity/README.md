# Auxiliary firmware integrity audit — consolidated

Date: 2026-12-24. [Source inventory](../related-products.json) preserves earlier evidence; this audit adds the missing 30 whole-file SHA-256 computations. Four batches record the actual reads and independent computation, with the earlier six verified records retained. Batch 04 intentionally repeats one exceptional image.

| Metric | Result |
|---|---:|
| Distinct ancillary application images | 36 |
| Total file bytes | 53160624 |
| Whole-file SHA-256 recorded | 36/36 |
| ESP XOR | 36/36 |
| Embedded SHA-256 matches declared image prefix | 36/36 |
| Strict end-of-file boundary after 32-byte digest | 35/36 |

## Exception: PandaSensePro 01.00.00.00

The exact blob `4604b9ee8f984c088532dd4810f9fcb8463dfef8` was fetched twice. Full file 1,463,840 bytes. Digest begins at offset 1,457,968; the declared image prefix SHA-256 matches the following 32 bytes. Remaining 5,840 bytes are neither all FF nor all zero. Whole-file SHA-256 `e1fc395ba0475073042e40891f20d6d9bf1fc297c75e29480bf157cbe826cb88`. The strict boundary test remains false. The trailer format, authenticity, purpose and safety are not established; do not strip or deploy it. Batch 03's false result refers to combined hash-and-boundary validation, not a demonstrated hash mismatch.

All 36 selected ancillary files have an embedded digest match, but this does not authenticate their publisher. Together with the six primary Breath images in the primary manifest: 42 distinct images, 60,481,824 bytes, 42/42 XOR and embedded digest matches, 41/42 strict image boundaries. Counts exclude Releases-only assets and duplicate paths. No signatures, secure boot state, physical operation or hardware safety verified.

[Final machine-readable manifest](manifest.json); [offline verifier](../../tools/verify_related_images.py). Place official repository checkouts under one local root, each named after its repository (for example PandaTouch). No downloads or flashing performed by the tool. The Python wrapper itself has not been separately executed here; actual hash and boundary computations ran in connector JavaScript using SHA-256 known-answer tests.

The auxiliary source manifest remains historical (six hashes recorded when created); this audit supersedes the earlier outstanding-hash count.
