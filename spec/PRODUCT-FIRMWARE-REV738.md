# THERMION — Rev738 / S19 PF-07 Interruption-safe offline quarantine recovery and strict integrity audit

**PENDING_EXACT_CI**. Input main `0ef802cdf3c754a26a30176053315aa3cd3c1ae9`; previous verified `737`. [Candidate](review/CANDIDATE-PRODUCT-OFFLINE-RECOVERY-REV738.json).

Use exclusive atomic publication for the internal package producer as well as anchored assembly/recovery. Read one bounded strict audit snapshot and reject duplicate rows/keys, nonfinite values, integer/Boolean substitution, missing constituents and stale source. Test real process termination before publication, ordinary write failure, fresh reattempt and preserved destination. No runtime firmware or browser source changes.

15/15 driver, 18/18 receipt and 4/4 prerequisite tests passed locally. Added one real-C3 archive producer interruption/retry test (125 package tests expected in pinned target CI).

Original product tasks 0/342; optimization 8/16. Actual qualified gates OPEN. No physical operation, device write, external provider, independent/product acceptance, USB Flasher or release.
