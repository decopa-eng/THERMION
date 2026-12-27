#pragma once
#include "candidate_http_response.hpp"
#include "signed_reply_verifier.hpp"
#include "challenge_wire.hpp"
#include "peer_provision.hpp"
#include "thm/signed_api_ingress.hpp"
namespace thm::qualification {
struct DetachedServerReply {
    CandidateHttpResponse response;
    candidate::AuthSignature signature{};
};
// Isolated serialized server composition. Takes a separately provisioned
// seed by value to isolate provider callbacks; erase the local copy after
// derivation. Caller owns and erases the original. No raw signing port,
// no key export, no actual transport or persistent storage. A mock STOP
// result is not a physical acknowledgement. One lifetime per credential.
class SignedReplyServer final {
    friend class ChallengeListener;
    candidate::NetworkStatusPort network_;
    candidate::CredentialPort credentials_;
    PeerProvisionOwner* provision_{};
    std::optional<candidate::ApiCredential> bound_;
    candidate::AuthKey public_{};
    std::array<std::uint8_t,64> secret_{};
    struct StagedProof {
        candidate::SessionToken token{};
        std::array<std::uint8_t,candidate::signed_api_request_size> bytes{};
    };
    // Store only the exact signed envelope. The generic session reader
    // still receives its normal full, independently owned payload.
    std::optional<StagedProof> staged_{};
    std::optional<candidate::NetworkTick> last_now_{};
    std::uint64_t operation_{};
    bool busy_{},ready_{},retired_{};
    [[nodiscard]] candidate::SessionReadPort input() noexcept;
    [[nodiscard]] candidate::CredentialPort scoped_credentials() const noexcept;
    [[nodiscard]] bool observe_authority(std::optional<candidate::NetworkTick>) noexcept;
    void retire() noexcept;
    candidate::SignedApiIngress ingress_;
public:
    // Explicit raw qualification fixture; not trusted provisioning.
    SignedReplyServer(candidate::NetworkStatusPort,candidate::CredentialPort,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey seed) noexcept;
    SignedReplyServer(candidate::NetworkStatusPort,PeerProvisionOwner&,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey seed) noexcept;
    ~SignedReplyServer();
    SignedReplyServer(SignedReplyServer const&)=delete;
    SignedReplyServer& operator=(SignedReplyServer const&)=delete;
    [[nodiscard]] std::optional<candidate::AuthKey> public_key() const noexcept;
    // Live preflight only: no request decoding, signing or operation reservation.
    [[nodiscard]] bool tick(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<ChallengeReplyBytes> handle_wire(candidate::SessionToken,
        std::span<std::uint8_t const>,bool eof,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<DetachedServerReply> handle(candidate::SignedApiProof,
        ReplyChallenge,std::optional<candidate::NetworkTick>) noexcept;
};
}
