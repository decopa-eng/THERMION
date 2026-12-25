# WF-04 original host foundation
Initial four-module subset of the design graph; not the complete host_mock profile. No actuator, GPIO, radio, storage, target SDK or operational command surface. The mock logical clock has no physical units. Runtime lifecycle witness is single-threaded and not the safety supervisor. Provider lifetime is explicit. No reference source used for these original files. Same-agent review, not independent evidence.
Build with `cmake -S firmware/host -B build-host -G Ninja -DTHM_SANITIZERS=ON`, then `cmake --build build-host` and `ctest --test-dir build-host --output-on-failure -V`. Compiler/host tests do not establish target ABI, timing, stack, physical outputs or product acceptance.

Contract revision 2: ClockPort defaults invalid and returns an empty optional for missing context/callback; provider lifetime remains the caller's responsibility. ManualClock is noncopyable/nonmovable; prepare/start/step check observed monotonicity; stopping does not depend on time. Exhaustive single-step transition matrix (7 states × 6 actions), fault and boundary cases, not a concurrent or physical model. Host and target link fixture share the exact foundation implementation; see [target fixture](../target/README.md).

## WF-06 bounded host sensor slice

[Sensor contract and limits](../SENSOR-MOCK-SCOPE.md). thm_sensor is an isolated synthetic library and host test executable; not yet composed into the target or a product safety path. The prior four-module target receipt is unchanged. All fixture IDs/ticks/values are synthetic. No physical thresholds or filtering/calibration implementation.

Sensor Rev02 adds explicit in-instance generation rotation and a distinct control-only synthetic two-point mean with freshness and provenance. See [scope](../SENSOR-MOCK-SCOPE.md). This is not a selected physical filter or durable epoch allocator.

WF-07: isolated `thm_safety` host observer and tests, always inhibits, no permit or backend. See [scope](../SAFETY-MOCK-SCOPE.md).

Safety Rev02: distinct synthetic acquisition reasons and incident-bound acknowledgement; [verified host receipt](../../WF07-SAFETY-REV02-RECEIPT.json). Always inhibited; no product output gate or target safety binding.

WF-07 isolated output boundary denial witness: [scope](../GATE-MOCK-SCOPE.md). No permit, backend or physical output; tests use only synthetic provider and logical time.

Gate Rev02 retires observed interrupted authority; [verified host receipt](../../WF07-GATE-REV02-RECEIPT.json). All requests remain denied. Next: bounded host composition tests.

WF-07 serialized chain test composes the actual sensor, safety and gate instances through the test-only root. Gate Rev03 observes mutations without a request, all outputs denied. [Scope](../CHAIN-MOCK-SCOPE.md).

Chain Rev02: [verified receipt](../../WF07-CHAIN-REV02-RECEIPT.json), 65/65 integration assertions per profile. Explicit local observation while gate context unavailable; every request denied. Single-threaded test fixture only.

Chain Rev03 adds local evaluation independent of terminal gate disposition. WF-08 isolated synthetic local intent owner: [scope](../MODES-MOCK-SCOPE.md). No real authority/permit, target or physical mode binding.

WF-08 mode Rev01 and chain Rev03 verified: [receipt](../../WF08-MODES-REV01-RECEIPT.json). Separate actual mode owner chain fixture added; no target binding or physical output.

Actual mode owner composition verified: [receipt](../../WF08-MODE-CHAIN-RECEIPT.json), 37/37 integration assertions per host profile. All outputs denied; terminal gate/local provider cases in actual mode composition remain open.

WF-08 numeric witness: [scope](../REGULATION-MOCK-SCOPE.md). No physical controller, permit, or target binding. Mode-chain Rev02 adds terminal gate/local provider loss cases.

Regulation Rev01 and mode-chain Rev02 verified: [receipt](../../WF08-REGULATION-REV01-RECEIPT.json). 928 checks per host profile. No physical controller or output binding.

Numeric Rev02 resets on reference change and drains lower saturation; actual filtered sensor/mode/gate host composition validates provenance and remains zero under denial. CI pending.

Numeric Rev03 verified: [receipt](../../WF08-REGULATION-REV03-RECEIPT.json). 1032 checks per profile. Rejected-context isolation and all gate denial outcomes tested; no product output binding.

WF-08 heater/fan diagnostic witnesses, [scope](../THERMAL-INTENT-MOCK-SCOPE.md); independent protective assessment and actual serialized mode-chain tests. No actuator binding. Numeric Rev04 isolates rejected sample generation. CI pending.

Thermal intent Rev02 and numeric Rev04 verified: [receipt](../../WF08-THERMAL-INTENT-REV02-RECEIPT.json). 1138 assertions per profile. Separate protective assessment time and explicit unknown feedback; no physical output.

WF-09 original host preference owner and test-only storage: [scope](../CONFIG-MOCK-SCOPE.md). Actual host build audit enforces profile source/include boundaries; no physical backend. CI pending.

Config Rev02 verified: [receipt](../../WF09-CONFIG-REV02-RECEIPT.json), 1211 assertions per profile and eight compiler-audit negative fixtures. Physical-only actuator provider excluded. Twelve module directories started, ten compiled component modules plus two header-only modules; no full product acceptance.

WF-09 append-only fault journal and restore-aware safety witness: [scope](../FAULT-JOURNAL-MOCK-SCOPE.md). Host fixture only; no durable clear, target storage or output.

Fault journal Rev02 verified: [receipt](../../WF09-FAULT-JOURNAL-REV02-RECEIPT.json), 1315 assertions per profile. Fresh boot read and pending/historical reason retention, restore-aware safety lane always inhibited. No actual NVS or product boot binding.

WF-13 bounded passive diagnostics: [scope](../DIAGNOSTICS-MOCK-SCOPE.md). No physical or control authority. CI pending.

Diagnostics Rev02 verified: [receipt](../../WF13-DIAGNOSTICS-REV02-RECEIPT.json), 1446 assertions per profile. Typed bounded ring, incremental reader gap and explicit capture age; no physical or control authority. Thirteen of fourteen host module directories started.

WF-08 local UI witness: [scope](../LOCAL-UI-MOCK-SCOPE.md). Separate local STOP, ordered synthetic intent and passive diagnostic display. No GPIO/indicator or physical output. CI pending.

Local UI Rev02 verified: [receipt](../../WF08-LOCAL-UI-REV02-RECEIPT.json), 1514 checks per profile, all 14 host module source directories verified by compiler inventory (12 compiled, two header-only). Next complete non-actuating host test composition and link dependency evidence. No product acceptance.

All-host serialized composition witness: [scope](../FULL-HOST-MOCK-SCOPE.md), actual archive member audit. No physical output or product acceptance. CI pending.

All-host Rev03 verified: [receipt](../../WF04-FULL-HOST-REV03-RECEIPT.json), 1569 assertions per profile, all 14 modules represented in one test executable, 12 extracted archives/13 objects and scoped strong symbol audit. Test-only; physical backend excluded.
