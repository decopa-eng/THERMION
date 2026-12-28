#pragma once
#include "thm/configured_update_owner.hpp"
#include "thm/signed_image_verifier.hpp"
#include "signed_boot_attestation.hpp"
namespace thm::qualification {
enum class OtaStageResult : std::uint8_t { refused, staged_verified, aborted, unknown };
// Serialized synchronous platform adapter; abort only certifies no live
// backend operation, NOT that modified inactive bytes were restored.
struct OtaStageBackend {
    void* context{};
    bool (*begin)(void*,candidate::UpdateRequest const&) noexcept{};
    bool (*write)(void*,std::span<std::uint8_t const>) noexcept{};
    bool (*finish)(void*) noexcept{};
    bool (*read)(void*,std::size_t,std::span<std::uint8_t>) noexcept{};
    bool (*abort)(void*) noexcept{};
    // Called only after exact readback under the still-held lease.
    ManifestCommit (*persist_manifest)(void*,candidate::UpdateRequest const&,InstalledManifest const&) noexcept{};
};
struct OtaStageAuthority {
    void* context{};
    // Independent actual platform admission, including exclusive flash
    // owner, deployed layout/bootloader, thermal and consumer quiescence.
    // Synthetic maintenance admission alone is never this authority.
    bool (*check)(void*,candidate::UpdateRequest const&,candidate::FlashTicket,candidate::Tick) noexcept{};
    std::optional<candidate::Tick> (*clock)(void*) noexcept{};
};
// Historical staging receipt; never a standalone selection credential.
// A separate exclusive selection owner must keep flash/thermal/consumer
// quiescence through the entire selection operation, including journal
// writes. The released staging ticket is only a correlation identity.
struct OtaStagedReceipt {
    candidate::UpdateRequest request{};
    candidate::FlashTicket ticket{};
    InstalledManifest manifest{};
    candidate::Tick completed_at{};
};
enum class OtaSelectionResult : std::uint8_t { refused, selected, unknown };
struct OtaSelectionBackend {
    void* context{};
    // Fresh exact candidate bytes + authenticated persisted manifest,
    // live inactive geometry and currently selected rollback partition.
    bool (*revalidate)(void*,OtaStagedReceipt const&) noexcept{};
    // Durable exact pending record before any selector mutation.
    ManifestCommit (*prepare)(void*,OtaStagedReceipt const&) noexcept{};
    bool (*choose)(void*,OtaStagedReceipt const&) noexcept{};
    // Verify actual selected slot, retained running identity and exact
    // candidate. Do not infer success from a setter acknowledgement.
    bool (*read_selected)(void*,OtaStagedReceipt const&) noexcept{};
    // Durable completion of the exact pending transaction.
    ManifestCommit (*complete)(void*,OtaStagedReceipt const&) noexcept{};
};
struct OtaSelectionAuthority {
    void* context{};
    bool (*check)(void*,OtaStagedReceipt const&,candidate::Tick) noexcept{};
};
// One attempt, immutable borrowed image for this synchronous call only.
// Owner must be exclusively dedicated to this transaction. All sources
// share the same actual monotonic epoch, no restamping of old evidence.
// Selection is a separate one-shot transaction requiring fresh proof,
// durable journal and independent exclusivity; never reboots.
class LeasedOtaStager final {
    candidate::ConfiguredUpdateOwner& owner_;
    const candidate::ImageTrustPolicy policy_;
    const OtaStageBackend backend_;
    const OtaStageAuthority authority_;
    bool attempted_{},busy_{},selection_attempted_{};
    std::optional<OtaStagedReceipt> staged_{};
    std::optional<candidate::SelectionEvidence> selected_{};
public:
    LeasedOtaStager(candidate::ConfiguredUpdateOwner& owner,candidate::ImageTrustPolicy policy,
        OtaStageBackend backend,OtaStageAuthority authority) noexcept:
        owner_(owner),policy_(policy),backend_(backend),authority_(authority){}
    LeasedOtaStager(LeasedOtaStager const&)=delete;
    LeasedOtaStager& operator=(LeasedOtaStager const&)=delete;
    [[nodiscard]] OtaStageResult stage(candidate::UpdateRequest const&,candidate::SignedImageView,bool) noexcept;
    [[nodiscard]] OtaSelectionResult select(OtaSelectionBackend,OtaSelectionAuthority,bool local_approval) noexcept;
    [[nodiscard]] candidate::SelectionEvidencePort selection_port() & noexcept;
    candidate::SelectionEvidencePort selection_port() &&=delete;
};
}
