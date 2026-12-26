#pragma once
#include "thm/thermal_intent_contracts.hpp"
namespace thm {
// Separate synthetic user and protective observations; neither grants output.
struct MockFanRequest {
    std::optional<Tick> evaluated_at{};
    MockGateIdentity user_identity{};
    std::uint64_t protective_config{};
    SensorEpoch protective_epoch{};
    FanIntentView policy{};
};
struct MockFanRequestPort {
    void* context{};
    std::optional<MockFanRequest> (*evaluate)(void*,ThermalMockContext const&,
        ProtectiveCoolingAssessment const&,Tick) noexcept{};
    [[nodiscard]] std::optional<MockFanRequest> read(ThermalMockContext const& c,
        ProtectiveCoolingAssessment const& p,Tick now) const noexcept {
        return context&&evaluate?evaluate(context,c,p,now):std::nullopt;
    }
};
[[nodiscard]] constexpr bool valid_mock_fan_request(MockFanRequest const& r,
        ThermalMockContext const& c,ProtectiveCoolingAssessment const& p,Tick now) noexcept {
    using D=IntentDisposition;using P=CoolingDisposition;
    if(r.evaluated_at!=now||r.user_identity!=c.identity||
       r.protective_config!=p.config||r.protective_epoch!=p.epoch)return false;
    auto const& v=r.policy;
    if(!c.now&&v.user!=D::invalid_context)return false;
    switch(v.user){
    case D::invalid_context:case D::stopped:case D::safety_inhibited:
    case D::mode_ineligible:case D::prerequisites_missing:case D::boundary_denied:break;
    case D::recorded_denied:
        if(c.now!=now||!current_context({c.identity.config,c.identity.sensor},c)||
           !active_mode(c)||c.mode.intent!=MockIntent::user_fan||c.safety.current||c.safety.latched||
           c.cooling!=MockEvidence::satisfied||c.protection!=MockEvidence::satisfied||
           c.gate.reason!=MockGateReason::no_permit)return false;
        break;
    default:return false;
    }
    if(v.protective==P::assessment_required)return v.observed_need==CoolingNeed::unknown;
    if(!valid_identity({p.config,p.epoch})||p.evaluated_at!=now||
       p.thermal_basis!=MockEvidence::satisfied||v.observed_need!=p.need)return false;
    switch(v.protective){
    case P::not_required_mock:return p.need==CoolingNeed::not_required_mock;
    case P::prerequisites_missing:return p.need==CoolingNeed::required_mock&&
        (p.power!=MockEvidence::satisfied||p.fault_compatibility!=MockEvidence::satisfied);
    case P::recorded_denied:return p.need==CoolingNeed::required_mock&&
        p.power==MockEvidence::satisfied&&p.fault_compatibility==MockEvidence::satisfied;
    default:return false;
    }
}
}
