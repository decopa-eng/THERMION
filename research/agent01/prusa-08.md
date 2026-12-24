# AJAN 01 — Prusa stage 08: source provenance and release ancestry

2026-12-24. [Evidence](prusa-08-evidence.json). Exact pinned-tree identity verified for 59/59 records (39 source records, 20 historical path records; 51 unique pinned paths across 10 snapshots). No mismatch. Identity is not a complete semantic or line-range audit.

## Legacy bridge release ancestry

The [0.8.1 tag](https://github.com/prusa3d/Prusa-Link/tree/31e85687953b7b91c14ba8522293cd135f4c39ba) resolves to the stated commit. The [pinned master](https://github.com/prusa3d/Prusa-Link/tree/f9c30a56109688ed5669c430b9dd2a595d57adf9) is separately identified.

- [PR 1009](https://github.com/prusa3d/Prusa-Link/pull/1009): merge 85746ebf2fabf36ce5e3aeef6ff32a42146f89b1, 2026-03-06T07:57:24Z. [Compare against 0.8.1](https://github.com/prusa3d/Prusa-Link/compare/85746ebf2fabf36ce5e3aeef6ff32a42146f89b1...31e85687953b7b91c14ba8522293cd135f4c39ba) confirms release tag is behind (7); [compare against pinned master](https://github.com/prusa3d/Prusa-Link/compare/85746ebf2fabf36ce5e3aeef6ff32a42146f89b1...f9c30a56109688ed5669c430b9dd2a595d57adf9) confirms inclusion in master ancestry (136 commits ahead).
- [PR 1080](https://github.com/prusa3d/Prusa-Link/pull/1080): merge 44fa5666be3a6ef460a94edf73d5639b1db22ac6, 2026-12-14T13:46:46Z. [Compare against 0.8.1](https://github.com/prusa3d/Prusa-Link/compare/44fa5666be3a6ef460a94edf73d5639b1db22ac6...31e85687953b7b91c14ba8522293cd135f4c39ba) confirms release tag is behind (137); [compare against pinned master](https://github.com/prusa3d/Prusa-Link/compare/44fa5666be3a6ef460a94edf73d5639b1db22ac6...f9c30a56109688ed5669c430b9dd2a595d57adf9) confirms inclusion in master ancestry (6 commits ahead).

Neither merge commit belongs to the 0.8.1 tag history. Both are ancestors of the examined master. The 0.8.2 and v0.8.2 refs did not resolve. No conclusion about other distribution channels, runtime correctness, or future release.

## Remaining verification

No new synthetic suite for this provenance task; latest verified [868/868](prusa-06-ci.json). Stage 02 is still not committed. Selected public-source discovery is nearing closure, but actual firmware/provider capability, installed version and authorized device connectivity remain open. Physical safety validation remains separate. No vendor implementation or device changes.
