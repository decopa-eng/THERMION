#pragma once
#include "nvs_ota_selection_journal.hpp"
namespace thm::qualification {
enum class BootConfirmationResult : std::uint8_t { refused,confirmed,unknown };
struct BootConfirmationSample {
    OtaSelectionJournalBytes record{};
    OtaRecoveryView view{};
};
// Fresh independently verified current-boot samples. Serialized exclusive
// owner throughout; historical tickets and timestamps are not live authority.
struct BootConfirmationBackend {
    void* context{};
    std::optional<BootConfirmationSample> (*sample)(void*,candidate::Tick deadline) noexcept{};
    bool (*mark_valid)(void*,BootConfirmationSample const&,candidate::Tick not_before,candidate::Tick deadline) noexcept{};
    std::optional<candidate::Tick> (*clock)(void*) noexcept{};
    ManifestCommit (*retire)(void*,BootConfirmationSample const&,candidate::Tick,candidate::Tick) noexcept{};
};
struct BootConfirmationAuthority {
    void* context{};
    // Independent qualified health, exact current boot, config compatibility,
    // thermal/network/flash quiescence and deployed no-eFuse-write policy.
    // Signature or SDK state alone is insufficient. Check before and after.
    bool (*check)(void*,BootConfirmationSample const&,candidate::Tick) noexcept{};
    // Separate incomplete-transaction admission; never changes history.
    bool (*pending_reconciliation)(void*,BootConfirmationSample const&,candidate::Tick) noexcept{};
};
// Rejection is not reboot or proof that the predecessor has run.
// Separate authority attests failed health and predecessor compatibility.
enum class BootRollbackResult : std::uint8_t { refused,predecessor_selected,unknown };
struct BootRollbackSample {
    BootConfirmationSample current{};
    InstalledManifest predecessor{};
};
struct BootRollbackBackend {
    void* context{};
    std::optional<BootRollbackSample> (*sample)(void*,candidate::Tick deadline) noexcept{};
    bool (*mark_invalid)(void*,BootRollbackSample const&,candidate::Tick not_before,candidate::Tick deadline) noexcept{};
};
struct BootRollbackAuthority {
    void* context{};
    bool (*check)(void*,BootRollbackSample const&,candidate::Tick) noexcept{};
    bool (*pending_reconciliation)(void*,BootConfirmationSample const&,candidate::Tick) noexcept{};
};
// Separate authority attests durable archival of the exact record and
// qualified current health/config/quiescence. Rollback additionally
// requires an independent durable record of the actual rejected candidate
// boot followed by the currently observed predecessor; no inferred rollback.
struct BootRetirementAuthority {
    void* context{};
    bool (*check)(void*,BootConfirmationSample const&,candidate::Tick) noexcept{};
    // Exact historical candidate identity for this archived transaction,
    // not a guess from the currently running predecessor or SDK flag.
    std::optional<candidate::BootIdentity> (*rejected_history)(void*,BootConfirmationSample const&,candidate::Tick) noexcept{};
    // Separate explicit resolution of an incomplete selection record.
    // Archive original pending bytes; never attest selection completion.
    bool (*pending_reconciliation)(void*,BootConfirmationSample const&,candidate::Tick) noexcept{};
};
enum class BootRetirementResult : std::uint8_t { refused,retired,unknown };
class BootConfirmationOwner final {
    const BootConfirmationBackend backend_;
    const BootRollbackBackend rollback_;
    bool attempted_{},busy_{};
public:
    explicit BootConfirmationOwner(BootConfirmationBackend backend,BootRollbackBackend rollback={}) noexcept:
        backend_(backend),rollback_(rollback){}
    BootConfirmationOwner(BootConfirmationOwner const&)=delete;
    BootConfirmationOwner& operator=(BootConfirmationOwner const&)=delete;
    [[nodiscard]] BootRollbackResult reject(BootRollbackAuthority,candidate::Tick duration,bool local_approval) noexcept;
    [[nodiscard]] BootConfirmationResult confirm(BootConfirmationAuthority,candidate::Tick duration,bool local_approval) noexcept;
    [[nodiscard]] BootRetirementResult retire(BootRetirementAuthority,candidate::Tick duration,bool local_approval) noexcept;
};
#ifdef ESP_PLATFORM
class SdkBootConfirmation final {
    friend class SdkOtaArchiveReceiver;
    NvsOtaSelectionJournal& journal_;
    SdkBootObserver& observer_;
    const candidate::ImageTrustPolicy policy_;
    BootConfirmationOwner owner_;
    [[nodiscard]] std::optional<BootConfirmationSample> sample(candidate::Tick deadline) noexcept;
    [[nodiscard]] bool mark_valid(BootConfirmationSample const&,candidate::Tick not_before,candidate::Tick deadline) noexcept;
    [[nodiscard]] std::optional<BootRollbackSample> rollback_sample(candidate::Tick deadline) noexcept;
    [[nodiscard]] bool mark_invalid(BootRollbackSample const&,candidate::Tick not_before,candidate::Tick deadline) noexcept;
    [[nodiscard]] ManifestCommit retire_confirmed(BootConfirmationSample const&,candidate::Tick not_before,candidate::Tick deadline) noexcept;
    // Only the configured archive receiver may request SDK retirement.
    // Unlike the generic native owner, this path always verifies NVS proof.
    [[nodiscard]] BootRetirementResult retire(std::uint64_t domain,std::array<std::uint8_t,32> const& key,
        BootConfirmationAuthority,candidate::Tick duration,bool local_approval) noexcept;
public:
    SdkBootConfirmation(NvsOtaSelectionJournal&,SdkBootObserver&,candidate::ImageTrustPolicy) noexcept;
    SdkBootConfirmation(SdkBootConfirmation const&)=delete;
    SdkBootConfirmation& operator=(SdkBootConfirmation const&)=delete;
    [[nodiscard]] BootRollbackResult reject(BootRollbackAuthority,candidate::Tick duration,bool local_approval) noexcept;
    [[nodiscard]] BootConfirmationResult confirm(BootConfirmationAuthority,candidate::Tick duration,bool local_approval) noexcept;
};
#endif
}
