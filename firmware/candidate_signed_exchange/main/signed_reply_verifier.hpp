#pragma once
#include "unverified_http_reply.hpp"
#include "thm/api_credentials.hpp"
namespace thm::qualification {
using ReplyChallenge=candidate::AuthEpoch;
struct ReplyTranscript {
    std::array<std::uint8_t,445> bytes{};
    std::size_t size{};
};
// Caller-owned output, with no overlap between output and any input.
// On failure the output is cleared; no partial transcript is usable.
[[nodiscard]] bool write_reply_transcript(ReplyTranscript& out,
    candidate::AuthKey const& server,candidate::SignedApiProof const& request,
    ReplyChallenge const&,std::span<std::uint8_t const> response) noexcept;
[[nodiscard]] std::optional<ReplyTranscript> encode_reply_transcript(
    candidate::AuthKey const& server,candidate::SignedApiProof const& request,
    ReplyChallenge const&,std::span<std::uint8_t const> response) noexcept;
// Cryptographic provenance of the claimed response ONLY. No authorization,
// trusted clock, physical status, or actual actuation acknowledgement.
class VerifiedReplyClaim final {
    friend class SignedReplyVerifier;
    UnverifiedHttpReply claim_;
    explicit VerifiedReplyClaim(UnverifiedHttpReply claim) noexcept:claim_(claim){}
public:
    [[nodiscard]] UnverifiedHttpReply claim() const noexcept{return claim_;}
};
// One-shot verifier. Caller provisions a trusted server pin, exact locally
// issued proof and unique unpredictable challenge. No server signing, RNG,
// persistent replay ledger, TLS or challenge exchange in this specimen.
class SignedReplyVerifier final {
    friend class ChallengeClient;
    candidate::AuthKey server_;
    candidate::SignedApiProof request_;
    ReplyChallenge challenge_;
    candidate::NetworkTick start_{},deadline_{};
    bool pending_{};
    [[nodiscard]] bool expired(candidate::NetworkTick now) const noexcept{return now>=deadline_;}
public:
    SignedReplyVerifier(candidate::AuthKey const&,candidate::SignedApiProof const&,ReplyChallenge const&,
        candidate::NetworkTick local_deadline,std::optional<candidate::NetworkTick> local_now) noexcept;
    SignedReplyVerifier(SignedReplyVerifier const&)=delete;
    SignedReplyVerifier& operator=(SignedReplyVerifier const&)=delete;
    [[nodiscard]] std::optional<VerifiedReplyClaim> finish(std::span<std::uint8_t const>,
        candidate::AuthSignature const&,bool eof,std::optional<candidate::NetworkTick> local_now) noexcept;
};
}
