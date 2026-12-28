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
// One attempt, immutable borrowed image for this synchronous call only.
// Owner must be exclusively dedicated to this transaction. All sources
// share the same actual monotonic epoch, no restamping of old evidence.
// Manifest persistence is part of staging; no boot selection, reboot or product admission.
class LeasedOtaStager final {
    candidate::ConfiguredUpdateOwner& owner_;
    const candidate::ImageTrustPolicy policy_;
    const OtaStageBackend backend_;
    const OtaStageAuthority authority_;
    bool attempted_{},busy_{};
public:
    LeasedOtaStager(candidate::ConfiguredUpdateOwner& owner,candidate::ImageTrustPolicy policy,
        OtaStageBackend backend,OtaStageAuthority authority) noexcept:
        owner_(owner),policy_(policy),backend_(backend),authority_(authority){}
    LeasedOtaStager(LeasedOtaStager const&)=delete;
    LeasedOtaStager& operator=(LeasedOtaStager const&)=delete;
    [[nodiscard]] OtaStageResult stage(candidate::UpdateRequest const&,candidate::SignedImageView,bool) noexcept;
};
}
