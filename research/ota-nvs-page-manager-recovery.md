# Stage 120 — ESP-IDF 5.3.3 PageManager restart recovery and duplicate-version resolution

Agent 00 / 2026-12-24. Baseline 8ba4103ace921004dc7bab7ad4b9593ce0540a06. Exact public upstream tag v5.3.3, verified tag object 93b06e4ddc4fe7654ab53ad901ade1b6ac954051, commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. Target firmware manifest reports 5.3.3-dirty. Extends Stage 119; this does not map the opaque Panda helper to an NVS API symbol.

## THM-A00-OTA-120-01 — Power-loss duplicate resolution is explicit

The pinned PageManager source sorts valid pages by ascending page sequence; the most recent page is at the back of the ordered list. On initialization it explicitly documents the power-loss case in which a new item has been written but the old item has not yet been erased. It scans the last item on the newest page and attempts to erase an older matching key/chunk from earlier non-FREEING pages. For BLOB_INDEX records, if no same-format duplicate was removed, there is a fallback that tries to remove the prior-format BLOB record with the same namespace/key/chunk. This is a concrete compatibility/recovery path, not a power-loss test result.

Within an active page, the entry-table loader detects duplicate item identity and, when the duplicate is earlier than the current item, erases the earlier span. Source comments say datatype is not used in the hash identity; this is why a newer BLOB_INDEX can supersede an older legacy BLOB for the same namespace/key. Illegal entry states and inconsistent headers also trigger span erasure; errors can invalidate the page or propagate.

## THM-A00-OTA-120-02 — Interrupted page compaction recovery

Normal page reclamation activates a destination page, marks a victim page FREEING, copies live entries, then erases the victim and returns it to the free-page list. On startup, PageManager detects a FREEING page, prepares/activates a new page as needed, copies remaining entries from the interrupted victim, and erases it. The source checks return values for activation, copy and erase; an error returns from PageManager::load. This differs from the blob orphan-cleanup helpers in Stage 117, which return void and do not propagate erase failures.

## Bounded cut-point classifications

Seven source-backed locations are recorded: before new BLOB data; during new data; after all data but before BLOB_INDEX; after new index before old index removal; legacy BLOB to new BLOB_INDEX replacement; interrupted FREEING-page compaction; and illegal/partial entry recovery. These do not model flash program granularity, page-state bit transitions, erase failure, brownout ramp, SPI bus state or power-on timing. Successful recovery depends on the underlying flash operations completing. The vendor's dirty SDK may differ from the public tag.

## Verification delta

The v5.3.3 pinned-source checker had passed 16/16 groups in [Stage 119 run 51586624038](https://github.com/decopa-eng/THERMION/actions/runs/51586624038). Eight further source-contract assertions now cover sequence ordering, duplicate resolution, legacy BLOB fallback, FREEING-page recovery, compaction order and illegal entry handling. [Stage 120 CI run 51587085855](https://github.com/decopa-eng/THERMION/actions/runs/51587085855), job 159443060637, exact checker commit 8ba4103ace921004dc7bab7ad4b9593ce0540a06 succeeded with 24/24 v5.3.3 NVS source-contract and recovery groups. [Receipt](agent00-stage120-ci-result.json). The public signed release tag is a version-matched baseline, not proof that the device's dirty working tree is byte-identical. No flash simulator, target runtime, physical power-cut test, binary API binding, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
