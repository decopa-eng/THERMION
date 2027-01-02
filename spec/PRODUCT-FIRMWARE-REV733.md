# THERMION — Rev733 / S14 PF-02 Persistence schema and restart compatibility regression

**PENDING_EXACT_CI**. Input main `aa79b75f17ec2e029ffecc7995fbdaf45c23e3b9`; previous scoped prerequisite verified. [Candidate receipt](review/CANDIDATE-PRODUCT-PERSISTENCE-COMPATIBILITY-REV733.json).

## Concrete gap and scope

Existing SDK NVS/browser regression already demonstrated accepted vs durable vs notified, interruption before/after commit, foreign fault-domain and invalid version, with no automatic repair. Add five named private emulation-only malformed records: short and long record, foreign magic, zero generation, disabled-display/nonzero detail. The actual NVS owner reopens the isolated partition and refuses each; read back the exact malformed bytes and separate fault record after another restart to exclude automatic repair, migration or erasure. Each browser case must clear confirmed data, leave save unavailable and show all three outcome bits false. No arbitrary raw record input via browser; fixture names are private harness-only.

Retain all original 20 preference cases and actual local notification parity, plus five new SDK schema/restart and five browser compatibility cases. No new production NVS behavior, real device NVS write or operational intent restoration. Same exact scoped target and resource evidence required.

Formal product tasks 0/342 and optimization 8/16; all qualified gates remain OPEN. No actual device, actuation, tuning, flashing/write/OTA, USB Flasher, independent review, product acceptance or release. Stop after verified Rev734.
