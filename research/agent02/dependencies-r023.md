# THM-A02-R023 — Dragon-family dependency provenance and IDF 6 migration gap audit
24/12/2026 | Ajan 02 | Independent clean-room research only.

## Baseline and scope
THERMION starting main 84f76e57816c180acc6a550666f0fc413a89d5f7, tree 00d3289d2953c5a3a01caf6cd23b7341b4d1031f. Agent00 stage37 and Agent01 blocker triage reviewed. R022 report/evidence committed, but its handoff update had been blocked. R022 successful explicit ET_REL libc comparison remains evidenced by libc-r022.md and libc-r022-evidence.json; no full application link or runtime. This report independently records the next-stage state; no retry of the blocked write. No new replacement implementation files read or copied; public dependency metadata and historical CI logs only. No OEM BIN reread, product dependency admission, hardware or deployment.

## Current upstream identity
DragonCore main cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/tree 39b6aa9e96dcec03254cd94ca4a36b998092671e and DragonBreath main 274acfdf8c6f62ed824bed2ef599a38176dcf3dc/tree b48964c1f32e00e0c0520e376295302f3f087eb9 both rechecked unchanged. Both recursive trees returned complete, not truncated. 14 Core component manifests, one Core test lock and one Breath main manifest identified and fetched at these pins. Manifest evidence is metadata, not a dependency-import recommendation.

| Core component | Declared component version | Manifest blob |
|---|---|---|
| dc_bambu | 0.35.3 | 8c9fbb51d2c1c05d010ce097054d9ee2ea66188b |
| dc_breath_link | 0.1.0 | fc04af5546f213fa45bceeba438c118720951a73 |
| dc_evlog | 0.35.3 | b6ebf49490cf3f5dea2b85f183faf4d0f243652c |
| dc_lighting | 0.35.3 | 82db7895f3099c8f5bea045f8d9268195e78944d |
| dc_moonraker | 0.35.3 | 1c95d1010d99bdd3855b8f9959279111fca9f97d |
| dc_mqtt | 0.35.3 | 1ce9b36819412f1f96d9dce519ab56d2b2332ad1 |
| dc_peer | 0.1.0 | 5edf7eb2ee83d3b46f495107c1bcfbd94ba11996 |
| dc_pid | 0.1.0 | 08ef36858ec608432a56b9036d69f09ee97c77ab |
| dc_portal | 0.35.3 | 0755b54eb09e08b0bfdc558705407bc97bfffb03 |
| dc_prusa | 0.35.3 | 20af9e890d46e2bdbee11d4584093f9909bd8a7b |
| dc_registry | 0.1.0 | 31667a62e1c94f560edba5bfa069de256d647c89 |
| dc_source | 0.1.2 | f99cb9d8b5091cd45aef814b143e431dcc97a1c3 |
| dc_ui | 0.35.3 | 1c13aa7e8e12aa8be299bb1e0792973690145a5d |
| dc_wifi | 0.35.3 | d1e1b3b532c07df75d96430e57a8ffc24bef2069 |

14/14 declare MIT and IDF >=5.3. Nine declare version 0.35.3, four 0.1.0, one 0.1.2. These component versions are not repository tag v0.36.0, actual linked build identity, or evidence of 6.1.1 compatibility. Only three additional registry dependencies appear in the 14 manifests: lighting led_strip ^2.5.3, Moonraker websocket ^1.3.0, Wi-Fi mdns ^1.4.0. Absence of another declaration does not prove absence of a built-in SDK dependency or indirect dependency; implementation build files were deliberately not read.

