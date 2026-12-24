# THERMION

**Precision Thermal Intelligence**

Independently maintained firmware research and development for the BIGTREETECH / BIQU Panda Breath chamber heater and filter, with authorized source reuse.

## Project baseline

- Target: ESP32-C3 (RISC-V), subject to physical board verification.
- Required language: C++23.
- Required SDK target: ESP-IDF 6.1.1 (official tag verified at 051e4c4eb20346e043cdd47bc388fde75ff8af63; exact toolchain and build compatibility not yet verified; project C++23 must be explicitly selected).
- Research source: [official Panda_Breath repository](https://github.com/bigtreetech/Panda_Breath).
- Owner decision (2026-12-24, superseding the earlier no-copy/no-adaptation restrictions): EmberCore and EmberBase may be consulted, researched, reverse-engineered, reused verbatim and directly adapted for THERMION. Reuse is conditional on established rights to use and, where applicable, publish the exact material, compatible licenses, required notices and obligations, confidentiality and documented source provenance. Review and validate each candidate for the THERMION target and safety requirements; authorization to reuse is not acceptance of a component, hardware setting or deployment. Do not publish material without publication rights, secrets or confidential data.
- No unauthorized third-party/vendor binaries, extracted UI, disassembly listings or source code are distributed here. The EmberCore/EmberBase permission does not grant rights to unrelated vendor materials or inherited third-party code.
- Separate research evidence, source-reuse decisions, requirements and implementation. Agent 99 research quarantine remains removed. Strict clean-room or independently staffed clean-room status is not claimed for the project; reused implementations must not be described as clean-room implementations. Independent validation and all acceptance gates remain in force.
- Approved visual identity: brushed-metal hexagon, cyan and amber thermal accents, silver T, power-symbol O; tagline PRECISION THERMAL INTELLIGENCE. Logo asset not yet imported.

## Status (2026-12-24)

Research only. No target firmware built, flashed, run or accepted. Hardware mappings, thermal protection, boot/reset behavior and independent thermal cutoff remain open. Do not use research observations as deployable GPIO or safety settings.

See `research/` for evidence and `spec/` for independent requirements as these are added.
