# THERMION — Agent 98 R040 | SDK Wi-Fi archive dependency screening and retention boundaries

**Date:** 2026-12-24  
**Baseline:** 96bc1d633b4838b0a9b45b2f7c00f72757f244cf  
**Status:** ACTUAL ARCHIVE INVENTORY AND HOST PARTIAL-LINK WITNESS COMPLETE / FINAL RETENTION AND RUNTIME ACCEPTANCE OPEN

## Scope and provenance

R039 measured selected input sections in two SDK archives. R040 extends the inventory to all seven prebuilt native C3 Wi-Fi archives declared by the pinned component CMake file, and examines potential symbol dependencies rather than repeating section byte accounting. The CMake file declares six other archive dependencies for each of seven archive targets (42 directed pairs); this does not prove 42 retained dependencies. The public Wi-Fi initialization contract includes resource allocation and starting a task; the source wrapper invokes internal initialization. No private OEM implementation or proprietary library bytes transferred.

- [components/esp_wifi/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/CMakeLists.txt) — blob a0c6f614167afc5515f23bab83238242ef434b54, lines 88–124
- [components/esp_wifi/linker.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/linker.lf) — blob 830cdef2de8456696a738a67d461cbde18f99b6c, lines 103–166
- [components/esp_wifi/src/wifi_init.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/src/wifi_init.c) — blob 7209805dbe560af4b456cf41d184c16671e5efff, lines 450–490
- [components/esp_wifi/include/esp_wifi.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/include/esp_wifi.h) — blob d37c9da0e6e1c111f3b564fb677e27defbeea7a7, lines 390–430
- [docs/en/api-guides/performance/size.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/size.rst) — blob 88156f6cbda98a8934279ad167eeed8ecb778098, lines 19–32

## Actual official SDK archive inventory

[Run 51544855701](https://github.com/decopa-eng/THERMION/actions/runs/51544855701), job 159302370972, success. Pinned SDK/container and workflow head 42bc9ad3b1d46ed7c07ed495c2dcfe09ac7a50ce. Full normalized log 17996 characters, embedded JSON 4631 characters; source marker and seven archive completion markers checked. Both R039 archive hashes match. [Original harness](R040-dependencies.py), [workflow](../../.github/workflows/agent98-r040-wifi-dependencies.yml), [measured evidence](R040-evidence.json) blob f34ee1f6324a1b9134e0138b01fcbaf277a2dec6. Actual ar member counts and readelf symbol tables from seven archives, no SDK archive link or code execution.

| Archive | Members | File bytes | Distinct definitions | Distinct imports | Weak-only | Same archive possible | Outside inventory | Unique other archive | Multiple other archives |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| core | 1 | 4108 | 8 | 4 | 0 | 0 | 2 | 2 | 0 |
| espnow | 2 | 68300 | 48 | 61 | 0 | 21 | 5 | 35 | 0 |
| mesh | 15 | 1004804 | 596 | 307 | 0 | 192 | 28 | 87 | 0 |
| net80211 | 50 | 1287346 | 1188 | 793 | 6 | 522 | 78 | 187 | 0 |
| pp | 30 | 541180 | 937 | 517 | 1 | 408 | 80 | 28 | 0 |
| smartconfig | 8 | 199862 | 154 | 97 | 0 | 70 | 15 | 12 | 0 |
| wapi | 3 | 46870 | 25 | 26 | 0 | 9 | 6 | 11 | 0 |
| Sum | 109 | 3152470 | 2956 | 1805 | 7 | 1222 | 214 | 362 | 0 |

Definitions and imports are distinct names **within** each archive; sums can count a name in multiple archives. Global, weak and unique bindings screened; no claim of link resolution by type, visibility, strength, version or relocation. Weak-only imports classified first. Same-archive candidates may still require extraction. Outside-inventory names may be supplied by another SDK component or ROM. A unique other archive means exactly one candidate provider archive in this limited inventory, not a guaranteed unique definition or required link edge. No symbol names from proprietary binaries published.

## Potential graph

14 of 42 directed pairs have nonzero unique-other-archive candidates (all possible-other-archive counts equal unique counts in this inventory). The graph covers all member symbol tables, including potentially unextracted or discarded members. Nonzero candidate edges:

| Importing archive | Candidate provider | Distinct names |
|---|---|---:|
| core | net80211 | 2 |
| espnow | net80211 | 31 |
| espnow | pp | 4 |
| mesh | core | 1 |
| mesh | net80211 | 72 |
| mesh | pp | 14 |
| net80211 | core | 6 |
| net80211 | espnow | 3 |
| net80211 | mesh | 14 |
| net80211 | pp | 164 |
| pp | net80211 | 28 |
| smartconfig | net80211 | 12 |
| wapi | net80211 | 10 |
| wapi | pp | 1 |

Strongly connected groups: core, espnow, mesh, net80211, pp; smartconfig; wapi. Reachability from each node: core → core, espnow, mesh, net80211, pp; espnow → core, espnow, mesh, net80211, pp; mesh → core, espnow, mesh, net80211, pp; net80211 → core, espnow, mesh, net80211, pp; pp → core, espnow, mesh, net80211, pp; smartconfig → core, espnow, mesh, net80211, pp, smartconfig; wapi → core, espnow, mesh, net80211, pp, wapi. The nontrivial group is a warning against treating one whole archive as an independently removable feature based only on its name. Aggregate graph closure overapproximates potential symbol relationships; it is not member-level selection, retained relocation reachability, runtime call graph, or proof that disabling a feature is impossible. Declared CMake dependency edges likewise cannot establish actual cost.

## Separate actual host witness

[Reproducer](R040-host-repro.sh), [actual host evidence](R040-host-evidence.json) blob 04ba137984517c9a1f692c7e336f445f4d775653. Four original synthetic C object compilations, three archives, three GNU ld 2.44 ET_REL partial links on x86_64, GCC 14.2. All entry zero, no program headers. A root imports one sibling, one unique cross-archive provider, one outside symbol, one ambiguous strong/weak provider, and one weak optional symbol. Ordered A/B/C and reversed grouped C/B/A resolve b,c,shared,sibling,optional and leave ext deliberately undefined; reversed ungrouped C/B/A retains only root and sibling, leaving b,ext,shared and weak optional unresolved. Actual SHA256 and nm results retained. The optional symbol is defined when the member containing another required definition is extracted; weak-only import classification is not absence of possible retention. Original shell commands preserved with quoting and pipefail added for publication. No execution or target extrapolation.

## Optimization acceptance

OPT-FW: use actual generated map, member extraction and retained allocated relocations to attribute costs before removing dependencies; raw archive lengths include metadata and are not firmware sizes. OPT-RAM: static sections and runtime allocations need separate measurement. OPT-CPU and OPT-WIFI: aggregate graph is not a timing or traffic measurement; matched latency, CPU, heap, reconnect and throughput evidence required. No removal of Wi-Fi features or security capabilities, production flag choice, new OEM decoding, executable firmware, hardware operation or P0 closure. Independent Clean-Room Firmware mandatory.
