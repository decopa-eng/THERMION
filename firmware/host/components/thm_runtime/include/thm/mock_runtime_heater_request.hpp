#pragma once
#include "thm/runtime.hpp"
#include "thm/heater_request_contracts.hpp"
namespace thm {
enum class MockHeaterDispatch : std::uint8_t { not_running, invalid_context, unavailable, observed_denied };
struct MockHeaterDispatchResult {
    MockHeaterDispatch status{MockHeaterDispatch::not_running};
    std::optional<MockHeaterRequest> request{};
    [[nodiscard]] constexpr bool applied() const noexcept {return false;}
};
// Serialized host diagnostic request. Shared clock and correctly paired
// provider assumed; never grants safety permission or creates a runtime step.
[[nodiscard]] inline MockHeaterDispatchResult dispatch_mock_heater(
    Runtime const& runtime,ClockPort clock,MockHeaterRequestPort port,ThermalMockContext const& c) noexcept {
    using S=MockHeaterDispatch;
    if(runtime.state()!=Lifecycle::running)return {};
    auto const now=clock.now();
    if(!now||c.now!=now||c.evaluated_at!=now||
       !valid_identity({c.identity.config,c.identity.sensor})||
       !c.identity.revision||!c.identity.authority||c.mode.generation!=c.identity.authority)
        return {S::invalid_context,{}};
    auto const r=port.read(c);
    if(runtime.state()!=Lifecycle::running||clock.now()!=now)return {S::invalid_context,{}};
    if(!r)return {S::unavailable,{}};
    if(!valid_mock_heater_request(*r,c))return {S::invalid_context,{}};
    return {S::observed_denied,r};
}
}
