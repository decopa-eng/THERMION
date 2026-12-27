#pragma once
#include "thm/api_signature_grant.hpp"
#include "thm/native_api_ingress.hpp"
#include "thm/remote_stop_owner.hpp"
namespace thm::candidate {
// V2 application envelope: 18-byte request, 8-byte credential generation,
// 32-byte epoch, 64-byte Ed25519 signature. The transport token is included
// in the canonical signed data and must match the live session.
inline constexpr std::size_t signed_api_request_size=122;
[[nodiscard]] std::optional<SignedApiProof> decode_signed_api(SessionToken,std::span<std::uint8_t const>) noexcept;
[[nodiscard]] std::optional<SignedApiProof> decode_signed_api(SessionPayload const&) noexcept;
// One serialized composition per credential store. No external proof callback,
// no unsigned fallback, no public grant port. Borrowed providers must outlive
// the owner; actual network protocol adapters remain separate.
class SignedApiIngress final {
    NetworkSessionReader input_;
    NetworkStatusPort network_;
    CredentialPort credentials_;
    std::optional<ApiCredential> bound_{};
    std::optional<SignedApiProof> proof_{};
    std::optional<SessionPayload> pending_{};
    std::optional<NetworkTick> tick_{};
    bool busy_{};
    [[nodiscard]] NetworkStatusPort scoped_network() noexcept;
    [[nodiscard]] ApiProofSource proof_source() noexcept;
    [[nodiscard]] SessionReadPort staged_input() noexcept;
    ApiSignatureGrant grant_;
    RemoteStopOwner stop_;
    NativeApiIngress ingress_;
public:
    SignedApiIngress(TransportLane,SessionReadPort,NetworkStatusPort,CredentialPort,
        ApiStatusPort,thm::MockModes&,NetworkTick ttl) noexcept;
    SignedApiIngress(SignedApiIngress const&)=delete;
    SignedApiIngress& operator=(SignedApiIngress const&)=delete;
    [[nodiscard]] ApiReply handle(SessionToken,std::optional<NetworkTick>) noexcept;
};
}
