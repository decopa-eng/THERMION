# WF10 target integration evidence boundary — Rev01

Input code: `29b926209479221857ed3c5c4b200fbd890dd13b`. Same-agent technical review under THM-POL-001; not independent acceptance. No change to product task denominator.

| Evidence slice | Status | Next concrete evidence |
|---|---|---|
| WFO-01/03, NET-08/09/10/11/12/15/16 | Separate host lifecycle fixture verified | Actual selected provider callback identities, queue and teardown contract, target composition tests |
| NET-13/14, SEC-05/07/08/12 | Synthetic scope and fixture operations verified | Real credential provider and explicit role/session binding |
| NET-01/02/03/04/05, SEC-04/06 | Synthetic protocol lifecycle only | Selected transport, actual TLS trust/clock/identity handling, provider link and negative tests |
| WFO-02, NET-06/07, SEC-03 | No selected implementation receipt in fixture | Feature disposition, provisioning and credential storage |
| SEC-02/09/11, TST-10/14/15 | Partial host regression only | Selected dependency inventory/security review, protocol fuzzing and safety authority checks |
| C3 compiler object feasibility | [Run 51770330457](https://github.com/decopa-eng/THERMION/actions/runs/51770330457): completed; verified receipt false | Resolve concrete object evidence gaps |
| Selected full target link and resource closure | Not established | Selected dependency profile, actual retained ELF/map, full-image regression |
| Runtime RF/CPU/heap/task stack and hardware | Not measured | Separately authorized non-actuating runtime qualification and physical gates |

Existing target_mock and host_mock profiles remain unchanged. No app link, BIN, upload, execution or physical operation is requested by the separate object experiment. Object code and ABI size are not retained firmware Flash or total target RAM. No product tasks closed.

Rev22 target object experiment failed: [run 51770330457](https://github.com/decopa-eng/THERMION/actions/runs/51770330457), job 160045902750, pinned ESP-IDF 6.1.1 identity verified; guard raised ValueError: unexpected linked image after requested object targets. The failed run did not list the file(s); cause not proven, no target receipt. Rev23 removes Ninja execution entirely: directly replay exact generated -c commands, require no preexisting owner objects, validate only exact CMake compiler ABI probe filenames at configure time, log hashes before/after, reject any new/changed image, and check five image-classification negatives. Retain ELF32 RISC-V REL, ABI and stack checks. No app link or target execution. CI pending. No change to owner sources or admitted profiles.

Rev23 target replay failed at `9b9af8878a80924f5b2a2db223d8c6102e7e2c88`: [CI 51770717993](https://github.com/decopa-eng/THERMION/actions/runs/51770717993), pinned ESP-IDF 6.1.1 confirmed, exact C/CXX CMake ABI probe inventory logged; guard rejected unreviewed compiler side output (response-file or save-temps option, triggering argument not logged). [Failure receipt](WF10-TARGET-OBJECT-REV23-FAILURE.json). No target object acceptance. Host regression 20914/20914 per normal and ASan/UBSan, 23/23 CTest, zero warnings, four other workflows succeeded. Rev24 expands bounded GCC response inputs only under disposable build or pinned SDK/tool roots, hashes contents, validates expanded compiler arguments and source/output identity, rejects link/plugin/unsafe side output options, removes only explicit save-temps flags if present and records this deviation, executes direct -c only, preserves unchanged image inventory. Seven negative command/response tests plus existing five image-classification negatives. CI pending; no owner source changes, product profile or physical operation.
