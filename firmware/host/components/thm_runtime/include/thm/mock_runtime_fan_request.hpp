#pragma once
#include "thm/runtime.hpp"
#include "thm/fan_request_contracts.hpp"
namespace thm {
enum class MockFanDispatch : std::uint8_t { invalid_context, unavailable, observed_denied };
struct MockFanDispatchResult {
    MockFanDispatch status{MockFanDispatch::invalid_context};
    bool user_context_eligible{};
    std::optional<MockFanRequest> request{};
    [[nodiscard]] constexpr bool applied() const noexcept {return false;}
};
// Host observation only. When user lane is unavailable, invalidate its
// context before reading provider; do not suppress separate protective lane.
// No continuous safety service, permission, or measured cooling.
[[nodiscard]] inline MockFanDispatchResult dispatch_mock_fan(
    Runtime const& runtime,ClockPort clock,MockFanRequestPort port,ThermalMockContext c,
    ProtectiveCoolingAssessment const& protective) noexcept {
    using S=MockFanDispatch;
    auto const now=clock.now();
    if(!now)return {};
    auto const state=runtime.state();
    bool const eligible=state==Lifecycle::running&&c.now==now&&
        current_context({c.identity.config,c.identity.sensor},c);
    if(!eligible){c.now.reset();c.evaluated_at.reset();}
    auto const r=port.read(c,protective,*now);
    if(clock.now()!=now||runtime.state()!=state)return {};
    if(!r)return {S::unavailable,eligible,{}};
    if(!valid_mock_fan_request(*r,c,protective,*now))return {};
    return {S::observed_denied,eligible,r};
}
}
