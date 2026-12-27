#pragma once
#include "thm/native_api_contract.hpp"
namespace thm::qualification {
struct CandidateHttpResponse {
    std::array<std::uint8_t,192> bytes{};
    std::size_t size{};
};
// Existing candidate response grammar; encoding is not authentication.
[[nodiscard]] std::optional<CandidateHttpResponse> encode_candidate_http_reply(
    candidate::ApiReply const&,candidate::NetworkTick now) noexcept;
}
