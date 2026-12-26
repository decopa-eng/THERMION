#include "thm/mock_policy_sample.hpp"
#include "thm/mock_sampled_heater.hpp"
#include "thm/mock_sampled_fan.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
MockObservation sample(SensorRole role,std::uint64_t seq,Tick now,Acquisition state=Acquisition::valid){
    return {role,role==SensorRole::chamber?11U:22U,cfg.epoch,seq,seq,now,state,20,1};
}
struct Fixture {
    MockSnapshot snap{};
    unsigned reads{};
    static MockSnapshot read(void* p,std::optional<Tick>) noexcept {
        auto& f=*static_cast<Fixture*>(p);++f.reads;return f.snap;
    }
    MockPolicySamplePort port() noexcept{return {this,read};}
};
template<class T> concept HasPort=requires(T&& r){policy_sample_port(static_cast<T&&>(r));};
}
static_assert(HasPort<MockSensor&>);
static_assert(!HasPort<MockSensor>);
static_assert(!HasPort<MockSensor const&>);
int main(){
    using D=IntentDisposition;using P=CoolingDisposition;
    MockSensor sensor(cfg);MockHeater heater({7,cfg.epoch});MockFan fan({7,cfg.epoch});
    auto port=policy_sample_port(sensor);
    ThermalMockContext c{1,1,{7,1,cfg.epoch,1},{MockIntent::manual_heat,1,true,false,20},
                         {0,0,false,0},{MockGateReason::no_permit},MockEvidence::satisfied,MockEvidence::satisfied};
    ProtectiveCoolingAssessment protect{7,cfg.epoch,1,CoolingNeed::required_mock,
                                      MockEvidence::satisfied,MockEvidence::satisfied,MockEvidence::satisfied};
    auto heat=evaluate_sampled_heater(heater,c,port,cfg);
    check(heat.disposition==D::prerequisites_missing&&!heat.observed_intent&&!heat.applied(),"missing local sample");
    check(sensor.submit(sample(SensorRole::chamber,1,1),1)==SampleStatus::valid,"chamber");
    check(sensor.submit(sample(SensorRole::element,1,1),1)==SampleStatus::valid,"element");
    heat=evaluate_sampled_heater(heater,c,port,cfg);
    check(heat.disposition==D::recorded_denied&&heat.observed_intent==MockIntent::manual_heat&&!heat.applied(),"coherent sample only denied intent");
    c.mode.intent=MockIntent::user_fan;
    auto fan_view=evaluate_sampled_fan(fan,c,protect,1,port,cfg);
    check(fan_view.user==D::recorded_denied&&fan_view.protective==P::recorded_denied&&!fan_view.applied()&&!fan_view.observed_airflow(),"fan intent and protective assessment distinct");
    c.now=7;c.evaluated_at=7;protect.evaluated_at=7;
    fan_view=evaluate_sampled_fan(fan,c,protect,7,port,cfg);
    check(fan_view.user==D::prerequisites_missing&&fan_view.protective==P::recorded_denied,"stale user sample does not erase protective assessment");
    c.mode.intent=MockIntent::manual_heat;
    heat=evaluate_sampled_heater(heater,c,port,cfg);
    check(heat.disposition==D::prerequisites_missing&&!heat.observed_intent,"stale heater sample");
    check(sensor.submit(sample(SensorRole::chamber,2,8),8)==SampleStatus::valid,"fresh chamber");
    check(sensor.submit(sample(SensorRole::element,2,8,Acquisition::open_circuit),8)==SampleStatus::open_circuit,"fault element");
    c.now=8;c.evaluated_at=8;
    check(evaluate_sampled_heater(heater,c,port,cfg).disposition==D::prerequisites_missing,"fault rejected");
    check(sensor.submit(sample(SensorRole::chamber,3,9),9)==SampleStatus::valid,"recover chamber");
    check(sensor.submit(sample(SensorRole::element,3,9),9)==SampleStatus::valid,"recover element");
    c.now=9;c.evaluated_at=9;
    check(evaluate_sampled_heater(heater,c,port,cfg).disposition==D::recorded_denied,"recovery still denied");
    Fixture f{sensor.snapshot(9),0};
    check(coherent_mock_policy_sample(f.port(),cfg,9)&&f.reads==1,"one provider read");
    f.snap.context.evaluated_at=8;
    check(!coherent_mock_policy_sample(f.port(),cfg,9),"wrong evaluation tick");
    f.snap=sensor.snapshot(9);f.snap.channels[0].raw->channel_id=22;
    check(!coherent_mock_policy_sample(f.port(),cfg,9),"wrong channel");
    f.snap=sensor.snapshot(9);f.snap.channels[0].raw->observed_at=10;
    check(!coherent_mock_policy_sample(f.port(),cfg,9),"future sample");
    f.snap=sensor.snapshot(9);f.snap.channels[0].raw->cohort=99;
    check(!coherent_mock_policy_sample(f.port(),cfg,9),"cohort mismatch");
    f.snap=sensor.snapshot(9);f.snap.channels[0].raw->acquisition=Acquisition::short_circuit;
    check(!coherent_mock_policy_sample(f.port(),cfg,9),"fake valid quality");
    f.snap=sensor.snapshot(9);f.snap.channels[0].raw->observed_at=7;
    check(!coherent_mock_policy_sample(f.port(),cfg,9),"skew mismatch");
    check(!coherent_mock_policy_sample({},cfg,9),"absent port");
    auto invalid=cfg;invalid.epoch.mapping=0;
    auto n=f.reads;
    check(!coherent_mock_policy_sample(f.port(),invalid,9)&&f.reads==n,"invalid config no read");
    check(!coherent_mock_policy_sample(f.port(),cfg,{})&&f.reads==n,"missing time no read");
    c.mode.intent=MockIntent::stopped;c.safety.stop_asserted=true;
    check(evaluate_sampled_heater(heater,c,f.port(),cfg).disposition==D::stopped&&f.reads==n,"STOP independent");
    c.mode.intent=MockIntent::manual_heat;c.safety.stop_asserted=false;c.safety.latched=1;
    check(evaluate_sampled_heater(heater,c,f.port(),cfg).disposition==D::safety_inhibited&&f.reads==n,"safety independent");
    c.safety.latched=0;c.gate.reason=MockGateReason::feedback_invalid;
    check(evaluate_sampled_heater(heater,c,f.port(),cfg).disposition==D::boundary_denied&&f.reads==n,"gate denial independent");
    std::printf("THERMION_POLICY_SAMPLE_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
