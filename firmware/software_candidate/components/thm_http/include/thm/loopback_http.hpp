#pragma once
#include "thm/network_session_owner.hpp"
#include "thm/signed_api_ingress.hpp"
#include <chrono>
namespace thm::candidate {
// Native Linux loopback qualification only. Caller owns the connected socket,
// preassigns the trusted session token/tick and shuts down the request write side.
// One request per connection, no public listener, TLS or physical authority.
enum class LoopbackResult : std::uint8_t { refused, replied, reply_failed };
struct LoopbackExchange {
    LoopbackResult transport{LoopbackResult::refused};
    ApiOutcome outcome{ApiOutcome::refused};
};
[[nodiscard]] LoopbackExchange serve_loopback_http(int fd,HttpSessionOwner&,SignedApiIngress&,
    SessionToken,NetworkTick expiry,NetworkTick now,std::chrono::milliseconds budget) noexcept;
}
