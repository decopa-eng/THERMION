#pragma once
#include "thm/mock_output_gate.hpp"
#include "thm/mock_actuator_backend.hpp"
namespace thm::candidate {
// Sole owner of the denial-only backend. No mutable backend handle escapes.
// Serialized, host-only; a provider callback cannot re-enter the gate.
// Borrowed clock/context must outlive this instance.
class ExclusiveMockOutputGate final {
    MockOutputGate gate_;
    MockActuatorBackend backend_;
    bool busy_{};
    [[nodiscard]] MockGateResult evaluate(MockGateRequest const*) noexcept;
public:
    ExclusiveMockOutputGate(ClockPort clock,MockGatePort context) noexcept:gate_(clock,context){}
    ExclusiveMockOutputGate(ExclusiveMockOutputGate const&)=delete;
    ExclusiveMockOutputGate& operator=(ExclusiveMockOutputGate const&)=delete;
    [[nodiscard]] MockGateResult submit(MockGateRequest const& request) noexcept;
    [[nodiscard]] MockGateResult observe() noexcept;
    [[nodiscard]] MockActuatorAudit audit() const noexcept{return backend_.audit();}
};
}
