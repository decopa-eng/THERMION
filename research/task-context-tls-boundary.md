# Stage 96 — RISC-V initial context and thread-local storage boundary

Agent 00 / 2026-12-24. Official 04.00.00.02 application at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Starting THERMION snapshot 943003a4247fcebed7c4761e05b0902af04fb661. Extends Stage 95. Public SDK v5.3.3 [RISC-V port](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/portable/riscv/port.c#L198-L425), blob 646fa7686ec5be0c2265ee5af4619e07d40c0484. No reference implementation or executable bytes transferred.

## Selected primary observations

- Entry 0x420e63b6 checks low four bits of its input pointer (0x420e63c6), consistent with a 16-byte alignment contract.
- Four selected TLS symbol constructions at 0x420e63f0–0x420e6416 resolve to the same address 0x3c120abc. In conjunction with the public TLS layout and the selected subtraction operands, this is consistent with zero selected initialized/uninitialized TLS extents for this linked image, not proof that C-library per-task state or all task-local allocations are absent. Distinguish Stage 95's separate TCB+88 initialization.
- TLS-region copy/zero candidates at 0x420e6430 and 0x420e6442 resolve to public ROM routines 0x40000358 and 0x40000354, respectively.
- The initial frame path prepares a zero range of 144 bytes at input-after-TLS minus 156 (0x420e644a–0x420e6458) and returns a pointer at input-after-TLS minus 160 (0x420e645c). The 144-byte zero range occupies offsets 4 through 147 within that 160-byte reservation; do not treat the remaining 16 bytes as proved unused. Selected pointer and argument/global-pointer stores follow. This is a static initial-frame reservation, not a measured maximum interrupt or runtime stack depth. Exact field attribution requires a separately verified frame layout.
- Public SDK permits TLS area and context size variation across configurations/targets. The OEM observation is not a THERMION SDK 6.1.1 ABI guarantee. No adoption of numeric reference values in independent firmware.

## Independent resource acceptance

Count stack alignment loss, language/SDK TLS, initial context, worst-case application calls and interrupt/context activity separately. Obtain target link-map TLS sizes and configuration, target ABI frame sizes and real high-watermarks before selecting stack budgets. The 16-byte alignment and 160-byte observed reservation are not a minimum safe stack. No measured CPU, RAM, or energy improvement. No target execution, device operation or P0 closure.

## Verification and prior CI correction

New connector-side semantic checks against newly fetched pinned image: 5/5 PASS (entry mask, equal TLS symbols, ROM copy/zero targets, frame reservation and range, selected initial pointer stores). Replay added to existing host checker. Stage 96 runner outcome pending.

Stage 95 first CI run 51569021569 / job 159382814135 failed at first_failure. Both compressed allocation-result branches use a0 (x10), not the saved copies in x9/x8. Checker operands corrected in commit 4cc8936156100f9af4cc9f28cbd711c75b37073f; original semantic allocation/rollback observations unchanged. Corrected [run 51569198524](https://github.com/decopa-eng/THERMION/actions/runs/51569198524), job 159383415497, success; logs show 9/9 Stage 94 groups, 10/10 Stage 95 groups, 16/16 Stage 94 abstract cases. Total prior CI count 6,932 (501 static, 6,425 synthetic/abstract, 6 arithmetic), excluding new Stage 96 checks. Failed run retained, not counted.

Next: independently verify target SDK frame/TLS contracts and consolidate resource findings; no repeat scans or unmeasured savings claims.
