# Stage 78 — Persistent mode restore and startup re-arm boundary

Ajan 00 / 2026-12-24. All six pinned official Panda Breath application images at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](mode-restore-rearm-evidence.json). Refines Stages 25, 61, 67, 68 and 77. Selected static behavior only, no firmware bytes, vendor source, stored credential values or disassembly published.

## THM-BOOT-029 — Configuration record initialization is not retained intent validation

All six selected mode-record intervals fall wholly inside the respective application BSS zero-fill ranges established in Stage 61. In all five legacy images the selected NVS read and deferred write pass the same live mode-record address (16 bytes in the first two, 20 bytes in the next three). In 04.x the 36-byte read targets the live record; the selected write copies into a temporary buffer before normalization. Application zero-fill and a later restore are distinct operations. No measured boot order, successful restore or physical safety proof.

| Version | Live record | Bytes | Selected restore | Selected deferred write |
|---|---|---:|---|---|
| 1.0.1 | 0x3fc92494 | 16 | 0x4200c30c | 0x4200c3ec |
| 1.0.2 | 0x3fc92494 | 16 | 0x4200c222 | 0x4200c302 |
| 1.0.3 | 0x3fc97a54 | 20 | 0x4200d030 | 0x4200d14c |
| 1.0.4 | 0x3fc97a74 | 20 | 0x4200d762 | 0x4200d8aa |
| 1.0.5 | 0x3fc97b2c | 20 | 0x4200d73e | 0x4200d886 |
| 04.00.00.02 | 0x3fc94a44 | 36 | 0x4200a5c0 | 0x4200a292 (copy) |

## THM-NVS-020 — Legacy restore applies derived fields before result branch

The five selected reads save the return value, then read two byte fields from the live mode record and publish working temperature-like and hours words. The hours conversion helper is invoked before the selected saved-result branch. Versions 1.0.4 and 1.0.5 additionally write literal 3 to a separate GP-relative byte in this region; its full role is not attributed here. These fields match the custom-profile offsets from Stage 76. No local pre-application exact-size or returned-status check demonstrated on this selected path. A failed read, short record or malformed data was not injected; actual post-error values and downstream validation are unknown.

## THM-NVS-021 — Legacy stored record is consumed by a separate work gate

In each legacy image a selected unsigned byte load from offset zero of the same persisted mode record is immediately followed by a zero-test branch in a local work-control path. Four use full-width branches; 1.0.5 uses a compressed branch in its refactored helper. The selected branch skips the subsequent mode work dispatch on zero. This establishes the local linkage of persisted configuration and a logical work gate; it is not a physical re-arm contract, evidence of observed automatic heating after reset, or proof of all gate writers. The selected legacy write paths pass the live record directly; no temporary one-byte normalization at those particular call sites.

## THM-NVS-022 — 04.x selected normalization is narrower than full mode disable

The selected getter maps mode 1/2/3 to separate enable bytes at offsets 4/5/6. The selected restore clears offset 6, invokes the profile helper and ordinal getter, and stores derived fields before testing the saved read result. The selected write copies 36 bytes, clears the corresponding offset in the temporary record, then invokes the generic write wrapper. Only that one explicit normalization is proven at these selected sites. A separate default initializer clears all three enable bytes. This does not establish that the other fields are never cleared elsewhere, that any particular retained request becomes active, or that restored state is safe. Mode setter admission and logical output controls remain distinct from physical actuation.

Independent acceptance requires rejecting invalid configuration before use, separating persistent preferences from volatile authorization, invalidating prior authorization after reset/fault, requiring an explicit fresh validated re-arm, and verifying physical inhibition independently. No production policy selected, no copied vendor layout, no device execution or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host checker verifies selected pointer, branch, field and BSS containment groups. CI result recorded separately.

**CI execution follow-up:** [run 51531846397](https://github.com/decopa-eng/THERMION/actions/runs/51531846397), job 159259796988, exact commit dd8b36b2d9abf643aee198636736e2a6f909407b. Completed successfully; 24/24 selected mode restore/re-arm static groups and all prior regression groups passed. [CI result](agent00-stage78-ci-result.json). No device reset, NVS fault injection or physical acceptance.

**Stage 79 follow-up:** [legacy fault-to-work-gate linkage and independent acceptance](fault-work-gate-acceptance.md) corroborates selected clears of the same live record byte on sensor-status faults in all five legacy images. No durable or physical safety proof.
