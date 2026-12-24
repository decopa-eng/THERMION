# AJAN 01 — Prusa stage 10 and cross-ecosystem research evidence index

2026-12-24. [Evidence](prusa-10-evidence.json). Two additional nontruncated official trees, 2,438 blobs inventoried, two selected README records verified against pinned trees. These repositories are boundary checks, not newly supported thermal providers.

- [prusa3d/Prusa-Firmware-MMU/README.md](https://github.com/prusa3d/Prusa-Firmware-MMU/blob/48d4d920be0b5337aa6251489f5073bb5f878f1b/README.md#L1): Separate 8-bit MMU2S/MMU3 accessory firmware, reports accessory states while operations run; not an independent FFF printer or chamber-temperature source. Keep accessory status separate from printer/job observation.
- [prusa3d/Prusa-Firmware-SL1/README.md](https://github.com/prusa3d/Prusa-Firmware-SL1/blob/f793c1ca95fbbf2d8cd8c5a76cc90cfa9a7afa79/README.md#L1): Separate SLA system image and submodule build repository. FFF thermal-observation support cannot be extrapolated to SLA. Screened out of the selected FFF scope; no build, image retrieval or device action.

## Research coverage

| Ecosystem | Selected providers | Source review | Actual compatibility |
|---|---|---|---|
| Bambu Lab | Bambu Studio documented source behavior / printer LAN telemetry | Targeted source review complete | Unverified |
| Klipper | Klipper host / Moonraker | Targeted source review complete | Unverified |
| Snapmaker | Original serial; SM2 legacy; SACP J1/Artisan; U1 Klipper/Moonraker | Targeted source review complete | Unverified |
| Prusa | Buddy embedded Link; legacy bridge Link; separate self-hosted Connect | Targeted source review complete | Unverified |

### Bambu Lab
Selected legacy and newer status schema, full/delta distinctions, model-specific chamber fields. Host projection experiment covers synthetic complete-buffer ASCII subset only.

Evidence: [README.md](README.md), [ci-04.json](ci-04.json).

Open: Actual model/firmware LAN observations, authorization, target parser/build, physical compatibility.

### Klipper
Object discovery, status, optional sensors, job and controller metadata. Transport acknowledgement, event time and physical sample age are distinct.

Evidence: [klipper-01.md](klipper-01.md), [klipper-02.md](klipper-02.md), [klipper-03.md](klipper-03.md), [klipper-04.md](klipper-04.md).

Open: Actual configured objects, authorized connection, target/runtime interoperability.

### Snapmaker
Distinct dialects and model/toolhead identities, conditional fields and optional sensors. Ray metadata is laser-only; no FFF support inferred.

Evidence: [snapmaker-01.md](snapmaker-01.md), [snapmaker-02.md](snapmaker-02.md), [snapmaker-03.md](snapmaker-03.md), [snapmaker-07.md](snapmaker-07.md), [snapmaker-08.md](snapmaker-08.md), [snapmaker-09.md](snapmaker-09.md).

Open: Original regression root cause, installed firmware capabilities, physical connectivity.

### Prusa
Local status and server metadata are separate. Selected Buddy status renderers lack chamber field; proposed addition remains unmerged at recorded observation. Bridge support list is source documentation, not actual compatibility. Model profiles not live capabilities.

Evidence: [prusa-01.md](prusa-01.md), [prusa-03.md](prusa-03.md), [prusa-04.md](prusa-04.md), [prusa-05.md](prusa-05.md), [prusa-06.md](prusa-06.md), [prusa-07.md](prusa-07.md), [prusa-08.md](prusa-08.md), [prusa-09.md](prusa-09.md).

Open: Stage 02 uncommitted gap, unresolved 0.8.2 release refs, installed firmware/provider capability, authorized device validation.

## Verification ledger

- Latest cumulative synthetic research model CI: [868/868](prusa-06-ci.json), run 51480056533, zero warning lines. Historical totals 411 and 744 are earlier overlapping checkpoints, not additional tests.
- Separate Bambu host projection experiment: [288 distinct cases](ci-04.json), repeated in sanitized and optimized builds, both passed; run 51467644201. No MCU performance or actual MQTT claim.
- Auxiliary BIGTREETECH research: [targeted review](../auxiliary-final.md). Separate primary Panda Breath work remains outside AJAN 01 scope.
- No new test suite for evidence consolidation. No physical or target validation, no vendor code transfer, no change to P0 policy.

## Disposition

Targeted public-source discovery for Bambu Lab, Klipper, Snapmaker and Prusa is complete within the selected scope. This is not exhaustive source audit or real-world compatibility certification. Stage 02 is explicitly outstanding, not marked complete; 0.8.2 refs and installed-version/device verification remain unresolved. The next useful evidence is actual authorized runtime observations and target validation under separate project authorization, not repeated generic metadata tests.
