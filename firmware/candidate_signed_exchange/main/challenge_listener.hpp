#pragma once
#include "challenge_tcp.hpp"
namespace thm::qualification {
// Isolated loopback only. A trusted caller reserves the token independently;
// neither TCP nor raw network events establish identity. Owns its signer for
// one credential lifetime, without exposing a typed or legacy fallback.
enum class ChallengeAccept : std::uint8_t { pending, accepted, rejected, retired };
class ChallengeListener final {
    candidate::NetworkStatusPort network_;
    candidate::CredentialPort credentials_;
    PeerProvisionOwner* provision_{};
    std::optional<candidate::ApiCredential> bound_;
    bool opened_{},active_{},retired_{},busy_{};
    SignedReplyServer server_;
    ChallengeTcp transport_;
    OwnedStream listener_{};
    std::optional<candidate::NetworkTick> last_{};
    candidate::NetworkTick expiry_{};
    std::uint64_t watermark_{};
    std::uint16_t port_{};
    std::optional<candidate::SessionToken> reserved_{};
    candidate::NetworkTick reserved_deadline_{};
    [[nodiscard]] candidate::CredentialPort scoped_credentials() const noexcept;
    [[nodiscard]] bool live(std::optional<candidate::NetworkTick>) noexcept;
    void retire() noexcept;
    [[nodiscard]] bool eligible(candidate::SessionToken,candidate::NetworkTick,candidate::NetworkTick) const noexcept;
    [[nodiscard]] ChallengeAccept accept_snapshot(candidate::SessionToken,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step_active(std::optional<candidate::NetworkTick>) noexcept;
public:
    // Explicit raw qualification fixture; not trusted provisioning.
    ChallengeListener(candidate::NetworkStatusPort,candidate::CredentialPort,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey seed) noexcept;
    ChallengeListener(candidate::NetworkStatusPort,PeerProvisionOwner&,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey seed) noexcept;
    ~ChallengeListener();
    ChallengeListener(ChallengeListener const&)=delete;
    ChallengeListener& operator=(ChallengeListener const&)=delete;
    [[nodiscard]] bool open(candidate::NetworkTick expiry,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::uint16_t port() const noexcept{return port_;}
    [[nodiscard]] ChallengeAccept accept_once(candidate::SessionToken,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick>) noexcept;
    // Trusted caller supplies the independently assigned token once.
    // No accept or watermark consumption during reservation. While reserved,
    // only poll_reserved may drive accept/dispatch; stop abandons the queue.
    [[nodiscard]] bool reserve(candidate::SessionToken,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    // Immutable issuer-bound admission; raw reserve remains a fixture path.
    [[nodiscard]] bool reserve_issued(IssuedLocalRequest const&,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult poll_reserved(std::optional<candidate::NetworkTick>) noexcept;
    void stop() noexcept;
};
}
