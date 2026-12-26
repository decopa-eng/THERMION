#include "thm/mock_policy_sample.hpp"
#include "thm/mock_sampled_heater.hpp"
#include "thm/mock_sampled_fan.hpp"
#include <cstdio>
#include <limits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
MockObservation sample(MockSensorConfig const& config,SensorRole role,std::uint64_t seq,Tick observed){
    return {role,role==SensorRole::chamber?config.chamber_id:config.element_id,
            config.epoch,seq,seq,observed,Acquisition::valid,20,1};
}
ThermalMockContext context(MockSensorConfig const& config,Tick now,MockIntent intent){
    return {now,now,{7,1,config.epoch,1},{intent,1,true,false,std::numeric_limits<Tick>::max()},
            {0,0,intent==MockIntent::stopped,0},{MockGateReason::no_permit},
            MockEvidence::satisfied,MockEvidence::satisfied};
}
}
int main(){
    using D=IntentDisposition;using P=CoolingDisposition;
    MockSensor sensor(cfg);MockHeater heater({7,cfg.epoch});MockFan fan({7,cfg.epoch});
    auto port=policy_sample_port(sensor);
    auto submit_pair=[&](MockSensorConfig const& config,std::uint64_t seq,Tick a,Tick b,Tick now){
        check(sensor.submit(sample(config,SensorRole::chamber,seq,a),now)==SampleStatus::valid,"submit chamber");
        check(sensor.submit(sample(config,SensorRole::element,seq,b),now)==SampleStatus::valid,"submit element");
    };
    auto heating=[&](Tick now){return evaluate_sampled_heater(heater,context(cfg,now,MockIntent::manual_heat),port,cfg);};
    auto cooling=[&](Tick now,MockIntent intent){
        ProtectiveCoolingAssessment p{7,cfg.epoch,now,CoolingNeed::required_mock,
            MockEvidence::satisfied,MockEvidence::satisfied,MockEvidence::satisfied};
        return evaluate_sampled_fan(fan,context(cfg,now,intent),p,now,port,cfg);
    };
    submit_pair(cfg,1,0,1,1);
    auto h=heating(5);
    check(h.disposition==D::recorded_denied&&!h.applied(),"inclusive age and skew boundary");
    auto f=cooling(5,MockIntent::user_fan);
    check(f.user==D::recorded_denied&&f.protective==P::recorded_denied&&!f.applied(),"fan at boundary");
    h=heating(6);check(h.disposition==D::prerequisites_missing&&!h.observed_intent,"one tick beyond age");
    submit_pair(cfg,2,7,7,7);
    check(heating(7).disposition==D::recorded_denied,"fresh same tick");
    check(sensor.submit(sample(cfg,SensorRole::element,2,7),7)==SampleStatus::replay_or_order,"same tick rejection");
    check(heating(7).disposition==D::prerequisites_missing,"same tick cannot reuse prior good read");
    f=cooling(7,MockIntent::user_fan);
    check(f.user==D::prerequisites_missing&&f.protective==P::recorded_denied&&!f.observed_airflow(),"invalid user sample retains separate protective assessment");
    f=cooling(7,MockIntent::stopped);
    check(f.user==D::stopped&&f.protective==P::recorded_denied&&!f.applied(),"STOP not a physical cooling decision");
    submit_pair(cfg,3,8,8,8);
    check(heating(8).disposition==D::recorded_denied,"fresh recovery is still denied");
    check(heating(7).disposition==D::prerequisites_missing,"regressed clock rejected");
    check(heating(8).disposition==D::prerequisites_missing,"clock fault stays latched");
    auto next=cfg;next.epoch.timebase=4;
    check(sensor.restart(next.epoch,9)==RestartStatus::restarted,"explicit new epoch");
    submit_pair(next,1,9,9,9);
    check(heating(9).disposition==D::prerequisites_missing,"old epoch cannot consume new samples");
    MockHeater new_heater({7,next.epoch});
    h=evaluate_sampled_heater(new_heater,context(next,9,MockIntent::manual_heat),port,next);
    check(h.disposition==D::recorded_denied&&!h.applied(),"new epoch remains denied");
    constexpr auto top=std::numeric_limits<Tick>::max();
    MockSensor edge(cfg);auto edge_port=policy_sample_port(edge);
    check(edge.submit(sample(cfg,SensorRole::chamber,1,top-5),top)==SampleStatus::valid,"upper tick chamber");
    check(edge.submit(sample(cfg,SensorRole::element,1,top-4),top)==SampleStatus::valid,"upper tick element");
    check(coherent_mock_policy_sample(edge_port,cfg,top),"max tick no arithmetic wrap");
    std::printf("THERMION_POLICY_SAMPLE_STATEFUL %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
