#pragma once
#include "thm/contracts.hpp"
namespace thm {
inline constexpr std::uint32_t http_session_mock_revision=1;
enum class HttpPhase : std::uint8_t { idle, connecting, connected, peer_verified, application_ready, retiring, faulted };
enum class HttpEventKind : std::uint8_t { connected, trust_result, application_ready, failed };
enum class PeerVerdict : std::uint8_t { absent, rejected, verified };
enum class HttpResult : std::uint8_t { accepted, ignored, rejected, retired, unavailable };
struct HttpSessionPolicy {
    std::uint32_t expected_peer{};
    Tick lifetime{};
    std::uint32_t maximum_sessions{};
};
struct HttpSessionIdentity {
    std::uint64_t link{}, session{};
    constexpr bool operator==(HttpSessionIdentity const&) const noexcept=default;
};
struct HttpEvent {
    HttpSessionIdentity identity{};
    std::uint64_t sequence{};
    HttpEventKind kind{};
    PeerVerdict verdict{};
    std::uint32_t peer{};
    constexpr bool operator==(HttpEvent const&) const noexcept=default;
};
struct HttpSessionView {
    HttpPhase phase{HttpPhase::idle};
    std::optional<HttpSessionIdentity> identity{};
    std::optional<Tick> deadline{};
    bool cleanup_required{};
    bool transport_connected{};
    bool peer_verified{};
    bool application_ready{};
    // No field freshness, authentication/authorization or actuation claim.
};
}
