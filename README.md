# THERMION

**Precision Thermal Intelligence**

Independent clean-room firmware research for the BIGTREETECH / BIQU Panda Breath chamber heater and filter.

## Project baseline

- Target: ESP32-C3 (RISC-V), subject to physical board verification.
- Required language: C++23.
- Required SDK target: ESP-IDF 6.1.1 (official tag verified at 051e4c4eb20346e043cdd47bc388fde75ff8af63; exact toolchain and build compatibility not yet verified; project C++23 must be explicitly selected).
- Research source: [official Panda_Breath repository](https://github.com/bigtreetech/Panda_Breath).
- Owner clarification (2026-12-24): EmberCore and EmberBase may be consulted, researched and reverse-engineered as comparative references. Independently verified behavioral findings, technical concepts and design lessons may inform THERMION. Do not copy source code verbatim or directly reuse/adapt their implementation. Write THERMION code independently; preserve provenance, licensing and confidentiality. Research permission is not product or physical-safety acceptance.
- No vendor binaries, extracted UI, disassembly listings or copied implementation code are distributed here.
- Separate evidence from independently authored requirements and implementation. Comparative research is permitted; a strict independently staffed clean-room process is not yet attested. The Agent 99 research quarantine is removed by the owner clarification; independent validation and all acceptance gates remain in force.
- Approved visual identity: brushed-metal hexagon, cyan and amber thermal accents, silver T, power-symbol O; tagline PRECISION THERMAL INTELLIGENCE. Logo asset not yet imported.

## Status (2026-12-24)

Research only. No target firmware built, flashed, run or accepted. Hardware mappings, thermal protection, boot/reset behavior and independent thermal cutoff remain open. Do not use research observations as deployable GPIO or safety settings.

See `research/` for evidence and `spec/` for independent requirements as these are added.
