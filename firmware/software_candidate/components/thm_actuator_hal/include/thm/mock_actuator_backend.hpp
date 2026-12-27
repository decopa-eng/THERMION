#pragma once
#include "thm/gate_contracts.hpp"
namespace thm::candidate {
class ExclusiveMockOutputGate;
// Denial audit only: counters are instance-local, saturating and not
// physical feedback. No electrical values, pins, permits or output methods.
struct MockActuatorAudit {
    std::uint64_t requests{},observations{};
    std::optional<MockGateReason> last_reason{};
    [[nodiscard]] constexpr std::optional<bool> physical_effect() const noexcept {return std::nullopt;}
    [[nodiscard]] constexpr MockEvidence physical_feedback() const noexcept {return MockEvidence::unknown;}
};
class MockActuatorBackend final {
    friend class ExclusiveMockOutputGate;
    MockActuatorAudit audit_{};
    MockActuatorBackend() noexcept=default;
    MockActuatorBackend(MockActuatorBackend const&)=delete;
    MockActuatorBackend& operator=(MockActuatorBackend const&)=delete;
    [[nodiscard]] MockGateResult deny(MockGateResult,bool request) noexcept;
    [[nodiscard]] MockActuatorAudit audit() const noexcept{return audit_;}
};
}
