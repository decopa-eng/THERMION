# Stage 64 — Manufacturer protection evidence and application-file partition boundary

Ajan 00 / 2026-12-24. [Structured evidence](hardware-protection-partition-boundary-evidence.json). Pinned primary repository 2b9596864c24d57048f6ae2f8554dceb617c3241; manufacturer documentation accessed 2026-12-24. No third-party firmware implementation consulted or reused as evidence.

## THM-HW-001 — documented hardware envelope, not a safety case

The [manufacturer wiki](https://btt.dev.biquwiki.com/en/docs/panda-series/module/panda-breath), revision log and specifications, distinguishes hardware V1.0 and V1.1, with a mechanical revision dated 2026-05-30. It specifies a 300 W PTC, 350 W operating rating, 110–220 V AC input, 3.3 V logic and two fans. Its listed PTC limit is 105 °C and maximum chamber temperature is 60 °C. These are manufacturer-stated product specifications, not independently accepted THERMION limits or measured safety trip points. Earlier selected binary temperature comparisons cannot be used to establish cutoff independence or physical accuracy. The actual owned unit revision and electrical differences remain unverified.

## THM-HW-002 — independent protection evidence classification

The same wiki's firmware warning identifies a thermistor-related software protection sensitivity issue and a first-heating calibration change in V1.0.2. This is a manufacturer statement, not a reproduced malfunction; no workaround or reduction of protection proposed. The [pinned product README](https://github.com/bigtreetech/Panda_Breath/blob/2b9596864c24d57048f6ae2f8554dceb617c3241/readme.md) documents a manual main power switch; installation documentation describes thermal insulation at specified mounting locations. Neither proves an automatic independent thermal cutoff, stuck-switch protection, electrical isolation topology or protective earth. The reviewed pinned repository inventory does not identify a PCB schematic or independent cutoff component specification. The physical P0 requirements remain open: qualified verification of actual revision, component identity and ratings, circuit independence, safe reset and single-fault behavior. Do not energize or bypass protection to obtain evidence.

## THM-OTA-013 — full-file bytewise partition signature screen

The pinned official repository tree contains six application BINs and two firmware release-note text files; no separately identified bootloader or partition table file. Stage 14's aligned scan is expanded to every complete 32-byte file window. Results:

| Version | Raw partition magic hits | Plausible standard app/data entries | MD5 marker hits |
|---|---:|---:|---:|
| 1.0.1 | 0 | 0 | 0 |
| 1.0.2 | 0 | 0 | 0 |
| 1.0.3 | 0 | 0 | 0 |
| 1.0.4 | 0 | 0 | 0 |
| 1.0.5 | 2 | 0 | 0 |
| 04.00.00.02 | 1 | 0 | 0 |

The standard record screen requires positive aligned offset/size, app alignment and a bounded end, as detailed in JSON. All raw hits fail these plausibility criteria. No standard partition table MD5 marker with reserved FF padding was observed. This is a negative result on distributed application bytes only, not a proof of absence in actual Flash. Custom/encoded/encrypted records and undistributed regions are not covered. Public format reference: [esp_flash_partitions.h](https://github.com/espressif/esp-idf/blob/v5.3.3/components/bootloader_support/include/esp_flash_partitions.h).

## THM-OTA-012 — header interpretation and remaining deployment evidence

All six selected headers identify ESP32-C3, DIO, size code 2 (4 MiB header capacity), clock code 15 (clock source divided by one), app secure_version 0, and hash-appended flag 1. The selected image boundary leaves 32 bytes after aligned checksum end. The [SDK header contract](https://github.com/espressif/esp-idf/blob/v5.3.3/components/bootloader_support/include/esp_app_format.h) distinguishes the simple appended digest from secure-boot signatures. The header does not measure installed flash capacity, actual clock, eFuse state or active bootloader policy. No partition offsets or production layout adopted. Actual bootloader/partition metadata and qualified recovery evidence are required to close THM-OPEN-005; no device operation authorized by this research step.

The independent CI verifier repeats image hash, bytewise screen, header and digest boundary checks, including embedded SHA-256 verification. It does not verify mutable manufacturer statements or physical protection. GNU C++23 / ESP-IDF 6.1.1 unchanged. No implementation, deployment or P0 closure.

**CI execution follow-up:** [run 51509068370](https://github.com/decopa-eng/THERMION/actions/runs/51509068370), job 159185821169, exact commit d2919fd3fdf713ec729aa7a3f9d20c783189f42a. Completed successfully; six new application partition boundary groups and all earlier regression groups passed. [CI result](agent00-stage64-ci-result.json). No physical safety acceptance.

**Registry correction (Stage 70):** The original Stage 64 partition-screen ID THM-OTA-011 collided with the Stage 27 boot-comparison record. Canonical partition-screen ID is THM-OTA-013; THM-OTA-012 is unchanged. Historical commits, evidence JSON and CI results remain unchanged.
