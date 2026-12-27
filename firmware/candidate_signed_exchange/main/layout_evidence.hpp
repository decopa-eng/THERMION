#pragma once
#include "challenge_client.hpp"
#include "thm/signed_api_ingress.hpp"

namespace thm::qualification::layout_evidence {
using namespace candidate;
// Reconstructed field layouts from Rev390 and Rev383 respectively.
// Compare on the compiler/ABI that actually builds the current code.
// These are not historical binary measurements or runtime stack bounds.
struct PreviousChallengeClientLayout {
    CredentialPort credentials;
    ChallengeEntropyPort entropy;
    std::optional<ApiCredential> bound;
    AuthKey pin;
    std::array<std::uint8_t,64> secret;
    std::optional<SignedReplyVerifier> pending;
    std::array<ChallengeEntropy,4> recent_entropy;
    std::size_t entropy_slot;
    std::optional<NetworkTick> last_now;
    NetworkTick deadline;
    std::uint64_t watermark;
    bool busy,ready,retired;
};
struct PreviousSignedIngressLayout {
    NetworkSessionReader input;
    NetworkStatusPort network;
    CredentialPort credentials;
    std::optional<ApiCredential> bound;
    std::optional<SignedApiProof> proof;
    std::optional<SessionPayload> pending;
    std::optional<NetworkTick> tick;
    bool busy;
    ApiSignatureGrant grant;
    RemoteStopOwner stop;
    NativeApiIngress ingress;
};
static_assert(sizeof(ChallengeClient)+sizeof(NetworkTick)<=sizeof(PreviousChallengeClientLayout));
static_assert(sizeof(SignedApiIngress)+session_capacity<=sizeof(PreviousSignedIngressLayout));
}
