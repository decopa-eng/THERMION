# Auxiliary research — final high-value source pass

2026-12-24. Scope: non-Panda_Breath BIGTREETECH sources only. [Pinned source evidence](auxiliary-final-evidence.json). This is targeted research closure, not a complete audit of every repository/ref, firmware release or physical system.

## Fork provenance
| Fork | Ahead | Behind | Disposition |
|---|---:|---:|---|
| RepRapFirmware | 1 | 5379 | Unique STM32 board change irrelevant |
| Moonraker | 0 | 953 | Read protocol behavior; no fork import |
| ESP-Protocols | 1 | 673 | Old close patch superseded in problem coverage by more extensive upstream changes; runtime equivalence unverified |
| FluidNC | 0 | 914 | Read architecture; no fork import |

Counts are GitHub compare results on the observed branch pairs at the investigation date, not timeless properties. GPL sources are references only. No vendor code copied.

## Independent design/test requirements
- **THERM-REF-01**: distinguish thermal plant characterization, regulation and independent supervisory protection. Compare simple hysteresis and bounded closed-loop alternatives using simulation and measured plant data; no vendor tuning constants or physical heater testing here. RepRap FOPDT includes heating rate, cooling rate (fan on/off), delay and maximum actuator fraction; LocalHeater separately evaluates control and monitor outcomes. Do not assume its PWM output hardware is compatible with Breath.
- **THERM-REF-02**: characterize sensor uncertainty, missing samples, insufficient rise and temperature excursions separately; ensure a fault can inhibit heat independently of control arithmetic. No relaxation of existing P0 gates.
- **NET-REF-01**: correlate response IDs to active connection epoch, atomically publish complete validated messages, invalidate pending requests and stale observations on disconnect, bound deadlines and memory.
- **NET-REF-02**: test close send failure, peer disconnect during close, auto reconnect, stop/destroy race and callback reentrancy. The current Espressif upstream contains stronger close handling and fixes fbfb7382, 183bd5c7, be97cd0a, b2b86d73. Do not blindly import old patch; select a supported pinned component only after IDF 6.1.1 build/runtime verification. Blocking network operations must not hold the thermal supervisor.
- **RES-REF-01**: stream precompressed assets in bounded chunks; measure CPU, minimum heap, largest free block, and control deadline behavior under concurrent clients. FluidNC demonstrates streaming and gzip, not C3 performance results.
- **RES-REF-02**: separate bounded work queues and realtime control; avoid unbounded backlog and priority inversion. FluidNC's pinned tasks and blocking calls are not transferable scheduling assumptions for ESP32-C3.
- **LIC-REF-01**: independently authored behavior and tests only. Review licenses and strict analyst/implementer separation before implementation.

## Executed independent synthetic experiment
Reused 12 neutral ASCII JSON fixtures from prior expansion. Four fragment patterns per document: whole, halves, 127-character, bytewise. Test-only capacity 4096 ASCII characters; not a production byte cap or physical threshold. Additional eight lifecycle/validation cases. 56/56 passed in connector JS; [results](auxiliary-final-tests.json). The model rejects oversize input without publication, accepts matching complete responses within test capacity and discards old connection epochs. It is not an actual WebSocket stack, UTF-8 validation, JSON-RPC conformance, adversarial parser test or firmware implementation. Standalone JS wrapper not separately run in Node.

## Disposition
The four previously identified highest-return source reviews are complete for the selected files and questions. Recommend stopping further broad BIGTREETECH auxiliary searches unless a concrete new implementation blocker arises. 51 auxiliary application images, 6 primary images, two auxiliary recovery containers previously examined; six release-only packages remain inaccessible/unparsed and additional organization files remain unscreened. No claim full organization or firmware reverse engineering is complete. No changes to hardware, production thresholds, safety gates, or Panda_Breath primary research.
