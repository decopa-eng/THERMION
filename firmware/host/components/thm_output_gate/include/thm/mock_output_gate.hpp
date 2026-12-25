#pragma once
#include "thm/gate_contracts.hpp"
namespace thm {
// No actuator handle, callback, or permit minting. Synchronous host-only
// denial witness. The clock and live mock context provider must outlive it.
class MockOutputGate final {
    ClockPort clock_;
    MockGatePort context_;
    std::optional<Tick> last_now_{};
    std::optional<MockGateIdentity> last_identity_{};
    std::optional<std::uint64_t> last_sequence_{};
    bool time_fault_{};
    bool identity_fault_{};
    std::optional<std::uint64_t> retired_authority_{};
    bool retire_first_valid_{};
    void retire_current_authority() noexcept;
    [[nodiscard]] MockGateResult evaluate(MockGateRequest const* request) noexcept;
public:
    explicit MockOutputGate(ClockPort clock, MockGatePort context) noexcept
        : clock_(clock), context_(context) {}
    MockOutputGate(MockOutputGate const&)=delete;
    MockOutputGate& operator=(MockOutputGate const&)=delete;
    [[nodiscard]] MockGateResult submit(MockGateRequest const& request) noexcept;
    // Observe an interruption even without an output request; never consumes a sequence.
    [[nodiscard]] MockGateResult observe() noexcept;
};
}
