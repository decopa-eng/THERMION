#pragma once
#include "signed_reply_verifier.hpp"
namespace thm::qualification {
// Separate binary qualification profile, not an extension of the existing HTTP V2 wire.
inline constexpr std::size_t challenged_request_size=219;
using ChallengeRequestBytes=std::array<std::uint8_t,challenged_request_size>;
using ChallengeAuthBytes=std::array<std::uint8_t,255>;
struct ChallengeRequest {
    candidate::SignedApiProof proof;
    ReplyChallenge challenge;
    candidate::AuthSignature binding;
};
struct ChallengeReplyBytes {
    std::array<std::uint8_t,259> bytes{};
    std::size_t size{};
};
[[nodiscard]] ChallengeAuthBytes challenge_auth(candidate::AuthKey const&,candidate::SignedApiProof const&,ReplyChallenge const&) noexcept;
[[nodiscard]] std::optional<ChallengeRequestBytes> encode_challenge_request(ChallengeRequest const&) noexcept;
[[nodiscard]] std::optional<ChallengeRequest> decode_challenge_request(candidate::SessionToken,std::span<std::uint8_t const>,bool eof) noexcept;
[[nodiscard]] std::optional<ChallengeReplyBytes> encode_challenge_reply(std::span<std::uint8_t const>,candidate::AuthSignature const&) noexcept;
// Consumes verifier on every attempt, even a malformed envelope.
[[nodiscard]] std::optional<VerifiedReplyClaim> finish_challenge_reply(SignedReplyVerifier&,std::span<std::uint8_t const>,bool eof,std::optional<candidate::NetworkTick>) noexcept;
}
