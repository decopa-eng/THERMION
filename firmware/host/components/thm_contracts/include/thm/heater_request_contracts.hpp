#pragma once
#include "thm/thermal_intent_contracts.hpp"
namespace thm {
// Historical synthetic denial record only. No duty, setpoint or output permit.
struct MockHeaterRequest {
    std::optional<Tick> evaluated_at{};
    MockGateIdentity identity{};
    HeaterIntentView policy{};
};
struct MockHeaterRequestPort {
    void* context{};
    std::optional<MockHeaterRequest> (*evaluate)(void*,ThermalMockContext const&) noexcept{};
    [[nodiscard]] std::optional<MockHeaterRequest> read(ThermalMockContext const& c) const noexcept {
        return context&&evaluate?evaluate(context,c):std::nullopt;
    }
};
[[nodiscard]] constexpr bool valid_mock_heater_request(MockHeaterRequest const& r,
                                                       ThermalMockContext const& c) noexcept {
    using D=IntentDisposition;
    if(r.evaluated_at!=c.now||r.identity!=c.identity)return false;
    switch(r.policy.disposition){
    case D::invalid_context:case D::stopped:case D::safety_inhibited:
    case D::mode_ineligible:case D::prerequisites_missing:case D::boundary_denied:
        return !r.policy.observed_intent;
    case D::recorded_denied:
        return r.policy.observed_intent==c.mode.intent&&
            (c.mode.intent==MockIntent::manual_heat||c.mode.intent==MockIntent::local_auto||
             c.mode.intent==MockIntent::drying)&&
            current_context({c.identity.config,c.identity.sensor},c)&&active_mode(c)&&
            c.safety.current==0&&c.safety.latched==0&&
            c.cooling==MockEvidence::satisfied&&c.protection==MockEvidence::satisfied&&
            c.gate.reason==MockGateReason::no_permit;
    }
    return false;
}
}
