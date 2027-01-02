# THERMION — Rev729 / S10 PF-09 board and sensor evidence contract

**PENDING_EXACT_CI**. Input main `c852ad70d553cabe2f91963ee55df95faa9fbe10`. [Candidate receipt](review/CANDIDATE-PRODUCT-BOARD-SENSOR-EVIDENCE-REV729.json).

The selected MockBoard/HAL remains unqualified and no real acquisition is admitted. The passive inspector binds a serialized existing mock capture to the expected pair of distinct channel identities, mapping/calibration/timebase epoch, current evaluation tick, raw/filtered provenance, and synthetic age/skew budgets. Missing, copied, stale, mixed, invalid and foreign data produce no current sensor view; the board remains unqualified. No values or output capabilities are returned.

The separate record intake contract requires expected board, variant, hardware revision, distinct role-ordered channel identities and matching epoch, a board/variant record digest, and per-channel calibration-scope, uncertainty-report and independent-source record references. Missing, inconsistent, stale and future references are refused. A structurally consistent record is explicitly metadata-only; digest presence does not authenticate contents, establish independence or qualify a measurement. No real pins, thresholds, measurements, calibration coefficients or physical provider.

Local focused strict C++23 and ASan/UBSan tests: 33/33 each (local leak detection disabled). Exact native and SDK execution of the same cases and existing regressions pending. Actual NR-01/04/05/06 and P0-01/P0-03 qualified evidence remains outstanding; formal 0/342, optimization 8/16. Owner explicitly authorizes S10 then S11 / Rev730 only. No operation, external admission, writing/flashing/OTA/eFuse, independent acceptance, product acceptance, USB Flasher or release.
