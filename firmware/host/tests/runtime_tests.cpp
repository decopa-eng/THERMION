#include "thm/manual_clock.hpp"
#include "thm/runtime.hpp"
#include <cstdio>
#include <limits>
#include <array>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool ok, char const* name) {
    ++checks;
    if (!ok) { ++failures; std::fprintf(stderr,"FAIL %s\n",name); }
}
struct MutableClock { Tick value{}; static Tick read(void const* p) noexcept { return static_cast<MutableClock const*>(p)->value; } };
}
static_assert(!std::is_copy_constructible_v<ManualClock>);
static_assert(!std::is_move_constructible_v<ManualClock>);
static_assert(!std::is_copy_constructible_v<Runtime>);
namespace {
using Action = Result (Runtime::*)() noexcept;
constexpr std::array<Action,6> actions{&Runtime::initialize,&Runtime::prepare,&Runtime::start,&Runtime::step,&Runtime::request_stop,&Runtime::finish_stop};
constexpr std::array<Lifecycle,7> states{Lifecycle::constructed,Lifecycle::initialized,Lifecycle::ready,Lifecycle::running,Lifecycle::quiescing,Lifecycle::stopped,Lifecycle::faulted};
using S=Lifecycle;
using R=Result;
struct Expected { R result; S state; };
constexpr auto bad(S s) { return Expected{R::invalid_transition,s}; }
constexpr auto ok(S s) { return Expected{R::ok,s}; }
constexpr std::array<std::array<Expected,6>,7> oracle{{
    {ok(S::initialized),bad(S::constructed),bad(S::constructed),bad(S::constructed),bad(S::constructed),bad(S::constructed)},
    {bad(S::initialized),ok(S::ready),bad(S::initialized),bad(S::initialized),ok(S::quiescing),bad(S::initialized)},
    {bad(S::ready),bad(S::ready),ok(S::running),bad(S::ready),ok(S::quiescing),bad(S::ready)},
    {bad(S::running),bad(S::running),bad(S::running),ok(S::running),ok(S::quiescing),bad(S::running)},
    {bad(S::quiescing),bad(S::quiescing),bad(S::quiescing),bad(S::quiescing),ok(S::quiescing),ok(S::stopped)},
    {bad(S::stopped),bad(S::stopped),bad(S::stopped),bad(S::stopped),ok(S::stopped),ok(S::stopped)},
    {bad(S::faulted),bad(S::faulted),bad(S::faulted),bad(S::faulted),bad(S::faulted),bad(S::faulted)}
}};
bool reach(Runtime& r, MutableClock& clock, S goal) {
    if(goal==S::constructed) return true;
    if(r.initialize()!=R::ok) return false;
    if(goal==S::initialized) return true;
    if(r.prepare()!=R::ok) return false;
    if(goal==S::ready) return true;
    if(r.start()!=R::ok) return false;
    if(goal==S::running) return true;
    if(goal==S::faulted) { clock.value=0; return r.step()==R::clock_regressed; }
    if(r.request_stop()!=R::ok) return false;
    if(goal==S::quiescing) return true;
    return r.finish_stop()==R::ok;
}
void transition_matrix() {
    for(std::size_t s=0;s<states.size();++s) {
        for(std::size_t a=0;a<actions.size();++a) {
            MutableClock clock{10};
            Runtime r({&clock,MutableClock::read});
            bool const setup=reach(r,clock,states[s]) && r.state()==states[s];
            check(setup,"matrix setup");
            if(!setup) continue;
            auto const before=r.steps();
            auto const result=(r.*actions[a])();
            auto const want=oracle[s][a];
            check(result==want.result && r.state()==want.state &&
                r.steps()==before+static_cast<std::uint64_t>(a==3 && want.result==R::ok),
                "matrix result/state/step count");
        }
    }
}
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
    ClockPort blank{};
    check(!blank.valid() && !blank.now().has_value(),"default clock invalid safely");
    check(!ClockPort{&mc,nullptr}.now().has_value(),"missing callback safely rejected");
    check(!ClockPort{nullptr,MutableClock::read}.now().has_value(),"missing context safely rejected");
    MutableClock during_prepare{10};
    Runtime pr({&during_prepare,MutableClock::read});
    check(pr.initialize()==Result::ok,"prepare clock setup");
    during_prepare.value=9;
    check(pr.prepare()==Result::clock_regressed && pr.state()==Lifecycle::faulted,"reject regression at prepare");
    MutableClock after_prepare{10};
    Runtime ap({&after_prepare,MutableClock::read});
    check(ap.initialize()==Result::ok,"prepare updates time setup");
    after_prepare.value=12;
    check(ap.prepare()==Result::ok,"prepare accepts forward clock");
    after_prepare.value=11;
    check(ap.start()==Result::clock_regressed && ap.state()==Lifecycle::faulted,"start compares latest observation");
    MutableClock stop_clock{10};
    Runtime st({&stop_clock,MutableClock::read});
    check(st.initialize()==Result::ok && st.prepare()==Result::ok && st.start()==Result::ok,"stop clock setup");
    stop_clock.value=0;
    check(st.request_stop()==Result::ok && st.finish_stop()==Result::ok,"stop does not require clock");
    transition_matrix();
    std::printf("THERMION_HOST_CHECKS %u/%u\n",checks-failures,checks);
    return failures ? 1 : 0;
}
