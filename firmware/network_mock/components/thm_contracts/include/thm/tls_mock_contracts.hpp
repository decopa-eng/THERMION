#pragma once
#include "thm/network_mock_contracts.hpp"
#include <array>
namespace thm {
inline constexpr std::uint32_t tls_mock_revision=1;
enum class TrustTransport : std::uint8_t { http, mqtt, websocket };
enum class TrustStatus : std::uint8_t { verified_fixture, denied, stale, unavailable };
struct TrustScope {
    TrustTransport transport{};
    std::uint64_t link{}, session{};
    constexpr bool operator==(TrustScope const&) const noexcept=default;
};
struct TrustRule {
    std::uint32_t peer{}, anchor{};
};
struct TrustPolicy {
    std::array<TrustRule,3> rules{};
    std::uint32_t revision{};
    Tick challenge_lifetime{};
};
struct TrustChallenge {
    TrustScope scope{};
    std::uint64_t nonce{};
    std::uint32_t policy_revision{};
    Tick deadline{};
    constexpr bool operator==(TrustChallenge const&) const noexcept=default;
};
// Synthetic provider observations, not cryptographic evidence.
struct TrustEvidence {
    TrustChallenge challenge{};
    std::uint32_t peer{}, anchor{};
    bool chain_verified{}, name_verified{}, validity_verified{}, secure_transport{};
};
struct TrustDecision {
    TrustStatus status{TrustStatus::unavailable};
    std::optional<TrustScope> scope{};
    std::uint32_t peer{};
    // No credential, application authentication, authorization or heater permit.
};
}
