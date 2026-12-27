#pragma once
#include "thm/network_session.hpp"
#include <chrono>
#include <string_view>
namespace thm::candidate {
// One MQTT 3.1.1 clean-session read on a fresh caller-owned IPv4 loopback
// TCP socket. No credentials, external addresses, commands or reconnect.
// Caller must close descriptor on every outcome. Local token is not remote identity.
[[nodiscard]] std::optional<SessionPayload> loopback_bambu_report(
    int fd,std::string_view serial,SessionToken,std::chrono::milliseconds budget) noexcept;
}
