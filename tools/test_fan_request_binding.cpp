#include "thm/mock_fan_request.hpp"
#include "thm/mock_runtime_fan_request.hpp"
#include "thm/mock_policy_sample.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
struct Fixture {
    std::optional<MockFanRequest> value{};
    unsigned reads{};
    ManualClock* advance{};
    static std::optional<MockFanRequest> read(void* p,ThermalMockContext const&,
        ProtectiveCoolingAssessment const&,Tick) noexcept {
        auto& f=*static_cast<Fixture*>(p);++f.reads;
        if(f.advance)(void)f.advance->advance(1);
        return f.value;
    }
    MockFanRequestPort port() noexcept{return {this,read};}
};
template<class T> concept HasPort=requires(T&& v){static_cast<T&&>(v).port();};
}
static_assert(HasPort<MockFanRequestEndpoint&>);
static_assert(!HasPort<MockFanRequestEndpoint>);
static_assert(!HasPort<MockFanRequestEndpoint const&>);
int main(){
    using D=IntentDisposition;using P=CoolingDisposition;using S=MockFanDispatch;
    ManualClock clock;Runtime runtime(clock.port());MockSensor sensor(cfg);MockFan fan({7,cfg.epoch});
    MockFanRequestEndpoint endpoint(fan,policy_sample_port(sensor),cfg);
    ThermalMockContext c{0,0,{7,1,cfg.epoch,1},{MockIntent::user_fan,1,true,false,20},
                         {0,0,false,0},{MockGateReason::no_permit},MockEvidence::satisfied,MockEvidence::satisfied};
    ProtectiveCoolingAssessment p{7,cfg.epoch,0,CoolingNeed::required_mock,
        MockEvidence::satisfied,MockEvidence::satisfied,MockEvidence::satisfied};
    auto run=[&](){return dispatch_mock_fan(runtime,clock.port(),endpoint.port(),c,p);};
    auto expect=[&](D user,P protective,bool eligible,char const* label){
        auto const x=run();
        check(x.status==S::observed_denied&&x.user_context_eligible==eligible&&x.request&&
            x.request->policy.user==user&&x.request->policy.protective==protective&&
            !x.applied()&&!x.request->policy.applied()&&!x.request->policy.observed_rotation()&&
            !x.request->policy.observed_airflow(),label);
    };
    expect(D::invalid_context,P::recorded_denied,false,"constructed protective remains separate");
    check(runtime.initialize()==Result::ok&&runtime.prepare()==Result::ok,"prepare");
    expect(D::invalid_context,P::recorded_denied,false,"ready protective only");
    check(runtime.start()==Result::ok,"start");
    expect(D::prerequisites_missing,P::recorded_denied,true,"no sample");
    check(sensor.submit({SensorRole::chamber,11,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"chamber");
    check(sensor.submit({SensorRole::element,22,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"element");
    expect(D::recorded_denied,P::recorded_denied,true,"both denied observations");
    check(sensor.submit({SensorRole::element,22,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::replay_or_order,"same tick rejection");
    expect(D::prerequisites_missing,P::recorded_denied,true,"no stale user sample");
    c.mode.intent=MockIntent::stopped;c.safety.stop_asserted=true;
    expect(D::stopped,P::recorded_denied,true,"STOP preserves separate protective assessment");
    c.mode.intent=MockIntent::user_fan;c.safety.stop_asserted=false;c.safety.latched=1;
    expect(D::safety_inhibited,P::recorded_denied,true,"latch independent");
    c.safety.latched=0;c.gate.reason=MockGateReason::feedback_invalid;
    expect(D::boundary_denied,P::recorded_denied,true,"gate independent");
    c.gate.reason=MockGateReason::no_permit;c.evaluated_at=1;
    expect(D::invalid_context,P::recorded_denied,false,"invalid user clock");
    c.evaluated_at=0;p.power=MockEvidence::unknown;
    expect(D::prerequisites_missing,P::prerequisites_missing,true,"unknown protective power");
    p.power=MockEvidence::satisfied;p.need=CoolingNeed::not_required_mock;
    expect(D::prerequisites_missing,P::not_required_mock,true,"explicit not required");
    p.need=CoolingNeed::required_mock;p.thermal_basis=MockEvidence::unknown;
    expect(D::prerequisites_missing,P::assessment_required,true,"unknown protective basis");
    p.thermal_basis=MockEvidence::satisfied;p.evaluated_at=1;
    expect(D::prerequisites_missing,P::assessment_required,true,"wrong protective tick");
    p.evaluated_at=0;p.config=8;
    expect(D::prerequisites_missing,P::assessment_required,true,"wrong protective config");
    p.config=7;
    Fixture f;auto read=[&](){return dispatch_mock_fan(runtime,clock.port(),f.port(),c,p);};
    check(read().status==S::unavailable&&f.reads==1,"missing record");
    f.value=MockFanRequest{0,c.identity,p.config,p.epoch,{D::prerequisites_missing,P::recorded_denied,CoolingNeed::required_mock}};
    check(read().status==S::observed_denied&&f.reads==2,"structural record");
    f.value->evaluated_at=1;check(read().status==S::invalid_context,"wrong record tick");f.value->evaluated_at=0;
    f.value->user_identity.authority=2;check(read().status==S::invalid_context,"wrong user identity");f.value->user_identity=c.identity;
    f.value->protective_config=8;check(read().status==S::invalid_context,"wrong protective identity");f.value->protective_config=7;
    f.value->policy.observed_need=CoolingNeed::not_required_mock;check(read().status==S::invalid_context,"contradictory need");f.value->policy.observed_need=CoolingNeed::required_mock;
    f.value->policy.protective=static_cast<P>(255);check(read().status==S::invalid_context,"unknown disposition");f.value->policy.protective=P::recorded_denied;
    p.power=MockEvidence::unknown;check(read().status==S::invalid_context,"forged protective prerequisites");p.power=MockEvidence::satisfied;
    f.value->policy.user=D::recorded_denied;c.safety.latched=1;
    check(read().status==S::invalid_context,"forged user with latch");c.safety.latched=0;
    f.value->policy.user=D::prerequisites_missing;
    f.advance=&clock;check(read().status==S::invalid_context,"clock changed");f.advance=nullptr;
    c.now=1;c.evaluated_at=1;p.evaluated_at=1;
    check(dispatch_mock_fan(runtime,clock.port(),{},c,p).status==S::unavailable,"absent port");
    check(runtime.request_stop()==Result::ok,"request stop");
    expect(D::invalid_context,P::recorded_denied,false,"quiescing protective only");
    check(runtime.finish_stop()==Result::ok,"finish stop");
    expect(D::invalid_context,P::recorded_denied,false,"stopped protective only");
    f.value->evaluated_at=1;f.value->policy.user=D::recorded_denied;
    check(read().status==S::invalid_context,"forged user while stopped");
    check(runtime.steps()==0,"no fabricated progress");
    std::printf("THERMION_FAN_REQUEST_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
