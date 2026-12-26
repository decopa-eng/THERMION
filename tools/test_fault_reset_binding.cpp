#include "thm/mock_fault_reset_request.hpp"
#include "thm/mock_fault_reset_dispatch.hpp"
#include "thm/manual_clock.hpp"
#include "thm/mock_sensor.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
constexpr MockSafetyConfig safety_cfg{cfg,7,100,100};
struct Source {
    MockSensor sensor{cfg};
    MockSafetyInput input{};
    unsigned reads{};
    bool available{true};
    bool wrong_tick{};
    ManualClock* advance_clock{};
    Source(){
        input.config_generation=7;input.authority_generation=1;input.stop_asserted=true;
        input.deadline=input.cooling=input.protection=input.consistency=input.fault_restore=input.maintenance_clear=MockEvidence::satisfied;
        check(sensor.submit({SensorRole::chamber,11,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"sample chamber");
        check(sensor.submit({SensorRole::element,22,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"sample element");
    }
    static std::optional<MockSafetyInput> read(void* p,Tick now) noexcept {
        auto& s=*static_cast<Source*>(p);++s.reads;
        if(!s.available)return {};
        auto out=s.input;out.now=s.wrong_tick?now+1:now;out.raw=s.sensor.snapshot(now);
        if(s.advance_clock)(void)s.advance_clock->advance(1);
        return out;
    }
    MockFaultResetInputPort port() noexcept{return {this,read};}
    MockSafetyInput current(Tick now){return *read(this,now);}
};
template<class T> concept HasPort=requires(T&& v){static_cast<T&&>(v).port();};
}
static_assert(HasPort<MockFaultResetEndpoint&>);
static_assert(!HasPort<MockFaultResetEndpoint>);
static_assert(!HasPort<MockFaultResetEndpoint const&>);
int main(){
    using A=MockAcknowledge;
    ManualClock clock;MockModes modes(7);MockSafety safety(safety_cfg);Source source;
    MockFaultResetEndpoint endpoint(safety,clock.port(),source.port());
    source.input.deadline=MockEvidence::unknown;
    auto d=safety.evaluate(source.current(0));
    check(d.current==fault_bit(MockFault::deadline)&&d.incident==1,"initial fault");
    MockFaultResetRequest req{MockSource::local,true,d.incident,modes.view().generation,7,4};
    auto dispatch=[&](MockFaultResetRequest r,bool available=true){
        return dispatch_mock_fault_reset(modes,endpoint.port(),clock.port(),r,available);
    };
    auto bad=req;bad.authorized=false;auto n=source.reads;
    check(dispatch(bad)==A::refused&&source.reads==n,"unauthorized no read");
    bad=req;bad.source=MockSource::remote;
    check(dispatch(bad)==A::refused&&source.reads==n,"remote no read");
    check(dispatch(req,false)==A::refused&&source.reads==n,"local source unavailable");
    bad=req;bad.generation++;
    check(dispatch(bad)==A::refused&&source.reads==n,"stale generation");
    bad=req;bad.expires_at=0;
    check(dispatch(bad)==A::refused&&source.reads==n,"exclusive expiry");
    check(dispatch(req)==A::refused,"active fault cannot clear");
    source.input.deadline=MockEvidence::satisfied;
    bad=req;bad.incident++;
    check(dispatch(bad)==A::refused,"wrong incident");
    source.available=false;check(dispatch(req)==A::refused,"missing input");
    source.available=true;source.wrong_tick=true;check(dispatch(req)==A::refused,"wrong tick");
    source.wrong_tick=false;source.input.stop_asserted=false;
    check(dispatch(req)==A::refused,"independent STOP missing");
    source.input.stop_asserted=true;source.input.authority_generation=2;
    check(dispatch(req)==A::refused,"input generation mismatch");
    source.input.authority_generation=1;source.input.config_generation=8;
    check(dispatch(req)==A::refused,"input config mismatch");
    source.input.config_generation=7;
    check(endpoint.port().send(req,1)==A::refused,"different evaluation tick refused");
    source.advance_clock=&clock;check(dispatch(req)==A::refused,"clock changes during read");
    source.advance_clock=nullptr;
    check(dispatch(req)==A::cleared_without_rearm,"explicit healthy acknowledgement");
    auto v=modes.view();
    check(v.stop_asserted()&&!v.ready&&v.generation!=req.generation,"STOP and retired generation");
    source.input.authority_generation=v.generation;
    d=safety.evaluate(source.current(1));
    check(d.current==0&&d.latched==0&&d.inhibited(),"safety cleared only mock latch");
    n=source.reads;check(dispatch(req)==A::refused&&source.reads==n,"old request cannot replay");
    req.generation=v.generation;check(dispatch(req)==A::refused,"no latch to clear");
    source.input.deadline=MockEvidence::unknown;d=safety.evaluate(source.current(1));
    check(d.incident==2&&d.latched!=0,"new incident");
    source.input.deadline=MockEvidence::satisfied;
    check(dispatch(req)==A::refused,"previous incident cannot clear recurrence");
    req.incident=d.incident;
    v=modes.observe({1,7,true,true});
    req.generation=v.generation;source.input.authority_generation=v.generation;
    n=source.reads;
    check(dispatch(req)==A::refused&&source.reads==n&&!modes.view().ready,"readiness edge retires request");
    v=modes.observe({1,7,true,true});
    check(modes.submit({MockIntent::user_fan,MockSource::local,v.generation,1,4},{1,7,true,true})==ModeResult::admitted_mock,"synthetic active mode");
    req.generation=modes.view().generation;n=source.reads;
    check(dispatch(req)==A::refused&&source.reads==n&&!modes.view().stop_asserted(),"active mode refused");
    modes.stop();v=modes.view();req.generation=v.generation;source.input.authority_generation=v.generation;
    check(dispatch(req)==A::refused,"ready STOP requires fresh generation");
    v=modes.view();req.generation=v.generation;source.input.authority_generation=v.generation;
    check(dispatch(req)==A::cleared_without_rearm,"fresh stopped request");
    check(modes.view().stop_asserted()&&!modes.view().ready,"no rearm after recurrence");
    check(MockFaultResetPort{}.send(req,1)==A::refused,"missing endpoint");
    bad=req;bad.authorized=false;n=source.reads;
    check(endpoint.port().send(bad,1)==A::refused&&source.reads==n,"endpoint checks authorization");
    MockSafety restored(safety_cfg,9,{FaultRecord{fault_record_schema,9,1,fault_bit(MockFault::deadline)},0,false});
    MockFaultResetEndpoint restored_endpoint(restored,clock.port(),source.port());
    req.generation=modes.view().generation;source.input.authority_generation=req.generation;req.incident=1;
    check(dispatch_mock_fault_reset(modes,restored_endpoint.port(),clock.port(),req,true)==A::refused,"restore lane cannot clear");
    std::printf("THERMION_FAULT_RESET_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
