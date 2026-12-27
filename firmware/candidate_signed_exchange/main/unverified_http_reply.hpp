#pragma once
#include "thm/native_api_contract.hpp"
#include <span>
namespace thm::qualification {
// Only a syntax/semantic decode of an untrusted candidate V2 response.
// Never an ApiReply, authenticated observation, permission or physical fact.
// EOF must be observed by the caller; no TLS or replay protection here.
enum class ClaimedReply : std::uint8_t { status, mock_stop };
struct UnverifiedHttpReply {
    ClaimedReply claim{};
    std::uint8_t intent{},flags{};
    std::uint64_t generation{},captured_at{},expiry{};
};
[[nodiscard]] std::optional<UnverifiedHttpReply> decode_unverified_http_reply(
    std::span<std::uint8_t const> bytes,candidate::ApiOperation expected,bool eof) noexcept;
}
