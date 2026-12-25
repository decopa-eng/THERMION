#include "thm/mock_heater.hpp"
#include "thm/mock_fan.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
using D=IntentDisposition;
using P=CoolingDisposition;
constexpr auto good=MockEvidence::satisfied;
constexpr ThermalMockIdentity identity{7,{1,2,3}};
constexpr ThermalMockContext context(MockIntent i=MockIntent::manual_heat) {
    return {1,1,{7,2,identity.epoch,2},{i,2,true,false,10},
        {0,0,i==MockIntent::stopped,0},{MockGateReason::no_permit},good,good};
}
constexpr ProtectiveCoolingAssessment assessment{7,identity.epoch,1,CoolingNeed::required_mock,good,good,good};
void verify(ThermalMockContext const& c,ProtectiveCoolingAssessment const& p,
            D heater,D user,P protective,char const* label) {
    auto const h=MockHeater(identity).evaluate(c);
    auto const f=MockFan(identity).evaluate(c,p,c.now);
    check(h.disposition==heater&&f.user==user&&f.protective==protective&&
        !h.applied()&&!f.applied()&&!f.observed_rotation()&&!f.observed_airflow()&&
        f.observed_need==(protective==P::assessment_required?CoolingNeed::unknown:
            protective==P::not_required_mock?CoolingNeed::not_required_mock:CoolingNeed::required_mock)&&
        (h.disposition==D::recorded_denied?h.observed_intent==c.mode.intent:!h.observed_intent),label);
}
}
static_assert(!std::is_convertible_v<HeaterIntentView,MockGateRequest>);
static_assert(!std::is_convertible_v<FanIntentView,MockGateRequest>);
int main() {
    for(auto i:{MockIntent::manual_heat,MockIntent::local_auto,MockIntent::drying})
        verify(context(i),assessment,D::recorded_denied,D::mode_ineligible,P::recorded_denied,"thermal intent only");
    verify(context(MockIntent::user_fan),assessment,D::mode_ineligible,D::recorded_denied,P::recorded_denied,"user fan independent");
    verify(context(MockIntent::stopped),assessment,D::stopped,D::stopped,P::recorded_denied,"STOP does not clear protective assessment");
    verify(context(static_cast<MockIntent>(99)),assessment,D::mode_ineligible,D::mode_ineligible,P::recorded_denied,"unknown mode");
    for(unsigned k=0;k<10;++k) {
        auto c=context();
        auto p=assessment;
        if(k==0)c.now.reset();
        if(k==1)c.evaluated_at=0;
        if(k==2)c.identity.config=8;
        if(k==3)++c.identity.sensor.mapping;
        if(k==4)++c.identity.authority;
        if(k==5)c.identity.revision=0;
        if(k==6)c.safety.stop_asserted=true;
        if(k==7)c.mode.generation=0;
        if(k==8)c.identity.authority=0;
        if(k==9)c.evaluated_at.reset();
        verify(c,p,D::invalid_context,D::invalid_context,k==0?P::assessment_required:P::recorded_denied,"invalid user context");
    }
    for(unsigned k=0;k<4;++k) {
        auto c=context();
        if(k==0)c.mode.ready=false;
        if(k==1)c.mode.terminal=true;
        if(k==2)c.mode.expires_at=1;
        if(k==3)c.mode.expires_at.reset();
        verify(c,assessment,D::mode_ineligible,D::mode_ineligible,P::recorded_denied,"inactive mode");
    }
    for(auto i:{MockIntent::manual_heat,MockIntent::user_fan}) {
        auto c=context(i);
        c.safety.current=fault_bit(MockFault::sensor_open);
        verify(c,assessment,D::safety_inhibited,D::safety_inhibited,P::recorded_denied,"user fault separate from qualified mock assessment");
        c.safety.current=0;c.safety.latched=fault_bit(MockFault::clock);
        verify(c,assessment,D::safety_inhibited,D::safety_inhibited,P::recorded_denied,"latched fault");
        c.safety.latched=0;
        for(auto e:{MockEvidence::unknown,MockEvidence::failed,static_cast<MockEvidence>(99)}) {
            c.cooling=e;c.protection=good;
            verify(c,assessment,i==MockIntent::manual_heat?D::prerequisites_missing:D::mode_ineligible,
                i==MockIntent::user_fan?D::prerequisites_missing:D::mode_ineligible,P::recorded_denied,"cooling evidence required");
            c.cooling=good;c.protection=e;
            verify(c,assessment,i==MockIntent::manual_heat?D::prerequisites_missing:D::mode_ineligible,
                i==MockIntent::user_fan?D::prerequisites_missing:D::mode_ineligible,P::recorded_denied,"protection evidence required");
        }
        c.protection=good;
        for(auto reason:{MockGateReason::clock_invalid,MockGateReason::context_unavailable,
            MockGateReason::context_invalid,MockGateReason::context_regressed,MockGateReason::stop_asserted,
            MockGateReason::safety_fault,MockGateReason::feedback_invalid,MockGateReason::retired_identity,
            MockGateReason::retired_authority,MockGateReason::malformed_request,MockGateReason::expired_request,
            MockGateReason::replay,static_cast<MockGateReason>(99)}) {
            c.gate={reason};
            verify(c,assessment,i==MockIntent::manual_heat?D::boundary_denied:D::mode_ineligible,
                i==MockIntent::user_fan?D::boundary_denied:D::mode_ineligible,P::recorded_denied,"gate denial never controls protective assessment");
        }
    }
    for(unsigned k=0;k<9;++k) {
        auto p=assessment;
        if(k==0)p.evaluated_at.reset();
        if(k==1)p.evaluated_at=0;
        if(k==2)p.evaluated_at=2;
        if(k==3)p.config=8;
        if(k==4)++p.epoch.timebase;
        if(k==5)p.need=CoolingNeed::unknown;
        if(k==6)p.need=static_cast<CoolingNeed>(99);
        if(k==7)p.thermal_basis=MockEvidence::unknown;
        if(k==8)p.thermal_basis=MockEvidence::failed;
        verify(context(MockIntent::stopped),p,D::stopped,D::stopped,P::assessment_required,"unknown protective state not no-need");
    }
    for(auto e:{MockEvidence::unknown,MockEvidence::failed,static_cast<MockEvidence>(99)}) {
        auto p=assessment;p.power=e;
        verify(context(MockIntent::stopped),p,D::stopped,D::stopped,P::prerequisites_missing,"protective power unresolved");
        p=assessment;p.fault_compatibility=e;
        verify(context(MockIntent::stopped),p,D::stopped,D::stopped,P::prerequisites_missing,"protective fault compatibility unresolved");
    }
    auto p=assessment;p.need=CoolingNeed::not_required_mock;
    verify(context(MockIntent::user_fan),p,D::mode_ineligible,D::recorded_denied,P::not_required_mock,"no protective demand does not clear user intent");
    check(MockHeater({}).evaluate(context()).disposition==D::invalid_context,"invalid heater config");
    check(MockFan({}).evaluate(context(),assessment,1).protective==P::assessment_required,"invalid fan config");
    MockFan independent(identity);
    auto user=context(MockIntent::user_fan);
    user.now.reset();
    auto view=independent.evaluate(user,assessment,1);
    check(view.user==D::invalid_context&&view.protective==P::recorded_denied&&
        view.observed_need==CoolingNeed::required_mock&&!view.applied(),"missing user time does not suppress local assessment");
    user=context(MockIntent::user_fan);
    view=independent.evaluate(user,assessment,std::nullopt);
    check(view.user==D::recorded_denied&&view.protective==P::assessment_required&&
        view.observed_need==CoolingNeed::unknown,"missing local time cannot be replaced by user time");
    view=independent.evaluate(user,assessment,2);
    check(view.user==D::recorded_denied&&view.observed_need==CoolingNeed::unknown&&
        view.protective==P::assessment_required,"stale local assessment despite current user time");
    auto demand=assessment;demand.evaluated_at=2;
    demand.power=MockEvidence::failed;
    view=independent.evaluate(user,demand,2);
    check(view.user==D::recorded_denied&&view.protective==P::prerequisites_missing&&
        view.observed_need==CoolingNeed::required_mock,"power failure does not erase known demand");
    demand.power=good;demand.need=CoolingNeed::not_required_mock;
    view=independent.evaluate(user,demand,2);
    check(view.protective==P::not_required_mock&&view.observed_need==CoolingNeed::not_required_mock&&
        !view.observed_rotation()&&!view.observed_airflow(),"no need is not physical feedback");
    std::printf("THERMION_THERMAL_INTENT_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
