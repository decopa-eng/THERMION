# Stage 71 — Local action record ownership and bounded delivery evidence

Ajan 00 / 2026-12-24. Official 04.00.00.02 application image pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](local-action-record-ownership-evidence.json). This is a targeted follow-up to Stage 66 and Stage 60, not a renewed broad SDK survey. No reference implementation or executable bytes transferred.

## THM-UI-013 — Bounded producer and record admission

A mixed-width direct-transfer inventory finds one selected incoming call to the record producer, the previously identified long-event route. The producer rejects unsigned type values above ten and type nine; an optional non-null field is passed to the ROM strlcpy candidate with a capacity of 64, with its returned source length required to be at most 63 before insertion. Public [ESP32-C3 ROM symbols](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld) corroborate strlcpy, memset and memcpy entry identities. Null optional data follows a separate route. The selected capacity test compares depth for equality to eight, not a general corruption check. On full or invalid input the local function exits without a delivery acknowledgment. No actual loss, corruption or external trigger reproduced.

## THM-UI-014 — Static ring-like insertion and initial state

The selected protected insertion reads depth, increments the sequence word, loads a separate index candidate, adds depth, masks to three bits, multiplies by 76 and copies one record into the resulting location. The depth increment is published after the copy. This is consistent with insertion into an eight-slot ring-like structure, but a dequeue/head-update consumer is not yet resolved. The selected 608-byte span and the sequence, depth, head candidate and notification words are wholly contained within the previously verified 04.x application BSS clear interval (Stage 61). This corroborates initial zeroing on that startup path, not runtime occupancy, all reset classes or preservation through reboot. No dynamic allocation is established for this selected span.

## THM-FAULT-013 — Adjacent state is not notification consumption

An adjacent word receives a direct store through a separate helper. Exactly one selected incoming transfer was found to that helper. The caller writes the same incoming value to another nearby word before the helper and calls a separate routine after it. Neither local path demonstrates a notification read or clear. A bytewise screen of the six mapped segments for the record base and four control-word addresses finds no embedded literal matches; the selected adjacent full-width base materialization occurs once. The earlier notification producer evidence remains authoritative. These bounded negative results cannot exclude indirect or nonadjacent materializations, aliases, memory-loaded pointers or unreachable code. The consumer, clearing semantics and delivery completeness remain OPEN.

## THM-UI-015 — Independent acceptance boundary

Separate admitted intent from queued, consumed, acknowledged and durable state. An independently authored system should validate queue ownership, capacity invariants, explicit overflow reporting, reset recovery and bounded delivery without relying on the vendor record layout. Keep safety permission independent of non-safety notifications and UI delivery. No vendor limits or layout adopted. Host-only checker verifies selected static anchors, direct-transfer inventory and BSS containment; no target execution, physical safety acceptance or deployment. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51521229598](https://github.com/decopa-eng/THERMION/actions/runs/51521229598), job 159225286904, exact commit 9d29cfcdecb57ee1cddb62caa72a16ce4f19f339. Completed successfully; 11/11 new selected static checks and all prior regression groups passed. [CI result](agent00-stage71-ci-result.json). No actual consumer or physical verification.

**Stage 72 follow-up:** [THM-UI-016–017 / THM-FAULT-014](local-action-address-provenance.md) extends the screen to bounded branch and call-preserved register provenance. Recovers the known depth load/store missed by linear reset; no additional consumer or clear candidate.
