#pragma once
#include "thm/flash_lease_owner.hpp"
#include "thm/lease_completion_evidence.hpp"
namespace thm::candidate {
// Serialized adapter for the actual native storage owner. All transaction
// calls must go through this adapter; owner and adapter outlive borrowers.
// A receipt describes release only, never image selection or physical safety.
class FlashCompletionWitness final {
    FlashLeaseOwner& owner_;
    std::optional<LeaseCompletionEvidence> receipt_{};
public:
    explicit FlashCompletionWitness(FlashLeaseOwner& owner) noexcept:owner_(owner){}
    FlashCompletionWitness(FlashCompletionWitness const&)=delete;
    FlashCompletionWitness& operator=(FlashCompletionWitness const&)=delete;
    [[nodiscard]] FlashLeasePort port() & noexcept;
    FlashLeasePort port() &&=delete;
    [[nodiscard]] LeaseCompletionEvidencePort evidence() const & noexcept;
    LeaseCompletionEvidencePort evidence() const &&=delete;
};
}
