# AJAN 01 — Prusa stage 05: bridge support and job metadata

2026-12-24. Five pinned source records, all blob identities verified. [Evidence](prusa-05-evidence.json).

- [README.md](https://github.com/prusa3d/Prusa-Link/blob/f9c30a56109688ed5669c430b9dd2a595d57adf9/README.md#L1): Documented bridge targets MK2.5, MK2.5S, MK3, MK3S and MK3S+; firmware floor 3.14.0 for this snapshot. Local interface separate from Connect. Accessory support is version-specific; distinguish officially supported combinations from expected compatibility.
- [prusa/link/printer_adapter/state_manager.py](https://github.com/prusa3d/Prusa-Link/blob/f9c30a56109688ed5669c430b9dd2a595d57adf9/prusa/link/printer_adapter/state_manager.py#L261): Base, printing and override status layers have different precedence; external status alone cannot reveal all internal states. Notifications reflect external state changes.
- [prusa/link/printer_adapter/job.py](https://github.com/prusa3d/Prusa-Link/blob/f9c30a56109688ed5669c430b9dd2a595d57adf9/prusa/link/printer_adapter/job.py#L85): Job identity can be unknown initially; recovery may preserve identity; job ending and idle are distinct. No persistence operations adopted.
- [tests/test_state_manager.py](https://github.com/prusa3d/Prusa-Link/blob/f9c30a56109688ed5669c430b9dd2a595d57adf9/tests/test_state_manager.py#L78): Vendor tests document initial BUSY/uncertainty and reported status precedence; not executed.
- [tests/test_job.py](https://github.com/prusa3d/Prusa-Link/blob/f9c30a56109688ed5669c430b9dd2a595d57adf9/tests/test_job.py#L129): Vendor tests document initially unknown job ID, new job ID and recovery identity continuity; not executed.

Preserve device, session and job identity; unknown labels remain unknown. 26/26 synthetic metadata checks executed. [Results](prusa-05-tests.json). No real hardware, native vendor execution or communication tests. Previous stage 02 remains an explicit outstanding write gap. CI separate.
