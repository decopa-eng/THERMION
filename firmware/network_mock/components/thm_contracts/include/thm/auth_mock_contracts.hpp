#pragma once
#include "thm/tls_mock_contracts.hpp"
namespace thm {
inline constexpr std::uint32_t auth_mock_revision=2;
// Fixture-only operations, not product API endpoints.
enum class FixtureOperation : std::uint8_t { read_status=1, display_preference=2 };
enum class FixtureRole : std::uint8_t { viewer, editor };
enum class AuthStatus : std::uint8_t { allowed_fixture, denied, stale, unavailable };
struct AuthRule {
    std::uint32_t principal{};
    FixtureRole role{};
};
struct AuthPolicy {
    std::array<AuthRule,2> rules{};
    Tick lifetime{};
};
struct AuthObservation {
    TrustScope scope{};
    Tick deadline{};
    bool application_ready{};
};
struct AuthBinding {
    TrustScope scope{};
    std::uint32_t principal{};
    Tick deadline{};
    constexpr bool operator==(AuthBinding const&) const noexcept=default;
};
struct AuthRequest {
    TrustScope scope{};
    std::uint32_t principal{};
    std::uint64_t sequence{};
    FixtureOperation operation{};
    std::uint8_t value{};
    constexpr bool operator==(AuthRequest const&) const noexcept=default;
};
struct AuthDecision {
    AuthStatus status{AuthStatus::unavailable};
    std::optional<AuthRequest> request{};
};
// A synchronous fixture service port. The context and function must be
// supplied by the trusted composition, never from network input.
struct AuthPort {
    void* context{};
    // Trusted lifecycle observation must reach the owner even when ingress is malformed.
    bool (*observe)(void*,TrustTransport,std::optional<AuthObservation>,Tick) noexcept{};
    AuthDecision (*authorize)(void*,AuthRequest const&,std::optional<AuthObservation>,Tick) noexcept{};
};
}
