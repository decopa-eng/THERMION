#pragma once
#include "thm/network_session.hpp"
#include <chrono>
namespace thm::candidate {
// Restricted RFC 6455 one-shot receive-only client for a normalized advisory
// fixture. Fresh connected IPv4 loopback socket, caller owns descriptor and
// closes on every outcome. No external address, vendor RPC, TLS or credentials.
[[nodiscard]] std::optional<SessionPayload> loopback_websocket_read(
    int fd,SessionToken,std::chrono::milliseconds budget) noexcept;
}
