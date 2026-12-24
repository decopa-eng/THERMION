# Stage 51 — Queue allocation, semaphore and mutex priority paths

Ajan 00 / 2026-12-24. Official 04.00.00.02 application BIN pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](queue-mutex-resource-evidence.json). Selected static operand/branch checks and public SDK comparison; no vendor implementation, raw binary or disassembly distributed.

## THM-RES-077 — queue control allocation and reset

The selected dynamic queue create entry at 0x420e68fa rejects zero length, checks the high half of the unsigned length × item-size product and guards the additional 84 bytes. Its selected allocation wrapper requests capability 2052 (internal/8-bit). On success it places item storage immediately after the 84-byte object when item size is nonzero, records length at +60, item size at +64, clears the static allocation flag and resets the queue. The selected reset clears message count at +56, initializes read/write and tail positions, sets both lock bytes to -1 and initializes the two waiting lists on new-queue creation. The static creation path checks the same 84-byte structure size and sets the static flag. These match [public queue creation and reset](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/queue.c). Eighteen bounded direct transfers to the selected dynamic creation entry were found; indirect calls, other APIs and live instance counts are not established.

## THM-RES-078 — revised lwIP mailbox allocation arithmetic

Stage 35 resolved a separate eight-byte mailbox wrapper and four-byte queue items, but excluded the queue control structure. Stage 36 assigned the six-slot mailbox to per-netconn receive storage. The exact Stage 35 queue creation target is now corroborated.

| Selected mailbox | Slots | Payload storage | Queue request | Wrapper + queue requests |
|---|---:|---:|---:|---:|
| TCPIP core | 32 | 128 B | 212 B | 220 B |
| Per-netconn receive | 6 | 24 B | 108 B | 116 B |

These are calculated requested sizes, assuming the selected creation path reaches allocation, not actual allocator block costs, simultaneous residency or measured heap. Message/pbuf payloads, metadata, alignment, additional mailboxes and task costs are excluded. The earlier 136-byte core sum was a deliberately incomplete subtotal, not a conflicting measurement.

## THM-RES-079 — mutex and semaphore ownership

The selected dynamic mutex wrapper at 0x420e6896 requests length 1 and item size 0, clears holder, head discriminator and recursive count, then calls the selected generic send to establish initial availability. A separate static wrapper uses the static creation path. The selected counting-semaphore wrapper checks nonzero maximum and initial count not greater than maximum, then creates a zero-item-size queue and stores the initial count. The diagnostic-linked semaphore take decrements available count; for a mutex (null head discriminator) it calls the helper incrementing the current TCB held-mutex count at +76 and stores the current holder. If blocked on a mutex the selected path calls the inheritance helper. A timeout-related priority adjustment call was found, but its body was not traced. The selected queue copy helper handles zero-size items without payload copies; on mutex give it calls disinheritance and clears the holder before incrementing availability. For data items, selected front/back copy, circular wrap and overwrite count adjustment are present. Public [queue.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/queue.c) corroborates these roles. No runtime ownership or semaphore latency measured.

## THM-RES-080 — priority inheritance and restoration

The selected inheritance entry 0x420e7ffe compares holder and current-task priorities (+44). It updates the holder priority when lower; for a holder already on the ready list it removes/reinserts the item and updates the ready bitmap. The selected disinherit entry 0x420e7f0a verifies current holder and nonzero held count, decrements the held count at +76, and when the count reaches zero and current differs from base priority (+72), restores base priority with selected ready-list and bitmap updates. These match [public FreeRTOS task priority functions](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c). No guarantee of bounded priority inversion, deadlock freedom, timeout restoration or measured contention follows. Independent acceptance: benchmark matched-capability allocation costs, queue payload copying, lock wait/hold times and priority-inversion scenarios with isolated simulated thermal workloads; preserve ownership, backpressure, event ordering and independent safety requirements. No queue replacement, production policy, firmware modification, target operation or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 52 follow-up:** [THM-RES-081–084](mutex-timeout-event-group.md) corroborates the selected timeout adjustment body and Event Group lifecycle. Former-priority ready bitmap consistency after timeout is an open static review concern, not a reproduced fault.
