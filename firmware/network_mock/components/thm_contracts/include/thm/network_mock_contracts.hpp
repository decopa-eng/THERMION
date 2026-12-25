#pragma once
#include "thm/contracts.hpp"
namespace thm {
inline constexpr std::uint32_t network_mock_revision=1;
// Synthetic ticks and counters; no RF settings or authentication semantics.
enum class LinkPhase : std::uint8_t { idle, connecting, associated, ip_ready, retiring, backoff, stopped, faulted };
enum class LinkEventKind : std::uint8_t { associated, ip_ready, ip_changed, disconnected, failed };
enum class LinkResult : std::uint8_t { accepted, ignored, rejected, retired, unavailable };
struct LinkPolicy {
    Tick connect_timeout{};
    Tick initial_retry{};
    Tick maximum_retry{};
    std::uint32_t maximum_attempts{};
};
struct LinkEvent {
    std::uint64_t attempt{};
    std::uint64_t sequence{};
    LinkEventKind kind{};
};
struct LinkView {
    LinkPhase phase{LinkPhase::idle};
    std::uint64_t attempt{};
    std::uint32_t attempts_started{};
    std::optional<Tick> deadline{};
    bool association{};
    bool ip{};
    bool cleanup_required{};
    // A link token only names this ready interval. Never a session,
    // observation freshness, command authorization or physical permission.
    std::optional<std::uint64_t> link_token{};
};
}
