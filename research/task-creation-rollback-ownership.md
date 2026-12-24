# Stage 94 — Dynamic task creation, failure rollback and ownership accounting

Agent 00 / 2026-12-24. Primary image: [official 04.00.00.02](https://github.com/bigtreetech/Panda_Breath/blob/2b9596864c24d57048f6ae2f8554dceb617c3241/Firmware/04.00.00.02/panda_breath_04.00.00.02.bin), blob `5ec0b14457892932d9faf7d2a1d7c184c2e8513e`, 1,233,184 bytes. Starting THERMION snapshot: be501db0cc18ebdf43fe2333a0f01f72714c8367. Extends [Stage 32](task-resource-inventory.md), [Stage 50](task-notification-resource.md), [Stage 93](task-termination-reclaim.md). Public SDK v5.3.3 [task creation contract](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/esp_additions/freertos_tasks_c_additions.h#L152-L280), source blob ec2236b87acabd023236d7e91a5ec78ce63d551b. Research-only; no OEM code, disassembly or binary bytes transferred.

## New primary observations

Selected dynamic creation entry 0x420e7cc0 preserves the requested stack size and passes it directly to the allocator at 0x420e7d14 (target 0x420e62ee). No scaling in this selected route. First null-result gate leads to failure return -1. Successful stack allocation reaches a second request of 336 bytes at 0x420e7d34/38; second null-result gate reaches the release of the first allocation at 0x420e7d70/72, target 0x420e62fc, then the same failure return. Successful second allocation passes length 336 and zero to the call pair at 0x420e7d46/4a (target 0x40000354, zero-initialization candidate); selected stack pointer store at 0x420e7d5c is at TCB offset 48. Initialization call pair 0x420e7d5e/62 (target 0x4038b05e) precedes ready-list candidate call 0x420e7d68 (target 0x420e722a) and success return 1. This sequence is consistent with the public non-SMP, downward-stack branch of the pinned SDK. Neither helper body was exhaustively traced in this stage. No assertion of all allocation failures, externally published handles, or actual runtime memory state.

Stage 93 selected ownership byte +333 and the dynamic disposal route corroborate two distinct allocations; zeroing of the selected TCB region is consistent with dynamic ownership value zero. This does not establish the layout or allocation size for THERMION's target SDK or arbitrary static tasks.

## Conditional resource arithmetic

Stage 32 selected 04.x direct-site stack literals sum to 58,880 B (16 sites). If each of these sites uses this dynamic route exactly once, the selected TCB payload subtotal is 16 × 336 = 5,376 B and the combined requested payload is 64,256 B. Selected BLE pair: 7,168 + 672 = 7,840 B; selected OTA pair: 10,240 + 672 = 10,912 B. These are hypothetical site sums, not simultaneous use, measured heap, guaranteed reclaim, actual incremental savings or production stack sizing. Six unresolved stack arguments, allocator rounding/metadata, TLS, task-local resources, buffers and concurrency excluded. In particular task-exit acknowledgment must not be equated with completion of idle reclamation.

## Verification receipt

Executed connector-side mixed-width operand and direct transfer checks against a newly fetched pinned OEM image; no uploaded executable bytes. 9/9 selected groups PASS:

- PASS — primary identity and size
- PASS — stack argument preserved and passed to allocator
- PASS — first allocation null gate and failure return
- PASS — TCB allocation size and same allocator
- PASS — second allocation null gate
- PASS — TCB zero initialization arguments
- PASS — stack pointer store at TCB plus 48
- PASS — initializer and ready publication order
- PASS — second allocation failure releases stack

Executed 16/16 original abstract cases covering two allocation outcomes, immediate versus self deletion, and idle service/no service; asserted failure leaves no allocation, immediate/serviced deletion releases both, self deletion without idle service leaves both owned, exit acknowledgment distinct from reclaim. This is a finite synthetic accounting model, not execution of OEM code or an RTOS test. No independently rerunnable checker or GitHub Actions result for Stage 94 yet; previous Stage 93 CI count remains 6,897 and is not incremented by these connector-side checks.

## Independent handoff objectives

- Require explicit owner and failure rollback for every separately allocated task resource; do not expose a usable handle until admission succeeds. Verify independently on the target SDK.
- Distinguish worker exit, cleanup acknowledgment, and actual memory recovery. Reject unsafe duplicate starts while a previous generation is still draining; use separate generation identifiers.
- Measure like-for-like stack requested, task-local allocations, heap capabilities, minimum-ever free heap, largest fit, allocation failures, idle scheduling and control deadline latency. No stack cuts or resource savings asserted.
- Preserve independent clean-room separation. No reference layout, address, allocation value or implementation becomes a THERMION implementation constant. All physical P0 gates remain OPEN; no target execution, firmware deployment or hardware energization.

Next: independently verify initialization/helper contracts and target SDK compatibility, then close remaining distinct primary gaps rather than repeating allocation/deletion scans.
