# Stage 95 — Initial task state, handle publication and ready admission

Agent 00 / 2026-12-24. Pinned official 04.00.00.02 image, source commit 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Starting THERMION snapshot 873cc88777fa2022bb0c9f98281828b02e1a8508. Extends [Stage 94](task-creation-rollback-ownership.md), [Stage 93](task-termination-reclaim.md) and Stage 46. Public SDK corroboration: [task initialization and ready admission](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L989-L1310), source blob 368a20599fd5b27e438d4dc885b5b5355bfe1ee5. No vendor code or binary transferred.

## New selected observations

| Group | Evidence and bounded interpretation |
|---|---|
| Stack fill | 0x4038b064/6c/86: stack pointer from TCB +48, fill value 165, same ROM call 0x40000354 as Stage 94 zeroing; consistent with stack-fill contract. |
| Top alignment | 0x4038b08e–98: depth minus one, base addition, mask -16 and store TCB +68. Selected high-address calculation, not actual remaining stack margin. |
| Name bound | 0x4038b0a0/ae/ba: 16-byte bound, name offset +52, terminator +67. Not a proposed product name limit. |
| Priority | 0x4038b0be/c0/e8/ec: bound 24, assertion path otherwise, current and base priority at +44/+72. No recovery/clamping on an assertion-return path proved. |
| List ownership | 0x4038b0e4–112: list items +4/+24, event sort value 25 minus priority, owner pointers +16/+36. |
| Context and handle | 0x4038b11e/126/128/12c: context initializer candidate, returned top at +0, optional handle output after initialization, before caller invokes ready admission at 0x420e7d68. |
| Ready counter | 0x420e7238/44/50/52: enters selected critical section, increments task count. |
| First task lists | 0x420e7264/6a/70: 500-byte span stepped by 20, consistent with 25 ready lists. Separate list initialization calls present. |
| Ready insertion | 0x420e7320/24/34/38/3a: link/container writes and ready-list count increment. |
| Preemption | 0x420e7340–62: scheduler-state gate and strict higher priority comparison, selected yield helper then critical exit. No dispatch latency measured. |

The optional task handle store occurs before ready-list publication, not after the creation API returns. This narrows the Stage 94 open handle-publication boundary. A running scheduler may dispatch a newly created higher-priority task before the creator continues; this is consistent with public SDK semantics, not a measured OEM runtime sequence. Independent application admission should use an explicit lifecycle handshake and not infer a fully initialized application resource solely from a non-null task handle. Avoid duplicate generations or assuming task-return ordering; retain fault and cancellation handling. This is a proposed independent acceptance objective, not an approved implementation.

The selected full-stack fill and TCB initialization incur work proportional to requested stack bytes plus a fixed TCB size; no cycle measurement or optimization benefit inferred. Static allocation may avoid dynamic heap fragmentation but still consumes memory and initialization time; no replacement policy adopted. The Stage 94 336-byte TCB is specific to the observed image, not the target SDK ABI.

## Evidence and replay

Ten new selected static groups independently checked by connector-side mixed-width operand/transfer decoding of a newly fetched pinned image, all PASS. [Replay tool](../tools/verify_agent00_task_creation.py) now includes nine Stage 94 groups and 16 Stage 94 abstract accounting cases plus ten Stage 95 groups, with source SHA-256 validation against the manifest. Stage 94 groups are regression coverage, not newly discovered findings. GitHub Actions outcome must be recorded separately; no claim of successful runner execution yet. No hardware energization, target execution, measured memory/CPU savings or physical P0 closure.

Next: verify the port-context initialization and actual target SDK contracts, then consolidate distinct residual gaps; do not repeat these selected scans.
