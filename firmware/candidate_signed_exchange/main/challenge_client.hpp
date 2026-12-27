#pragma once
#include "challenge_wire.hpp"
#include "peer_provision.hpp"
namespace thm::qualification {
// Provider must supply fresh unpredictable entropy on every call.
// A successful return is a contract, not proof of hardware RNG quality.
using ChallengeEntropy=std::array<std::uint8_t,24>;
struct ChallengeEntropyPort {
    void* context{};
    bool (*fill)(void*,ChallengeEntropy&) noexcept{};
};
// One serialized client lifetime per credential. Local time and the
// peer's request expiry are separate domains. No key export or raw signing.
class ChallengeClient final {
    friend class LocalClientExchange;
    friend class LocalIssuedService;
    friend class LocalIssuedRuntime;
    friend class ChallengeTcp;
    candidate::CredentialPort credentials_;
    ChallengeEntropyPort entropy_;
    std::optional<candidate::ApiCredential> bound_;
    candidate::AuthKey pin_{};
    std::array<std::uint8_t,64> secret_{};
    std::optional<SignedReplyVerifier> pending_{};
    // Bounded fault detection, not a statistical or cryptographic RNG proof.
    std::array<ChallengeEntropy,4> recent_entropy_{};
    std::size_t entropy_slot_{};
    std::optional<candidate::NetworkTick> last_now_{};
    std::uint64_t watermark_{};
    bool busy_{},ready_{},retired_{},provisioned_{};
    [[nodiscard]] PeerProvisionOwner* provision_owner() const noexcept;
    [[nodiscard]] bool signing_current() const noexcept;
    // Passive identity check: a stale transport must never cancel or read
    // a different pending operation, even when callers violate exclusivity.
    [[nodiscard]] bool owns_pending(candidate::SessionToken) const noexcept;
    void retire() noexcept;
    [[nodiscard]] bool observe(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool request_allowed(candidate::ApiRequest const&) const noexcept;
    // Non-reserving local preflight, not an authorization grant. The real
    // begin repeats live checks immediately before reserving and signing.
    [[nodiscard]] bool preflight(candidate::ApiRequest const&,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>) noexcept;
public:
    // Explicit raw qualification fixture; not trusted provisioning.
    ChallengeClient(candidate::CredentialPort,candidate::AuthKey const& pin,
        candidate::AuthKey const& seed,ChallengeEntropyPort) noexcept;
    // The caller cannot substitute a pin independently of the signed pair.
    ChallengeClient(PeerProvisionOwner&,candidate::AuthKey const& seed,ChallengeEntropyPort) noexcept;
    ~ChallengeClient();
    ChallengeClient(ChallengeClient const&)=delete;
    ChallengeClient& operator=(ChallengeClient const&)=delete;
    [[nodiscard]] std::optional<ChallengeRequestBytes> begin(candidate::ApiRequest,
        candidate::NetworkTick local_deadline,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<VerifiedReplyClaim> finish(std::span<std::uint8_t const>,
        bool eof,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool awaiting(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool cancel(std::optional<candidate::NetworkTick>) noexcept;
};
}
