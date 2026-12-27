#pragma once
#include "challenge_client.hpp"
#include "signed_reply_server.hpp"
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
// Reconstructed Rev392 server layout, with the full staged SessionPayload.
struct PreviousSignedServerLayout {
    NetworkStatusPort network;
    CredentialPort credentials;
    PeerProvisionOwner* provision;
    std::optional<ApiCredential> bound;
    AuthKey public_key;
    std::array<std::uint8_t,64> secret;
    std::optional<SessionPayload> staged;
    std::optional<NetworkTick> last_now;
    std::uint64_t operation;
    bool busy,ready,retired;
    SignedApiIngress ingress;
};
// Reconstructed Rev393 exact-body staging layout.
struct PreviousCompactStage {
    SessionToken token;
    std::array<std::uint8_t,signed_api_request_size> bytes;
};
struct PreviousCompactServerLayout {
    NetworkStatusPort network;
    CredentialPort credentials;
    PeerProvisionOwner* provision;
    std::optional<ApiCredential> bound;
    AuthKey public_key;
    std::array<std::uint8_t,64> secret;
    std::optional<PreviousCompactStage> staged;
    std::optional<NetworkTick> last_now;
    std::uint64_t operation;
    bool busy,ready,retired;
    SignedApiIngress ingress;
};
// Rev375 original provisioning owner member layout.
struct PreviousProvisionOwnerLayout {
    AuthKey root,scope;
    ProvisionCheckpoint checkpoint;
    ProvisionCheckpointPort journal;
    bool journaled,busy;
    std::optional<PeerProvision> active;
    std::optional<NetworkTick> last;
    bool retired;
};
// The issuer adds an eight-byte counter; retain at least 56 bytes of the prior savings.
static_assert(sizeof(PeerProvisionOwner)+56<=sizeof(PreviousProvisionOwnerLayout));
static_assert(sizeof(SignedReplyServer)+128<=sizeof(PreviousCompactServerLayout));
static_assert(sizeof(SignedReplyServer)+256<=sizeof(PreviousSignedServerLayout));
static_assert(sizeof(ChallengeClient)+sizeof(NetworkTick)<=sizeof(PreviousChallengeClientLayout));
static_assert(sizeof(SignedApiIngress)+session_capacity<=sizeof(PreviousSignedIngressLayout));
}
