# Stage 52 — Mutex timeout adjustment and Event Group lifecycle

Ajan 00 / 2026-12-24. Official 04.00.00.02 application BIN pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](mutex-timeout-event-group-evidence.json). Selected local static operands, diagnostic references and public SDK comparison. No proprietary implementation, disassembly or executable bytes distributed.

## THM-RES-081 — timeout priority adjustment and ready bitmap review

Stage 51's semaphore timeout call at 0x420e7090 reaches 0x420e77f8. Diagnostic references identify the public vTaskPriorityDisinheritAfterTimeout contract. The selected helper rejects null holder, asserts nonzero held-mutex count (+76), computes max(base priority at +72, highest remaining waiter priority), compares with current priority (+44) and changes it only when exactly one mutex is held. It checks that the holder is not the current task, updates the priority and, when the event-list value is not reserved, updates that value. For a task on the former-priority ready list it removes and reinserts the list item and updates the ready bitmap. This matches [pinned tasks.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L5225-L5330).

Important static review concern: after the priority store at 0x420e787a, the selected path reloads the new priority at 0x420e78b0; the empty-list bitmap clear and subsequent set use this reloaded value. The pinned upstream function likewise calls portRESET_READY_PRIORITY with pxTCB->uxPriority after assignment. The old-priority bit's correctness is not proven. Record this as an independent scheduler invariant test item, not a reproduced fault, and do not import or modify vendor code. Multiple-held-mutex behavior and complete lock graph remain open.

## THM-RES-082 — Event Group allocation and bit contract

Selected dynamic create 0x420e60ac requests 36 bytes through the same internal/8-bit allocation wrapper corroborated in Stage 51. On success it zeros the bit word at +0, initializes the waiting list at +4 and clears the static-allocation flag at +24. The selected wait and set entries check the reserved high byte, and wait rejects a zero request. The observed mask 0x00ffffff provides 24 application bits. The three selected control flags are clear-on-exit (0x01000000), unblocked-by-set (0x02000000) and wait-all (0x04000000), consistent with [public event_groups.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/event_groups.c#L59-L85). The 36-byte request is not an allocator block cost or full waiter memory footprint.

## THM-RES-083 — wait and timeout paths

The selected wait entry 0x420e61a0 suspends scheduling, reads event bits and tests the requested intersection. Any-bit waits accept nonzero intersection; all-bit waits require equality with the requested mask. If already satisfied it conditionally clears requested bits; an unsatisfied zero-timeout wait returns without blocking. Otherwise the selected path attaches the request and control flags to the waiting list with the timeout argument, resumes scheduling and conditionally yields. On return it checks the unblocked-by-set flag, rechecks current bits on the timeout path under a critical section, conditionally clears matching bits, and strips the high control byte from the return value. Selected call inventory:

| Direct transfer | Mask | Clear | All | Timeout ticks |
|---|---:|---:|---:|---|
| 0x4200900c | 1 | 1 | 0 | 200 |
| 0x42015f0c | 4 | 1 | 1 | 0 |
| 0x420163f0 | 2 | 0 | 1 | computed |
| 0x42016d24 | 1 | 0 | 1 | 0xffffffff |
| 0x42069962 | unresolved | unresolved | unresolved | unresolved |

The first row corroborates the earlier selected thermal/application loop wait. Stage 48 establishes the selected 04.x nominal 1-ms OS tick, so 200 ticks corresponds nominally to 200 ms. It is not measured elapsed time, guaranteed wakeup latency, control period or a physical safety limit. Other caller roles are not assigned. The direct scan excludes indirect transfers.

## THM-RES-084 — set/clear/delete and independent acceptance

Selected set 0x420e60d2 ORs the input mask into the group, traverses waiting entries, tests any/all policy, accumulates the clear-on-exit masks, and invokes the unblock helper with the unblocked-by-set control flag. After traversal it clears the accumulated bits, resumes scheduling and returns current bits. This corroborates aggregate clearing after waiter processing, not a bound on the number or duration of wakeups. Clear 0x420e6034 returns the previous bit word and stores the masked result under a critical section. Delete 0x420e5fb0 suspends scheduling, repeatedly unblocks waiting entries with the control flag, resumes and frees only the selected dynamically allocated object. These match the public [Event Group lifecycle](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/event_groups.c#L331-L700). No universal lifetime safety or event counting guarantee: repeated sets of the same bit do not form a payload queue.

Independent acceptance: test scheduler bitmap/list consistency after single-mutex timeout, multiple-held-mutex timeout and release permutations; test multiple any/all waiters, clear-on-exit aggregation, timeout races, deletion ownership and wakeup latency on an independently qualified isolated test target. Preserve independent physical protection. No production priority, timing or event mechanism changes selected, no runtime measurement, firmware build, target execution or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 53 follow-up:** [THM-RES-085–088](task-delay-timeout.md) corroborates selected relative delay, wrap-aware delayed-list and timeout paths, plus a conditional five-tick application-loop delay. Neither the 200-tick event timeout nor five-tick delay establishes a fixed control period.
