#pragma once
#include "thm/auth_mock_contracts.hpp"
#include <span>
namespace thm {
inline constexpr std::uint32_t api_mock_revision=1;
enum class IngressStatus : std::uint8_t { validated_fixture, malformed, denied, unavailable };
struct IngressResult {
    IngressStatus status{IngressStatus::unavailable};
    std::optional<AuthRequest> candidate{};
};
// Fixture-only body [revision, operation, value], exactly three bytes.
// No actual mutation, durable result or physical permission.
[[nodiscard]] IngressResult validate_mock_ingress(std::span<std::uint8_t const> body,TrustScope scope,
    std::uint32_t principal,std::uint64_t sequence,std::optional<AuthObservation> observation,
    AuthPort port,Tick now) noexcept;
}
