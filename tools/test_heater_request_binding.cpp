#include "thm/mock_heater_request.hpp"
#include "thm/mock_runtime_heater_request.hpp"
#include "thm/mock_policy_sample.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
struct Fixture {
    std::optional<MockHeaterRequest> value{};
    unsigned reads{};
    ManualClock* advance{};
    static std::optional<MockHeaterRequest> read(void* p,ThermalMockContext const&) noexcept {
        auto& f=*static_cast<Fixture*>(p);++f.reads;
        if(f.advance)(void)f.advance->advance(1);
        return f.value;
    }
    MockHeaterRequestPort port() noexcept{return {this,read};}
};
template<class T> concept HasPort=requires(T&& v){static_cast<T&&>(v).port();};
}
static_assert(HasPort<MockHeaterRequestEndpoint&>);
static_assert(!HasPort<MockHeaterRequestEndpoint>);
static_assert(!HasPort<MockHeaterRequestEndpoint const&>);
int main(){
    using D=IntentDisposition;using S=MockHeaterDispatch;
    ManualClock clock;Runtime runtime(clock.port());MockSensor sensor(cfg);MockHeater heater({7,cfg.epoch});
    MockHeaterRequestEndpoint endpoint(heater,policy_sample_port(sensor),cfg);
    ThermalMockContext c{0,0,{7,1,cfg.epoch,1},{MockIntent::manual_heat,1,true,false,20},
                         {0,0,false,0},{MockGateReason::no_permit},MockEvidence::satisfied,MockEvidence::satisfied};
    auto run=[&](){return dispatch_mock_heater(runtime,clock.port(),endpoint.port(),c);};
    auto expect=[&](D disposition,char const* label){
        auto const x=run();
        check(x.status==S::observed_denied&&x.request&&x.request->policy.disposition==disposition&&!x.applied()&&!x.request->policy.applied(),label);
    };
    check(run().status==S::not_running,"constructed");
    check(runtime.initialize()==Result::ok&&runtime.prepare()==Result::ok&&runtime.start()==Result::ok,"start");
    expect(D::prerequisites_missing,"missing samples");
    check(sensor.submit({SensorRole::chamber,11,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"chamber");
    check(sensor.submit({SensorRole::element,22,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"element");
    auto x=run();check(x.status==S::observed_denied&&x.request&&x.request->policy.observed_intent==MockIntent::manual_heat&&!x.applied(),"actual sampled policy");
    check(sensor.submit({SensorRole::element,22,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::replay_or_order,"same tick invalidation");
    expect(D::prerequisites_missing,"no stale success");
    c.mode.intent=MockIntent::stopped;c.safety.stop_asserted=true;
    expect(D::stopped,"STOP");
    c.mode.intent=MockIntent::manual_heat;c.safety.stop_asserted=false;c.safety.latched=1;
    expect(D::safety_inhibited,"latch");
    c.safety.latched=0;c.gate.reason=MockGateReason::feedback_invalid;
    expect(D::boundary_denied,"gate denial");
    c.gate.reason=MockGateReason::no_permit;
    Fixture f;
    auto read=[&](){return dispatch_mock_heater(runtime,clock.port(),f.port(),c);};
    check(read().status==S::unavailable&&f.reads==1,"absent record");
    f.value=MockHeaterRequest{0,c.identity,{D::recorded_denied,MockIntent::manual_heat}};
    check(read().status==S::observed_denied&&f.reads==2,"structural record only");
    f.value->evaluated_at=1;check(read().status==S::invalid_context,"wrong tick");
    f.value->evaluated_at=0;f.value->identity.authority=2;check(read().status==S::invalid_context,"wrong identity");
    f.value->identity=c.identity;f.value->policy.observed_intent=MockIntent::user_fan;
    check(read().status==S::invalid_context,"wrong intent");
    f.value->policy={D::stopped,MockIntent::manual_heat};check(read().status==S::invalid_context,"contradictory disposition");
    f.value->policy={static_cast<D>(255),{}};check(read().status==S::invalid_context,"unknown disposition");
    f.value->policy={D::recorded_denied,MockIntent::manual_heat};c.safety.latched=1;
    check(read().status==S::invalid_context,"forged record with latch");c.safety.latched=0;
    c.mode.intent=MockIntent::stopped;c.safety.stop_asserted=true;
    check(read().status==S::invalid_context,"forged record with STOP");
    c.mode.intent=MockIntent::manual_heat;c.safety.stop_asserted=false;
    auto n=f.reads;c.evaluated_at=1;check(read().status==S::invalid_context&&f.reads==n,"mismatched input no callback");
    c.evaluated_at=0;f.advance=&clock;check(read().status==S::invalid_context,"clock changed");f.advance=nullptr;
    c.now=1;c.evaluated_at=1;
    check(dispatch_mock_heater(runtime,clock.port(),{},c).status==S::unavailable,"absent port");
    check(runtime.request_stop()==Result::ok,"stop runtime");
    n=f.reads;check(read().status==S::not_running&&f.reads==n,"quiescing no callback");
    check(runtime.finish_stop()==Result::ok,"finish stop");
    check(read().status==S::not_running&&f.reads==n,"stopped no callback");
    check(runtime.steps()==0,"no progress fabrication");
    std::printf("THERMION_HEATER_REQUEST_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
