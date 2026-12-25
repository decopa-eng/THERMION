#include "thm/manual_clock.hpp"
#include "thm/runtime.hpp"
#include <cstdio>
#include <limits>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool ok, char const* name) {
    ++checks;
    if (!ok) { ++failures; std::fprintf(stderr,"FAIL %s\n",name); }
}
struct MutableClock { Tick value{}; static Tick read(void const* p) noexcept { return static_cast<MutableClock const*>(p)->value; } };
}
int main() {
    ManualClock clock;
    Runtime r(clock.port());
    check(r.state()==Lifecycle::constructed,"initial state");
    check(r.step()==Result::invalid_transition,"step before initialize");
    check(r.start()==Result::invalid_transition,"start before prepare");
    check(r.initialize()==Result::ok,"initialize");
    check(r.initialize()==Result::invalid_transition,"no duplicate initialize");
    check(r.prepare()==Result::ok,"prepare");
    check(r.prepare()==Result::invalid_transition,"no duplicate prepare");
    check(r.start()==Result::ok,"start");
    check(clock.advance(3),"clock advance");
    check(r.step()==Result::ok && r.steps()==1,"one step");
    check(r.request_stop()==Result::ok && r.state()==Lifecycle::quiescing,"quiesce");
    check(r.step()==Result::invalid_transition && r.steps()==1,"no step while stopping");
    check(r.request_stop()==Result::ok,"repeated stop request");
    check(r.finish_stop()==Result::ok,"finish stop");
    check(r.finish_stop()==Result::ok,"repeat finish");
    check(r.start()==Result::invalid_transition,"no implicit restart");
    check(clock.advance(std::numeric_limits<Tick>::max()-3),"clock exact maximum");
    check(!clock.advance(1) && clock.port().now()==std::numeric_limits<Tick>::max(),"reject wrap without mutation");
    MutableClock mc{10};
    Runtime bad({&mc,MutableClock::read});
    check(bad.initialize()==Result::ok && bad.prepare()==Result::ok && bad.start()==Result::ok,"regression setup");
    mc.value=9;
    check(bad.step()==Result::clock_regressed && bad.state()==Lifecycle::faulted && bad.steps()==0,"clock rollback fails closed");
    check(bad.start()==Result::invalid_transition,"no restart after fault");
    Runtime missing({nullptr,nullptr});
    check(missing.initialize()==Result::invalid_transition && missing.state()==Lifecycle::faulted,"missing clock");
    std::printf("THERMION_HOST_CHECKS %u/%u\n",checks-failures,checks);
    return failures ? 1 : 0;
}
