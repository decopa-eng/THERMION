# THERMION — Rev727 / S08 PF-04 resilient setup and reconnect

**PENDING_EXACT_CI**. Input main `55bfe4248a3160cb21c08ba41a536c598a3f8db9`; verified S07 receipt `CANDIDATE-PRODUCT-SERVICE-TRUST-REV726-VERIFIED.json`. Prior main 6/6 workflows, 8/8 exact jobs; only S08 authorized.

## Defect and acceptance

- `WifiSetupOwner::poll` previously knew neither whether an absent link was simply pending nor whether the attributed event stream had permanently retired. Add a separate optional sticky-loss witness from the same station collector; no shared network-status ABI change. Check it during start, owner poll, final confirmation, and after durable readback. Known terminal loss aborts once through the existing cleanup/readback owner; unknown cleanup remains terminal. Ordinary missing association remains testing. No new radio or provisioning authority.
- Preserve all 16 SDK states, add nine named cases: stale generation, reconnect association and IP before admission, canceled replay, loss before/after association, duplicate IP, loss after confirmed durable commit, fresh owner after that loss. Existing foreign-event case now requires automatic cancellation without commit instead of waiting for manual cancel. Existing stored selection stays intact on canceled trial; changed durable selection after successful commit with loss cannot restore operational intent. Keep old admitted port retired and no automatic restore.
- Observe SDK task owner, original station queue, NVS profile owner and local mock dashboard. Association, IP, trial admission, trust and application are separate. All SDK payloads are exact Chromium fixture inputs; retain 23 prior browser checks, add nine new cases and two hostile contradictions. Trust and application unavailable; read-only local status remains available after loss. No actual radio, device, credentials, external peer or product acceptance.
- Strict local focused owner 106/106; ASan/UBSan 106/106 with leak detection disabled due local sandbox ptrace incompatibility. Actual SDK, Chromium, hosted native and isolated C3 required; no current candidate pass claimed yet.
- Existing requirements THM-NR-17-01/02 and THM-WP-WFO-01/02/03 remain open for actual qualification. Technical self-review only, no writes to a device, OTA, physical, USB Flasher, product acceptance or release.

[Candidate receipt](review/CANDIDATE-PRODUCT-SETUP-RECONNECT-REV727.json). Stop at verified Rev727; S09 / proposed Rev728 not started.
