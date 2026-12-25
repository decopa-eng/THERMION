#pragma once
#include "thm/safety_contracts.hpp"
namespace thm {
// Bounded single-threaded host observer; no actuator or permission.
// Configuration is immutable; replacement/epoch ownership is out of scope.
class MockSafety final {
    MockSafetyConfig config_;
    std::optional<Tick> last_now_{};
    std::optional<std::uint64_t> last_authority_{};
    MockFaultMask latched_{};
    MockFaultMask prior_current_{};
    std::uint64_t incident_{};
    bool incident_exhausted_{};
    bool clock_fault_{};
    bool configured_{};
public:
    explicit MockSafety(MockSafetyConfig config) noexcept;
    MockSafety(MockSafety const&)=delete;
    MockSafety& operator=(MockSafety const&)=delete;
    [[nodiscard]] MockSafetyDecision evaluate(MockSafetyInput const& in) noexcept;
    // Explicit request, freshly evaluated prerequisites and asserted STOP.
    // Cannot clear a terminal timebase fault or create heating authority.
    [[nodiscard]] MockAcknowledge acknowledge(MockSafetyInput const& in,
                                               std::uint64_t expected_incident) noexcept;
};
}
