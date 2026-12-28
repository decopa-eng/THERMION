#pragma once
#include "thm/network_session.hpp"
#include "thm/read_only_query.hpp"
#include <chrono>
namespace thm::candidate {
// Connected, freshly opened IPv4 loopback TCP socket, exclusively owned by
// caller. One exchange; caller closes fd on every result. No authentication,
// DNS, connect, TLS, retries, physical authority or external network access.
[[nodiscard]] std::optional<SessionPayload> loopback_http_get(
    int fd,ReadOnlyQuery,SessionToken,std::chrono::milliseconds budget) noexcept;
}
