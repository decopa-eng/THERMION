#include "thm/mock_regulation_request.hpp"
#include "thm/mock_runtime_regulation_request.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
struct Fixture {
    std::optional<MockRegulationRequest> value{};
    unsigned calls{};
    ManualClock* advance{};
    static std::optional<MockRegulationRequest> read(void* p,NumericSnapshotInput const&) noexcept {
        auto& f=*static_cast<Fixture*>(p);++f.calls;
        if(f.advance)(void)f.advance->advance(1);
        return f.value;
    }
    MockRegulationRequestPort port() noexcept{return {this,read};}
};
template<class T> concept HasPort=requires(T&& v){regulation_request_port(static_cast<T&&>(v));};
}
static_assert(HasPort<MockRegulationBoundary&>);
static_assert(!HasPort<MockRegulationBoundary>);
static_assert(!HasPort<MockRegulationBoundary const&>);
int main(){
    using D=MockRegulationDispatch;using B=NumericBoundaryStatus;using N=NumericStatus;
    ManualClock clock;Runtime runtime(clock.port());MockSensor sensor(cfg);
    MockRegulationBoundary boundary({{2,1,100,5},cfg,7});
    auto port=regulation_request_port(boundary);
    NumericSnapshotInput in{0,7,{MockIntent::local_auto,1,true,false,20},{},25,true,{MockGateReason::no_permit}};
    auto dispatch=[&](){return dispatch_mock_regulation(runtime,clock.port(),port,in);};
    auto denied=[&](B expected,char const* label){auto const r=dispatch();check(r.status==D::observed_denied&&r.request&&r.request->disposition==expected&&!r.applied(),label);};
    auto pair=[&](std::uint64_t seq,Tick tick){
        check(sensor.submit({SensorRole::chamber,11,cfg.epoch,seq,seq,tick,Acquisition::valid,20,1},tick)==SampleStatus::valid,"chamber");
        check(sensor.submit({SensorRole::element,22,cfg.epoch,seq,seq,tick,Acquisition::valid,20,1},tick)==SampleStatus::valid,"element");
        in.now=tick;in.control=sensor.control_snapshot(tick);
    };
    pair(1,0);
    check(dispatch().status==D::not_running,"constructed");
    check(runtime.initialize()==Result::ok&&runtime.prepare()==Result::ok,"prepare");
    check(dispatch().status==D::not_running,"ready");
    check(runtime.start()==Result::ok,"start");
    denied(B::inhibited,"actual boundary denied");
    denied(B::replay_or_order,"actual replay");
    check(clock.advance(1),"advance");
    pair(2,1);in.mode.intent=MockIntent::stopped;
    denied(B::mode_ineligible,"STOP not eligible");
    in.mode.intent=MockIntent::local_auto;
    denied(B::replay_or_order,"STOP does not refresh sample");
    check(clock.advance(1),"advance");pair(3,2);
    in.safety_clear=false;denied(B::mode_ineligible,"safety loss");
    in.safety_clear=true;
    check(clock.advance(1),"advance");pair(4,3);
    in.config_generation=8;denied(B::invalid_context,"wrong config denied");
    in.config_generation=7;denied(B::inhibited,"corrected config still denied");
    Fixture f;
    auto read=[&](){return dispatch_mock_regulation(runtime,clock.port(),f.port(),in);};
    check(read().status==D::unavailable&&f.calls==1,"missing record");
    f.value=MockRegulationRequest{3,7,1,B::inhibited,N::inhibited};
    auto result=read();check(result.status==D::observed_denied&&result.request&&!result.applied()&&f.calls==2,"one passive denial record");
    f.value->evaluated_at=2;check(read().status==D::invalid_context,"old tick");
    f.value->evaluated_at=3;f.value->generation=2;check(read().status==D::invalid_context,"wrong generation");
    f.value->generation=1;f.value->config=8;check(read().status==D::invalid_context,"wrong config");
    f.value->config=7;f.value->numeric_status=N::calculated_mock;check(read().status==D::invalid_context,"numeric calculation not request");
    f.value->numeric_status=N::baseline;check(read().status==D::invalid_context,"baseline not request");
    f.value->numeric_status=N::inhibited;f.value->disposition=static_cast<B>(255);check(read().status==D::invalid_context,"unknown disposition");
    f.value->disposition=B::inhibited;
    auto n=f.calls;in.now=2;check(read().status==D::invalid_context&&f.calls==n,"old input no provider call");
    in.now=3;f.advance=&clock;check(read().status==D::invalid_context,"clock changed during evaluation");f.advance=nullptr;
    in.now=4;check(dispatch_mock_regulation(runtime,clock.port(),{},in).status==D::unavailable,"absent port");
    check(runtime.request_stop()==Result::ok,"stop");
    n=f.calls;check(read().status==D::not_running&&f.calls==n,"quiescing no callback");
    check(runtime.finish_stop()==Result::ok,"finish stop");
    check(read().status==D::not_running&&f.calls==n,"stopped no callback");
    check(runtime.steps()==0,"no fabricated progress");
    std::printf("THERMION_REGULATION_REQUEST_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
