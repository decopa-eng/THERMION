#include "thm/mock_validated_config.hpp"
#include "thm/mock_validated_sensor_config.hpp"
#include "thm/mock_validated_regulation_config.hpp"
#include "thm/mock_validated_heater_config.hpp"
#include "thm/mock_validated_fan_config.hpp"
#include "thm/mock_validated_runtime_config.hpp"
#include "thm/mock_regulation_request.hpp"
#include "thm/mock_policy_sample.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
struct Storage {
    std::optional<MockConfigRecord> value{MockConfigRecord{mock_config_schema,7,{true,1}}};
    ConfigCommit outcome{ConfigCommit::committed};
    static ConfigRead read(void* p) noexcept {
        auto& s=*static_cast<Storage*>(p);
        return {s.value?ConfigReadStatus::record:ConfigReadStatus::unavailable,s.value};
    }
    static ConfigCommit commit(void* p,MockConfigRecord const& old,MockConfigRecord const& next) noexcept {
        auto& s=*static_cast<Storage*>(p);
        if(s.value!=old)return ConfigCommit::not_committed;
        if(s.outcome==ConfigCommit::committed)s.value=next;
        return s.outcome;
    }
    ConfigStoragePort port() noexcept{return {this,read,commit};}
};
struct CountedConfig {
    MockValidatedConfigPort source{};
    mutable unsigned reads{};
    static std::optional<MockConfigRecord> read(void const* p) noexcept {
        auto const& f=*static_cast<CountedConfig const*>(p);++f.reads;return f.source.current();
    }
    MockValidatedConfigPort port() const& noexcept{return {this,read};}
};
struct Request {
    MockRegulationRequestPort source{};
    unsigned calls{};
    static std::optional<MockRegulationRequest> read(void* p,NumericSnapshotInput const& input) noexcept {
        auto& f=*static_cast<Request*>(p);++f.calls;return f.source.read(input);
    }
    MockRegulationRequestPort port() noexcept{return {this,read};}
};
}
int main(){
    using D=IntentDisposition;using P=CoolingDisposition;using B=NumericBoundaryStatus;using R=MockRegulationDispatch;
    Storage store;MockConfig config(store.port());CountedConfig count{validated_config_port(config)};
    auto port=count.port();MockSensor sensor(cfg);auto samples=policy_sample_port(sensor);
    MockHeater heater({7,cfg.epoch});MockFan fan({7,cfg.epoch});
    MockRegulationBoundary regulation({{2,1,100,5},cfg,7}),runtime_regulation({{2,1,100,5},cfg,7});
    ManualClock clock;Runtime runtime(clock.port());Request request{regulation_request_port(runtime_regulation)};
    ThermalMockContext c{0,0,{7,1,cfg.epoch,1},{MockIntent::manual_heat,1,true,false,20},
                         {0,0,false,0},{MockGateReason::no_permit},MockEvidence::satisfied,MockEvidence::satisfied};
    ProtectiveCoolingAssessment p{7,cfg.epoch,0,CoolingNeed::required_mock,
        MockEvidence::satisfied,MockEvidence::satisfied,MockEvidence::satisfied};
    NumericSnapshotInput in{0,7,{MockIntent::local_auto,1,true,false,20},{},25,true,{MockGateReason::no_permit}};
    auto heat=[&](){return evaluate_with_validated_config(heater,c,samples,cfg,port);};
    auto cooling=[&](){auto fan_context=c;if(fan_context.mode.intent==MockIntent::manual_heat)fan_context.mode.intent=MockIntent::user_fan;
        return evaluate_with_validated_config(fan,fan_context,p,c.now,samples,cfg,port);};
    auto numeric=[&](){return evaluate_with_validated_config(regulation,in,port);};
    auto dispatch=[&](){return dispatch_with_validated_config(runtime,clock.port(),request.port(),in,port);};
    auto pair=[&](std::uint64_t seq,Tick tick){
        check(sensor.submit({SensorRole::chamber,11,cfg.epoch,seq,seq,tick,Acquisition::valid,20,1},tick)==SampleStatus::valid,"chamber");
        check(sensor.submit({SensorRole::element,22,cfg.epoch,seq,seq,tick,Acquisition::valid,20,1},tick)==SampleStatus::valid,"element");
        in.now=tick;in.control=sensor.control_snapshot(tick);
        c.now=tick;c.evaluated_at=tick;p.evaluated_at=tick;
    };
    pair(1,0);
    check(!snapshot_with_validated_config(sensor,port,7,0),"unloaded raw unavailable");
    check(!control_with_validated_config(sensor,port,7,0),"unloaded control unavailable");
    check(heat().disposition==D::invalid_context,"unloaded heater denied");
    auto f=cooling();check(f.user==D::invalid_context&&f.protective==P::assessment_required&&!f.applied(),"unloaded fan both unknown");
    check(numeric().status==B::invalid_context,"unloaded regulation evaluates denial");
    auto reads=count.reads;
    check(dispatch().status==R::not_running&&count.reads==reads&&request.calls==0,"constructed no callbacks");
    check(runtime.initialize()==Result::ok&&runtime.prepare()==Result::ok&&runtime.start()==Result::ok,"start");
    check(dispatch().status==R::invalid_context&&request.calls==0,"unloaded runtime denies");
    check(config.reload().status==ConfigStatus::loaded,"load");
    auto raw=snapshot_with_validated_config(sensor,port,7,0);
    check(raw&&raw->status==SnapshotStatus::coherent_mock,"confirmed raw");
    auto control=control_with_validated_config(sensor,port,7,0);
    check(control&&control->status==SnapshotStatus::coherent_mock,"confirmed control");
    auto h=heat();check(h.disposition==D::recorded_denied&&!h.applied(),"confirmed heater still denied");
    reads=count.reads;f=cooling();check(f.user==D::recorded_denied&&f.protective==P::recorded_denied&&count.reads==reads+1&&!f.applied(),"fan reads config once");
    auto n=numeric();check(n.status==B::inhibited&&n.numeric.bounded_coordinate==0&&n.numeric.integral==0,"numeric denial");
    auto d=dispatch();check(d.status==R::observed_denied&&!d.applied()&&request.calls==1,"runtime denial");
    c.identity.config=8;
    f=cooling();check(f.user==D::invalid_context&&f.protective==P::recorded_denied,"wrong user generation does not erase protective");
    c.identity.config=7;p.config=8;
    f=cooling();check(f.user==D::recorded_denied&&f.protective==P::assessment_required,"wrong protective generation");
    p.config=7;
    check(config.update({7,{true,2},true}).status==ConfigStatus::committed,"new generation");
    check(!snapshot_with_validated_config(sensor,port,7,0)&&!control_with_validated_config(sensor,port,7,0),"old sensor composition refused");
    check(heat().disposition==D::invalid_context,"old heater context");
    f=cooling();check(f.user==D::invalid_context&&f.protective==P::assessment_required,"old fan contexts");
    check(numeric().status==B::invalid_context,"old regulation context");
    check(dispatch().status==R::invalid_context&&request.calls==1,"old runtime context no callback");
    in.config_generation=8;c.identity.config=8;p.config=8;
    check(heat().disposition==D::invalid_context,"new generation not adopted by old heater");
    f=cooling();check(f.user==D::invalid_context&&f.protective==P::assessment_required,"old fan owner rejects new generation");
    check(numeric().status==B::invalid_context,"old regulation owner rejects new generation");
    check(dispatch().status==R::observed_denied&&request.calls==2,"actual regulation owner denies new generation");
    store.outcome=ConfigCommit::unknown;
    check(config.update({8,{true,3},true}).status==ConfigStatus::uncertain,"uncertain commit");
    check(!snapshot_with_validated_config(sensor,port,8,0),"uncertain sensor no snapshot");
    check(heat().disposition==D::invalid_context,"uncertain heater");
    f=cooling();check(f.user==D::invalid_context&&f.protective==P::assessment_required,"uncertain fan");
    check(dispatch().status==R::invalid_context&&request.calls==2,"uncertain runtime");
    check(config.reload().status==ConfigStatus::loaded,"explicit reload");
    check(!control_with_validated_config(sensor,port,7,0),"old generation not rewritten");
    check(runtime.request_stop()==Result::ok,"stop");
    reads=count.reads;check(dispatch().status==R::not_running&&count.reads==reads&&request.calls==2,"quiescing no callbacks");
    check(runtime.finish_stop()==Result::ok,"finish");
    check(dispatch().status==R::not_running&&runtime.steps()==0,"stopped no progress");
    check(!snapshot_with_validated_config(sensor,{},8,0),"missing port");
    std::printf("THERMION_VALIDATED_CONFIG_CONSUMERS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
