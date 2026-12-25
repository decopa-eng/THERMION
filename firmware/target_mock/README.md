# Target mock — unavailable-provider link only

Separate project; historical four-module target link unchanged. All 17 selected target-mock modules represented through an original unavailable-provider composition. Board identity and resources unqualified; HAL returns no observations, input or indicator access, feedback unknown. Storage port explicitly unavailable and cannot commit. No actual NVS, pins, ADC, GPIO, actuator backend or credentials. Existing 14 host modules reused as synthetic witnesses; logical runtime and STOP callback do not establish physical behavior. Native tests of same composition; ESP-IDF pinned Picolibc ELF link only, no BIN packaging or artifact publication, do not flash/run. All nine WF-05 actual evidence items remain open. No product task closure, physical operation, independent acceptance or optimization claim. CI pending.

Rev02 corrects initial verifier file content mix-up; no Rev01 pass claimed. Link and native evidence pending.

Rev02 verified: [receipt](../../WF04-TARGET-MOCK-REV02-RECEIPT.json), 22/22 checks per native profile, 18 target C++23 units, Picolibc ELF link. Rev03 adds static ELF accounting, not actual Flash image size, peak RAM or CPU/Wi-Fi measurements. No runtime or physical permission.

Static baseline verified: [receipt](../../WF04-TARGET-MOCK-STATIC-BASELINE-RECEIPT.json). Actual ELF section/segment accounting, 9 rejected ELF parser fixtures, all link and native regressions passed. Named dummy sections remain visible; no physical Flash, peak RAM, CPU or Wi-Fi measurement.

Compiler experiment: separate CI instruments a disposable copy with -Os/-O2 and -fstack-usage on first-party components only. Canonical compiler flags unchanged. Single-frame compiler estimates are not task stack or high-water measurements. No product optimization result or deployment. CI pending.

Rev01 verified: [receipt](../../WF04-COMPILER-EXPERIMENT-REV01-RECEIPT.json). Keep -Os: 5062 fewer allocated file-backed section bytes than -O2; no runtime CPU or task-stack conclusion. Rev02 retains complete stack rows and normalized first-party command hashes, compares exact experiment identity, separates absent/ambiguous compiler records. CI pending.

Rev02 comparison rejected (18 mismatched normalized command hashes) despite successful links. [Failure evidence](../../WF04-COMPILER-EXPERIMENT-REV02-FAILURE.json). Rev03 uses explicit grouped options, full command vectors, fresh stack reports and strict fingerprint comparison. No weakening of equality check. CI pending.

Compiler Rev03 verified: [receipt](../../WF04-COMPILER-EXPERIMENT-REV03-RECEIPT.json). Keep -Os; complete normalized command comparison passed. Sensor private implementation candidate pending native/host and target static measurement. No measured saving yet.
