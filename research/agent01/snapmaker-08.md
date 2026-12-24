# AJAN 01 — Snapmaker stage 08: model capability matrix

2026-12-24. [Evidence](snapmaker-08-evidence.json). Eight model definitions and eight selected source records plus previously reviewed U1. Desktop metadata only; no minimum firmware version proven.

| Family | Print heads | Other heads |
|---|---|---|
| A150 | single,dual | laser,CNC |
| A250 | single,dual | laser,CNC |
| A350 | single,dual | laser,CNC |
| Artisan | dual SM2,dual Artisan | laser,CNC |
| J1 | IDEX | none |
| Ray | none | laser |
| Original | single | laser,CNC |
| Original extended | single | laser,CNC |

- [src/app/machines/snapmaker-2-toolheads.ts](https://github.com/Snapmaker/Luban/blob/db573f5dff3c6db2361e198d120fb3481088196b/src/app/machines/snapmaker-2-toolheads.ts#L4): Printing, laser and CNC head identifiers separate.
- [src/server/services/machine/channels/SacpChannel.ts](https://github.com/Snapmaker/Luban/blob/db573f5dff3c6db2361e198d120fb3481088196b/src/server/services/machine/channels/SacpChannel.ts#L260): Shared module ID 13; desktop heuristic hardware revision 129–137 means SM2 dual extruder, otherwise Artisan. Duplicate modules stored as arrays but individual-module getters skip arrays. Legacy path defaults absent heads to extruder and two heads to IDEX. Heartbeat emits cached state; bed report selects first zone and defaults missing to zero. Single nozzle branch uses module key as index (FIXME); two-nozzle branch dereferences potentially absent left record and defaults missing right values to zero. Static candidates only.
- [src/server/services/machine/sacp/SacpClient.ts](https://github.com/Snapmaker/Luban/blob/db573f5dff3c6db2361e198d120fb3481088196b/src/server/services/machine/sacp/SacpClient.ts#L592): Selected query helpers decode data before local result-code check.
- [src/server/services/machine/instances/J1Instance.ts](https://github.com/Snapmaker/Luban/blob/db573f5dff3c6db2361e198d120fb3481088196b/src/server/services/machine/instances/J1Instance.ts#L27): SACP serial/TCP preparation, text preparation unimplemented; default and count-based head inference.
- [src/server/services/machine/instances/ArtisanInstance.ts](https://github.com/Snapmaker/Luban/blob/db573f5dff3c6db2361e198d120fb3481088196b/src/server/services/machine/instances/ArtisanInstance.ts#L27): SACP serial/TCP preparation, text preparation unimplemented; hardware revision heuristic for single module.
- [src/models/ModuleInfo.ts](https://github.com/Snapmaker/Snapmaker-SACP/blob/1e66470d81555416dca4f854d9d9277b0e905386/src/models/ModuleInfo.ts#L9): Separate module key, type, index, state, hardware and firmware revision; counted variable records; no explicit local count cap. No device identifiers copied.
- [src/models/DryBoxInfo.ts](https://github.com/Snapmaker/Snapmaker-SACP/blob/1e66470d81555416dca4f854d9d9277b0e905386/src/models/DryBoxInfo.ts#L4): 27-byte accessory status shape; drybox chamber and outlet readings distinct from printer air, humidity/time/lid/power separate. Units and actual support unverified.
- [src/models/MotherBoardTemperatureInfo.ts](https://github.com/Snapmaker/Snapmaker-SACP/blob/1e66470d81555416dca4f854d9d9277b0e905386/src/models/MotherBoardTemperatureInfo.ts#L4): Counted index/float records push same mutable object and do not clear destination on reparse. Static aliasing and stale accumulation candidate; no vendor runtime reproduction.

Separate actual active toolhead, availability, nozzle, bed zones, board, drybox and printer air. Never infer thermal permission from model or metadata. 34/34 synthetic checks executed. [Results](snapmaker-08-tests.json). No actual firmware, device or safety validation. CI separate. Targeted Snapmaker discovery substantially complete; Prusa deferred pending owner instruction.