## Lock versus actual CI versus product release
Core committed test lock blob d9673bc55c07370d7c09566c20c9f93a2b7480f6, target esp32c3, SDK 5.3.1, format version 2.0.0. [Exact Core head CI job](https://github.com/justinh-rahb/dragon-core/actions/runs/51383870359/job/158760421950), retrieved 1422-line log: actual manager default format 1.0.0 differs from committed 2.0.0; explicitly reports recreating and updating lock, then resolving four dependencies. Three registry versions match committed lock. Recreated lock hash not retrieved, so no claim of byte-identical or independently verified content hashes. Historical product release values from R008 actual logs are separate.

| Registry dependency | Core lock | Core CI actual resolved | Breath v1.1.22 actual log (R008) |
|---|---|---|---|
| esp_websocket_client | 1.8.0 | 1.8.0 | 1.9.0 |
| led_strip | 2.5.5 | 2.5.5 | not established in R008 |
| mdns | 1.11.3 | 1.11.3 | 1.16.1 |

Core lock recorded hashes respectively dc00233af846f3a744ada283a300e0d586040aadc3ee67361645ecdce4523672, 28c6509a727ef74925b372ed404772aeedf11cce10b78c3f69b3c66799095e2d, e81ca7a7f53ea34e78274df054da692c272e1315572876b237b1748e267c013b. These are committed metadata, not independently verified downloaded archive hashes. Breath manifest blob 28eeedc00d4cf80e35dfd84d078ab56cbc9c44ce selects 11 Core components, 9 repository tag references and 2 exact head references. R008 already pinned these; no new count of unique findings. No lock file found in the complete Breath tree under the exact dependencies.lock filename. Do not infer release dependency integrity or reproducibility from a successful build alone.

## Official SDK migration gap
Exact SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63, protocols migration document blob 814efcc84df9a49ecf4bfa62455e05eab3fc4, lines 12 and 234–236. [Official ESP32-C3 migration guide](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32c3/migration-guides/release-6.x/6.0/protocols.html): JSON and MQTT moved from bundled SDK components to managed components. R018 already proves isolated official MQTT 1.2.0 compilation; JSON selection/compilation not yet established. [cJSON candidate 1.7.19~2](https://components.espressif.com/components/espressif/cjson/versions/1.7.19~2/dependencies?language=en) declares IDF >=5.0, as does [WebSocket candidate 1.9.0](https://components.espressif.com/components/espressif/esp_websocket_client/versions/1.9.0/dependencies?language=en). Registry pages retrieved 24/12/2026; declared version range is not a target build or security audit. mDNS exact 1.16.1 registry dependency page not retrievable; 1.16.0 public registry listing verified, but its dependency page also unavailable. Do not claim current latest mDNS version or adopt 1.16.1 solely because of upstream release logs. [mDNS 1.16.0 listing](https://components.espressif.com/components/espressif/mdns/versions/1.16.0/readme?language=en).

Independent acceptance direction: explicit component-manager version, exact resolved lock and source hashes, retained lock regeneration evidence, exact compile profile and build output identity; no uncontrolled version drift. Select only required official dependencies, after provenance/license and independent functional/resource verification. JSON framing and semantic validation are distinct; cap depth/size/allocation, preserve rejection of ambiguous duplicate fields, do not treat a syntactically parsed object as fresh or authoritative. WebSocket session and mDNS discovery are transport/discovery, not source authenticity. No parser, product schema, security configuration, additional library or version choice admitted in this pass. Agent01 provider semantics remains separate.

## Continuation
151 historical finding IDs/25 acceptance domains unchanged, AC16/18/19/22/25 refined. R022 explicit ET_REL comparison PASS (Picolibc TEXT378, Newlib TEXT813; small probe only), R012/R018 actual component compile PASS; full product link, real RAM/CPU and physical tests OPEN. Next useful research: exact official JSON/WebSocket/mDNS component feasibility as isolated compile-only experiments if necessary, independently bounded parsing evidence, and product resource baseline only after authorized implementation. No new CI or synthetic tests claimed in this metadata audit. No DragonCore/DragonBreath source/dependency transfer. This file records continuity independently; prior HANDOFF.md remains at R021. Preserve Ajan00/01 lanes, status-only chat.
