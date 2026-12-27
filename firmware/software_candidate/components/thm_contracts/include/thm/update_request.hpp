#pragma once
#include "thm/boot_evidence.hpp"
#include "thm/maintenance_authority.hpp"
namespace thm::candidate {
// Native request admission only. Digest fields identify bytes attested by
// an injected verifier; this contract does not itself verify signatures.
struct CandidateImage {
    ImageDigest digest{};
    std::uint64_t bytes{};
    BootSlot target{};
    std::uint64_t layout{};
    constexpr bool operator==(CandidateImage const&) const noexcept=default;
};
struct UpdateRequest {
    MaintenanceIntent intent{};
    CandidateImage image{};
    BootIdentity rollback{};
    constexpr bool operator==(UpdateRequest const&) const noexcept=default;
};
struct VerifiedTransfer {
    CandidateImage image{};
    BootIdentity rollback{};
    Tick observed_at{};
    bool integrity{},compatibility{},authorization{};
};
struct TransferVerificationPort {
    void* context{};
    std::optional<VerifiedTransfer> (*read)(void*,std::optional<Tick>) noexcept{};
    [[nodiscard]] std::optional<VerifiedTransfer> current(std::optional<Tick> now) const noexcept{
        return context&&read?read(context,now):std::nullopt;
    }
};
struct UpdateRequestPort {
    void* context{};
    std::optional<FlashTicket> (*submit)(void*,UpdateRequest const&,std::optional<Tick>) noexcept{};
    [[nodiscard]] std::optional<FlashTicket> request(UpdateRequest const& r,std::optional<Tick> now) const noexcept{
        return context&&submit?submit(context,r,now):std::nullopt;
    }
};
}
