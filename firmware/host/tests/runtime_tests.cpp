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
    // Separate transition boundaries and instance isolation.
    MutableClock before_start{20};
    Runtime pre({&before_start,MutableClock::read});
    check(pre.initialize()==Result::ok && pre.prepare()==Result::ok,"ready before rollback");
    before_start.value=19;
    check(pre.start()==Result::clock_regressed && pre.state()==Lifecycle::faulted,"reject regressed clock at start");
    Runtime early(clock.port());
    check(early.initialize()==Result::ok && early.request_stop()==Result::ok,"stop before prepare");
    check(early.finish_stop()==Result::ok && early.state()==Lifecycle::stopped,"early stop final state");
    check(early.prepare()==Result::invalid_transition && early.steps()==0,"no restart after early stop");
    Runtime no_read({&mc,nullptr});
    check(no_read.initialize()==Result::invalid_transition && no_read.state()==Lifecycle::faulted,"null read callback");
    Runtime no_context({nullptr,MutableClock::read});
    check(no_context.initialize()==Result::invalid_transition && no_context.state()==Lifecycle::faulted,"null context");
    ManualClock separate;
    Runtime isolated(separate.port());
    check(isolated.initialize()==Result::ok && isolated.prepare()==Result::ok && isolated.start()==Result::ok,"separate instance");
    check(isolated.step()==Result::ok && isolated.steps()==1 && r.state()==Lifecycle::stopped,"instance isolation");
    check(isolated.finish_stop()==Result::invalid_transition && isolated.state()==Lifecycle::running,"no stop completion without quiesce");
    check(isolated.request_stop()==Result::ok && isolated.finish_stop()==Result::ok,"separate stop");
    std::printf("THERMION_HOST_CHECKS %u/%u\n",checks-failures,checks);
    return failures ? 1 : 0;
}
