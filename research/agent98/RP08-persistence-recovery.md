# RP08 — Persistence, update and recovery research closure

## Scope and evidence

This is a bounded desktop conclusion, not approval of an update design or a physical recovery test. Prior studies R018 and R027 already distinguish readable persistent records from semantically compatible records and boot identity from mere version labels. The migration fault model separately covers interrupted write boundaries. Repeating those models is not necessary.

| Evidence | Pinned identity |
|---|---|
| ESP-IDF 6.1.1 research source | commit 051e4c4eb20346e043cdd47bc388fde75ff8af63 |
| components/app_update/esp_ota_ops.c | blob 4ee7814beaf2c3a00909f69167eed39ea50b7c02 |
| components/app_update/include/esp_ota_ops.h | blob 4d99d7ae8f04645879b5b74df3e0b3c22de00d93 |
| [R018](R018-versioned-persistence.md) | 130c143f687ca6067007a12b978bdfaa40d54c77 |
| [R027](R027-boot-identity.md) | 7fc32b6a1da4fee16995980dbae876644585aa87 |
| [Migration fault model](../nvs-migration-fault-model.md) | 69bc915d5290bb35380917e963eb727ff1efbf21 |
| [OTA recovery](../ota-recovery-validation.md) | 59a9e291c264eb0f4a9e95ff3382dde6744aa813 |
| [Partition boundary](../hardware-protection-partition-boundary.md) | bb60acdf16037c19320d1a74281d0be5d0c2336e |

## Additional source-level findings

**RP08-FIND-001 — ownership termination is distinct from update success.** The valid-handle path of esp_ota_end (source lines 617–659) removes/frees its operation entry on cleanup, including failure paths after final partial write, validation, or optional staging-to-final copy. The header contract (180–230) separately states that the handle is no longer valid regardless of end result. Application-level completion must distinguish handle consumption from durable outcome; a generic retry of the same handle is not justified. Abort is a separate lifecycle operation. No failure injection was performed.

**RP08-FIND-002 — validation and boot selection are different durable boundaries.** The boot-selection path validates before selecting (849–865); the metadata rewrite helper erases then writes the selected sector (661–675). Neither successful image validation nor a requested boot target alone establishes that the next actual boot is confirmed. Pending-verification policy can reject initiation/resumption (155–182, 262–269). Exact partition table, bootloader build, rollback configuration, device security state and actual recovery are external evidence, not derivable from an application-only artifact.

| Boundary | Required independent evidence |
|---|---|
| Persistence read | backend compatibility, schema identity, semantic checks |
| Interrupted migration | old/new completeness and verified commit boundary |
| Update write/end | operation ownership, finalization status and durable effects |
| Boot selection | validated image, durable selection metadata, observed actual boot |
| Confirmation | running identity, health verification and configured rollback semantics |
| Recovery/rearm | independent safety permission, no assumption that restart restores previous intent |

No production update procedure, partition layout, key, configuration, hardware operation or destructive test is authorized here.

**Disposition: CLOSED-EVIDENCED (bounded desktop question).** Physical power-cut, bootloader/partition identity, actual rollback, durable recovery and all applicable P0 gates remain open. Existing R018/R027 and migration models are reused without recounting them as new experiments.
