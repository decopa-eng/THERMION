# THERMION — Rev733 / S14 PF-02 Persistence schema and restart compatibility regression

**VERIFIED_SCOPED**. Input main `aa79b75f17ec2e029ffecc7995fbdaf45c23e3b9`; previous scoped prerequisite verified. [Candidate receipt](review/CANDIDATE-PRODUCT-PERSISTENCE-COMPATIBILITY-REV733.json).

## Concrete gap and scope

Existing SDK NVS/browser regression already demonstrated accepted vs durable vs notified, interruption before/after commit, foreign fault-domain and invalid version, with no automatic repair. Add five named private emulation-only malformed records: short and long record, foreign magic, zero generation, disabled-display/nonzero detail. The actual NVS owner reopens the isolated partition and refuses each; read back the exact malformed bytes and separate fault record after another restart to exclude automatic repair, migration or erasure. Each browser case must clear confirmed data, leave save unavailable and show all three outcome bits false. No arbitrary raw record input via browser; fixture names are private harness-only.

Retain all original 20 preference cases and actual local notification parity, plus five new SDK schema/restart and five browser compatibility cases. No new production NVS behavior, real device NVS write or operational intent restoration. Same exact scoped target and resource evidence required.

Formal product tasks 0/342 and optimization 8/16; all qualified gates remain OPEN. No actual device, actuation, tuning, flashing/write/OTA, USB Flasher, independent review, product acceptance or release. Stop after verified Rev734.

**2027-01-02 — Rev733 / S14 PF-02 VERIFIED_SCOPED.** Exact source `826695c20f37a7585949cdf3b193c30578575ca0` / tree `51c97b96ddd74f9d06526fd235d0984f4ec09714`, 6/6 workflows and 8/8 exact checkout jobs. Native 5528/5528 each; SDK TLS 9/9; diagnostic SDK 13/13, Chromium 25/25; retained safety, printer, Wi-Fi, API, maintenance, preferences and Chromium floors. Selected C3 non-actuating link only 695216 B; 10/10 clean outputs equal. Original browser preferences 20/20; added schema and restart 5/5 SDK and 5/5 Chromium with malformed and separate fault bytes unchanged. [Verified receipt](review/CANDIDATE-PRODUCT-PERSISTENCE-COMPATIBILITY-REV733-VERIFIED.json), [scope](spec/PRODUCT-FIRMWARE-REV733.md). Continue to owner-authorized Rev734; stop after Rev734. No actual qualified board, physical, device write, independent or product acceptance or release.
