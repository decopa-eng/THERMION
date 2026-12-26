#pragma once
#include "thm/runtime.hpp"
#include "thm/regulation_request_contracts.hpp"
namespace thm {
enum class MockRegulationDispatch : std::uint8_t { not_running, invalid_context, unavailable, observed_denied };
struct MockRegulationDispatchResult {
    MockRegulationDispatch status{MockRegulationDispatch::not_running};
    std::optional<MockRegulationRequest> request{};
    [[nodiscard]] constexpr bool applied() const noexcept {return false;}
};
// Runtime-side bounded denial record only. Serialized trusted fixture;
// not an independent proof of input freshness, authorization or cadence.
[[nodiscard]] inline MockRegulationDispatchResult dispatch_mock_regulation(
    Runtime const& runtime,ClockPort clock,MockRegulationRequestPort port,NumericSnapshotInput const& in) noexcept {
    using S=MockRegulationDispatch;
    if(runtime.state()!=Lifecycle::running)return {};
    auto const now=clock.now();
    if(!now||in.now!=now||!in.config_generation||!in.mode.generation)return {S::invalid_context,{}};
    auto const r=port.read(in);
    if(clock.now()!=now)return {S::invalid_context,{}};
    if(!r)return {S::unavailable,{}};
    if(r->evaluated_at!=now||r->config!=in.config_generation||r->generation!=in.mode.generation||
       !valid_mock_regulation_disposition(*r))return {S::invalid_context,{}};
    return {S::observed_denied,r};
}
}
