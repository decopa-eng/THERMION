# THERMION — Agent 98 RP02 | Board and cross-lifecycle GPIO ownership

**Date:** 2026-12-24
**Baseline:** e030d3657503d8bb53ec3c56508bda152ba5572b
**Disposition:** DESK-CLOSED-EXTERNAL — source-level ownership boundary clarified; physical board and reset evidence remains open.

## Specific new source question

Earlier Agent 02 pin audits establish namespaces, candidate roles and conflicts. Agent 00 establishes selected initialization, interrupt service, reset and mirror behavior. Neither a successful GPIO operation nor the SDK reservation warning should be equated with exclusive application ownership. Inspect the exact target SDK, not an older OEM driver.

Pinned SDK sources:
- [components/esp_driver_gpio/src/gpio.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_driver_gpio/src/gpio.c) — 9118f41f4510401a952157dcdfaeee83749c6d76, lines 249–260,351–475,496–514
- [components/esp_driver_gpio/include/driver/gpio.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_driver_gpio/include/driver/gpio.h) — ff5d452e7c017146bb84c44807066310e6450048, lines 42–71,423–510
- [components/esp_hw_support/esp_gpio_reserve.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_hw_support/esp_gpio_reserve.c) — c2e5ec71c087d752260cf9f5742b4145b71a93f4, lines 13–30
- [components/esp_hw_support/include/esp_private/esp_gpio_reserve.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_hw_support/include/esp_private/esp_gpio_reserve.h) — e08e849808493bc3d0082e60974ca64172008ac9, lines 6–23,33–55

**RP02-FIND-001 — reservation is not an ownership proof.** In the pinned gpio_config implementation, the initial invalid-mask/unsupported-output checks are distinct from the later conflict check. The latter can detect a previously reserved pin but logs a warning and continues reconfiguration rather than rejecting that operation. The function selects GPIO function and returns success after the loop. The source explicitly notes that GPIO-matrix input-only use is not reserved and cannot be detected by this check. The private reservation helper is a shared atomic mask: reserve sets bits and returns the prior mask; revoke clears bits and returns the prior mask. It contains no actor or generation identity. The public gpio_reset_pin path configures pulls, disables input/output, selects GPIO function, and revokes the bit. The helper itself is not an ownership-token or synchronization contract across reconfiguration, release and delayed callbacks.

Independent design review must therefore distinguish semantic owner admission, lifecycle/generation, peripheral teardown, API result and physical observation. A successful driver configuration, clear reservation bit or lack of warning cannot establish exclusive ownership. An ownerless reset/revoke after another lifecycle obtained the pin would require independently justified exclusion; the source alone does not demonstrate a race in THERMION or the OEM firmware. No conflicting driver operation or live fault was performed. This is a new target-source-level boundary, not a production patch or pin selection.

**RP02-FIND-002 — reset and hold semantics are distinct.** gpio_reset_pin is an application API with a pull-up request and disabled I/O, not a CPU/ROM reset or guaranteed de-energization. gpio_set_level returns after a HAL call, not after pad/load feedback. The public header distinguishes per-pin hold, digital deep-sleep hold, post-wake hold release and global force hold. A known state before release is a separate requirement; global force hold affects flash and UART and is cancelled during ROM boot. USB pads have documented post-deep-sleep restrictions. Do not infer maintained off state from the latch, hold request, successful return or SDK reservation status. This extends the existing PAD-05/06 and Stage 87 evidence without replacing their physical boundaries.

## Cross-lifecycle evidence matrix

| Lifecycle / namespace | Existing bounded evidence | Missing qualifying evidence |
|---|---|---|
| Silicon vs module vs PCB | Agent 02 candidate MINI pad table; GPIO/pad identifiers distinct; module/PCB identity unverified | Actual module markings and revision-specific traced nets; no inferred spare or shared pin assignment |
| ROM / straps / partial power | Documented strap roles and typical startup behavior; manufacturer revision distinction | Actual board pulls, reset/ROM and partial-power waveforms, isolated load behavior; no maximum inferred from typical pulse |
| Application initialization | Stage 62 ordering and Stage 63 output-enable vs latch/service paths | Qualified physical off before any permission; actual failure/rollback and exclusive ownership; no reliance on local startup byte |
| Runtime peripheral handoff | Target conflict warning and ownerless private reservation bit; selected request mirror provenance | Independently reviewed owner lifecycle and stale release/callback exclusion; actual pad/load state distinct |
| Low power and wake | Per-pin vs deep-sleep vs global hold contracts; USB wake restriction | Admitted power mode, actual wake and handoff electrical behavior; no retained permission |
| Brownout / abrupt reset / orderly shutdown | Stage 30 brownout reset path differs from application shutdown wrapper | Independent physical safe behavior without callback dependency; actual reset/recovery evidence |
| Maintenance / update | Shared UART/USB/strap candidates and Stage 87 logical idle evidence | Exclusive ownership and isolated physical acceptance across maintenance, reset and return to service |
| Independent cutoff | Manufacturer product claims and no corroborating schematic in screened primary repository | Actual component identity, topology, independent cutoff and qualified single-fault verification |

Prior reviewed records:
- [agent02/pin-audit-02.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/agent02/pin-audit-02.md) — 11fc992bf0798b65445a789324f2aee06cbabc7d
- [gpio-driver-service.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/gpio-driver-service.md) — f00b53f398e486e0562ef7135b5bd4273d8f72ef
- [hardware-protection-partition-boundary.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/hardware-protection-partition-boundary.md) — bb60acdf16037c19320d1a74281d0be5d0c2336e
- [brownout-shutdown.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/brownout-shutdown.md) — 12cf6d52b633b0a0834d2d121e9afa4840550735
- [gpio-request-mirror.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/gpio-request-mirror.md) — 4d380d4d4e144b593a6d9f816457563b8f3aec6a
- [control-startup-order.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/control-startup-order.md) — 9acabb3fc02cb55953f9858846542155944f438a

## Disposition

The desk ownership contract and lifecycle matrix are complete for RP02. Exact physical module, PCB variants, actual mapping, electrical behavior and protection cannot be established from the available source contracts. THM-OPEN-001/004/007 and applicable SAF requirements remain open; the developer/reviewer must obtain qualified board evidence before any production pin selection. No standards survey, physical operation, production settings, copied reference design or new empirical test count. RP03 follows. Independent Clean-Room Firmware mandatory.
