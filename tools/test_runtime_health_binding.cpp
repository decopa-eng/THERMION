#include "thm/mock_runtime_health.hpp"
#include "thm/mock_runtime_health_reader.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
void state_check(MockRuntimeHealthReader const& reader,Lifecycle state,std::uint64_t steps){
    auto const v=reader.observe();
    check(v&&v->state==state&&v->completed_steps==steps&&!v->lost_events,"actual state and progress, unknown loss");
}
template<class T> concept HasPort=requires(T&& r){runtime_health_port(static_cast<T&&>(r));};
struct Clock {Tick value{};static Tick read(void const* p) noexcept{return static_cast<Clock const*>(p)->value;}};
struct Provider {
    std::optional<MockRuntimeHealth> value{};
    mutable unsigned calls{};
    static std::optional<MockRuntimeHealth> read(void const* p) noexcept {
        auto const& self=*static_cast<Provider const*>(p);++self.calls;return self.value;
    }
};
}
static_assert(HasPort<Runtime&>);
static_assert(HasPort<Runtime const&>);
static_assert(!HasPort<Runtime>);
static_assert(!HasPort<Runtime const>);
int main(){
    ManualClock clock;Runtime owner(clock.port());
    MockRuntimeHealthReader reader(runtime_health_port(owner));
    state_check(reader,Lifecycle::constructed,0);
    check(owner.initialize()==Result::ok,"initialize");state_check(reader,Lifecycle::initialized,0);
    check(owner.prepare()==Result::ok,"prepare");state_check(reader,Lifecycle::ready,0);
    check(owner.start()==Result::ok,"start");state_check(reader,Lifecycle::running,0);
    check(clock.advance(1),"advance");
    check(owner.step()==Result::ok,"step");state_check(reader,Lifecycle::running,1);
    state_check(reader,Lifecycle::running,1);
    check(owner.steps()==1,"read does not create progress");
    check(owner.request_stop()==Result::ok,"stop request");state_check(reader,Lifecycle::quiescing,1);
    check(owner.finish_stop()==Result::ok,"finish stop");state_check(reader,Lifecycle::stopped,1);
    check(owner.step()==Result::invalid_transition,"stopped step rejected");
    state_check(reader,Lifecycle::stopped,1);
    Clock reg{3};Runtime faulty({&reg,Clock::read});
    check(faulty.initialize()==Result::ok&&faulty.prepare()==Result::ok&&faulty.start()==Result::ok,"fault setup");
    check(faulty.step()==Result::ok,"fault setup progress");
    reg.value=2;check(faulty.step()==Result::clock_regressed,"clock regression");
    state_check(MockRuntimeHealthReader(runtime_health_port(faulty)),Lifecycle::faulted,1);
    Runtime unavailable({});check(unavailable.initialize()==Result::invalid_transition,"missing clock");
    state_check(MockRuntimeHealthReader(runtime_health_port(unavailable)),Lifecycle::faulted,0);
    Provider p;MockRuntimeHealthReader supplied({&p,Provider::read});
    check(!supplied.observe()&&p.calls==1,"missing observation");
    p.value=MockRuntimeHealth{Lifecycle::running,7,0};
    auto const zero=supplied.observe();
    check(zero&&zero->lost_events==0&&p.calls==2,"explicit zero differs from unknown");
    p.value.reset();check(!supplied.observe()&&p.calls==3,"no cached fallback");
    p.value=MockRuntimeHealth{static_cast<Lifecycle>(255),0,{}};
    check(!supplied.observe()&&p.calls==4,"unknown lifecycle rejected");
    p.value=MockRuntimeHealth{Lifecycle::ready,1,{}};
    check(!supplied.observe()&&p.calls==5,"impossible early progress rejected");
    check(!MockRuntimeHealthReader({}).observe(),"absent port");
    check(!MockRuntimeHealthReader({nullptr,Provider::read}).observe(),"absent context");
    check(!MockRuntimeHealthReader({&p,nullptr}).observe()&&p.calls==5,"absent callback");
    std::printf("THERMION_RUNTIME_HEALTH_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
