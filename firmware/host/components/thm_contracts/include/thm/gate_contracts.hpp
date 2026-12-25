#pragma once
#include "thm/safety_contracts.hpp"
namespace thm {
inline constexpr std::uint32_t gate_mock_revision=3;
// Identity only: not a permit, not a physical request or electrical value.
struct MockGateIdentity {
    std::uint64_t config{};
    std::uint64_t authority{};
    SensorEpoch sensor{};
    std::uint64_t revision{};
    constexpr bool operator==(MockGateIdentity const&) const noexcept = default;
};
struct MockGateRequest {
    MockGateIdentity identity{};
    std::uint64_t sequence{};
    Tick expires_at{}; // exclusive, synthetic logical ticks
};
struct MockGateContext {
    MockGateIdentity identity{};
    std::optional<Tick> evaluated_at{};
    MockSafetyDecision safety{};
    MockEvidence feedback{};
};
// Read by the gate at submission, not supplied with a request. Mock-only
// borrowed provider; owner must keep it alive and serialize all access.
struct MockGatePort {
    void const* context{};
    std::optional<MockGateContext> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<MockGateContext> current() const noexcept {
        if(!context || !read) return std::nullopt;
        return read(context);
    }
};
enum class MockGateReason : std::uint8_t {
    no_permit, clock_invalid, context_unavailable, context_invalid,
    context_regressed, stop_asserted, safety_fault, feedback_invalid,
    retired_identity, retired_authority, malformed_request, expired_request, replay
};
struct MockGateResult {
    MockGateReason reason{MockGateReason::no_permit};
    // There is intentionally no positive applied/permission representation.
    [[nodiscard]] constexpr bool inhibited() const noexcept { return true; }
    [[nodiscard]] constexpr bool applied() const noexcept { return false; }
};
}
